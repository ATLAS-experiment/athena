/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "RatesAnalysis/RatesTrigger.h"
#include "L1TopoRatesCalculator.h"
#include <xAODEgamma/ElectronContainer.h>
#include "TrigConfData/L1Connector.h"
#include <tuple>
#include <limits>
#include "TH1.h"
#include "GaudiKernel/ITHistSvc.h"
#include <nlohmann/json.hpp>
#include <RatesAnalysis/L1Emu.h>

/// Copied from TrigT1CTP/src/CTPUtil.cxx
namespace CTPUtil {

    std::bitset<256> convertToBitset(const std::vector<uint32_t>& words) {
        std::bitset<256> bitset;
        for (size_t i(0); i < words.size(); ++i) {
            std::bitset<256> bs = words[i];
            bs <<= (i * 32);
            bitset |= bs;
        }
        return bitset;
    };

    uint32_t getMuonMult( const std::vector<unsigned int>& words, unsigned int startbit, unsigned int endbit ) {
        std::bitset<256> bits = convertToBitset(words);
        std::bitset<256> mask = (1u << (endbit - startbit + 1 )) - 1;
        bits >>= startbit;
        return static_cast<uint32_t>((bits&mask).to_ulong());
    };

}


L1TopoRatesCalculator::L1TopoRatesCalculator( const std::string& name, ISvcLocator* pSvcLocator ) : RatesAnalysisAlg(name, pSvcLocator) {
}

StatusCode L1TopoRatesCalculator::initialize() {
    
    ATH_MSG_ALWAYS("Initializing L1TopoRatesCalculator");
    
    ATH_CHECK( RatesAnalysisAlg::initialize() ); // Initialise my parent class first
    
    ATH_CHECK( m_trigDecisionKey.initialize() ); // Then initialise my fields afterwards
    
    ATH_CHECK(m_l1topoKey.initialize()); //L1Topo
    
    ATH_CHECK(m_muctpiKey.initialize()); //L1Topo
    
    //Accessing L1Menu----------------------------------------------
    
    const TrigConf::L1Menu * l1menu = nullptr;
    ATH_CHECK( detStore()->retrieve(l1menu)); //detStore() returns m_detStore. detStore() from AthCommonDataStore.h
    
    for (size_t i = 0; i < m_userDefinedNames.value().size(); ++i) {
        m_userDefinedMap[m_userDefinedNames.value()[i]] = m_userDefinedDefinitions.value()[i];
        auto el = m_l1EmuMap.try_emplace(
            m_userDefinedNames.value()[i],
            m_userDefinedNames.value()[i],
            m_userDefinedDefinitions.value()[i]
        );
        // Check that insertion succeeded
        ATH_CHECK(el.second);
        ATH_MSG_INFO("Emulate " << m_userDefinedNames.value()[i] << " with definition:");
        ATH_MSG_INFO(m_userDefinedDefinitions.value()[i]);
        ATH_MSG_INFO(el.first->second.to_string());
    }
    for (const std::string& L1_item : m_L1_items_json) {
        bool found = false;
        for (const TrigConf::L1Item& L1item : *l1menu) {
            const std::string& L1name = L1item.name();
            if (L1name == L1_item){
                const std::string& L1definition = L1item.definition();
                m_L1_item_definitions.push_back(L1definition);
                m_L1_items.push_back(L1_item);
                auto el = m_l1EmuMap.try_emplace(L1name,L1name,L1definition);
                // Check that insertion succeeded
                ATH_CHECK(el.second);
                found = true;
                break;
            }
        }
        if (!found) {
            ATH_MSG_DEBUG("Warning: L1 item '" << L1_item << "' not found in the L1 menu!");
        }	
    }
    
    for (const auto& pair : m_userDefinedMap) {
        m_L1_items.push_back(pair.first);
        m_L1_item_definitions.push_back(pair.second);
    }
    // Filling trigger map --------------
    
    std::set<std::string> unique_L1_thresholds{};
    
    // --------------------------------    
    for (const std::string& L1_item : m_L1_items) {
        std::set<std::pair<std::string,size_t> > triggerThresholdsMults = m_l1EmuMap.at(L1_item).getAllThresholdsMults();
        for(auto& thresh_mult : triggerThresholdsMults) {
            auto& conn = l1menu->connector(l1menu->connectorNameFromThreshold(thresh_mult.first));
            auto& tl = conn.triggerLine(thresh_mult.first);
            size_t maxTOBs = (1 << tl.nbits())-1;
            if (thresh_mult.second > maxTOBs) {
                ATH_MSG_ERROR(
                    "Requested multiplicity " << thresh_mult.second << " for " << thresh_mult.first
                     << " > max nTOBs == " << maxTOBs
                );
                return StatusCode::FAILURE;
            }
            unique_L1_thresholds.insert(thresh_mult.first);
        }
    }

    // Add unique thresholds to member list
    m_L1_thresholds.reserve(unique_L1_thresholds.size());
    m_L1_thresholds.insert(m_L1_thresholds.begin(),unique_L1_thresholds.begin(), unique_L1_thresholds.end());

    for (const std::string& threshold : unique_L1_thresholds) {	
        ATH_MSG_DEBUG("Filling L1menu parameters from item: " << threshold);
        ResultDefinition definition;
        definition.flatindex = 0;
        definition.clock = 0;
        definition.nBit = 0;
        definition.fromSim = true;
        definition.overflow = true;
        ATH_MSG_DEBUG("Item being analyzed: " << threshold);
        for( const auto & connName : l1menu->connectorNames() ) {
            auto & conn = l1menu->connector(connName);
            for( auto & tl : conn.triggerLines() ) {
                //For electrical connectors from the L1Topo boards a triggerline vector holds up to 16 signals
                if ((connName == "Topo2El") || (connName == "Topo3El")){
                    for (size_t fpga = 0; fpga < 2; ++fpga){ //run over fpgas
                        for (size_t clock = 0; clock < 2; ++clock){ //run over clocks
                            for (auto & tl : conn.triggerLines(fpga,clock)){
                                if (tl.name() == threshold){
                                    definition.flatindex = tl.flatindex();
                                    definition.nBit = tl.nbits();
                                    definition.clock = tl.clock();
                                    if (connName == "Topo2El") definition.conID = 2;
                                    if (connName == "Topo3El") definition.conID = 3;
                                }
                                else{
                                    continue;
                                }
                            }
                        }
                    }
                } else if (
                    (connName == "Topo1Opt0") || (connName == "Topo1Opt1")
                    || (connName == "Topo1Opt2") || (connName == "Topo1Opt3")
                ) {
                    if (tl.name() == threshold){
                        definition.flatindex = tl.flatindex();
                        definition.nBit = tl.nbits();
                        definition.clock = 0;
                        if (connName == "Topo1Opt0") definition.conID = 4;
                        if (connName == "Topo1Opt1") definition.conID = 5;
                        if (connName == "Topo1Opt2") definition.conID = 6;
                        if (connName == "Topo1Opt3") definition.conID = 7;
                    }
                } else if (connName == "MuCTPiOpt0") {
                    for (auto& tl : conn.triggerLines() ) {
                        m_muonTriggerLines[tl.name()] = std::make_pair(tl.startbit(), tl.endbit());
                    }
                    // This still makes a dummy definition but we ignore the result later
                } else {continue;}
            }
        }
        m_definitions.push_back(definition);	
    }
    
    //----------------------------------------------------- 
    return StatusCode::SUCCESS;
}

StatusCode L1TopoRatesCalculator::ratesInitialize() {
    ATH_MSG_DEBUG("In ratesInitialize()");
    
    if (m_doHistograms){
        size_t nbins = m_L1_items.size();
        ATH_MSG_DEBUG("################## Registering rates matrix:");
        m_ratesMatrixHist = new TH2D("rates_matrix","L1item Rates matrix",nbins,0,1,nbins,0,1);
        m_countsMatrixHist = new TH2D("counts_matrix","L1item Counts matrix",nbins,0,1,nbins,0,1);
        m_L1TopoScoreMatrixHist = new TH2D("L1TopoScore_matrix","L1TopoScore matrix",nbins,0,1,nbins,0,1);
        ATH_CHECK( histSvc()->regHist("/RATESTREAM/rates_matrix", m_ratesMatrixHist) );
        ATH_CHECK( histSvc()->regHist("/RATESTREAM/counts_matrix", m_countsMatrixHist) );
        ATH_CHECK( histSvc()->regHist("/RATESTREAM/L1TopoScore_matrix", m_L1TopoScoreMatrixHist) );
    } 
    // Here we assume a full-ring, other functions are available to change this assumption.
    // @see setTargetLumiMu(const double lumi, const double mu);
    // @see setTargetLumiBunches(const double lumi, const int32_t bunches);
    // @see setTargetMuBunches(const double mu, const int32_t bunches);
    setTargetLumi( m_lumi );
    
    //-------------------
    
    // Define triggers to emulate
    // TDT can be used instead by ATH_CHECK(addAllExisting());
    
    // name, prescale, expressPrescale, seedName, seedPrescale, groups
    std::set<std::string> triggerGroup {"RATE_SingleElectron"};
    
    // Initialize rates matrix of zeros and right size ----------------------------------------
    
    std::vector<double> vector_zeros(m_L1_items.size(), 0);
    for (size_t i = 0; i < m_L1_items.size(); ++i){
        m_rates_matrix.push_back(vector_zeros);
        m_rates_matrix2.push_back(vector_zeros);
        m_rates_matrix_TDT.push_back(vector_zeros);
        m_rates_matrix2_TDT.push_back(vector_zeros);
        m_counts_matrix_TDT.push_back(vector_zeros);
        m_count_matrix.push_back(vector_zeros);
        m_L1TopoScore_matrix.push_back(vector_zeros);
        m_L1TopoScore_errors.push_back(vector_zeros);
        
    }
    // Set labels of Rates matrix 
    // Bin 0 is underflow
    for (size_t i{1}; const std::string& l1item : m_L1_items){
        m_ratesMatrixHist ->GetXaxis()->SetBinLabel(i, l1item.c_str());
        m_ratesMatrixHist ->GetYaxis()->SetBinLabel(i, l1item.c_str());
        m_countsMatrixHist ->GetXaxis()->SetBinLabel(i, l1item.c_str());
        m_countsMatrixHist ->GetYaxis()->SetBinLabel(i, l1item.c_str());
        m_L1TopoScoreMatrixHist ->GetXaxis()->SetBinLabel(i, l1item.c_str());
        m_L1TopoScoreMatrixHist ->GetYaxis()->SetBinLabel(i, l1item.c_str());
        ++i;
    }  
    //-----------------------------------------------------------------------------------------
    ATH_MSG_ALWAYS("Add Existing");
    
    for (const std::string& L1_item : m_L1_items_json) {
        ATH_CHECK( addExisting(L1_item, false));
    }
    
    return StatusCode::SUCCESS;
}

uint32_t L1TopoRatesCalculator::L1TopoSimResultsContainer_decoder(const L1TopoRatesCalculator::ResultDefinition& definition, SG::ReadHandle<xAOD::L1TopoSimResultsContainer>& cont) {
    // Decoding L1TopoSimResults

    uint32_t resultValue = 999;

    if (definition.fromSim) {
        std::vector<uint32_t>result_vector(2,0);
        xAOD::L1TopoSimResultsContainer const* resultCont = cont.cptr();
        for (size_t iresult{0}; const xAOD::L1TopoSimResults* result : *resultCont) {
            long long topoWordPrint = result->topoWord64();
            std::bitset<64> wordPrint(topoWordPrint);
            if (result->connectionId() != definition.conID) continue;
            
            std::vector<uint32_t> connectorWords(4); //4 x 32 = 128 bits should be enough
            unsigned int bitWidth = result->bitWidth();
            long long topoWord64 = result->topoWord64();
            std::bitset<64> word(topoWord64);
            if (bitWidth==32) { 
                ATH_MSG_DEBUG("Electrical connector ");
                
                long long topoWord = result->topoWord();
                std::bitset<32> word(topoWord);
                if (definition.overflow == 1){
                    long long topoWordOverflow = result->topoWordOverflow();
                    
                    std::bitset<32> wordRes(topoWord);
                    std::bitset<32> wordOver(topoWordOverflow);
                    word = wordRes | wordOver;
                }
                connectorWords[result->clock()] = static_cast<uint32_t>(word.to_ullong());
            } else { 
                ATH_MSG_DEBUG("Optical connector ");
                
                if (definition.overflow == 1){
                    long long topoWord64Overflow = result->topoWord64Overflow();
                    
                    std::bitset<64> wordRes(topoWord64);
                    std::bitset<64> wordOver(topoWord64Overflow);
                    word = wordRes | wordOver;
                }

                ATH_MSG_VERBOSE(
                    "definition" << std::endl
                    << "  conID: " << definition.conID << std::endl
                    << "  flatindex: " << definition.flatindex << std::endl
                    << "  nBit: " << definition.nBit << std::endl
                    << "  clock: " << definition.clock );

                ATH_MSG_VERBOSE( "Topoword: " << word );

                // May be used to have enough space for the 96 bits on optical connectors 
                // Counterintuitively, the first part of the 128-bit word is the last 64 bits
                connectorWords[2*(1-iresult) + 0] = static_cast<uint32_t>(word.to_ullong()); //first 32 bits 
                connectorWords[2*(1-iresult) + 1] = static_cast<uint32_t>(word.to_ullong() >> 32); //second 32 bits
                ++iresult;
            }
            
            //startOffset: for extraction of HW results to account for two fibers worth of data in one readout "TOB" block
            
            unsigned int startOffset = 0;
            
            if (result->connectionId() == 5 || result->connectionId() == 7){ // if Topo1Opt1 or Topo1Opt3
                startOffset = 96;
            } else { // All other connectors
                startOffset = 0;
            }
            resultValue = extractResult(connectorWords, definition, startOffset);
            ATH_MSG_VERBOSE( "resultValue: " << resultValue );
            result_vector[result->clock()] = resultValue; //Saving the result from the loop over result->clock
        }
        
        if ((result_vector[0]>1)||(result_vector[1]>1)){
            if (result_vector[0]>1) resultValue = result_vector[0];
            if (result_vector[1]>1) resultValue = result_vector[1];
        } else {
            resultValue = result_vector[0] | result_vector[1]; //OR between the results from the two result->clock iterations
        }
        
        return resultValue;
        
    } else {
        ATH_MSG_ERROR("definition.fromSim set to false");
        return 999;
    }
}


// Decoding L1Topo item (fromSim = true)
uint32_t L1TopoRatesCalculator::extractResult(const std::vector<uint32_t>& connectorContents, const L1TopoRatesCalculator::ResultDefinition& definition, unsigned int startOffset) {
    
    uint32_t result = 0; 
    unsigned int startindex = definition.flatindex + startOffset; //for optical clock is 0, for electrical account for structure of argument
    unsigned int endindex   = startindex + definition.nBit - 1;
    unsigned int firstWord  = startindex / 32; //integer division on purpose
    unsigned int lastWord   = endindex   / 32; //integer division on purpose
    unsigned int nBitAdded = 0;
    
    ATH_MSG_VERBOSE(
        "  Extract result with indices (" << startindex << "," << endindex << ") from words:" << std::endl
        << "  " << std::bitset<32>(connectorContents[0]) << std::endl
        << "  " << std::bitset<32>(connectorContents[1]) << std::endl
        << "  " << std::bitset<32>(connectorContents[2])
    );

    if ((firstWord>1) | (lastWord>1)){
        firstWord = firstWord%3;
        lastWord = lastWord%3;
    }
    
    for (unsigned int wordIndex=firstWord; wordIndex <= lastWord; wordIndex++) {
        unsigned int startPosInWord = (wordIndex == firstWord) ? (startindex % 32) : 0 ;
        unsigned int endPosInWord   = (wordIndex == lastWord)  ? (endindex % 32)   : 31;
        // might be %3 (3words/fiber)
        uint32_t mask = ((1u << (endPosInWord - startPosInWord + 1 )) - 1) << startPosInWord;
        uint32_t word = connectorContents[wordIndex];
        uint32_t masked = word & mask;
        uint32_t fragment = masked >> startPosInWord;
        ATH_MSG_VERBOSE(
            "    Process word " << wordIndex << " from " << startPosInWord << "-" << endPosInWord << " after already counting " << nBitAdded << " bits" << std::endl
            << "    word   = " << std::bitset<32>(word) << std::endl
            << "    mask   = " << std::bitset<32>(mask) << std::endl
            << "    masked = " << std::bitset<32>(masked) << std::endl
            << "    Fragment: " << std::bitset<32>(fragment)
        );
        
        result |= fragment << nBitAdded; //account for bits already accumulated from previous word(s)
        nBitAdded += endPosInWord - startPosInWord + 1;
    }
    return result;
    
}

StatusCode L1TopoRatesCalculator::ratesExecute(const EventContext& ctx) { //EXECUTE
  
    ATH_MSG_DEBUG("In ratesExecute");

    SG::ReadHandle<xAOD::TrigDecision> trigDecisionHandle(m_trigDecisionKey, ctx);

    const xAOD::TrigDecision* trigDecision = trigDecisionHandle.get();
    const std::vector<uint32_t> l1Triggers = trigDecision->tbp();
    SG::ReadHandle<xAOD::L1TopoSimResultsContainer> cont(m_l1topoKey, ctx);
    SG::ReadHandle<LVL1::MuCTPICTP> ctpinMuon(m_muctpiKey, ctx);

    if(!cont.isValid()){
    ATH_MSG_FATAL("Could not retrieve L1Topo EDM Container from the Simulation.");
    return StatusCode::FAILURE;
    }

    //---------------------------------------Mult Items

    // Main loop to fill matrix and trigger rates
    // It loops over ml1item2s_mult (mult) and l1Items_vector (no mult) to fill the correct decision in the matrix and in the trigger rate
    std::unordered_map<std::string, size_t> L1threshold_multiplicities;
    for (size_t i{0}; const std::string& thr : m_L1_thresholds){
        ATH_MSG_VERBOSE( "Evaluate threshold " << thr );
        L1threshold_multiplicities[thr] = 0;
        uint32_t result = L1TopoSimResultsContainer_decoder(m_definitions[i],cont);
        // Try to extract from MuCTPi before L1Topo
        if(m_muonTriggerLines.contains(thr)) {
            ATH_MSG_DEBUG("Retrieve MUCTPI result for " << thr );
            // +1 needed for Run 3 threshold encoding
            result = CTPUtil::getMuonMult( ctpinMuon->muCTPIWord(), m_muonTriggerLines[thr].first, m_muonTriggerLines[thr].second);
        }
        //Decision of the trigger item

        ATH_MSG_DEBUG("Trigger threshold: " << thr); 
        ATH_MSG_DEBUG("Decision from the decoder (L1TopoResultsContainer): " << result);
        L1threshold_multiplicities[thr] = result;
        ++i;
    }

    // Applying L1items operations-------

    std::map<std::string, bool> L1_result_Map;
    std::vector<bool> isPassed_L1item;

    for (const std::string& L1item : m_L1_items) {
        bool finalResult{false};
        if (m_l1EmuMap.contains(L1item)) {
            finalResult = m_l1EmuMap.at(L1item).evaluate(L1threshold_multiplicities);
        } else { 
            ATH_MSG_ERROR("Undefined item " << L1item);
            return StatusCode::FAILURE;
        }
        L1_result_Map[L1item] = finalResult;
        isPassed_L1item.push_back(finalResult);
    }

    //Rates Matrix-------------------------------------------
    m_denominator.push_back(m_ratesDenominator);
    double weight=0;
    double count=0;
    m_weighted_sum += m_weightingValues.m_enhancedBiasWeight;
    m_EB_weight.push_back(m_weightingValues.m_enhancedBiasWeight);
    for (size_t i = 0; i < m_rates_matrix.size(); ++i){
        for (size_t j = 0; j < m_rates_matrix.size(); ++j){
            bool flag = (isPassed_L1item[i] && isPassed_L1item[j]);
            weight=static_cast<double>((isPassed_L1item[i] && isPassed_L1item[j])*(m_weightingValues.m_enhancedBiasWeight)*(m_weightingValues.m_linearLumiFactor));
            if (flag) {
                count = 1;
            }else{
                count = 0;
            }
            (m_count_matrix[i])[j] += count;
            (m_rates_matrix[i])[j] += weight;
            (m_rates_matrix2[i])[j] += weight*weight;
        }
    }
    //------------------------------------------------------ 

    for (size_t i = 0; const std::string& l1item1 : m_L1_items) {
        // Check that trigger is in TDT
        if (getTriggerMap().find(l1item1)!=getTriggerMap().end()) {
            if(L1_result_Map[l1item1] != getTriggerMap().at(l1item1)->getPassed()) {
                ATH_MSG_WARNING( "EMU MISMATCH for " << l1item1 );
                ATH_MSG_WARNING( "  TDT: " << getTriggerMap().at(l1item1)->getPassed() );
                ATH_MSG_WARNING( "  EMU: " << L1_result_Map[l1item1] );
                m_l1EmuMap.at(l1item1).evaluate(L1threshold_multiplicities,true);
            }
            for (size_t j = 0; const std::string& l1item2 : m_L1_items) {
                if (getTriggerMap().find(l1item2)!=getTriggerMap().end()) {
                    double w_i = getTriggerMap().at(l1item1)->getTotalPrescaleWeight();
                    double w_j = getTriggerMap().at(l1item2)->getTotalPrescaleWeight();
                    double weight_result_tdt = w_i * w_j;
                    double weight_TDT = weight_result_tdt*(m_weightingValues.m_enhancedBiasWeight)*(m_weightingValues.m_linearLumiFactor);
                    m_counts_matrix_TDT[i][j] += weight_result_tdt;
                    m_rates_matrix_TDT[i][j] += weight_TDT;
                    m_rates_matrix2_TDT[i][j] += weight_TDT*weight_TDT;
                }
                ++j;
            }
        }
        ++i;
    }


    //-------------------------------------------------------  

    return StatusCode::SUCCESS;
}

StatusCode L1TopoRatesCalculator::ratesFinalize() {
    ATH_MSG_DEBUG("In ratesFinalize()");
    
    //Fill rates from TDT-----------------
    
    for (size_t i = 0; i < m_rates_matrix_TDT.size(); ++i) {
        for (size_t j = 0; j < m_rates_matrix_TDT.size(); ++j) {
            m_rates_matrix_TDT[i][j] = ((m_rates_matrix_TDT[i])[j])/(m_ratesDenominator);
            m_rates_matrix2_TDT[i][j] = std::sqrt(((m_rates_matrix2_TDT[i])[j]))/(m_ratesDenominator);
            ATH_MSG_DEBUG("TDT result (" << m_L1_items[i] << ", " << m_L1_items[j] << ") -> Value: " << m_rates_matrix_TDT[i][j] <<" +- " << m_rates_matrix2_TDT[i][j]);

            (m_rates_matrix[i])[j] = ((m_rates_matrix[i])[j])/(m_ratesDenominator);
            (m_rates_matrix2[i])[j] = std::sqrt((m_rates_matrix2[i])[j])/(m_ratesDenominator);

            ATH_MSG_DEBUG("Emulation result (" << m_L1_items[i] << ", " << m_L1_items[j] << ") -> Value: " << m_rates_matrix_TDT[i][j] <<" +- " << m_rates_matrix2_TDT[i][j]);
        }
    }

    
    //-----------------
    
    // Compare the trigger rates btw TDT and Rates Correlation matrix (RCM).
    // The TDT results do not include emulated groups, which can be ignored
    // For others, check that the results agree
    for (size_t i = 0; const std::string& name1 : m_L1_items) {
        auto it = getTriggerMap().find(name1);
        if (it == getTriggerMap().end()) {
            ATH_MSG_INFO( "Trigger not found in TDT: " << name1 );
        } else {
            double original = (m_rates_matrix[i][i]);
            double tdt = m_rates_matrix_TDT[i][i];
            if (original != tdt) {
                
                for (size_t j = 0; const std::string& name2 : m_L1_items) {
                    
                    auto jt = getTriggerMap().find(name2);
                    if (jt != getTriggerMap().end()) {
                        m_rates_matrix[i][j] = m_rates_matrix_TDT[i][j];
                        m_rates_matrix[j][i] = m_rates_matrix_TDT[j][i];
                        m_count_matrix[i][j] = m_counts_matrix_TDT[i][j];
                        m_count_matrix[j][i] = m_counts_matrix_TDT[j][i];
                        m_rates_matrix2[i][j] = m_rates_matrix2_TDT[i][j];
                        m_rates_matrix2[j][i] = m_rates_matrix2_TDT[j][i];
                    }
                    ++j;
                }
                ATH_MSG_INFO("Trigger rates replaced from TDT: " << name1 << ", TDT rate: " <<  tdt << ", RCM rate: " << original);
            }
        }
        ++i;
    }
    
    for (size_t i = 0; i < m_L1TopoScore_matrix.size(); ++i) {
        for (size_t j = 0; j < m_L1TopoScore_matrix.size(); ++j) {
            if (i == j) {
                m_L1TopoScore_matrix[i][j] = 1.0;
                m_L1TopoScore_errors[i][j] = 0.0;
            } else {
                double A  = m_rates_matrix[i][i];
                double B  = m_rates_matrix[j][j];
                double AB = m_rates_matrix[i][j];
                double sigma_A  = m_rates_matrix2[i][i];
                double sigma_B  = m_rates_matrix2[j][j];
                double sigma_AB = m_rates_matrix2[i][j];
                
                double denom = AB * (A + B - AB);
                if (AB == 0 || (A + B - AB) == 0 || denom == 0) {
                    m_L1TopoScore_matrix[i][j] = 0.0;
                    m_L1TopoScore_errors[i][j] = 0.0;
                    continue;
                }
                
                double topoScore = (A * B) / denom;
                m_L1TopoScore_matrix[i][j] = topoScore;
                
                double dfdA  = (B * (A + B - AB) - A * B) / (AB * pow(A + B - AB, 2));
                double dfdB  = (A * (A + B - AB) - A * B) / (AB * pow(A + B - AB, 2));
                double dfdAB = -(A + B - 2 * AB) / (pow(AB, 2) * pow(A + B - AB, 2));
                double sigma2 = pow(dfdA * sigma_A, 2)
                + pow(dfdB * sigma_B, 2)
                + pow(dfdAB * sigma_AB, 2);
                
                m_L1TopoScore_errors[i][j] = std::sqrt(sigma2);
                
            }
        }
    }
    
    //Fill rates matrix----------
    
    for (size_t i = 0; i < m_rates_matrix.size(); ++i) {
        for (size_t j = 0; j < m_rates_matrix.size(); ++j) {
            m_ratesMatrixHist->SetBinContent(j+1, i+1, ((m_rates_matrix[i])[j]));
            m_ratesMatrixHist->SetBinError(j+1, i+1,((m_rates_matrix2[i])[j]));
            m_countsMatrixHist->SetBinContent(j+1, i+1, ((m_count_matrix[i])[j]));
            m_L1TopoScoreMatrixHist->SetBinContent(j+1, i+1, ((m_L1TopoScore_matrix[i])[j]));
            m_L1TopoScoreMatrixHist->SetBinError(j+1, i+1,((m_L1TopoScore_errors[i])[j]));
        }
    }
    
    //--------------------------
    return StatusCode::SUCCESS;
}
