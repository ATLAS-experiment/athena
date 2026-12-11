/*
    Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef WTAConeMaker_h
#define WTAConeMaker_h

#include <iostream>
#include <algorithm>
#include <map>
#include "./WTAFixedInt.h"
#include "./WTAObject.h" // Use the WTATrigObj

class WTAParameters{ // Stores common WTAParameters, should be a protected variable of WTAConeMaker class
    public:
        WTAParameters(pt_t const_et_cut = 2000, pt_t seed_et_cut = 5000, tech_t jet_dR = R_PAR, 
        unsigned int max_const_n = 250, unsigned int max_seed_sorting_n = 50, unsigned int max_seed_n = 10, unsigned int max_const_per_jet_n = 99, 
        bool add_const_first = true) : // Takes 8 arguments, sets 9 parameters!
            m_ConstEtCut(const_et_cut), m_SeedEtCut(seed_et_cut), m_Jet_dR(jet_dR), m_Iso_dR(jet_dR),
            m_MaxConstN(max_const_n), m_MaxSeedSortingN(max_seed_sorting_n), m_MaxSeedN(max_seed_n), m_MaxConstPerJetN(max_const_per_jet_n), 
            m_AddConstFirst(add_const_first), m_max_input_towers(6400)
            {}; // Constructor

        void SetConstEtCut(pt_t ConstEtCut){m_ConstEtCut = ConstEtCut;};
        void SetSeedEtCut(pt_t SeedEtCut){m_SeedEtCut = SeedEtCut;};
        void SetIso_dR(tech_t Iso_dR){m_Iso_dR = Iso_dR;}; // Default is Jet_dR = Iso_dR. Use this for different Isolation condition
        void SetJet_dR(tech_t Jet_dR){m_Jet_dR = Jet_dR;};
        void SetMaxConstN(int MaxConstN){m_MaxConstN = MaxConstN;};
        void SetMaxSeedSortingN(int MaxSeedSortingN){m_MaxSeedSortingN = MaxSeedSortingN;};
        void SetMaxSeedN(int MaxSeedN){m_MaxSeedN = MaxSeedN;};
        void SetMaxConstPerJetN(int MaxConstPerJetN){m_MaxConstPerJetN = MaxConstPerJetN;};
        void SetAddConstFirst(bool add_const_first){m_AddConstFirst = add_const_first;};
        void SetMaxInputTowers(int max_input_towers){m_max_input_towers = max_input_towers;}

        pt_t GetConstEtCut(){return m_ConstEtCut;};
        pt_t GetSeedEtCut(){return m_SeedEtCut;};
        tech_t GetIso_dR(){return m_Iso_dR;};
        tech_t GetJet_dR(){return m_Jet_dR;};
        unsigned int GetMaxConstN(){return m_MaxConstN;};
        unsigned int GetMaxSeedSortingN(){return m_MaxSeedSortingN;};
        unsigned int GetMaxSeedN(){return m_MaxSeedN;};
        unsigned int GetMaxConstPerJetN(){return m_MaxConstPerJetN;};
        bool GetAddConstFirst(){return m_AddConstFirst;};
        unsigned int GetMaxInputTowers(){return m_max_input_towers;}

#ifdef BITWISE_SIMULATION
        // Can only use BitWidth() functions in BITWISE_SIMULATION mode
        // See WTASimTypes.h for default bitwidths
        void SetPtBitWidth(unsigned int bits){m_BitWidths.m_pt_t_bits = bits;};
        void SetEtaBitWidth(unsigned int bits){m_BitWidths.m_eta_t_bits = bits;};
        void SetPhiBitWidth(unsigned int bits){m_BitWidths.m_phi_t_bits = bits;};
        void SetMBitWidth(unsigned int bits){m_BitWidths.m_m_t_bits = bits;};
        void SetRing0PtBitWidth(unsigned int bits){m_BitWidths.m_ring0_pt_t_bits = bits;};
        void SetRing1PtBitWidth(unsigned int bits){m_BitWidths.m_ring1_pt_t_bits = bits;};
        void SetRing2PtBitWidth(unsigned int bits){m_BitWidths.m_ring2_pt_t_bits = bits;};
        void SetRing3PtBitWidth(unsigned int bits){m_BitWidths.m_ring3_pt_t_bits = bits;};
        void SetRing4PtBitWidth(unsigned int bits){m_BitWidths.m_ring4_pt_t_bits = bits;};
        void SetTotalTobNBitWidth(unsigned int bits){m_BitWidths.m_tob_n_t_bits = bits;};
        void SetRing0TobNBitWidth(unsigned int bits){m_BitWidths.m_ring0_tobn_t_bits = bits;};
        void SetRing1TobNBitWidth(unsigned int bits){m_BitWidths.m_ring1_tobn_t_bits = bits;};
        void SetRing2TobNBitWidth(unsigned int bits){m_BitWidths.m_ring2_tobn_t_bits = bits;};
        void SetRing3TobNBitWidth(unsigned int bits){m_BitWidths.m_ring3_tobn_t_bits = bits;};
        void SetRing4TobNBitWidth(unsigned int bits){m_BitWidths.m_ring4_tobn_t_bits = bits;};
        
        unsigned int GetPtBitWidth(){return m_BitWidths.m_pt_t_bits;};
        unsigned int GetEtaBitWidth(){return m_BitWidths.m_eta_t_bits;};
        unsigned int GetPhiBitWidth(){return m_BitWidths.m_phi_t_bits;};
        unsigned int GetMBitWidth(){return m_BitWidths.m_m_t_bits;};
        unsigned int GetRing0PtBitWidth(){return m_BitWidths.m_ring0_pt_t_bits;};
        unsigned int GetRing1PtBitWidth(){return m_BitWidths.m_ring1_pt_t_bits;};
        unsigned int GetRing2PtBitWidth(){return m_BitWidths.m_ring2_pt_t_bits;};
        unsigned int GetRing3PtBitWidth(){return m_BitWidths.m_ring3_pt_t_bits;};
        unsigned int GetRing4PtBitWidth(){return m_BitWidths.m_ring4_pt_t_bits;};
        unsigned int GetTotalTobNBitWidth(){return m_BitWidths.m_tob_n_t_bits;};
        unsigned int GetRing0TobNBitWidth(){return m_BitWidths.m_ring0_tobn_t_bits;};
        unsigned int GetRing1TobNBitWidth(){return m_BitWidths.m_ring1_tobn_t_bits;};
        unsigned int GetRing2TobNBitWidth(){return m_BitWidths.m_ring2_tobn_t_bits;};
        unsigned int GetRing3TobNBitWidth(){return m_BitWidths.m_ring3_tobn_t_bits;};
        unsigned int GetRing4TobNBitWidth(){return m_BitWidths.m_ring4_tobn_t_bits;};

        void SetAllBitWidths(const WTABitWidth& my_bit_widths){m_BitWidths = my_bit_widths;};
        const WTABitWidth& GetAllBitWidths() {return m_BitWidths;};
#endif

    private:
        pt_t m_ConstEtCut; // See WTASimTypes for LSB
        pt_t m_SeedEtCut;
        tech_t m_Jet_dR; // Merge Constituents < m_Jet_dR
        tech_t m_Iso_dR; // Merge Seeds < m_Iso_dR
        unsigned int m_MaxConstN; // Can take maximum 240 topotowers, and then separate them into two lists
        unsigned int m_MaxSeedSortingN;
        unsigned int m_MaxSeedN;
        unsigned int m_MaxConstPerJetN;
        bool m_AddConstFirst; // Default: True, failed seeds are insereted to the const-list first. Meaning, it will read the hard towers first
        unsigned int m_max_input_towers;

#ifdef BITWISE_SIMULATION
        // Default WTACone parameters
        WTABitWidth m_BitWidths;
#endif
};

class WTAConeMaker{
    public:
        WTAConeMaker(bool debug = false, bool verbose = false):
            m_DEBUG(debug), m_VERBOSE(verbose)
            {}; // Constructor
        virtual ~WTAConeMaker() = default; // Destructor, make it polymorphic
        
        void ResizeConstituentList();
        void ResizeSeedSortingList();
        void ResizeSeedList();
        void ResizeSeedNConstLists(){ResizeSeedList(); ResizeConstituentList();}
        void ResizeThisJetConstituents(WTAJet &jet);
        void ClearLists(){m_ConstituentList.clear(); m_SeedSortingList.clear(); m_SeedList.clear();};
        void PrintSeedList();
        WTAJet WTATrigObjToWTAJet(const WTATrigObj& obj);
        WTATrigObj WTAJetToWTATrigObj(const WTAJet& jet);
        const std::vector<WTATrigObj>& GetConstituentList() const {return m_ConstituentList;}; // Access these lists whenever we need
        const std::vector<WTATrigObj>& GetSeedSortingList() const {return m_SeedSortingList;};
        const std::vector<WTAJet>& GetSeedList() const {return m_SeedList;};
        std::vector<int> GetAssociateBits(WTATrigObj incoming_seed, int& max_pt_index); // Common seed-SeedList asso.bits

        std::vector<WTATrigObj> LoadInputs(const std::vector<pt_t>& ptVec, const std::vector<eta_t>& etaVec, const std::vector<phi_t>& phiVec, const std::vector<m_t>& mVec);

#ifdef BITWISE_SIMULATION
        std::vector<WTATrigObj> SetBitWidths(const std::vector<WTATrigObj>& InputTowers); // Called before FillLists for run-time bit-width configuration
#endif
        virtual void FillLists(const std::vector<WTATrigObj>& InputTowers); // Overwritten in the 2Pass
        void InitiateInputs(const std::vector<pt_t>& ptVec, const std::vector<eta_t>& etaVec, const std::vector<phi_t>& phiVec, const std::vector<m_t>& mVec); // LoadInputs() + FillLists()
        void InitiateInputs(const std::vector<WTATrigObj>& InputTowers); // LoadInputs() + FillLists()

        void InsertToConstList(const WTATrigObj& obj);
        virtual void SeedCleaning(); // Do baseline cleaning
        virtual void MergeConstsToSeeds(); // Can be overwritten
        void CreateERingInfo();

        void SetDEBUG(){m_DEBUG = true;}; // Printout for debug
        void SetVERBOSE(){m_DEBUG = true; m_VERBOSE = true;};
        bool GetDEBUG(){return m_DEBUG;}; // Printout for debug
        bool GetVERBOSE(){return m_VERBOSE;};

        WTAParameters m_WTAConeMakerParameter; // This should be accesible, in order to update the parameters

    protected:
        std::vector<WTATrigObj> m_ConstituentList;
        std::vector<WTATrigObj> m_SeedSortingList;
        std::vector<WTAJet> m_SeedList; // Max top-10 seeds

        bool m_DEBUG;
        bool m_VERBOSE;

};

// Include inline functions
#include "WTAConeMaker.icc"
#endif