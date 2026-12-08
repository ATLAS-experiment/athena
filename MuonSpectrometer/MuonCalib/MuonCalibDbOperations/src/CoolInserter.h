/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MuonCalib_CoolInserter_h
#define MuonCalib_CoolInserter_h

#include "AthenaBaseComps/AthAlgorithm.h"
#include "CoolApplication/Application.h"
#include "CoolApplication/DatabaseSvcFactory.h"
#include "CoolKernel/Exception.h"
#include "CoolKernel/IDatabase.h"
#include "CoolKernel/IDatabaseSvc.h"
#include "CoolKernel/IFolder.h"
#include "CoolKernel/IObject.h"
#include "CoolKernel/IObjectIterator.h"
#include "CoolKernel/Record.h"
#include "CoolKernel/StorageType.h"
#include "CoolKernel/types.h"
#include "GaudiKernel/ServiceHandle.h"
#include "GaudiKernel/ToolHandle.h"
#include "MuonCalibDbOperations/IConditionsStorage.h"
#include "MuonCalibDbOperations/IMuonCalibConditionsSource.h"
#include "MuonCalibStandAloneBase/NtupleStationId.h"
#include "MuonCalibStandAloneBase/RegionSelectionSvc.h"
#include "MuonIdHelpers/IMuonIdHelperSvc.h"
#include "MuonReadoutGeometry/MuonDetectorManager.h"


namespace MuonCalib {

    class CoolInserter : public AthAlgorithm {
    public:
        //====================destructor - constructor=================================
        using AthAlgorithm::AthAlgorithm;
        inline ~CoolInserter() = default;
        /** Is called at the beginning of the analysis */
        StatusCode initialize();
        /** execute function NOTE: This will read all events at once*/
        StatusCode execute(const EventContext& ctx);
        /** finalize functions */
        StatusCode finalize();
        bool CoolConnect(const std::string &connection_string, const std::string &tag_t0);

        bool StartT0Chamber(const NtupleStationId &sid);
        bool AppendT0(float t0, int validflag, float adc0);
        bool StoreT0Chamber(const NtupleStationId &id, const std::string &file, unsigned int creation_flags = 0);
        bool StoreRtChamber(const NtupleStationId &id, const std::map<int, SamplePoint> &points, const std::string &file,
                            unsigned int creation_flags = 0);
        //====================interface functions======================================
    private:
        //====================private data=============================================
        // version string - job option
        Gaudi::Property<std::string> m_version{this, "RtVersion", "v0.0"};
        // tags - job options
        Gaudi::Property<std::vector<std::string>> m_tagt0{this, "T0Tag", {}};  // tag of the folder
        Gaudi::Property<std::vector<std::string>> m_tagrt{this, "RtTag", {}};  // tag of the folder
        // overwirte iov - job-option
        Gaudi::Property<int> m_iov_start{this, "IOVStart", 0};
        Gaudi::Property<int> m_iov_end{this, "IOVEnd", 0};
        long long m_iovt_start{0}, m_iovt_end{0};
        // cool connection string - job option job option
        Gaudi::Property<std::string> m_cool_connection_string{this, "CoolConnectionString", ""};
        // cool folders - job options
        Gaudi::Property<std::vector<std::string>> m_t0_folder{this, "T0Folder", {}};
        Gaudi::Property<std::vector<std::string>> m_rt_folder{this, "RtFolder", {}};
        // indicate if cool folders should be compressed if they are created
        Gaudi::Property<std::vector<bool>> m_compressed_t0{this, "T0FolderCompress", {}};
        Gaudi::Property<std::vector<bool>> m_compressed_rt{this, "RtFolderCompress", {}};
        // calibration source tools - jo
        ToolHandleArray<IMuonCalibConditionsSource> m_calibration_sources{this, "CalibrationSources", {}};
        // region selection service - copy part of the calibration
        ServiceHandle<RegionSelectionSvc> m_reg_sel_svc{"RegionSelectionSvc", name()};
        // cool
        cool::IDatabasePtr m_db;
        std::vector<cool::IFolderPtr> m_mdtt0_fld;
        std::vector<cool::IFolderPtr> m_mdtrt_fld;
        cool::Application m_app;
        std::map<bool, coral::AttributeList> m_mdtt0_cool_row;
        std::map<bool, coral::AttributeList> m_mdtrt_cool_row;
        // flags for cool status
        bool m_cool_connect{false}, m_t0_created{false}, m_rt_created{false};
        // already filled chambers - do not double fill
        std::set<NtupleStationId> m_t0_filled, m_rt_filled;
        ServiceHandle<Muon::IMuonIdHelperSvc> m_idHelperSvc{this, "MuonIdHelperSvc", "Muon::MuonIdHelperSvc/MuonIdHelperSvc"};

        // MuonDetectorManager from the conditions store
        SG::ReadCondHandleKey<MuonGM::MuonDetectorManager> m_DetectorManagerKey{this, "DetectorManagerKey", "MuonDetectorManager",
                                                                                "Key of input MuonDetectorManager condition data"};

        std::ostringstream m_data_string;
        int m_n_tubes_added{0};
        int m_n_tubes_chamber{0};
        float m_aver_t0{0}, m_aver_adc{0};
        NtupleStationId m_sid;
        // create a new cool folder
        inline bool create_folder(const unsigned int &fldr_nr, const bool &is_rt);
    };

}  // namespace MuonCalib

#endif
