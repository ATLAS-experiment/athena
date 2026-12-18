# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
from AthenaConfiguration.ComponentFactory import CompFactory

def PhysValSecVtxCfg(flags, 
                   name: str = 'PhysValSecVtx',
                   **kwargs) -> ComponentAccumulator:
    acc = ComponentAccumulator()
    acc.setPrivateTools(CompFactory.PhysValSecVtx(name=name, **kwargs))
    return acc

def SecVtxMonTool(flags, vertexContainer="VrtSecInclusive_SecondaryVertices"):
    from AthenaMonitoringKernel.GenericMonitoringTool import GenericMonitoringTool
    monTool = GenericMonitoringTool(flags, 'SecVtxMonTool')
    monTool.HistPath = 'SquirrelPlots/SecVtx/'+vertexContainer

    # position
    monTool.defineHistogram( 'x', path='EXPERT', type='TH1F',
                             title='Vertex_x;x [mm];Entries', opt='Sumw2',
                             xbins=300, xmin=-300, xmax=300 )
    monTool.defineHistogram( 'y', path='EXPERT', type='TH1F',
                             title='Vertex_y;y [mm];Entries', opt='Sumw2',
                             xbins=300, xmin=-300, xmax=300 )
    monTool.defineHistogram( 'z', path='EXPERT', type='TH1F',
                             title='Vertex_z;z [mm];Entries', opt='Sumw2',
                             xbins=300, xmin=-300, xmax=300 )
    monTool.defineHistogram( 'r', path='EXPERT', type='TH1F',
                             title='Vertex_r;r [mm];Entries', opt='Sumw2',
                             xbins=300, xmin=0, xmax=300 )

    # four vector
    monTool.defineHistogram( 'pt', path='EXPERT', type='TH1F',
                             title='Vertex_pt;p_{T} [GeV];Entries', opt='Sumw2',
                             xbins=100, xmin=0, xmax=100 )
    monTool.defineHistogram( 'eta', path='EXPERT', type='TH1F',
                             title='Vertex_eta;#eta;Entries', opt='Sumw2',
                             xbins=50, xmin=-2.5, xmax=2.5 )
    monTool.defineHistogram( 'phi', path='EXPERT', type='TH1F',
                             title='Vertex_phi;#phi;Entries', opt='Sumw2',
                             xbins=64, xmin=-3.2, xmax=3.2 )
    monTool.defineHistogram( 'm', path='EXPERT', type='TH1F',
                             title='Vertex_m;m [GeV];Entries', opt='Sumw2',
                             xbins=100, xmin=0, xmax=100 )

    # misc
    monTool.defineHistogram( 'ntrk', path='EXPERT', type='TH1I',
                             title='Vertex_ntrk;n_{trk};Entries', opt='Sumw2',
                             xbins=20, xmin=0, xmax=20 )
    monTool.defineHistogram( 'chi2', path='EXPERT', type='TH1F',
                             title='Vertex_chi2;#chi^{2}/n_{DoF};Entries', opt='Sumw2',
                             xbins=50, xmin=0, xmax=10 )
    monTool.defineHistogram( 'charge', path='EXPERT', type='TH1I',
                             title='Vertex_charge;charge;Entries', opt='Sumw2',
                             xbins=20, xmin=-10, xmax=10 )
    monTool.defineHistogram( 'mind0', path='EXPERT', type='TH1F',
                             title='Vertex_mind0;d_{0,min} [mm];Entries', opt='Sumw2',
                             xbins=100, xmin=0, xmax=10 )
    monTool.defineHistogram( 'maxd0', path='EXPERT', type='TH1F',
                             title='Vertex_maxd0;d_{0,max} [mm];Entries', opt='Sumw2',
                             xbins=300, xmin=0, xmax=300 )

    return monTool


def PhysValSecVtxGMCfg(flags, 
                   name: str = 'PhysValSecVtxGM',
                   **kwargs) -> ComponentAccumulator:
    acc = ComponentAccumulator()
    kwargs.setdefault("VertexContainerKey", "VrtSecInclusive_SecondaryVertices")
    kwargs.setdefault("MonTool", SecVtxMonTool(flags, vertexContainer=kwargs["VertexContainerKey"]))
    acc.addEventAlgo(CompFactory.PhysValSecVtxGM(name, **kwargs))
    return acc
