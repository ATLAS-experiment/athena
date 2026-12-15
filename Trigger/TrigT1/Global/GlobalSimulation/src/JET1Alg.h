/*
 *   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */

#ifndef GLOBALSIM_JET1ALG_H
#define GLOBALSIM_JET1ALG_H

/*
  JET1 GEP Algorithm Simulation
*/

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "Gaudi/Property.h"


#include "TrigGepPerf/WTAConeParallelHelper.h"
#include "TrigGepPerf/WTACone2PassMaker.h"

#include "xAODCore/BaseContainer.h"

#include <vector>

namespace GlobalSim {

    class JET1Alg : public AthReentrantAlgorithm {
    public:

        using AthReentrantAlgorithm::AthReentrantAlgorithm;

        /** @brief initialize function running before first event */
        virtual StatusCode  initialize() override;
        /** @brief execute function running for every event */
        virtual StatusCode  execute(const EventContext& ) const override;

    private:

        /** @brief Key for the Input cell towers. Name of property is taken from TeamGate */
        SG::ReadHandleKey<xAOD::BaseContainer> m_inputTowersKey{this, "topoc_pu_type", "GlobalSim_CellTowers", "type=TowerV4; Key for the tower input (v4 encoding)"};

        /** @brief Key for the output jets. Name of property is taken from TeamGate */
        SG::WriteHandleKey<xAOD::BaseContainer> m_outputKey{this, "main_output", "GlobalSim_JET1Jets", "type=JET1Jet; Key for the output container"};

        /** @brief Algorithm settings in physical units, converted to tower codes through the input BitSpec in initialize */
        Gaudi::Property<float> m_constEtCut{this, "ConstEtCut", 2.0, "Minimum tower Et (GeV) for a tower to be used"};
        Gaudi::Property<float> m_seedEtCut{this, "SeedEtCut", 5.0, "Minimum tower Et (GeV) for a tower to be a seed"};
        Gaudi::Property<float> m_jetDR{this, "JetDR", 0.4, "Cone radius in eta/phi"};

        /** @brief Engine settings that are counts, passed unchanged */
        Gaudi::Property<unsigned int> m_blockN{this, "BlockN", 4, "Number of phi blocks processed in parallel"};
        Gaudi::Property<unsigned int> m_maxConstN{this, "MaxConstN", 250, "Maximum number of non-seed towers per block"};
        Gaudi::Property<unsigned int> m_maxSeedSortingN{this, "MaxSeedSortingN", 50, "Length of the Et-sorted seed candidate list per block"};
        Gaudi::Property<unsigned int> m_maxSeedN{this, "MaxSeedN", 10, "Maximum number of jets per block"};
        Gaudi::Property<unsigned int> m_maxConstPerJetN{this, "MaxConstPerJetN", 99, "Maximum number of constituents per jet"};
        Gaudi::Property<unsigned int> m_jetN{this, "JetN", 10, "Maximum number of output jets"};
        Gaudi::Property<bool> m_storeAmbiguousJets{this, "StoreAmbiguousJets", true, "Extend the output list by the number of equal-Et jets, since the firmware block merge order is latency dependent"};

        /** @brief Engine bit widths. 0 keeps the default of WTAParameters. They are passed to the
            engine through WTAParameters in every event */
        Gaudi::Property<unsigned int> m_ptBitWidth{this, "PtBitWidth", 0, "Bit width of Et in the WTA engine (0: engine default)"};
        Gaudi::Property<unsigned int> m_etaBitWidth{this, "EtaBitWidth", 0, "Bit width of eta in the WTA engine (0: engine default)"};
        Gaudi::Property<unsigned int> m_phiBitWidth{this, "PhiBitWidth", 0, "Bit width of phi in the WTA engine (0: engine default)"};
        Gaudi::Property<std::vector<unsigned int>> m_ringPtBitWidths{this, "RingPtBitWidths", {}, "Bit widths of the ring 0-4 Et sums in the WTA engine (empty: engine default)"};

        /** @brief Tower codes of the settings above, set in initialize */
        unsigned int m_constEtCode{0};
        unsigned int m_seedEtCode{0};
        unsigned int m_jetDRCode{0};

        /** @brief Engine bit widths in use (properties, or the WTAParameters defaults), set in initialize */
        WTABitWidth m_widths;

    };

}
#endif
