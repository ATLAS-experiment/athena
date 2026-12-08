#!/usr/bin/env python
# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

import json
from argparse import ArgumentParser

def parse_args():
    parser = ArgumentParser(
        prog='generate_L1TopoEmu_trig_json.py',
        description='Creates a json emulating groups of triggers defined in L1Menu',
    )
    parser.add_argument(
        'l1menu', type=str,
        help='L1 menu json from which to draw L1 trigger definitions'
    )
    parser.add_argument(
        '--output', type=str, default='triggers_emu.json',
        help='Output JSON for L1TopoRatesCalculator'
    )

    return parser.parse_args()

# Could move to external file, e.g. json
grouped_triggers = {
    # All primaries
    'L1_ALL_PRI_BPH': [
        'L1_BPH-2M9-2DR15-2MU5VF',
        'L1_BPH-8M15-0DR22-2MU5VF',
        'L1_BPH-0M10-3MU3VF',
    ],

    'L1_ALL_PRI_MU': [
        'L1_MU10BOM',
        'L1_MU14FCH',
        'L1_2MU8F',
        'L1_3MU5VF',
    ],

    'L1_ALL_PRI_TAU': [
        'L1_eTAU80_2cTAU30M_DR-eTAU30eTAU20',
        'L1_cTAU30M_2cTAU20M_DR-eTAU30LeTAU20L-jJ55',
        'L1_eTAU140',
        'L1_eTAU80_2eTAU60',
        'L1_cTAU20M_cTAU12M_4jJ30p0ETA24_0DETA24-eTAU30eTAU12',
        'L1_cTAU35M_2cTAU30M_2jJ55_3jJ50',

    ],

    'L1_ALL_PRI_XE': [
        'L1_jXE100',
        'L1_gXEJWOJ100',
        'L1_2jJ40_jXE110',
        'L1_MU14FCH_jXE80',
    ],

    'L1_ALL_PRI_EM': [
        'L1_eEM26M',
        'L1_2eEM18M',
        'L1_2eEM24L',
        'L1_eEM24L_3eEM12L',
        'L1_eEM40L_2eEM18L',
        'L1_ZAFB-04DPHIM-eEM18M',
        'L1_eEM18M_jEM25',
        'L1_13DR25-25M70-2eEM12L',
        'L1_2DR15-0M30-2eEM12L',
        'L1_DPHI-M70-2eEM15M',
    ],

    'L1_ALL_PRI_J': [
        'L1_jJ160',
        'L1_jJ125p30ETA49',
        'L1_3jJ90',
        'L1_4jJ40p0ETA25',
        'L1_jJ85p0ETA21_3jJ40p0ETA25',
        'L1_jMJJ-500-NFF',
        'L1_SC175-SCjJ10',
        'L1_gLJ140p0ETA25',
        'L1_BTAG-MU5VFjJ20_2jJ40p0ETA25_jJ50p0ETA25',
        'L1_HT190-jJ40s5pETA21',
    ],

    'L1_ALL_PRI_COMB': [
        'L1_eEM18M_2cTAU20M_jXE70',
        'L1_cTAU30M_3DR35-MU8F-eTAU30',
        'L1_MU8F_cTAU20M_jJ55_2jJ30',
        'L1_eEM18M_2cTAU20M_4jJ30',
    ],

    'L1_ALL_PRI_EXOT': [
        'L1_LATE-MU8F_jXE70',
        'L1_LLP2DPHI-jXE40-jJ40',
        'L1_10DR-MU14FCH-MU5VF',
        'L1_LFV-MU8VF',
        'L1_eTAU40HT',
        'L1_eTAU60HM',
    ],

    'L1_EOF_BPH': [
        'L1_BPH-2M9-0DR15-2MU3VF',
        'L1_BPH-2M9-2DR15-2MU5VF',
        'L1_LFV-MU5VF',
    ],

    'L1_EOF_MU': [
        'L1_DY-BOX-2MU3VF',
        'L1_2MU5VF',
        'L1_3MU3V',
    ],

    'L1_EOF_EM': [
        'L1_2eEM9',
    ],

    'L1_EOF_J': [
        'L1_jJ90',
        'L1_3jJ40p0ETA25',
    ],

    'L1_EOF_TAU': [
        'L1_cTAU30M_2cTAU20M_DR-eTAU30eTAU20',
        'L1_2cTAU50M_DPHI-2eTAU50',
    ],
}


def main():
    args = parse_args()
    menu = json.load(open(args.l1menu))

    emu_groups = []
    def compose_defs(deflist):
        return ' | '.join((f'({trigdef})' if '&' in trigdef else trigdef) for trigdef in deflist)

    all_triggers = set()
    all_primary_triggers = set()
    for group, triggers in grouped_triggers.items():
        deflist = []
        for trig in triggers:
            all_triggers.add(trig)
            if 'ALL_PRI' in group:
                all_primary_triggers.add(trig)
            deflist.append(menu['items'][trig]['definition'])

        emu_trig = {
            'name': group,
            'definition': compose_defs(deflist)
        }
        emu_groups.append(emu_trig)

    alldefs = [menu['items'][trig]['definition'] for trig in sorted(list(all_triggers))]
    all_primary_defs = [menu['items'][trig]['definition'] for trig in sorted(list(all_primary_triggers))]
    emu_groups.append(
        {
            'name': 'L1_PRIMARY',
            'definition': compose_defs(all_primary_defs)
        }
    )
    emu_groups.append(
        {
            'name': 'L1_ALL',
            'definition': compose_defs(alldefs)
        }
    )

    l1topo_triggers = {
        'L1_items': sorted(list(all_triggers)),
        'userDefinedL1items': emu_groups,
    }
    json.dump(l1topo_triggers,open(args.output,'w'),indent='\t')


if __name__=='__main__':
    main()