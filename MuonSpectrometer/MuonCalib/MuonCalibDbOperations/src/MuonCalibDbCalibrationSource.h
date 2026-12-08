/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MuonCalib_MuonCalibDbCalibrationSource
#define MuonCalib_MuonCalibDbCalibrationSource

// this
#include "MuonCalibDbOperations/IConditionsStorage.h"
#include "MuonCalibDbOperations/IMuonCalibConditionsSource.h"
// athena
#include "AthenaBaseComps/AthAlgTool.h"
#include "GaudiKernel/ToolHandle.h"

namespace MuonCalib {

    class CalibDbConnection;
    class RegionSelectorBase;
    class CalibHeadOperations;

    class MuonCalibDbCalibrationSource : public AthAlgTool, virtual public IMuonCalibConditionsSource, virtual public IConditionsStorage {
    public:
        //===============================destructor -- constructor======================
        /** constructor*/
        MuonCalibDbCalibrationSource(const std::string& t, const std::string& n, const IInterface* p);

        virtual ~MuonCalibDbCalibrationSource();
        //===============================AlgTool interface =============================
        /** initialize */
        StatusCode initialize();

        //===============================IConditionsStorage interface===================
        /** call back for t0 */
        bool StoreT0Chamber(const int& chamber, const std::map<TubeId, coral::AttributeList>& rows);
        // call back for rt
        bool StoreRtChamber(const int& chamber, const std::map<int, SamplePoint>& points);

    private:
        inline const std::vector<std::string>& RowsFromMdtTubeTable() const { return m_mdt_tube_cols; }
        inline const std::vector<std::string>& RowsFromMdtTubeVTable() const { return m_mdt_tube_v_cols; }
        //===============================IMuonCalibConditionsSource interface ==========
        inline void SetIOV(int& start, int& end) const {
            if (start < 0) { start = m_iov_start; }
            if (end < 0) { end = m_iov_end; }
        }
        //===============================job options====================================
        // head id and site name - job options
        Gaudi::Property<std::string> m_site_name{this, "SiteName", ""};
        Gaudi::Property<int> m_head_id{this, "HeadId", 0};
        // overwirte iov - job-option
        int m_iov_start = 0, m_iov_end = 0;
        // connection string for calibration db  - job option
        Gaudi::Property<std::string> m_calib_connection_string{this, "ConnectionString", ""};
        Gaudi::Property<std::string> m_calib_working_schema{this, "WorkingSchema", ""};
        // username and password for calib-db connection
        Gaudi::Property<std::string> m_username{this, "UserName", ""};
        Gaudi::Property<std::string> m_password{this, "Password", ""};
        // calibratino region, for which the calibration is copied
        Gaudi::Property<std::string> m_region_str{this, "Region", ""};
        // drift time offsets per radius - job options
        Gaudi::Property<std::vector<float>> m_drift_time_offsets{this, "DriftTimeOffsetsVsR", {}};
        // store t0 or rt
        Gaudi::Property<bool> m_store_t0{this, "StoreT0", true};
        Gaudi::Property<bool> m_store_rt{this, "StoreRT", true};
        // global t0 offset - added to the t0 values
        Gaudi::Property<float> m_t0_offset{this, "T0Offset", 0.0};
        // creation flags - job options
        Gaudi::Property<bool> m_time_slewing_applied{this, "TimeSlewingApplied", false};
        Gaudi::Property<bool> m_b_field_correction_applied{this, "BFieldCorrectionApplied", false};
        unsigned int m_creation_flags{0};
        //===============================private data==================================
        // selected columns
        std::vector<std::string> m_mdt_tube_cols, m_mdt_tube_v_cols;
        std::unique_ptr<CalibDbConnection> m_connection;
        std::unique_ptr<CalibDbConnection> m_data_connection;
        std::unique_ptr<CalibHeadOperations> m_head_ops;
        std::unique_ptr<RegionSelectorBase> m_region;

    protected:
        //===============================IMuonCalibConditionsSource interface ==========
        /** insert calibration */
        bool insert_calibration(bool store_t0, bool store_rt);
    };

}  // namespace MuonCalib

#endif
