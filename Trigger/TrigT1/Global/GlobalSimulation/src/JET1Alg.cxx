/*
 *   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */

#include "JET1Alg.h"
#include "GlobalSimulation/Object.h"
#include "GlobalSimulation/Tower.h"
#include "GlobalSimulation/JET1Jet.h"
#include "xAODCore/AuxContainerBase.h"

#include <cmath>
#include <cstdint>
#include <type_traits>

namespace GlobalSim {
  
    namespace {
        // Code of a value in a field
        template <typename Field>
        std::int64_t toCode(const Field& field, float value) {
            return field.encode(value).code();
        }

        // Largest code that fits in a number of bits
        std::uint64_t maxCode(unsigned int bits) {
            return bits >= 64 ? ~std::uint64_t{0} : (std::uint64_t{1} << bits) - 1;
        }
    }

    StatusCode JET1Alg::initialize() {

        CHECK( m_inputTowersKey.initialize() );
        CHECK( m_outputKey.initialize() );

        // Engine bit widths: set before any check below, since the checks use the engine ranges
        if (!m_ringPtBitWidths.value().empty() && m_ringPtBitWidths.value().size() != 5) {
            ATH_MSG_ERROR("RingPtBitWidths needs 5 values (rings 0-4), got " << m_ringPtBitWidths.value().size());
            return StatusCode::FAILURE;
        }
        std::vector<unsigned int> allWidths{m_ptBitWidth.value(), m_etaBitWidth.value(), m_phiBitWidth.value()};
        allWidths.insert(allWidths.end(), m_ringPtBitWidths.value().begin(), m_ringPtBitWidths.value().end());
        for (unsigned int bits : allWidths) {
            if (bits > 64) {
                ATH_MSG_ERROR("Engine bit widths must be between 1 and 64 (0 keeps the default), got " << bits);
                return StatusCode::FAILURE;
            }
        }
        // Start from the engine defaults, then apply the properties that are set
        m_widths = WTABitWidth{};
        if (m_ptBitWidth.value() > 0) m_widths.m_pt_t_bits = m_ptBitWidth.value();
        if (m_etaBitWidth.value() > 0) m_widths.m_eta_t_bits = m_etaBitWidth.value();
        if (m_phiBitWidth.value() > 0) m_widths.m_phi_t_bits = m_phiBitWidth.value();
        if (!m_ringPtBitWidths.value().empty()) {
            const auto& r = m_ringPtBitWidths.value();
            unsigned int* ringBits[] = {&m_widths.m_ring0_pt_t_bits, &m_widths.m_ring1_pt_t_bits, &m_widths.m_ring2_pt_t_bits,
                                        &m_widths.m_ring3_pt_t_bits, &m_widths.m_ring4_pt_t_bits};
            for (std::size_t i = 0; i < 5; ++i) {
                if (r[i] > 0) *ringBits[i] = r[i];
            }
        }

        // The engine grid (eta 0..ETA_MAX, phi 0..PHI_LEN) must fit in the widths
        if (ETA_MAX.raw() > maxCode(m_widths.m_eta_t_bits) || PHI_LEN.raw() > maxCode(m_widths.m_phi_t_bits)) {
            ATH_MSG_ERROR("EtaBitWidth/PhiBitWidth too narrow for the engine grid: eta range "
                          << maxCode(m_widths.m_eta_t_bits) << ", phi range " << maxCode(m_widths.m_phi_t_bits));
            return StatusCode::FAILURE;
        }

        // Thresholds in tower Et codes
        const auto constEtCode = toCode(v4::Tower::ptt, m_constEtCut.value());
        const auto seedEtCode = toCode(v4::Tower::ptt, m_seedEtCut.value());

        // dR as a number of bins: the difference to the code of 0 removes any
        // offset of the encoding. The cone is a disc in tower bins with one
        // radius for eta and phi, so both must give the same number of bins.
        const auto dREta = toCode(v4::Tower::eta, m_jetDR.value()) - toCode(v4::Tower::eta, 0);
        const auto dRPhi = toCode(v4::Tower::phi, m_jetDR.value()) - toCode(v4::Tower::phi, 0);
        if (dREta != dRPhi || dREta <= 0) {
            ATH_MSG_ERROR("JetDR = " << m_jetDR.value() << " gives " << dREta << " eta bins but "
                          << dRPhi << " phi bins");
            return StatusCode::FAILURE;
        }

        if (constEtCode < 0 || seedEtCode < 0
            || static_cast<std::uint64_t>(constEtCode) > maxCode(m_widths.m_pt_t_bits)
            || static_cast<std::uint64_t>(seedEtCode) > maxCode(m_widths.m_pt_t_bits)
            || static_cast<std::uint64_t>(dREta) > maxCode(m_widths.m_eta_t_bits)) {
            ATH_MSG_ERROR("Settings out of range of the WTA engine: ConstEtCut code " << constEtCode
                          << ", SeedEtCut code " << seedEtCode << ", JetDR code " << dREta);
            return StatusCode::FAILURE;
        }
        m_constEtCode = constEtCode;
        m_seedEtCode = seedEtCode;
        m_jetDRCode = dREta;

        // The engine fixes the number of phi bins at compile time (PHI_LEN in
        // WTASimTypes.h); it must match the phi binning of the input towers.
        using PhiBits = std::remove_cvref_t<decltype(v4::Tower::phi)>::bits_type;
        const double phiWidth = v4::Tower::phi.decode(PhiBits{1}) - v4::Tower::phi.decode(PhiBits{0});
        const long phiBins = std::lround(2 * M_PI / phiWidth);
        if (phiBins != static_cast<long>(PHI_LEN.raw())) {
            ATH_MSG_ERROR("Input towers have " << phiBins << " phi bins, the WTA engine is built for "
                          << PHI_LEN.raw());
            return StatusCode::FAILURE;
        }

        if (m_blockN.value() == 0 || PHI_LEN.raw() % m_blockN.value() != 0) {
            ATH_MSG_ERROR("BlockN must divide the " << PHI_LEN.raw() << " phi bins, got " << m_blockN.value());
            return StatusCode::FAILURE;
        }

        // The output fields must hold what the engine produces
        const bool outputFits =
            JET1Jet::ptt.width >= m_widths.m_pt_t_bits &&
            JET1Jet::eta.width >= m_widths.m_eta_t_bits &&
            JET1Jet::phi.width >= m_widths.m_phi_t_bits &&
            JET1Jet::ring_zero_ptt.width >= m_widths.m_ring0_pt_t_bits &&
            JET1Jet::ring_one_ptt.width >= m_widths.m_ring1_pt_t_bits &&
            JET1Jet::ring_two_ptt.width >= m_widths.m_ring2_pt_t_bits &&
            JET1Jet::ring_three_ptt.width >= m_widths.m_ring3_pt_t_bits &&
            JET1Jet::ring_four_ptt.width >= m_widths.m_ring4_pt_t_bits &&
            JET1Jet::total_tobs.width >= m_widths.m_tob_n_t_bits &&
            JET1Jet::ring_one_tobs.width >= m_widths.m_ring1_tobn_t_bits &&
            JET1Jet::ring_two_tobs.width >= m_widths.m_ring2_tobn_t_bits &&
            JET1Jet::ring_three_tobs.width >= m_widths.m_ring3_tobn_t_bits &&
            JET1Jet::ring_four_tobs.width >= m_widths.m_ring4_tobn_t_bits;
        if (!outputFits) {
            ATH_MSG_ERROR("JET1Jet fields are narrower than the WTA engine output");
            return StatusCode::FAILURE;
        }

        ATH_MSG_INFO("Tower codes: ConstEtCut " << m_constEtCode << ", SeedEtCut " << m_seedEtCode
                     << ", JetDR " << m_jetDRCode << "; phi bins " << phiBins
                     << "; engine widths pt/eta/phi " << m_widths.m_pt_t_bits << "/"
                     << m_widths.m_eta_t_bits << "/" << m_widths.m_phi_t_bits
                     << ", ring Et " << m_widths.m_ring0_pt_t_bits << "/" << m_widths.m_ring1_pt_t_bits << "/"
                     << m_widths.m_ring2_pt_t_bits << "/" << m_widths.m_ring3_pt_t_bits << "/"
                     << m_widths.m_ring4_pt_t_bits);

        return StatusCode::SUCCESS;
    }

    StatusCode JET1Alg::execute(const EventContext& ctx) const {

        ATH_MSG_DEBUG("Building WTAConeJets");
        // Read the GlobalCellTowers
        auto towers = SG::makeHandle(m_inputTowersKey, ctx);
        CHECK(towers.isValid());
        auto nTowers = towers->size();
        ATH_MSG_DEBUG("Reading " << nTowers << " cell towers from xAOD::BaseContainer");

        std::vector<WTATrigObj> input_towers;
        unsigned int nOutOfRange = 0;
        for(size_t i = 0; i < nTowers; i++){
            Object<v4::Tower> tower( *towers->at(i) );
            const auto ptt = tower.ptt.bits().to_ulong();
            const auto eta = tower.eta.bits().to_ulong();
            const auto phi = tower.phi.bits().to_ulong();
            // The engine keeps the low bits only; count towers where that loses information
            if (ptt > maxCode(m_widths.m_pt_t_bits) || eta > maxCode(m_widths.m_eta_t_bits) || phi >= PHI_LEN.raw()) ++nOutOfRange;
            WTATrigObj this_tower(ptt, eta, phi, 0, i);
            input_towers.push_back(this_tower);
        }
        if (nOutOfRange > 0) {
            ATH_MSG_WARNING(nOutOfRange << " of " << nTowers << " towers exceed the WTA engine ranges and are truncated");
        }

        // Do the usual
        std::unique_ptr<WTAConeMaker> MyWTAConeMaker = std::make_unique<WTACone2PassMaker>();
        WTAParameters MyWTAParameters = WTAParameters(
                                  m_constEtCode,
                                  m_seedEtCode,
                                  m_jetDRCode,
                                  m_maxConstN.value(),
                                  m_maxSeedSortingN.value(),
                                  m_maxSeedN.value(),
                                  m_maxConstPerJetN.value()
                                  );
        MyWTAParameters.SetPtBitWidth(m_widths.m_pt_t_bits);
        MyWTAParameters.SetEtaBitWidth(m_widths.m_eta_t_bits);
        MyWTAParameters.SetPhiBitWidth(m_widths.m_phi_t_bits);
        MyWTAParameters.SetRing0PtBitWidth(m_widths.m_ring0_pt_t_bits);
        MyWTAParameters.SetRing1PtBitWidth(m_widths.m_ring1_pt_t_bits);
        MyWTAParameters.SetRing2PtBitWidth(m_widths.m_ring2_pt_t_bits);
        MyWTAParameters.SetRing3PtBitWidth(m_widths.m_ring3_pt_t_bits);
        MyWTAParameters.SetRing4PtBitWidth(m_widths.m_ring4_pt_t_bits);

        MyWTAConeMaker->m_WTAConeMakerParameter = MyWTAParameters; // Pass the WTAConeParameters
        WTAConeParallelHelper wta_parallel_helper;
        wta_parallel_helper.SetBlockN(m_blockN.value());
        wta_parallel_helper.SetJetN(m_jetN.value());
        wta_parallel_helper.SetStoreAmbiguousJets(m_storeAmbiguousJets.value());
        wta_parallel_helper.CreateBlocks(input_towers);
        wta_parallel_helper.RunParallelWTA(MyWTAConeMaker);
        wta_parallel_helper.CheckJetInCore();
        std::vector<WTAJet> WTAJetList = wta_parallel_helper.GetAllJets(); // Bitwise Jets

        //Write out as an xAOD::BaseContainer of SG::AuxElements
        auto jets = SG::makeHandle(m_outputKey, ctx);
        CHECK( jets.record( std::make_unique<xAOD::BaseContainer>(), std::make_unique<xAOD::AuxContainerBase>()) );

        for(const auto& WTAJet: WTAJetList){
          jets->push_back( std::make_unique<SG::AuxElement>() );
          auto jet = Object<JET1Jet>( *jets->back());

          // Assigned through the bits overload, not the value one: ptt carries a 0.25 encoder,
          // so handing it the raw count would store a count where a physical value is expected
          // and multiply it by four on the way back out. The reference implementation writes
          // the count straight into the field (GoldenGate: obj.pt() & 0x1FFF).
          jet.ptt = std::bitset<jet.ptt.width>(WTAJet.pt());
          jet.eta = std::bitset<jet.eta.width>(WTAJet.eta());
          jet.phi = std::bitset<jet.phi.width>(WTAJet.phi());
          WTA4JetERingInfo ering_info = WTAJet.GetERingInfo();
          jet.ring_zero_ptt = ering_info.ring0_Et;
          jet.ring_one_ptt = ering_info.ring1_Et;
          jet.ring_two_ptt = ering_info.ring2_Et;
          jet.ring_three_ptt = ering_info.ring3_Et;
          jet.ring_four_ptt = ering_info.ring4_Et;
          jet.total_tobs = ering_info.total_TobN;
          jet.ring_one_tobs = ering_info.ring1_TobN;
          jet.ring_two_tobs = ering_info.ring2_TobN;
          jet.ring_three_tobs = ering_info.ring3_TobN;
          jet.ring_four_tobs = ering_info.ring4_TobN;
          // The WTA engine does not provide the flags yet, so they are written as
          // false. The fields still have to be filled: without them the aux variable
          // does not exist and packing the word throws. Note et_overflow is genuinely
          // set in the reference data, so this is a placeholder, not a final value.
          jet.flag_et_overflow      = false;
          jet.flag_error            = false;
          jet.flag_next_tob_same_et = false;
          jet.flag_truncate         = false;
        }

        return StatusCode::SUCCESS;
    }


}
