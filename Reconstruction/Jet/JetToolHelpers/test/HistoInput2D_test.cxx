// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

#include "JetToolHelpers/HistoInput2D.h"
#include "JetToolHelpers/JetContext.h"
#include "xAODJet/Jet.h"

#include "Gaudi/Interfaces/IOptionsSvc.h"
#include "GaudiKernel/ISvcLocator.h"
#include "GaudiKernel/ServiceHandle.h"
#include "TestTools/initGaudi.h"

#include "TDirectory.h"
#include "TFile.h"
#include "TH2D.h"

#include <cstdio>
#include <gtest/gtest.h>
#include <map>
#include <string>

class HistoInput2DTest : public ::testing::Test
{
protected:
    inline static const std::string s_rootFilePath = "/tmp/test_HistoInput2D.root";
    inline static const std::string s_histName = "h2_test";

    xAOD::Jet m_jet;
    JetHelper::JetContext m_context;

    static void SetUpTestSuite()
    {
        ISvcLocator* svcLoc = nullptr;
        ASSERT_TRUE(Athena_test::initGaudi(svcLoc));

        // X: 2 bins [0, 100, 200] -> centers at 50, 150
        // Y: 2 bins [0, 2, 4]     -> centers at 1, 3
        // Bilinear function: f(x, y) = 0.01 * x + 0.5 * y
        TFile f(s_rootFilePath.c_str(), "RECREATE");
        TH2D h2(s_histName.c_str(), "Test 2D Histo", 2, 0.0, 200.0, 2, 0.0, 4.0);
        h2.SetDirectory(&f);

        for (int ix = 1; ix <= 2; ++ix)
        {
            const double x = h2.GetXaxis()->GetBinCenter(ix);
            for (int iy = 1; iy <= 2; ++iy)
            {
                const double y = h2.GetYaxis()->GetBinCenter(iy);
                h2.SetBinContent(ix, iy, 0.01 * x + 0.5 * y);
            }
        }
        h2.Write();
        f.Close();
    }

    static void TearDownTestSuite()
    {
        std::remove(s_rootFilePath.c_str());
    }

    void SetUp() override
    {
        m_jet.makePrivateStore();
        m_jet.setJetP4(xAOD::JetFourMom_t(100e3, 2.0, 0.0, 10e3));
    }

    void setToolOptions(
        const std::string& toolPath,
        const std::map<std::string, std::string>& props)
    {
        ServiceHandle<Gaudi::Interfaces::IOptionsSvc> opts("JobOptionsSvc", toolPath);
        ASSERT_TRUE(opts.retrieve().isSuccess());
        for (const auto& [key, value] : props)
        {
            opts->set(toolPath + "." + key, value);
        }
    }

    void configureHistoTool(
        JetHelper::HistoInput2D& tool,
        const std::string& interpType)
    {
        setToolOptions(tool.name() + ".VarX", {
            {"Name", "'pt'"}, {"Type", "'float'"}, {"Scale", "0.001"}, {"isJetVar", "True"}
        });
        setToolOptions(tool.name() + ".VarY", {
            {"Name", "'abseta'"}, {"Type", "'float'"}, {"Scale", "1.0"}, {"isJetVar", "True"}
        });

        ASSERT_TRUE(tool.setProperty("varTool1", "JetHelper::VarTool/VarX").isSuccess());
        ASSERT_TRUE(tool.setProperty("varTool2", "JetHelper::VarTool/VarY").isSuccess());
        ASSERT_TRUE(tool.setProperty("inputfile", s_rootFilePath).isSuccess());
        ASSERT_TRUE(tool.setProperty("histName", s_histName).isSuccess());
        ASSERT_TRUE(tool.setProperty("InterpType", interpType).isSuccess());
    }
};

TEST_F(HistoInput2DTest, NoInterpolationReturnsBinContent)
{
    JetHelper::HistoInput2D tool("Histo2D_None");
    configureHistoTool(tool, "None");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // X = 70 GeV -> bin 1 (center 50), Y = 1.5 -> bin 1 (center 1.0)
    // Expected: 0.01*50 + 0.5*1.0 = 1.0
    m_jet.setJetP4(xAOD::JetFourMom_t(70e3, 1.5, 0.0, 10e3));
    EXPECT_NEAR(tool.getValue(m_jet, m_context), 1.0, 1e-5);
}

TEST_F(HistoInput2DTest, OnlyXInterpolation)
{
    JetHelper::HistoInput2D tool("Histo2D_OnlyX");
    configureHistoTool(tool, "OnlyX");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // X = 100 GeV (interpolated between 50 and 150), Y = 1.5 -> bin 1 (center 1.0)
    // Expected: 0.01*100 + 0.5*1.0 = 1.5
    m_jet.setJetP4(xAOD::JetFourMom_t(100e3, 1.5, 0.0, 10e3));
    EXPECT_NEAR(tool.getValue(m_jet, m_context), 1.5, 1e-5);
}

TEST_F(HistoInput2DTest, OnlyYInterpolation)
{
    JetHelper::HistoInput2D tool("Histo2D_OnlyY");
    configureHistoTool(tool, "OnlyY");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // X = 70 GeV -> bin 1 (center 50), Y = 2.0 (interpolated between 1.0 and 3.0)
    // Expected: 0.01*50 + 0.5*2.0 = 1.5
    m_jet.setJetP4(xAOD::JetFourMom_t(70e3, 2.0, 0.0, 10e3));
    EXPECT_NEAR(tool.getValue(m_jet, m_context), 1.5, 1e-5);
}

TEST_F(HistoInput2DTest, FullBilinearInterpolation)
{
    JetHelper::HistoInput2D tool("Histo2D_Full");
    configureHistoTool(tool, "Full");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // X = 100 GeV, Y = 2.0 -> Expected: 0.01*100 + 0.5*2.0 = 2.0
    m_jet.setJetP4(xAOD::JetFourMom_t(100e3, 2.0, 0.0, 10e3));
    EXPECT_NEAR(tool.getValue(m_jet, m_context), 2.0, 1e-5);
}

TEST_F(HistoInput2DTest, CachedProjectionsDoNotLeakIntoGDirectory)
{
    JetHelper::HistoInput2D tool("Histo2D_DirLeak");
    configureHistoTool(tool, "OnlyX");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // Check if HistoInput2D detaches its 1D projections from gDirectory
    EXPECT_EQ(gDirectory->FindObject("projx_1"), nullptr);
}
