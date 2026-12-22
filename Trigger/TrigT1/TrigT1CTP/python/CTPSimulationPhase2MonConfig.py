# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaMonitoringKernel.GenericMonitoringTool import GenericMonitoringTool


def CTPSimulationPhase2MonTool(flags, l1menu=None):
    """MonTool for CTPSimulationPhase2.

    l1menu: an L1MenuAccess. Default to using one from the job's flags.
    """
    if l1menu is None:
        from TrigConfigSvc.TriggerConfigAccess import getL1MenuAccess
        l1menu = getL1MenuAccess(flags)

    monTool = GenericMonitoringTool(flags, 'MonTool')
    path = 'EXPERT'

    monTool.defineHistogram('bcid', path=path, type='TH1I', title='Bunch crossing ID;BCID;Events',
                            xbins=3564, xmin=-0.5, xmax=3563.5)

    # item decisions after each stage (tbp, tap, tav) vs CTP ID (output)
    maxItems = 1024  # LVL1::CTPConstants::MAX_TRIG_ITEMS
    labelsById = [''] * maxItems
    for itemName, item in l1menu.itemsWithCtpid().items(): 
        labelsById[item['ctpid']] = f"{item['ctpid']} ({itemName})"

    for stage, desc in (('tbp', 'before prescale'), ('tap', 'after prescale'), ('tav', 'after veto')):
        # defineHistogram('xvar[,yvar][;histName]', title='title;x-axis;y-axis', ...)
        monTool.defineHistogram(f'{stage}Id;{stage}ById', path=path, type='TH1I',
                                title=f'Items passed {desc};CTP ID;Events',
                                xbins=maxItems, xmin=-0.5, xmax=maxItems - 0.5, xlabels=labelsById)

    # threshold multiplicities
    # x axis: thresholds ordered by connector and start bit, then the rest (e.g. internal) in menu order
    # y axis: 0 up to the largest multiplicity of the widest trigger line
    allThr = []
    maxBits = 1
    for conn in l1menu.connectorNames():
        # this connector's trigger lines in start-bit order
        lines = sorted(l1menu.connector(conn)["triggerlines"], key=lambda tl: tl['startbit'])
        for tl in lines:
            if tl['name'] not in allThr:
                allThr.append(tl['name'])
            maxBits = max(maxBits, tl.get('nbits', 1))

    for thr in l1menu.thresholdNames():
        if thr not in allThr:
            allThr.append(thr)
    nMult = 2 ** maxBits  

    monTool.defineHistogram('thrName,thrMult;thrMult', path=path, type='TH2I',
                            title='Threshold multiplicity;;Multiplicity',
                            xbins=len(allThr), xmin=0, xmax=len(allThr), xlabels=allThr,
                            ybins=nMult, ymin=-0.5, ymax=nMult - 0.5)

    return monTool
