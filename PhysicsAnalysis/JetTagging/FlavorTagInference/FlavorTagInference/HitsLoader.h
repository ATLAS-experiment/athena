/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

  This is a subclass of IConstituentsLoader. It is used to load the general IParticles from the jet 
  and extract their features for the NN evaluation. For now it supports only neutral flow objects.
  Charged flow objects have experimental support and are not recommended for use.
*/

#ifndef HITS_LOADER_H
#define HITS_LOADER_H

// local includes
#include "FlavorTagInference/ConstituentsLoader.h"
#include "FlavorTagInference/CustomGetterUtils.h"

// EDM includes
#include "xAODJet/JetFwd.h"
#include "xAODBase/IParticle.h"
#include "xAODTracking/TrackMeasurementValidationContainer.h"

#ifndef XAOD_STANDALONE
#include "xAODInDetMeasurement/SpacePointContainer.h"
#endif

// STL includes
#include <string>
#include <vector>
#include <functional>
#include <exception>
#include <type_traits>
#include <regex>

namespace FlavorTagInference {

  using namespace FlavorTagInference;

    ConstituentsInputConfig createHitsLoaderConfig(
      std::pair<std::string, std::vector<std::string>> hits_names
    );

    // Subclass for Hits loader inherited from abstract IConstituentsLoader class
    template <class HitCont_t>
    class HitsLoaderBase : public IConstituentsLoader {
      public:
        HitsLoaderBase(const ConstituentsInputConfig&, const FTagOptions& options);
        Inputs getData(const xAOD::IParticle& jet) const override;
        const FTagDataDependencyNames& getDependencies() const override;
        const std::set<std::string>& getUsedRemap() const override;
        const std::string& getName() const override;
        const ConstituentsType& getType() const override;

        using Hit_t = typename HitCont_t::base_value_type;

      protected:
        // typedefs
        typedef xAOD::IParticle Jet;
        typedef std::pair<std::string, double> NamedVar;
        typedef std::pair<std::string, std::vector<double> > NamedSeq;
        // hit typedefs
        typedef std::vector<const Hit_t*> Hits;

        // getter function
        typedef std::function<NamedSeq(const Jet&, const Hits&)> SeqFromHits;

        // usings for Hits getter
        using AE = SG::AuxElement;
        using HitLinks = std::vector<ElementLink<HitCont_t>>;
        using TMVV = std::vector<const Hit_t*>;

        
        std::vector<const Hit_t*> getHitsFromJet(const xAOD::IParticle& jet) const;

        getter_utils::SeqGetter<Hit_t> m_seqGetter;        
        std::function<TMVV(const Jet&)> m_associator;
    };

    class TMVHitsLoader : public HitsLoaderBase<xAOD::TrackMeasurementValidationContainer> {
    public:
        using HitsLoaderBase::HitsLoaderBase;
    };


    #ifndef XAOD_STANDALONE
    class SPHitsLoader : public HitsLoaderBase<xAOD::SpacePointContainer> {
    public:
        using HitsLoaderBase::HitsLoaderBase;
    };
    #endif
}

#endif
