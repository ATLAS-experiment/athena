// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

#include "JetToolHelpers/HistoInput1D.h"
#include "JetToolHelpers/JetContext.h"
#include "xAODJet/Jet.h"

#include "Gaudi/Interfaces/IOptionsSvc.h"
#include "GaudiKernel/ISvcLocator.h"
#include "GaudiKernel/ServiceHandle.h"
#include "TestTools/initGaudi.h"

#include "TFile.h"
#include "TH1D.h"

#include <cstdio>
#include <gtest/gtest.h>
#include <map>
#include <string>

class HistoInput1DTest : public ::testing::Test
{
protected:
    inline static const std::string s_rootFilePath = "/tmp/test_HistoInput1D.root";
    inline static const std::string s_histName = "h1_test";

    xAOD::Jet m_jet;
    JetHelper::JetContext m_context;

    static void SetUpTestSuite()
    {
        ISvcLocator* svcLoc = nullptr;
        ASSERT_TRUE(Athena_test::initGaudi(svcLoc));

        // 2 bins [0, 100, 200] -> centers at 50, 150
        // Linear function: f(x) = 0.02 * x -> f(50) = 1.0, f(150) = 3.0
        TFile f(s_rootFilePath.c_str(), "RECREATE");
        TH1D h1(s_histName.c_str(), "Test 1D Histo", 2, 0.0, 200.0);
        h1.SetDirectory(&f);

        for (int ix = 1; ix <= 2; ++ix)
        {
            const double x = h1.GetXaxis()->GetBinCenter(ix);
            h1.SetBinContent(ix, 0.02 * x);
        }
        h1.Write();
        f.Close();
    }

    static void TearDownTestSuite()
    {
        std::remove(s_rootFilePath.c_str());
    }

    void SetUp() override
    {
        m_jet.makePrivateStore();
        m_jet.setJetP4(xAOD::JetFourMom_t(100e3, 0.5, 0.0, 10e3));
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
        JetHelper::HistoInput1D& tool,
        const std::string& interpType)
    {
        setToolOptions(tool.name() + ".VarX", {
            {"Name", "'pt'"}, {"Type", "'float'"}, {"Scale", "0.001"}, {"isJetVar", "True"}
        });

        ASSERT_TRUE(tool.setProperty("varTool1", "JetHelper::VarTool/VarX").isSuccess());
        ASSERT_TRUE(tool.setProperty("inputfile", s_rootFilePath).isSuccess());
        ASSERT_TRUE(tool.setProperty("histName", s_histName).isSuccess());
        ASSERT_TRUE(tool.setProperty("InterpType", interpType).isSuccess());
    }
};

TEST_F(HistoInput1DTest, NoInterpolationReturnsBinContent)
{
    JetHelper::HistoInput1D tool("Histo1D_None");
    configureHistoTool(tool, "None");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // pt = 70 GeV -> bin 1 (center 50 GeV) -> content = 1.0
    m_jet.setJetP4(xAOD::JetFourMom_t(70e3, 0.5, 0.0, 10e3));
    EXPECT_NEAR(tool.getValue(m_jet, m_context), 1.0, 1e-5);
}

TEST_F(HistoInput1DTest, FullLinearInterpolation)
{
    JetHelper::HistoInput1D tool("Histo1D_Full");
    configureHistoTool(tool, "Full");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // pt = 100 GeV (midway between 50 and 150) -> 0.02 * 100 = 2.0
    m_jet.setJetP4(xAOD::JetFourMom_t(100e3, 0.5, 0.0, 10e3));
    EXPECT_NEAR(tool.getValue(m_jet, m_context), 2.0, 1e-5);
}

TEST_F(HistoInput1DTest, ClampsOutOfRangeValues)
{
    JetHelper::HistoInput1D tool("Histo1D_Clamp");
    configureHistoTool(tool, "Full");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // Above max (500 GeV -> clamped to upper edge 200 -> bin 2 content 3.0)
    m_jet.setJetP4(xAOD::JetFourMom_t(500e3, 0.5, 0.0, 10e3));
    EXPECT_NEAR(tool.getValue(m_jet, m_context), 3.0, 1e-5);
}

TEST_F(HistoInput1DTest, InvalidInterpolationTypeFails)
{
    JetHelper::HistoInput1D tool("Histo1D_Invalid");
    configureHistoTool(tool, "InvalidMode");
    ASSERT_TRUE(tool.initialize().isFailure());
}


TEST_F(HistoInput1DTest, OnlyXMatchesFullAndRejectsOnlyY)
{
    JetHelper::HistoInput1D toolOnlyX("Histo1D_OnlyX");
    configureHistoTool(toolOnlyX, "OnlyX");
    ASSERT_TRUE(toolOnlyX.initialize().isSuccess());

    m_jet.setJetP4(xAOD::JetFourMom_t(100e3, 0.5, 0.0, 10e3));
    EXPECT_NEAR(toolOnlyX.getValue(m_jet, m_context), 2.0, 1e-5);

    // Lower boundary clamping (pt = 0 GeV -> bin 1 content 1.0)
    m_jet.setJetP4(xAOD::JetFourMom_t(0.0, 0.5, 0.0, 0.0));
    EXPECT_NEAR(toolOnlyX.getValue(m_jet, m_context), 1.0, 1e-5);

    // OnlyY must fail on 1D histogram
    JetHelper::HistoInput1D toolOnlyY("Histo1D_OnlyY");
    configureHistoTool(toolOnlyY, "OnlyY");
    ASSERT_TRUE(toolOnlyY.initialize().isFailure());
}
