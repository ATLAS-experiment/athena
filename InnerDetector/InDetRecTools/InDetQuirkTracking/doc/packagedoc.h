/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/**
@page InDetQuirkTracking_page InDetQuirkTracking

@section InDetQuirkTracking_introduction Introduction:
InDetQuirkTracking is a package which contains an AlgTool to reconstruct quirk
pairs in the inner detector. A quirk pair is two heavy charged particles bound
by an infracolour string of constant tension. The pair oscillates about its
centre of mass while the centre of mass drifts, so the trajectory of each
quirk is not helical and its radius is not monotonic in time. Standard track
finding does not reconstruct such a trajectory.
All units are in mm and MeV.

@section InDetQuirkTracking_howitworks How it works:
The input is two sets of space points, one per quirk, and the vertex at which
the pair is produced. The fitting tool implements
InDet::IQuirkTrackFinderTool and returns the two momenta and an
InDet::QuirkFitResult.

InDet::QuirkScanFitTool fits the two momenta and the string tension. The
starting points are constructed from the space points: the oscillation plane
and the drift axis are taken from the principal axes of the hit positions, and
the tension is scanned over a bracket. No momentum seed and no value of the
tension are required as input.

InDet::QuirkTrackFinderAlg obtains the candidates of the event from an
InDet::IQuirkCandidateSelectorTool, applies the fitting tool to each
and records the result as an xAOD::TrackParticleContainer. The trajectory
starts at the primary vertex of the event, which the algorithm reads from the
vertex container. The selector performs the assignment of space points to the
two quirks.

The trajectory model and the fit are in the private headers of the package and
have no Athena dependency. test/QuirkScanFitTool_test.cxx exercises them
directly and requires no input file.

@section InDetQuirkTracking_limitations Limitations:
The vertex is an input to the fit and is not itself fitted.

The trajectory model uses a constant axial field rather than the field service
and includes no energy loss.

Space points are not written to the AOD by default. See
ActsConfig.ActsPersistificationConfig.PersistifySpacePoints.
*/
