/*
Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "FlavorTagInference/HitsLoader.h"
#include "xAODPFlow/FlowElement.h"
#include "FlavorTagInference/StringUtils.h"

namespace FlavorTagInference {
    

    template <class HitCont_t>
    HitsLoaderBase<HitCont_t>::HitsLoaderBase(
        const ConstituentsInputConfig& cfg,
        const FTagOptions& options
    ):
        IConstituentsLoader(cfg),
        m_seqGetter(getter_utils::SeqGetter<Hit_t>(
          cfg.inputs, options))
    {
        SG::ConstAccessor<HitLinks> acc("hitsAssociatedWithJet");
        m_associator = [acc](const xAOD::IParticle& jet) -> TMVV {
          TMVV hits;
          for (const ElementLink<HitCont_t>& link : acc(jet)){
            if (!link.isValid()) {
              throw std::logic_error("invalid hits link");
            }
            hits.push_back(*link);
          }
          return hits;
        };

        m_used_remap = m_seqGetter.getUsedRemap();
        m_name = cfg.name;
    }

    template <class HitCont_t>
    auto HitsLoaderBase<HitCont_t>::getHitsFromJet(
        const xAOD::IParticle& jet
    ) const -> std::vector<const Hit_t*>
    {
        std::vector<const Hit_t*> hits;
        for (const Hit_t *tp : m_associator(jet)) {
          hits.push_back(tp);
        }
        return hits;
    }

    template <class HitCont_t>
    Inputs HitsLoaderBase<HitCont_t>::getData(const xAOD::IParticle& jet) const {
        Hits sorted_hits = getHitsFromJet(jet);
        return m_seqGetter.getFeats(jet, sorted_hits);
    }

    template <class HitCont_t>
    const FTagDataDependencyNames& HitsLoaderBase<HitCont_t>::getDependencies() const {
        return m_deps;
    }

    template <class HitCont_t>
    const std::set<std::string>& HitsLoaderBase<HitCont_t>::getUsedRemap() const {
        return m_used_remap;
    }

    template <class HitCont_t>
    const std::string& HitsLoaderBase<HitCont_t>::getName() const {
        return m_name;
    }

    template <class HitCont_t>
    const ConstituentsType& HitsLoaderBase<HitCont_t>::getType() const {
        return m_config.type;
    }


    // Explicit instantiation for the two hit container types
    template class HitsLoaderBase<xAOD::TrackMeasurementValidationContainer>;

    #ifndef XAOD_STANDALONE
    template class HitsLoaderBase<xAOD::SpacePointContainer>;
    #endif

}
