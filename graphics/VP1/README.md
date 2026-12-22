<!-- Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration -->


# VP1 (Virtual Point 1) - The ATLAS 3D event display

### Introduction 

VP1  is the 3D event display for ATLAS. VP1 is the acronym of "or Virtual Point 1", being "Point 1" the site at CERN where the ATLAS experiment is.

VP1 is a framework, there are:

    * base packages for common functions and interfaces (VP1Base, VP1Gui, ...)
    * system packages implementing access to specific data collections  and systems and to handle all the information  from them (VP1GeometrySystems, VP1AODSystems, VP1TrackSystems, ...) 
    * plugin packages which define the usage and the visualization of systems (VP1GeometryPlugin, VP13DCocktailPlugin, ...)
    
    
### Documentation

Main website: https://atlas-vp1.web.cern.ch/atlas-vp1/home/

A hands-on tutorial focused on producing beautiful and informative event displays for physics papers: https://atlas-vp1.web.cern.ch/atlas-vp1/doc_new/tutorial_physics/index.html

The VP1 Blog, a collection of useful tips & tricks: https://atlas-vp1.web.cern.ch/atlas-vp1/blog/

User's support: for all requests and reports, feel free to file a JIRA ticket on the VP1 JIRA project: https://its.cern.ch/jira/projects/ATLASVPONE/summary

Mailing list - feel free to send us any questions about VP1 and related topics: https://atlas-vp1.web.cern.ch/atlas-vp1/home/contacts/

 
### Track collection listing

The standard `vp1` launcher lists discovered full track and segment
collections without applying the geometry-based name filters. The Tracks
tab lists collections by their event-store keys. Select a collection to
draw it.

| Example | Track collection listing |
| --- | --- |
| `vp1 events.pool.root` | Lists all discovered full track and segment collections by default. |
| `vp1 --easy events.pool.root` | Applies the geometry-based name filters. |
| `VP1_ALWAYS_SHOW_ALL_TRACK_COLLECTIONS=0 vp1 events.pool.root` | Applies the same listing filters for this launch. |
| `VP1_ALWAYS_SHOW_ALL_TRACK_COLLECTIONS=1 vp1 --easy events.pool.root` | Applies the filters because `--easy` takes precedence. |

On a normal launch, VP1 uses any explicit value of
`VP1_ALWAYS_SHOW_ALL_TRACK_COLLECTIONS` and defaults to `1` when it is unset.
`--easy` sets it to `0` in the VP1 process. See the
[Tracks system README](VP1Systems/VP1TrackSystems/README.md) for the exact
name rules and examples involving Run 4 collections.

### Drawing xAOD tracks

In **Extrapolate from 1st parameter** mode, Analysis first uses the same
configured Athena extrapolator and single-parameter trajectory builder as
Tracks. The POOL launcher configures `AtlasExtrapolator` by default. Tracks
can still select a different tool or propagation destination in its own controls.

To configure `AtlasExtrapolation` as an optional Analysis fallback, run:

```bash
vp1 /path/to/myESD.pool.root VP1.UseLegacyAnalysisExtrapolation=True
```

In a ComponentAccumulator job, pass `useLegacyAnalysisExtrapolation=True`
to `VP1AlgCfg`. The alternate engine is tried only if the primary tool cannot
produce a drawable path. If neither tool produces a path, Analysis uses stored
track points or draws a 10 cm direction segment for a perigee-only track.
**Use existing track parameters** skips extrapolation.

### Inspecting tracking geometry in 3DCocktail

Use **TrkGeo → Display Options → Clip Plane** to expose the detector interior.
The default YZ cut keeps the positive X half. To identify the axes, enable
**Guides → Coordinate axes**, open **Configure** and select **Show labels**.

See [tracking geometry cutaways](VP1Systems/VP1TrackingGeometrySystems/README.md)
and [coordinate axis labels](VP1Systems/VP1GuideLineSystems/README.md) for
the available settings.

### Input files and geometry-only sessions

| Input | Example | How VP1 opens it |
| --- | --- | --- |
| One local POOL file | `vp1 /data/myESD.pool.root` | VP1 checks that the path exists and Athena reads the file and its metadata. |
| One POOL file on EOS | `vp1 'root://eosatlas.cern.ch:1094//eos/atlas/path/myESD.pool.root'` | VP1 passes the URL to Athena, which opens it through XRootD using the session's EOS access. |
| Multiple POOL files | `vp1 --filesInput='/data/first.pool.root,root://eosatlas.cern.ch:1094//eos/atlas/path/second.pool.root'` | Use a comma-separated list. Local paths are checked individually and XRootD URLs are passed through. |
| Geometry only | `vp1` or `vp1 --phaseII` | VP1 opens without event input. Use `--phaseII` to select the default Run 4 geometry tag. |

Both the positional filename and `--filesInput` accept `root://` URLs.
Athena reports remote access errors, including unavailable files and missing
EOS credentials. Use the same Athena flags for local and remote inputs,
including the SQLite options below.

### Selecting SQLite geometry

After setting up Athena, pass the SQLite geometry options as Athena flag
assignments on the VP1 command line. Use the database that was used to
reconstruct the input ESD.

```bash
vp1 myESD.pool.root GeoModel.SQLiteDB=True \
    "GeoModel.SQLiteDBFullPath=/path/to/geometry.db"
```

`GeoModel.SQLiteDB=True` enables the SQLite geometry reader.
`GeoModel.SQLiteDBFullPath` selects the database file. With a POOL input
file, VP1 uses its metadata for autoconfiguration and accepts explicit
Athena flag overrides such as these. Use `--phaseII` only for launches
without an input file, where it selects the default Run 4 geometry tag.

#### Advanced example with the Muon R4 combined reconstruction test

For an ESD produced by `runR4_MuonCombRecoSPOTTest.sh` using its default
geometry, resolve the same database with the Athena helper used by the test.
This example requires access to `atlas-nightlies.cern.ch` on CVMFS.

```bash
geometry_db=$(python -c 'from MuonGeoModelTestR4.testGeoModel import MuonPhaseIITestDefaults as d; print(d.GEODB_R4)') &&
vp1 myESD.pool.root GeoModel.SQLiteDB=True "GeoModel.SQLiteDBFullPath=$geometry_db"
```

Use the exact database path from the reconstruction job if it used a custom
database or a different release's test default.

### Event display approvals

For event displays which are not part of any physics paper and which you want to use for public usage (press release, multimedia, conference, talk, ...), you can ask an express approval on this dedicated JIRA project: https://its.cern.ch/jira/projects/ATLDISPLAY/summary


### Temporary workaround for remote snapshot rendering

Some X11/GLX servers report a zero `GLX_MAX_PBUFFER_PIXELS` value. Affected
Coin versions then reduce the offscreen dimensions to an invalid size, so VP1
cannot save snapshots or compose rendered views. The pixel-limit workaround restored
correct snapshots in our SSH/XQuartz setup. The corresponding Coin fix is
tracked for AthenaExternals in
[MR 1490](https://gitlab.cern.ch/atlas/atlasexternals/-/merge_requests/1490).

A separate failure occurs when older Coin versions request an indirect GLX
context for their offscreen bootstrap, but the display cannot create it.
The original combined shim restored snapshots and composer images in a tested
Ubuntu/Wayland client setup using SSH to lxplus. The packaged workaround now
tries the original context request first and automatically retries a failed
indirect request with direct rendering requested. No extra option is needed.
This context retry is separate from the pixel-limit fix in MR 1490.

Remote mode automatically activates this combined workaround before Athena or
Coin is loaded. The explicit `--fix-snapshots` flag also works in normal mode.
No AthenaExternals or Coin rebuild is needed.

1. Use an Athena release or local VP1 build containing this launcher change.
   For a local build, rebuild/install VP1Algs and source the build setup again.
   The support files are installed under `share/VP1Algs/offscreen-workaround`.

2. Connect with your usual working X11 forwarding (for example `ssh -Y HOST`)
   and set up Athena and your VP1 build as usual. Run VP1 inside its Linux
   environment, including the container or VM if applicable. Start from a
   shell without earlier experimental shims or custom Coin library overrides.

3. Remote mode activates the workaround automatically. To request it explicitly:

   ```bash
   vp1 --fix-snapshots
   vp1 --fix-snapshots /path/to/events.pool.root
   ```

   Before importing Athena, VP1 compiles and caches the shim, then restarts
   itself with the process-local preload. Other arguments are preserved.
   The first launch requires a C compiler (`${CC:-cc}`) and OpenGL/X11 headers
   inside Linux, not on the macOS display client. On EL9/Fedora the header
   packages are typically `mesa-libGL-devel` and `libX11-devel`.
   `CC` must name a single compiler executable. Supported targets are Linux
   glibc on aarch64 and x86_64. Help remains available without compiling.

4. Save a snapshot and verify that the file contains the expected image.
   Also test image composition if you use it. To keep the terminal output:

   ```bash
   vp1 --fix-snapshots 2>&1 | tee vp1-workaround.log
   ```

   The launcher prints `enabled for this VP1 process`. When a zero query is
   changed, the shim prints `GLX_MAX_PBUFFER_PIXELS: 0 -> 16777216` once.
   If an indirect context request fails, it also prints
   `Indirect GLX context creation failed; retry with direct=True succeeded`
   (or `failed`). Either correction can be exercised independently; the absence
   of a message means that correction was not needed or not reached.
   Inspect the image to verify successful rendering.

For an older release without the new option, copy both files from
[share/offscreen-workaround](VP1Algs/share/offscreen-workaround) into one
Linux directory and run `bash /path/to/vp1-with-glx-workaround` with your
usual VP1 arguments. No AthenaExternals rebuild is needed in either case.

The shim changes successful zero-valued `GLX_MAX_PBUFFER_PIXELS` query
results to a synthetic `4096 * 4096` value, matching Coin's existing maximum
tile dimensions. This is a temporary reporting workaround, not a guarantee
of available GPU memory or pbuffer capacity. Positive limits, width/height
queries, and successful context requests are unchanged. Only a failed
`glXCreateContext(..., direct=False)` request is retried with `direct=True`;
the display, visual and shared context arguments are preserved. Failed direct
requests are not retried. A direct request does not guarantee a hardware GPU;
software rendering such as Mesa llvmpipe may be used.

The retry applies to GLX context requests within the preloaded process, not
only Coin's bootstrap. It does not change EGL selection or guarantee a fix
for other rendering failures. Regression tests exercise the automatic retry
without an X server. Visual validation of this retry implementation is still
required on both the Ubuntu/Wayland and XQuartz setups; the Ubuntu result
above used the original shim, which always requested direct rendering.

The launcher sets `LD_PRELOAD` only for VP1 and its child processes, preserving
any existing preload list. It does not modify the installed libraries or your
shell setup. The compiled library is cached under
`${XDG_CACHE_HOME:-$HOME/.cache}/vp1-glx-workaround`. For a home directory that
cannot load shared libraries, choose an executable local filesystem:

```bash
VP1_GLX_WORKAROUND_CACHE_DIR=/path/to/private/local-cache \
  vp1 --fix-snapshots
```

To test whether your release and display setup work without either correction,
launch `vp1 --no-fix-snapshots`. The pixel-limit fix alone does not address context creation. You can
then delete its cache directory; the installed support files can stay in place. If snapshots
still fail with this workaround, keep the log and report the failure rather
than adding the earlier force-direct shim on top.

## Remote viewing

The `vp1` launcher detects SSH sessions, common VNC/XRDP/NX/X2Go session
indicators, nonlocal X11 displays and localhost X11 forwarding displays (number
10 or higher). Detection uses the launch environment, without opening an X11
connection or querying OpenGL. Containers without forwarding indicators and some
remote desktop configurations may not be detected; an SSH session can also be a
false positive. Restart with `vp1 --no-remote` to bypass detection and use normal
mode. Use `vp1 --remote` to force remote mode without automatic detection.
The two flags are mutually exclusive. Detection and the overrides are processed
before Athena imports, so remote mode can preload the GLX compatibility shim.

Remote mode automatically enables the snapshot/composer workaround on Linux
glibc (aarch64 or x86_64). The cache is reused; initial compilation requires a C
compiler and OpenGL/X11 development headers. If automatic preparation fails or
the platform is unsupported, VP1 continues with remote rotation settings and
reports why snapshot compatibility is unavailable in the terminal and startup
notice. An explicit `--fix-snapshots` request retains its failure-on-error behavior.

Use `vp1 --remote --no-fix-snapshots` to retain remote mode while disabling
automatic shim activation, or `vp1 --no-remote --fix-snapshots` to request the
shim in normal mode. `--fix-snapshots` and `--no-fix-snapshots` are mutually
exclusive. An already preloaded shim remains active: the opt-out prevents new
automatic activation and cannot unload a library inherited through `LD_PRELOAD`.

The launcher preserves arguments and existing preload entries across restart,
and verifies that its shim is already preloaded to prevent a restart loop.
No shim is built when requesting help.

Remote mode also defaults `COIN_FULL_INDIRECT_RENDERING` to `1` before loading
Coin. This allows supported OpenGL 1.1+ features and extensions in indirect
contexts, including polygon offset where available. It does not force indirect
rendering or hardware acceleration; direct contexts already bypass Coin's
conservative indirect-rendering restriction. Existing values (including `0` or
an empty value) are preserved. `COIN_FORCE_GL1_0_ONLY=1` takes precedence and
prevents the automatic full-feature default. Normal mode does not change either
Coin variable. Terminal and GUI notices report the effective policy.

To retain remote mode while opting out of full indirect features:

```bash
COIN_FULL_INDIRECT_RENDERING=0 vp1 --remote
```

These settings affect VP1 and its child processes, without modifying the shell.
Coin's conservative default exists for compatibility with problematic drivers;
use the override above if enabling newer features causes rendering problems.

Remote mode prints the detection reason in the terminal, displays a notice in
the first main window and keeps a **REMOTE MODE** indicator in the status bar.
The notices include snapshot compatibility status (active, disabled or unavailable).
Batch mode prints the terminal notice but does not show a GUI dialog.

The 3D viewer's right-click menu contains **Continue rotating after mouse
release**. It defaults to off in remote mode and on in normal mode. Changing it
stops any current inertial spin when disabled and saves the preference for future
viewers and launches. Normal and remote preferences are stored separately in Qt
settings; loading a VP1 configuration does not overwrite them. Existing open
viewers keep their current setting. Direct mouse rotation and camera tours are
unaffected. Remote mode also activates the GLX snapshot compatibility workaround as described above.
