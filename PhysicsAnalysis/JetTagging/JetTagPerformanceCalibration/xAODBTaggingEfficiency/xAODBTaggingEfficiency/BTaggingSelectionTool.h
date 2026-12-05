/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

#ifndef CPBTAGGINGSELECTIONTOOL_H
#define CPBTAGGINGSELECTIONTOOL_H

#include "FTagAnalysisInterfaces/IBTaggingSelectionTool.h"
#include "xAODBTagging/BTagging.h"
#include "xAODBTaggingEfficiency/ToolDefaults.h"

#include "AsgTools/AsgTool.h"
#include <AsgTools/PropertyWrapper.h>
#include "PATCore/IAsgSelectionTool.h"
#include "CxxUtils/checker_macros.h"
#include "TFile.h"
#include "TSpline.h"
#include "TVector.h"
#include "TMatrixD.h"
#include <string>
#include <set>
#include <vector>
#include <map>
#include <limits>

class BTaggingSelectionTool: public asg::AsgTool,
			     public virtual IBTaggingSelectionTool,
			     public virtual IAsgSelectionTool  {
  typedef double (xAOD::BTagging::* tagWeight_member_t)() const;

  /// Create a proper constructor for Athena
  ASG_TOOL_CLASS2( BTaggingSelectionTool , IAsgSelectionTool, IBTaggingSelectionTool )

  public:
  /// Create a constructor for standalone usage
  BTaggingSelectionTool( const std::string& name );
  StatusCode initialize() override;

  /// Get the decision using a generic IParticle pointer
  virtual asg::AcceptData accept( const xAOD::IParticle* p ) const override;
  virtual asg::AcceptData accept( const xAOD::Jet& jet ) const override;

  /// Get the decision using thet jet's pt and tag weight values
  virtual asg::AcceptData accept(double /* jet pt */, double /* jet eta */, double /* tag_weight */ ) const override;
  virtual asg::AcceptData accept(double /* jet pt */, double /* jet eta*/ , double /* taggerWeight_b */, double /* taggerWeight_c */) const override;
  virtual asg::AcceptData accept(double /* jet pt */, double /* jet eta */, double /* dl1pb */, double /* dl1pc  */, double /* dl1pu */) const override; 
  virtual asg::AcceptData accept(double /* jet pt */, double /* jet eta */, double /* dl1pb */, double /* dl1pc  */, double /* dl1pu  */, double /* dl1ptau */) const override;

  /// Decide in which quantile of the tag weight distribution the jet belongs (continuous tagging)
  /// The return value represents the bin index of the quantile distribution
  virtual int getQuantile( const xAOD::IParticle* ) const override;
  virtual int getQuantile( const xAOD::Jet& ) const override;
  virtual int getQuantile( double /* jet pt */, double /* jet eta */, double /* tag weight */  ) const override;
  virtual int getQuantile( double /*pT*/, double /*eta*/, double /*tag_weight_b*/, double /*tag_weight_c*/ ) const override;

  virtual CP::CorrectionCode getCutValue(double /* jet pt */, double & cutval) const override;
   //1D tagging wrapper
  virtual CP::CorrectionCode getTaggerWeight( const xAOD::Jet& jet, double & tagweight) const override;
  virtual CP::CorrectionCode getTaggerWeight( double pb, double pc, double pu, double & tagweight) const override;
  virtual CP::CorrectionCode getTaggerWeight( double pb, double pc, double pu, double & tagweight, double ptau) const override;

  //flexibility for Continuous2D
  virtual CP::CorrectionCode getTaggerWeight( const xAOD::Jet& jet, double & weight ,bool getCTagW) const override;
  virtual CP::CorrectionCode getTaggerWeight( double /* dl1pb */, double /* dl1pc  */ , double /* dl1pu  */, double & weight, bool getCTagW , double /* dl1ptau  */ = 0.) const override;
  const asg::AcceptInfo& getAcceptInfo( ) const  override {return m_acceptinfo;} 
private:
  /// Helper function that decides whether a jet belongs to the correct jet selection for b-tagging
  virtual bool checkRange( double /* jet pt */, double /* jet eta */ , asg::AcceptData& ) const;
  //fill the spline or vector that store the cut values for a particular working point
  void InitializeTaggerVariables(std::string taggerName,std::string OP, TSpline3 *spline, TVector *constcut, double &fraction);

  bool m_initialised = false;
  bool m_continuous   = false; //Continuous1D
  bool m_continuous2D = false; //Continuous2D

  // Set to true if the tagger to be used is an online tagger i.e. b-jet trigger tagger
  bool m_usingOnlineTagger = false;

  // Boolean set in the initialize function, it is set to true if tagger outputs tau-probability or false otherwise 
  // All recent taggers (GN2v01 or above) are outputting a tau-probabilitiy  
  bool m_taggerWithTauFractions = true; 
 
  /// Object used to store the last decision
  asg::AcceptInfo m_acceptinfo;
  
  Gaudi::Property<double> m_minPt {this, "MinPt", 0 /*MeV*/, "Minimum jet pT cut (in MeV)"};
  Gaudi::Property<double> m_maxEta {this, "MaxEta", 2.5, "Maximum jet eta cut"};
  Gaudi::Property<double> m_maxRangePt {this, "MaxRangePt", 3000000 /*MeV*/, "Max pT range (in MeV)"};

  Gaudi::Property<std::string> m_CutFileName {this, "FlvTagCutDefinitionsFileName", ftag::defaults::cdi_path, "name of the files containing official cut definitions (uses PathResolver)"};
  Gaudi::Property<std::string> m_taggerName {this, "TaggerName", ftag::defaults::tagger, "tagging algorithm name"};
  Gaudi::Property<std::string> m_OP {this, "OperatingPoint", "", "operating point"};
  Gaudi::Property<std::string> m_jetAuthor {this, "JetAuthor", ftag::defaults::jet_collection, "jet collection"};
  Gaudi::Property<std::string> m_ContinuousBenchmarks {this, "CutBenchmarksContinuousWP", "", "comma separated list of tag bins that will be accepted as tagged: 1,2,3 etc.. "};
  
  Gaudi::Property<bool> m_ErrorOnTagWeightFailure{this, "ErrorOnTagWeightFailure", true, "optionally ignore cases where the tagweight cannot be retrieved. default behaviour is to give an error, switching to false will turn it into a warning"};
  //use c-tagging or b-tagging in 1D
  Gaudi::Property<bool> m_useCTag {this, "useCTagging", false, "Enabled only for FixedCut or Continuous WPs: define wether the cuts refer to b-tagging or c-tagging"};
  //use xAOD::BTagging object or not
  Gaudi::Property<bool> m_readFromBTaggingObject {this, "readFromBTaggingObject", false,       "Enabled to access btagging scores from xAOD::BTagging object; Can be disabled for GN2v01 to access the scores from the jet itself."};

  TFile *m_inf{};
  std::vector<double> m_continuouscuts;

  SG::ConstAccessor<float> m_accessor_pb;
  SG::ConstAccessor<float> m_accessor_pc;
  SG::ConstAccessor<float> m_accessor_pu;
  SG::ConstAccessor<float> m_accessor_ptau;

  struct taggerproperties{
    std::string  name;
    double fraction_b = std::numeric_limits<double>::max(); 
    double fraction_c = std::numeric_limits<double>::max();
    double fraction_tau = std::numeric_limits<double>::max();
    double fraction_tau_cTag = std::numeric_limits<double>::max();
    TSpline3*  spline = nullptr;
    TVector* constcut = nullptr;
    TMatrixD*  cuts2D = nullptr; //useful only in Continuous2D
    std::vector<int>  benchmarks; //useful only in Continuous WP. list of bins that are considered as tagged. 

    double get2DCutValue(int row, int column) const{
      TMatrixD& cuts2D_safe ATLAS_THREAD_SAFE = *(this->cuts2D); 
      double cut = cuts2D_safe(row,column);
      return cut;
    }

  };

  taggerproperties m_tagger;

  enum Tagger{UNKNOWN, MV2c10, MV2c20, DL1, GN1, GN2, GN3};
  Tagger m_taggerEnum{UNKNOWN};
  
  Tagger SetTaggerEnum(const std::string& taggerName){

    // For conditional taggers (related to b-jet trigger taggers) 
    // they have names such as 
    // ConditionalOnline{TaggerNameOnline}GivenOffline{TaggerNameOffline}WP{WorkingPoint}
    // or 
    // ConditionalOffline{TaggerNameOffline}GivenOnline{TaggerNameOnline}WP{WorkingPoint}
    // e.g. 
    // ConditionalOfflineGN2v01GivenOnlineDL1dWP60
    // ConditionalOfflineGN2v01GivenOnlineMV2c10WP70
    // ConditionalOfflineGN2v01GivenOnlineMV2c20WP70
    // ConditionalOnlineDL1dGivenOfflineGN2v01WP85
    // In both cases they are of the form Conditional[Online|Offline]XXTaggerGiven[Offline|Online]YYTagger
    // and the tagger to be used is the XXTagger 
    // hence this special checks for those taggers 
    const std::string conditionalOnline = "ConditionalOnline";
    const std::string conditionalOffline = "ConditionalOffline";
    const std::vector<std::string> vectMatchingTaggerNames({ "MV2c10", "MV2c20", "DL1", "GN1", "GN2", "GN3" });

    bool isConditionalTagger = taggerName.contains("Conditional");

    for (const std::string & matchingTaggerName: vectMatchingTaggerNames){ 
      bool foundMatchingName = false;
      if (isConditionalTagger){
        // If the tagger is a conditional tagger 
        // Check if name contains ConditionalOnline{Tagger} or ConditionalOffline{Tagger}
        if (taggerName.contains(conditionalOnline+matchingTaggerName) ||
            taggerName.contains(conditionalOffline+matchingTaggerName)) {
          foundMatchingName = true;
        }
      }
      else if (taggerName.contains(matchingTaggerName)){
        // In that case it is NOT a conditional tagger 
        // check if name simply contains the tagger 
        foundMatchingName = true;
      }

      // If no matching found then the tagger does not corresponds to the the current matchingTaggerName 
      // On the other hand if matching was found 
      // it means the tagger name was matched with the current matchingTaggerName 
      if (foundMatchingName){
        if      (matchingTaggerName == "MV2c10") { return Tagger::MV2c10; }
        // MV2c20: 2016 online b-jet trigger tagger (MV2 BDT discriminant)
        else if (matchingTaggerName == "MV2c20") { return Tagger::MV2c20; }
        else if (matchingTaggerName == "DL1"   ) { return Tagger::DL1;    }
        else if (matchingTaggerName == "GN1"   ) { return Tagger::GN1;    }
        else if (matchingTaggerName == "GN2"   ) { return Tagger::GN2;    }
        else if (matchingTaggerName == "GN3"   ) { return Tagger::GN3;    }
        else {
          ATH_MSG_ERROR("Tagger name NOT supported: taggerName=" << taggerName);
          return Tagger::UNKNOWN;
        }
      }
    }

    // If arriving here no matching was found raise an error 
    ATH_MSG_ERROR("Tagger name NOT supported: taggerName=" << taggerName);
    return Tagger::UNKNOWN;
  };
  //get from the CDI file the taggers cut object(that holds the definition of cut values)
  //and flaovur fraction (for DL1 tagger) and store them in the right taggerproperties struct
  StatusCode ExtractTaggerProperties(taggerproperties& tagger, const std::string& taggerName, const std::string& OP);

  std::vector<std::string> split (const std::string &input, const char &delimiter);

};

#endif // CPBTAGGINGSELECTIONTOOL_H
