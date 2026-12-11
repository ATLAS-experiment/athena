/*
    Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef WTAObject_h
#define WTAObject_h

#include <iostream>
#include <algorithm>
#include <cassert>
#include <cmath>

#include "WTASimTypes.h" // Use the WTASimTypes

template <typename T>
        static void SortByPt(std::vector<T>& list) // Simple List sorting
        {
            std::stable_sort(list.begin(), list.end(), // Use stable_sort to preserve the order of equal elements
                [](const T &a, const T &b)
                {
                    return a.pt() > b.pt();
                }
            );
        }

#ifdef BITWISE_SIMULATION
struct WTABitWidth{
    // BitWidth structure with default lengths
    // v10 JET1(https://teamgate-gbl.app.cern.ch/validation/algorithms/JET1)
    unsigned int m_pt_t_bits = 13;
    unsigned int m_eta_t_bits = 10;
    unsigned int m_phi_t_bits = 9;
    unsigned int m_m_t_bits = 1;
    unsigned int m_tech_t_bits = 8;
    unsigned int m_tob_n_t_bits = 6;
    unsigned int m_ring0_tobn_t_bits = 1;
    unsigned int m_ring1_tobn_t_bits = 4;
    unsigned int m_ring2_tobn_t_bits = 5;
    unsigned int m_ring3_tobn_t_bits = 5;
    unsigned int m_ring4_tobn_t_bits = 3;
    unsigned int m_ring0_pt_t_bits = 12;
    unsigned int m_ring1_pt_t_bits = 15;
    unsigned int m_ring2_pt_t_bits = 15;
    unsigned int m_ring3_pt_t_bits = 15;
    unsigned int m_ring4_pt_t_bits = 12;
};
#endif

class WTATrigObj{
    public:
        WTATrigObj(pt_t pt = 0, eta_t eta = 0, phi_t phi = 0, m_t m = 0, int idx = -99)
        : m_pt(pt), m_eta(eta), m_phi(phi), m_m(m), m_idx(idx){}; // Constructor

        pt_t pt()  const     {return m_pt;};
        void   pt(pt_t pt)   {m_pt = pt;};
        eta_t eta() const     {return m_eta;};
        void   eta(eta_t eta) {m_eta = eta;};
        phi_t phi() const     {return m_phi;};
        void   phi(phi_t phi) {m_phi = phi;};
        m_t m()   const     {return m_m;};
        void   m(m_t m)     {m_m = m;};
        int        idx() const     {return m_idx;};
        void   idx(int idx)        {m_idx = idx;};

#ifdef FLOATING_POINT_SIMULATION
        phi_t d_phi_0_2PI(const WTATrigObj& o2) const;
#endif
        phi_t d_phi_MPI_PI(const WTATrigObj& o2) const;
        eta_t d_eta(const WTATrigObj& o2) const {eta_t tmp = m_eta - o2.eta(); return tmp;}
        bool IsAssocdR(WTATrigObj& tower, tech_t dr);

        // comparison operators for easy sorting
        friend bool operator<  (const WTATrigObj &o1, const WTATrigObj &o2){ return o1.pt() <  o2.pt(); }; // Call .pt(), not directly access private m_pt
        friend bool operator>  (const WTATrigObj &o1, const WTATrigObj &o2){ return o1.pt() >  o2.pt(); };
        friend bool operator<= (const WTATrigObj &o1, const WTATrigObj &o2){ return o1.pt() <= o2.pt(); };
        friend bool operator>= (const WTATrigObj &o1, const WTATrigObj &o2){ return o1.pt() >= o2.pt(); };

        // operation override, for easy merging
        WTATrigObj operator+ (const WTATrigObj& obj) {
            WTATrigObj new_obj;
            new_obj.m_pt = this->pt() + obj.pt(); // Current default is the scalar sum, WTA
            new_obj.m_eta = this->eta();
            new_obj.m_phi = this->phi();
            new_obj.m_m = this->m();
            return new_obj;
        };

    private:
        pt_t m_pt;
        eta_t m_eta;
        phi_t m_phi;
        m_t m_m;
        int m_idx; // Index required to track constituent indices in TrigGepPerf

};

struct WTA4JetERingInfo {
    pt_t ring0_Et = 0;
    pt_t ring1_Et = 0;
    pt_t ring2_Et = 0;
    pt_t ring3_Et = 0;
    pt_t ring4_Et = 0;
    tobn_t total_TobN = 0;
    ring0_tobn_t ring0_TobN = 0;
    ring1_tobn_t ring1_TobN = 0;
    ring2_tobn_t ring2_TobN = 0;
    ring3_tobn_t ring3_TobN = 0;
    ring4_tobn_t ring4_TobN = 0;
};

class WTAJet : public WTATrigObj{       // The class
  public:             // Access specifier
    WTAJet (pt_t pt = 0, eta_t eta = 0, phi_t phi = 0, m_t m = 0, int idx = -99, tech_t jet_dr = R_PAR) :
        WTATrigObj(pt, eta, phi, m, idx) {
            m_Seed = WTATrigObj(pt, eta, phi, m, idx);
            m_jet_dr = jet_dr;
            m_ConstituentList.clear();
            m_ConstituentList.push_back(m_Seed);
            #ifdef FLOATING_POINT_SIMULATION
                m_ring_n = static_cast<unsigned int>(jet_dr / 0.1);
            #else
                m_ring_n = jet_dr;
            #endif
        };

    const WTATrigObj& GetSeed() const {return m_Seed;};
    void MergeConstituent(WTATrigObj &tower);
    void MergeConstituent(WTATrigObj *tower);
    void MergeWTAJet(WTAJet &targetjet);
    void PopOutLastConstituent();
    const std::vector<WTATrigObj>& GetConstituentList() const {return m_ConstituentList;};
    tobn_t GetConstituentCount() const {return static_cast<tobn_t>(m_ConstituentList.size());}; // Match the type
    
    unsigned int GetRingN(const WTATrigObj& tower) const;
    #ifdef BITWISE_SIMULATION
    void CreateERingInfo(const WTABitWidth& my_bitwidth);
    #else
    void CreateERingInfo(); // To be called after jet clustering is done
    #endif
    void PrintERingInfo() const;
    const WTA4JetERingInfo& GetERingInfo() const {return m_ERingInfo;};
    void SetERingInfo(const WTA4JetERingInfo& ering_info) {m_ERingInfo = ering_info;}; // When parsing the ref jet, ERingInfo does not get created automatically

  private:
    WTATrigObj m_Seed;
    std::vector<WTATrigObj> m_ConstituentList;
    tech_t m_jet_dr;
    unsigned int m_ring_n;
    WTA4JetERingInfo m_ERingInfo;
};

// Include inline functions
#include "WTAObject.icc"
#endif
