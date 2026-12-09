# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
## @file getProblemFolderFromLogs.py
## @brief The script for parse Athena debug logs and finding folders with different data (CREST and COOL)
## @author Evgeny Alexandrov <Evgeny.Alexandrov@cern.ch>
##
## Every IOV key a folder was retrieved at is compared, in one cool_crest_compare call per folder.
## The exit code is 0 if all compared folders are the same, 1 if any folder is different or could
## not be compared, 2 if the input file is missing.
##
## Limitation: cool_crest_compare compares JSON dumps in which CORAL writes float and double values
## with the default stream precision (6 significant digits), so values which differ only beyond
## that are reported as the same.

import argparse
import re
import subprocess
import sys
from collections import defaultdict
from dataclasses import dataclass, field
from enum import IntEnum
from pathlib import Path
from typing import Dict, Iterable, List, Optional, Tuple


# --------------------------------------------------------------------------- #
# Constants
# --------------------------------------------------------------------------- #

class CompareStatus(IntEnum):
    SAME = 0            # identical
    SAME_DATA = 1       # same "only data" (payload-only match)
    DIFFERENT = 2
    NO_CREST_DATA = 3
    CREST_OUTPUT_PROBLEM = 4
    COOL_OUTPUT_PROBLEM = 5
    CREST_CRASH = 6
    COOL_CRASH = 7
    WRONG_CREST_TAG = 8


# Single "master" line matching in cool_crest_compare output, per status.
# Order matters: first match wins.
_STATUS_PATTERNS: List[Tuple[re.Pattern, CompareStatus]] = [
    (re.compile(r'is the same in COOL and CREST'),                 CompareStatus.SAME),
    (re.compile(r'has the same only data in COOL and CREST'),      CompareStatus.SAME_DATA),
    (re.compile(r'is different in COOL and CREST'),                CompareStatus.DIFFERENT),
    (re.compile(r'ERROR in Crest\. CREST output has no data\.'),   CompareStatus.NO_CREST_DATA),
    (re.compile(r'CREST output file problem'),                     CompareStatus.CREST_OUTPUT_PROBLEM),
    (re.compile(r'COOL output file problem'),                      CompareStatus.COOL_OUTPUT_PROBLEM),
]

# Markers printed before per-timestamp lines; they apply to the whole folder.
_FOLDER_LEVEL_MARKERS: List[Tuple[re.Pattern, CompareStatus]] = [
    (re.compile(r'Start CREST dump:'),                          CompareStatus.CREST_CRASH),
    (re.compile(r'Start COOL dump:'),                           CompareStatus.COOL_CRASH),
    (re.compile(r'ERROR in Crest\. Global tag for folder'),     CompareStatus.WRONG_CREST_TAG),
]

_RE_COMPARE_HEADER = re.compile(r'Compare folder name:\s*(.+)$')
_RE_TIMESTAMP = re.compile(r'timestamp:\s*(\S+)')

_RE_USING_TAG = re.compile(r'Using tag (\S+)')
_RE_USING_TAG_FOR_FOLDER = re.compile(r'for folder (\S+)')
_RE_NO_DATA = re.compile(r'WARNING Folder (\S+) is requested but no data retrieved')
_RE_RETRIEVED = re.compile(r'Retrieved object:\s+folder\s+(?P<folder>\S+)\s+(?:at\s+)?IOV\s+(?P<iov>\S+)')

# Tags reported by cool_crest_compare, e.g. "(CrestTag=Foo, CoolTag=Bar)"
_RE_CREST_TAG = re.compile(r'CrestTag=([^\s,)]+)')
_RE_COOL_TAG = re.compile(r'CoolTag=([^\s,)]+)')

_RE_DB = re.compile(r'<db>(?P<db>[^<]+)</db>')
_RE_TAG = re.compile(r'<tag>(?P<tag>[^<]+)</tag>')
_RE_KEY = re.compile(r'<key>(?P<key>[^<]+)</key>')
_RE_NOOVER = re.compile(r'<noover\s*/>')
# Folder: '/' + path chars, stop at whitespace, '<', quote.
_RE_FOLDER = re.compile(r'/[^\s<>\'"]+')

# Lines that stop context collection (start of a new section/verdict).
_STOP_CONTEXT = re.compile(
    r'(Compare folder name:'
    r'|timestamp:'
    r'|Start CREST dump:'
    r'|Start COOL dump:'
    r'|ERROR in Crest\.'
    r'|CREST output file problem'
    r'|COOL output file problem'
    r'|The folder ")'
)

# Noise that is not kept as diagnostics.
_NOISE = re.compile(
    r'\[WARNING\] CREST_AUTH_MODE is unset'
    r'|MessageSvc not found'
    r'|ClassIDSvc\s+INFO'
    r'|Download tag would be:'
    r'|File (crest|cool)_dump/.* created'
    r'|Opening COOL connection'
    r'|HVS tag .* resolved to'
)


# --------------------------------------------------------------------------- #
# Data model
# --------------------------------------------------------------------------- #

@dataclass
class FolderInfo:
    """Everything we learned about a folder from the athena log."""
    db: Optional[str] = None
    tag: Optional[str] = None
    timestamps: List[str] = field(default_factory=list)
    command: Optional[str] = None

    def add_timestamp(self, ts: str) -> None:
        if ts and ts not in self.timestamps:
            self.timestamps.append(ts)


@dataclass
class CompareResult:
    status: CompareStatus
    lines: List[str] = field(default_factory=list)

    @property
    def message(self) -> str:
        return "\n".join(self.lines)


@dataclass
class FolderTags:
    """CREST/COOL tags as reported by cool_crest_compare."""
    crest: Optional[str] = None
    cool: Optional[str] = None


@dataclass
class ComparisonReport:
    """Aggregated comparison results, grouped by status."""
    folders: Dict[CompareStatus, Dict[str, Dict[str, CompareResult]]] = field(
        default_factory=lambda: defaultdict(lambda: defaultdict(dict))
    )
    commands: Dict[str, str] = field(default_factory=dict)
    tags: Dict[str, FolderTags] = field(default_factory=dict)

    def add(self, folder: str, key: str, res: CompareResult) -> None:
        self.folders[res.status][folder].setdefault(key, res)

    def has_problems(self) -> bool:
        problem_statuses = set(CompareStatus) - {
            CompareStatus.SAME, CompareStatus.SAME_DATA
        }
        return any(self.folders[s] for s in problem_statuses)


# --------------------------------------------------------------------------- #
# Parsing the athena log
# --------------------------------------------------------------------------- #

def _split_top_level(s: str) -> List[str]:
    """Split on commas that are outside single quotes."""
    out, buf, in_q = [], [], False
    for ch in s:
        if ch == "'":
            in_q = not in_q
            buf.append(ch)
        elif ch == ',' and not in_q:
            out.append(''.join(buf))
            buf = []
        else:
            buf.append(ch)
    if buf:
        out.append(''.join(buf))
    return out


def parse_folders_property(line: str) -> List[dict]:
    """
    Parse a 'Folders' property line (Python-list-like repr) into a list of
    dicts: {'folder': str, 'db': str, 'tag': str|None, 'key': str|None}.
    Skips '/TagInfo<metaOnly/>' marker elements.
    """
    result = []
    for raw in _split_top_level(line):
        elem = raw.strip()
        if len(elem) >= 2 and elem[0] == "'" and elem[-1] == "'":
            elem = elem[1:-1]
        if not elem or elem == '/TagInfo<metaOnly/>':
            continue

        db_m = _RE_DB.search(elem)
        if not db_m:
            continue
        db = db_m.group('db').strip()

        before = elem[:db_m.start()]
        after = elem[db_m.end():]

        # Folder: prefer after </db>, else last /-token before <db>.
        folder = None
        fm = _RE_FOLDER.search(after)
        if fm:
            folder = fm.group(0)
        else:
            matches = list(_RE_FOLDER.finditer(before))
            if matches:
                folder = matches[-1].group(0)
        if not folder:
            continue

        attrs_src = after
        tag_m = _RE_TAG.search(attrs_src)
        key_m = _RE_KEY.search(attrs_src)
        result.append({
            'folder': folder,
            'db': db,
            'tag': tag_m.group('tag') if tag_m else None,
            'key': key_m.group('key') if key_m else None,
        })
    return result


def _parse_folder_property_line(line: str, folders: Dict[str, FolderInfo]) -> None:
    if '/TagInfo<metaOnly/>' not in line:
        return
    for item in parse_folders_property(line):
        info = folders.setdefault(item['folder'], FolderInfo())
        info.db = item['db']
        if item['tag']:
            info.tag = item['tag']


def _parse_using_tag_line(line: str, folders: Dict[str, FolderInfo]) -> None:
    if 'Using tag ' not in line:
        return
    tag_match = _RE_USING_TAG.search(line)
    folder_match = _RE_USING_TAG_FOR_FOLDER.search(line)
    if not (tag_match and folder_match):
        return
    folder = folder_match.group(1)
    folders.setdefault(folder, FolderInfo()).tag = tag_match.group(1)


def _parse_no_data_line(line: str, unused: List[str]) -> None:
    m = _RE_NO_DATA.search(line)
    if m:
        unused.append(m.group(1))


def _parse_retrieved_line(line: str, folders: Dict[str, FolderInfo]) -> None:
    if 'Retrieved object: ' not in line:
        return
    m = _RE_RETRIEVED.search(line)
    if not m:
        return
    folder, ts = m.group('folder'), m.group('iov')
    folders.setdefault(folder, FolderInfo()).add_timestamp(ts)


def parse_athena_log(path: Path) -> Tuple[Dict[str, FolderInfo], List[str]]:
    """
    Return (folders, unused_folders) parsed from the athena log.

    `folders` maps folder name -> FolderInfo.
    `unused_folders` are folders for which Athena printed
    "requested but no data retrieved".
    """
    folders: Dict[str, FolderInfo] = {}
    unused: List[str] = []

    with path.open() as fh:
        for raw_line in fh:
            line = raw_line.rstrip()
            _parse_folder_property_line(line, folders)
            _parse_using_tag_line(line, folders)
            _parse_no_data_line(line, unused)
            _parse_retrieved_line(line, folders)

    return folders, unused


# --------------------------------------------------------------------------- #
# Running cool_crest_compare
# --------------------------------------------------------------------------- #

def build_command(app_path: str, args: argparse.Namespace,
                  folder: str, info: FolderInfo, server: str) -> str:
    parts = [
        app_path,
        '-g', args.gtag,
        '-G', args.gcooltag,
        '-f', folder,
        '-c', f'"{info.db}"',
        '-t', *info.timestamps,
        '-C', server,
    ]
    if info.tag:
        parts += ['--head'] if 'HEAD' in info.tag else ['-T', info.tag]
    return ' '.join(parts)


def run_comparisons(folders: Dict[str, FolderInfo], args: argparse.Namespace,
                    out_path: Path) -> Tuple[int, Dict[str, str]]:
    """
    Run cool_crest_compare for every folder with timestamps and a db.
    Returns (log_start_offset, {folder: command}).
    """
    server = f'{args.host}:{args.port}'
    commands: Dict[str, str] = {}

    if args.skipruncompare:
        log_start = 0
    else:
        with out_path.open('a') as fh:
            log_start = fh.tell()

    for folder, info in folders.items():
        if not info.timestamps:
            continue
        if not info.db:
            continue
        cmd = build_command(args.path, args, folder, info, server)
        info.command = cmd
        commands[folder] = cmd

        print(cmd)
        with out_path.open('a') as fh:
            if not args.skipruncompare:
                fh.write(f'Compare folder name: {folder}\n{cmd}\n')

        # shell=True because we intentionally embed quotes for -c "..."
        if not args.skipruncompare:
            subprocess.run(cmd + f' >>{out_path} 2>&1',
                           shell=True, check=False)

    return log_start, commands


# --------------------------------------------------------------------------- #
# Parsing cool_crest_compare output
# --------------------------------------------------------------------------- #

def parse_compare_output(
    out_path: Path, log_start: int
) -> Tuple[Dict[str, Dict[str, CompareResult]], Dict[str, FolderTags]]:
    """
    Parse the section of `out_path` appended after `log_start`.

    Returns:
        results: {folder: {key: CompareResult}}   key == "__folder__" or timestamp
        tags:    {folder: FolderTags}
    """
    results: Dict[str, Dict[str, CompareResult]] = {}
    tags: Dict[str, FolderTags] = {}
    current: Optional[str] = None
    # Context collection: (folder, key, CompareResult)
    collecting: Optional[Tuple[str, str, CompareResult]] = None

    def flush() -> None:
        nonlocal collecting
        collecting = None

    def remember_tags(folder: str, text: str) -> None:
        m = _RE_CREST_TAG.search(text)
        if m:
            tags.setdefault(folder, FolderTags()).crest = m.group(1)
        m = _RE_COOL_TAG.search(text)
        if m:
            tags.setdefault(folder, FolderTags()).cool = m.group(1)

    with out_path.open() as fh:
        fh.seek(log_start)
        for raw in fh:
            line = raw.rstrip('\n')
            stripped = line.rstrip()

            header = _RE_COMPARE_HEADER.search(stripped)
            if header:
                flush()
                current = header.group(1).strip()
                results.setdefault(current, {})
                continue
            if current is None:
                continue

            # Tags can appear in any line of the folder block.
            remember_tags(current, stripped)

            # Continue collecting context if active.
            if collecting is not None:
                if _STOP_CONTEXT.search(stripped):
                    flush()
                    # fall through: handle this line as an anchor
                elif not _NOISE.search(stripped) and stripped:
                    collecting[2].lines.append(stripped)
                    continue
                else:
                    continue

            # Folder-level markers (crash / wrong tag).
            for pattern, status in _FOLDER_LEVEL_MARKERS:
                if pattern.search(stripped):
                    res = CompareResult(status, [stripped])
                    results[current]['__folder__'] = res
                    collecting = (current, '__folder__', res)
                    break
            else:
                ts_match = _RE_TIMESTAMP.search(stripped)
                if not ts_match:
                    continue
                ts = ts_match.group(1)
                for pattern, status in _STATUS_PATTERNS:
                    if pattern.search(stripped):
                        res = CompareResult(status, [stripped])
                        results[current][ts] = res
                        if status != CompareStatus.SAME:
                            collecting = (current, ts, res)
                        break

    flush()

    # Drop folder-level marker when per-timestamp results exist.
    for folder, ts_map in results.items():
        if len(ts_map) > 1:
            ts_map.pop('__folder__', None)

    return results, tags


# --------------------------------------------------------------------------- #
# Reporting
# --------------------------------------------------------------------------- #

_STATUS_LABELS = {
    CompareStatus.DIFFERENT:            "Different data",
    CompareStatus.NO_CREST_DATA:        "No data in CREST",
    CompareStatus.SAME_DATA:            "Data the same, header is different",
    CompareStatus.CREST_OUTPUT_PROBLEM: "CREST problem folders",
    CompareStatus.COOL_OUTPUT_PROBLEM:  "COOL problem folders",
    CompareStatus.CREST_CRASH:          "CREST crash in folders",
    CompareStatus.COOL_CRASH:           "COOL crash in folders",
    CompareStatus.WRONG_CREST_TAG:      "CREST globaltagmap has wrong tag",
}

_CRASH_STATUSES = {CompareStatus.CREST_CRASH, CompareStatus.COOL_CRASH}


def build_report(
    compare_results: Dict[str, Dict[str, CompareResult]],
    commands: Dict[str, str],
    tags: Dict[str, FolderTags],
) -> ComparisonReport:
    report = ComparisonReport()
    for folder, key_map in compare_results.items():
        for key, res in key_map.items():
            report.add(folder, key, res)
        if folder in commands:
            report.commands[folder] = commands[folder]
    report.tags = tags
    return report


def create_problem_list_txt(report: ComparisonReport,
                            folders: Dict[str, FolderInfo],
                            args: argparse.Namespace) -> None:
    if (len(report.folders[CompareStatus.DIFFERENT])
            + len(report.folders[CompareStatus.CREST_CRASH]) == 0):
        return
    print("Create problem list in txt format:")
    with open("diff_folders.txt", "w", encoding="utf-8") as file:
        for status in (CompareStatus.DIFFERENT, CompareStatus.CREST_CRASH):
            for folder in report.folders[status]:
                info = folders.get(folder)
                db = info.db if info and info.db else "None"
                timestamp = info.timestamps
               # athena_tag = info.tag if info and info.tag else "None"
                ft = report.tags.get(folder)
                crest_tag = ft.crest if ft and ft.crest else "None"
                cool_tag = ft.cool if ft and ft.cool else "None"
                file.write(
                    f"{db} {folder} "
                    f"CrestTag={crest_tag} CoolTag={cool_tag} Timestamps={timestamp}\n"
                )


def print_report(report: ComparisonReport,
                 folders: Dict[str, FolderInfo],
                 unused: List[str],
                 no_db_folders: List[str],
                 args: argparse.Namespace) -> None:
    print("Problem folders:")
    for status, label in _STATUS_LABELS.items():
        if not report.folders[status]:
            continue
        if status == CompareStatus.SAME_DATA and not args.debug:
            continue
        print(label + ":")
        for folder in report.folders[status]:
            print(f"{report.commands.get(folder, folder)}")
            if status not in _CRASH_STATUSES:
                continue
            results = report.folders[status][folder]
            for key, res in results.items():
                key_label = "(folder)" if key == "__folder__" else key
                print(f"    [{key_label}] {res.status.name}")
                for ln in res.lines[1:]:
                    print(f"      {ln}")
        print()

    total = len(folders)
    compared = len({f for f, _ in _iter_compared(report)})
    print(
        f"Total folders in logs: {total}; "
        f"compared: {compared}; "
        f"unused: {len(unused)}; "
        f"correct: {len(report.folders[CompareStatus.SAME])}; "
        f"same-data: {len(report.folders[CompareStatus.SAME_DATA])}; "
        f"different: {len(report.folders[CompareStatus.DIFFERENT])}; "
        f"no CREST data: {len(report.folders[CompareStatus.NO_CREST_DATA])}; "
        f"COOL problems: {len(report.folders[CompareStatus.COOL_OUTPUT_PROBLEM])}; "
        f"CREST problems: {len(report.folders[CompareStatus.CREST_OUTPUT_PROBLEM])}; "
        f"COOL crash: {len(report.folders[CompareStatus.COOL_CRASH])}; "
        f"CREST crash: {len(report.folders[CompareStatus.CREST_CRASH])}; "
        f"wrong CREST tag: {len(report.folders[CompareStatus.WRONG_CREST_TAG])}"
    )

    for status in (CompareStatus.COOL_CRASH, CompareStatus.CREST_CRASH):
        if report.folders[status]:
            print(_STATUS_LABELS[status] + ":", list(report.folders[status]))

    if no_db_folders:
        print("Folders without <db> in the Folders property (not compared):", no_db_folders)

    compared_set = {f for f, _ in _iter_compared(report)}
    uncompared = set(folders) - compared_set - set(unused)
    if uncompared:
        print("Incomparable folders:", sorted(uncompared))
    if unused:
        print("Unread (Unused) folders:", unused)

    if args.debug:
        if report.folders[CompareStatus.SAME]:
            print("Correct folders:", list(report.folders[CompareStatus.SAME]))
        print("Full folder list:", sorted(compared_set))
        print("Total list folders in log:", sorted(folders))


def _iter_compared(report: ComparisonReport) -> Iterable[Tuple[str, CompareStatus]]:
    for status, mapping in report.folders.items():
        for folder in mapping:
            yield folder, status


# --------------------------------------------------------------------------- #
# CLI
# --------------------------------------------------------------------------- #

def parse_args(argv: Optional[Iterable[str]] = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description='Parse Athena debug logs and compare CREST/COOL data.',
        add_help=True,
    )
    parser.add_argument('--input', required=True,
                        help='Athena job log (text format) containing '
                             '"INFO Retrieved object: folder ..." lines.')
    parser.add_argument('--gtag', required=True, help='Global tag for CREST')
    parser.add_argument('--gcooltag', required=True, help='Global tag for COOL')
    parser.add_argument('--host', default='https://crest.cern.ch',
                        help='CREST service host (default: https://crest.cern.ch)')
    parser.add_argument('--port', default='443',
                        help='CREST service port (default: 443)')
    parser.add_argument('--out', default='log.out',
                        help='Output file for logs (default: log.out)')
    parser.add_argument('--path', default='cool_crest_compare',
                        help='Path to cool_crest_compare (default: cool_crest_compare)')
    parser.add_argument('--debug', action='store_true',
                        help='Enable debug output')
    parser.add_argument('--skipruncompare', action='store_true',
                        help='Skip real run compare application. Use old log of compare. '
                             'Intended for developers only.')
    parser.add_argument('--printproblemfolder', action='store_true',
                        help='Print special file with name diff_folders.txt. This file has list of problem folders with tags')
    return parser.parse_args(argv)


def main(argv: Optional[Iterable[str]] = None) -> int:
    args = parse_args(argv)

    input_path = Path(args.input)
    if not input_path.is_file():
        print("Error: input file does not exist", file=sys.stderr)
        return 2

    out_path = Path(args.out)
    folders, unused = parse_athena_log(input_path)
    if args.debug:
        print(f"Parsed {len(folders)} folders, {len(unused)} unused")
    no_db_folders = [f for f, info in folders.items()
                     if info.timestamps and not info.db]

    log_start, commands = run_comparisons(folders, args, out_path)
    compare_results, tags = parse_compare_output(out_path, log_start)
    report = build_report(compare_results, commands, tags)

    print_report(report, folders, unused, no_db_folders, args)

    if(args.printproblemfolder):
      create_problem_list_txt(report, folders, args)

    return 1 if report.has_problems() or no_db_folders else 0



if __name__ == "__main__":
    sys.exit(main())

