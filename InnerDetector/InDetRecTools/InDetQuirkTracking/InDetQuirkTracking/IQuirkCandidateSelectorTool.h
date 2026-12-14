/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
#ifndef INDETQUIRKTRACKING_IQUIRKCANDIDATESELECTORTOOL_H
#define INDETQUIRKTRACKING_IQUIRKCANDIDATESELECTORTOOL_H

#include <vector>
#include "GaudiKernel/IAlgTool.h"
#include "GaudiKernel/EventContext.h"
#include "GeoPrimitives/GeoPrimitives.h"
#include "InDetQuirkTracking/IQuirkTrackFinderTool.h"

namespace InDet {

  /// The space points assigned to each quirk of one pair.
  struct QuirkCandidate {
    std::vector<QuirkSpacePoint> spacePoints1;
    std::vector<QuirkSpacePoint> spacePoints2;
    int pdgId1{0};
    int pdgId2{0};
  };

  /// Builds quirk pair candidates for one event by assigning space points to
  /// the two quirks.
  class IQuirkCandidateSelectorTool : virtual public IAlgTool {
  public:
    DeclareInterfaceID(IQuirkCandidateSelectorTool, 1, 0);
    virtual ~IQuirkCandidateSelectorTool() = default;

    /// Append the candidates of this event. An event with none is not an
    /// error.
    virtual StatusCode candidates(const EventContext& ctx,
                                  std::vector<QuirkCandidate>& out) const = 0;
  };

}  // namespace InDet

#endif
