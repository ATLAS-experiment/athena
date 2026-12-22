/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

///////////////////////////////////////////////////////////////////////////
// Package : MuonDQAUtils - MuonDQAHistMap
// Author:   N. Benekos(MPI) - M. Woudstra(University of Massachusetts), J. Griffiths(University of Washington)
// August. 2007
//
// DESCRIPTION:
// Subject: Offline Muon Data Quality --> returns maps of HistLists
///////////////////////////////////////////////////////////////////////////

#ifndef MuonDQAHistMap_H
#define MuonDQAHistMap_H


#include "TH1.h"
#include "TH2.h"
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>
#include <map>
  
/////////////////////////////////////////////////////////////////////////////

class MuonDQAHistList {
 public:
  void clear() {
    m_H1s.clear();
    m_H2s.clear();
  }
  void addHist( TH1* p ) {
    m_H1s.push_back(p);
  }
  void addHist( TH2* p ) {
    m_H2s.push_back(p);
  }
  TH1* getH1( std::string_view histName ) const {
    return findHist(m_H1s, histName);
  }
  TH2* getH2( std::string_view histName ) const {
    return findHist(m_H2s, histName);
  }
   
 private:
  template <typename T>
  static T* findHist(const std::vector<T*>& histograms, std::string_view histName) {
    const auto it = std::ranges::find(histograms, histName, &T::GetName);
    return it != histograms.end() ? *it : nullptr;
  }
  std::vector<TH1*> m_H1s;
  std::vector<TH2*> m_H2s;
};
 

class MuonDQAHistMap {
 public:
  void clear() {
    m_data.clear();
  }
  
  void addList( const std::string& stationName, const MuonDQAHistList& lst ) {
    m_data[stationName] = lst;
  }
	
  MuonDQAHistList& getList( const std::string & stationName ) {
    return m_data[stationName];
  }
 
  void addList( int stationId, const MuonDQAHistList& lst ) {
    m_data_int[stationId] = lst;
  }
	
  MuonDQAHistList& getList( int stationId) {
    return m_data_int[stationId];
  }
  
 private:
  std::map< std::string, MuonDQAHistList > m_data;
  std::map< int, MuonDQAHistList > m_data_int;
};

#endif
