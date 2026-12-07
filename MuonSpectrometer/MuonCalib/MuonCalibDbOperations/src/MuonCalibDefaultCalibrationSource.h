/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MuonCalib_MuonCalibDefaultCalibrationSource
#define MuonCalib_MuonCalibDefaultCalibrationSource

#include <map>
#include <string>
#include <vector>

#include "AthenaBaseComps/AthAlgTool.h"
#include "GaudiKernel/ToolHandle.h"
#include "MuonCalibDbOperations/IMuonCalibConditionsSource.h"
#include "MuonCalibStandAloneBase/RegionSelectionSvc.h"

namespace MuonCalib {

    // MuonCalibStandAloneBase
    class RegionSelectorBase;

    class SamplePoint;
    class MuonCalibDefaultCalibrationSource : public AthAlgTool, virtual public IMuonCalibConditionsSource {
    public:
        //===============================destructor -- constructor======================
        /** constructor*/
        MuonCalibDefaultCalibrationSource(const std::string &t, const std::string &n, const IInterface *p);
        virtual ~MuonCalibDefaultCalibrationSource();
        //===============================AlgTool interface =============================
        /** initialize */
        StatusCode initialize();

    private:
        //===============================job options====================================
        // regions and t0 values
        Gaudi::Property<std::vector<std::string>> m_t0_region_str{this, "T0Regions", {}};
        Gaudi::Property<std::vector<float>> m_t0{this, "T0", {}};
        Gaudi::Property<std::vector<bool>> m_time_slewing_applied_t0{this, "TimeSlewingAppliedT0", {}};
        Gaudi::Property<std::vector<bool>> m_bfield_applied_t0{this, "BFieldCorrectionAppliedT0", {}};
        // regions and rt
        Gaudi::Property<std::vector<std::string>> m_rt_region_str{this, "RtRegions", {}};
        Gaudi::Property<std::vector<std::string>> m_rt_files{this, "RtFiles", {}};
        Gaudi::Property<std::vector<bool>> m_time_slewing_applied_rt{this, "TimeSlewingAppliedRt", {}};
        Gaudi::Property<std::vector<bool>> m_bfield_applied_rt{this, "BFieldCorrectionAppliedRt", {}};
        //==============================private data members============================
        // creation flags
        std::vector<unsigned int> m_creation_flags_t0;
        std::vector<unsigned int> m_creation_flags_rt;
        // region classes
        std::vector<std::unique_ptr<RegionSelectorBase> > m_t0_regions, m_rt_regions;
        // rtt point vector
        std::vector<std::map<int, SamplePoint> > m_rt_points;
        // region selection service - copy part of the calibration
        ServiceHandle<RegionSelectionSvc> m_reg_sel_svc{this, "RegionSelectionSvc", "RegionSelectionSvc"};
        //===============================private functions==============================
        // initialize regions
        StatusCode initialize_regions(const std::vector<std::string> &reg_str, std::vector<std::unique_ptr<RegionSelectorBase> > &reg);
        void initialize_creation_flags(const std::vector<bool> &ts_applied, const std::vector<bool> &bf_applied, unsigned int n_regions,
                                       std::vector<unsigned int> &flags);
        StatusCode load_rt_files();
        bool store_t0_fun();
        bool store_rt_fun();

    protected:
        //===============================IMuonCalibConditionsSource interface ==========
        /** insert calibration */
        bool insert_calibration(bool store_t0, bool store_rt);
    };

}  // namespace MuonCalib

#endif
