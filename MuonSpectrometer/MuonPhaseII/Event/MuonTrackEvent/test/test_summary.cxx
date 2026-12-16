/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include <MuonTrackEvent/HitSummary.h>
#include <stdlib.h>
#include <iostream>

int main() {
    using namespace Muon::MuonStationIndex;
    using namespace MuonR4;
    using Cat_t = HitSummary::HitCategory;
    using Stat_t = HitSummary::Status;

    HitSummary summary{};
    std::cout<<summary<<std::endl;
   
    std::uint8_t c = 0;
     for (const auto lay : {LayerIndex::Inner, LayerIndex::Middle, LayerIndex::Extended, LayerIndex::Outer}) {
        for (const auto small: {false, true}){
            for (const auto cat : {Cat_t::Precision, Cat_t::TriggerEta, Cat_t::TriggerPhi}){
                for (const auto stat: { Stat_t::OnTrack, Stat_t::Outlier, Stat_t::Hole}){
                    summary.value(cat,stat,lay, small) = (++c);
                }
            }
        }
    }
    using Nsw_t = HitSummary::NswCategory;
    std::uint8_t n = 100;
    for (const auto cat : {Nsw_t::MmHits, Nsw_t::sTgcEta, Nsw_t::sTgcPhi}) {
        for (const auto stat: { Stat_t::OnTrack, Stat_t::Outlier, Stat_t::Hole}){
            summary.nswValue(cat, stat) = (++n);
        }
    }
    std::cout<<summary<<std::endl;
    /// The NSW block must not interfere with the layer counters & vice versa
    n = 100;
    for (const auto cat : {Nsw_t::MmHits, Nsw_t::sTgcEta, Nsw_t::sTgcPhi}) {
        for (const auto stat: { Stat_t::OnTrack, Stat_t::Outlier, Stat_t::Hole}){
            if (summary.nswValue(cat, stat) != (++n)) {
                return EXIT_FAILURE;
            }
        }
    }
    c = 0;
    for (const auto lay : {LayerIndex::Inner, LayerIndex::Middle, LayerIndex::Extended, LayerIndex::Outer}) {
        for (const auto small: {false, true}){
            for (const auto cat : {Cat_t::Precision, Cat_t::TriggerEta, Cat_t::TriggerPhi}){
                for (const auto stat: { Stat_t::OnTrack, Stat_t::Outlier, Stat_t::Hole}){
                    if (summary.value(cat,stat,lay, small) != (++c)){
                        return EXIT_FAILURE;
                    }
                }
            }
        }
    }
  
    return EXIT_SUCCESS;
}