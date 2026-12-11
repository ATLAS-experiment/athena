/*
    Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef WTACone2PassMaker_h
#define WTACone2PassMaker_h

#include <iostream>
#include <algorithm>
#include <map>
#include "./WTAConeMaker.h" // Use the parent class

class WTACone2PassMaker : public WTAConeMaker{       // The 2Pass maker class
    // Stage1. Reading the input cell towers as they come, et sorted SeedList as result
    // Stage2. Do the SeedCleaning, critical to have the SeedList et sorted
    // Stage3. Do the tower>Seed clustering in WTA scheme(Jet eta,phi = seed eta,phi)
    public:
        WTACone2PassMaker(unsigned int RollOffBufferSize = 155)
        : WTAConeMaker(), // Calls WTAConeMaker constructor
          m_RollOffBufferSize(RollOffBufferSize) // Initialize with infinite RollOffBufferSize
        {}; // Constructor
        ~WTACone2PassMaker () {}; // Destructor

        void FillLists(const std::vector<WTATrigObj>& InputTowers) override; // Overwrite the WTAConeMaker::FillLists()
        void SeedCleaning() override; // Overwrite the WTAConeMaker::SeedCleaning()
        void MergeConstsToSeeds() override; // Overwrite the WTAConeMaker::MergeConstsToSeeds()
        void SetRollOffBufferSize(int rolloff_buffersize){m_RollOffBufferSize = rolloff_buffersize;}
        int GetRollOffBufferSize(){return m_RollOffBufferSize;}

        const std::vector<WTATrigObj>& GetRollOffList() const {return m_RollOffList;}; // Access the RollOffList

    private:
        std::vector<WTATrigObj> m_RollOffList; // For 2-Pass
        unsigned int m_RollOffBufferSize; // For 2-Pass
};

// Include inline functions
#include "WTACone2PassMaker.icc"
#endif