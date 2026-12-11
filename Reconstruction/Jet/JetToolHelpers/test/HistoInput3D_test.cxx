// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

#include "JetToolHelpers/HistoInput3D.h"
#include "JetToolHelpers/JetContext.h"
#include "xAODJet/Jet.h"

#include "Gaudi/Interfaces/IOptionsSvc.h"
#include "GaudiKernel/ISvcLocator.h"
#include "GaudiKernel/ServiceHandle.h"
#include "TestTools/initGaudi.h"

#include "TFile.h"
#include "TH3D.h"

#include <cstdio>
#include <gtest/gtest.h>
#include <map>
#include <memory>
#include <string>

class HistoInput3DTest : public ::testing::Test
{
protected:
    inline static const std::string s_rootFilePath = "/tmp/test_HistoInput3D.root";
    inline static const std::string s_histName = "h3_test";

    xAOD::Jet m_jet;
    JetHelper::JetContext m_context;

    static void SetUpTestSuite()
    {
        ISvcLocator* svcLoc = nullptr;
        ASSERT_TRUE(Athena_test::initGaudi(svcLoc));

        // Create a 3D histogram with known linear values: f(x, y, z) = 0.01*x + 0.1*y + 1.0*z
        // X: 2 bins [0, 100, 200] -> centers at 50, 150
        // Y: 2 bins [0, 2, 4]     -> centers at 1, 3
        // Z: 2 bins [0, 10, 20]   -> centers at 5, 15
        TFile f(s_rootFilePath.c_str(), "RECREATE");
        TH3D h3(s_histName.c_str(), "Test 3D Histo", 2, 0.0, 200.0, 2, 0.0, 4.0, 2, 0.0, 20.0);
        h3.SetDirectory(&f);

        for (int ix = 1; ix <= 2; ++ix)
        {
            const double x = h3.GetXaxis()->GetBinCenter(ix);
            for (int iy = 1; iy <= 2; ++iy)
            {
                const double y = h3.GetYaxis()->GetBinCenter(iy);
                for (int iz = 1; iz <= 2; ++iz)
                {
                    const double z = h3.GetZaxis()->GetBinCenter(iz);
                    h3.SetBinContent(ix, iy, iz, 0.01 * x + 0.1 * y + 1.0 * z);
                }
            }
        }
        h3.Write();
        f.Close();
    }

    static void TearDownTestSuite()
    {
        std::remove(s_rootFilePath.c_str());
    }

    void SetUp() override
    {
        m_jet.makePrivateStore();
        // Default jet: pt = 100 GeV (100e3 MeV), eta = 2.0, phi = 0.0, m = 10 GeV (10e3 MeV)
        m_jet.setJetP4(xAOD::JetFourMom_t(100e3, 2.0, 0.0, 10e3));
        // Context variable "mu" = 10.0
        m_context.setValue("mu", 10.0f);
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
        JetHelper::HistoInput3D& tool,
        const std::string& interpType)
    {
        // varTool1 (X): pt in GeV
        setToolOptions(tool.name() + ".VarX", {
            {"Name", "'pt'"}, {"Type", "'float'"}, {"Scale", "0.001"}, {"isJetVar", "True"}
        });
        // varTool2 (Y): abs(eta)
        setToolOptions(tool.name() + ".VarY", {
            {"Name", "'abseta'"}, {"Type", "'float'"}, {"Scale", "1.0"}, {"isJetVar", "True"}
        });
        // varTool3 (Z): context "mu"
        setToolOptions(tool.name() + ".VarZ", {
            {"Name", "'mu'"}, {"Type", "'float'"}, {"Scale", "1.0"}, {"isJetVar", "False"}
        });

        ASSERT_TRUE(tool.setProperty("varTool1", "JetHelper::VarTool/VarX").isSuccess());
        ASSERT_TRUE(tool.setProperty("varTool2", "JetHelper::VarTool/VarY").isSuccess());
        ASSERT_TRUE(tool.setProperty("varTool3", "JetHelper::VarTool/VarZ").isSuccess());
        ASSERT_TRUE(tool.setProperty("inputfile", s_rootFilePath).isSuccess());
        ASSERT_TRUE(tool.setProperty("histName", s_histName).isSuccess());
        ASSERT_TRUE(tool.setProperty("InterpType", interpType).isSuccess());
    }
};

TEST_F(HistoInput3DTest, NoInterpolationReturnsBinContent)
{
    JetHelper::HistoInput3D tool("Histo3D_None");
    configureHistoTool(tool, "None");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // Jet at (pt=70 GeV -> bin 1 center 50, eta=1.5 -> bin 1 center 1, mu=8 -> bin 1 center 5)
    m_jet.setJetP4(xAOD::JetFourMom_t(70e3, 1.5, 0.0, 10e3));
    m_context.setValue("mu", 8.0f, true);

    // Expected bin(1,1,1) content: 0.01*50 + 0.1*1 + 1.0*5 = 0.5 + 0.1 + 5.0 = 5.6
    EXPECT_NEAR(tool.getValue(m_jet, m_context), 5.6, 1e-5);
}

TEST_F(HistoInput3DTest, OnlyXInterpolation)
{
    JetHelper::HistoInput3D tool("Histo3D_OnlyX");
    configureHistoTool(tool, "OnlyX");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // X = 100 GeV (midway between centers 50 and 150 -> exact linear interp at 100)
    // Y = 1.5 -> bin 1 (center 1.0), Z = 8.0 -> bin 1 (center 5.0)
    m_jet.setJetP4(xAOD::JetFourMom_t(100e3, 1.5, 0.0, 10e3));
    m_context.setValue("mu", 8.0f, true);

    // Expected: 0.01*100 + 0.1*1.0 + 1.0*5.0 = 1.0 + 0.1 + 5.0 = 6.1
    EXPECT_NEAR(tool.getValue(m_jet, m_context), 6.1, 1e-5);
}

TEST_F(HistoInput3DTest, OnlyYInterpolation)
{
    JetHelper::HistoInput3D tool("Histo3D_OnlyY");
    configureHistoTool(tool, "OnlyY");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // X = 70 GeV -> bin 1 (center 50), Y = 2.0 (midway between centers 1 and 3), Z = 8.0 -> bin 1 (center 5)
    m_jet.setJetP4(xAOD::JetFourMom_t(70e3, 2.0, 0.0, 10e3));
    m_context.setValue("mu", 8.0f, true);

    // Expected: 0.01*50 + 0.1*2.0 + 1.0*5.0 = 0.5 + 0.2 + 5.0 = 5.7
    EXPECT_NEAR(tool.getValue(m_jet, m_context), 5.7, 1e-5);
}

TEST_F(HistoInput3DTest, OnlyZInterpolation)
{
    JetHelper::HistoInput3D tool("Histo3D_OnlyZ");
    configureHistoTool(tool, "OnlyZ");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // X = 70 GeV -> bin 1 (center 50), Y = 1.5 -> bin 1 (center 1), Z = 10.0 (midway between centers 5 and 15)
    m_jet.setJetP4(xAOD::JetFourMom_t(70e3, 1.5, 0.0, 10e3));
    m_context.setValue("mu", 10.0f, true);

    // Expected: 0.01*50 + 0.1*1.0 + 1.0*10.0 = 0.5 + 0.1 + 10.0 = 10.6
    EXPECT_NEAR(tool.getValue(m_jet, m_context), 10.6, 1e-5);
}

TEST_F(HistoInput3DTest, FullTrilinearInterpolation)
{
    JetHelper::HistoInput3D tool("Histo3D_Full");
    configureHistoTool(tool, "Full");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // Point strictly inside all bin centers: X = 100, Y = 2.0, Z = 10.0
    m_jet.setJetP4(xAOD::JetFourMom_t(100e3, 2.0, 0.0, 10e3));
    m_context.setValue("mu", 10.0f, true);

    // Expected: 0.01*100 + 0.1*2.0 + 1.0*10.0 = 1.0 + 0.2 + 10.0 = 11.2
    EXPECT_NEAR(tool.getValue(m_jet, m_context), 11.2, 1e-5);
}

TEST_F(HistoInput3DTest, InvalidInterpolationTypeFailsInitialize)
{
    JetHelper::HistoInput3D tool("Histo3D_InvalidInterp");
    configureHistoTool(tool, "InvalidMode");
    ASSERT_TRUE(tool.initialize().isFailure());
}

#include "TDirectory.h"

TEST_F(HistoInput3DTest, CachedProjectionsDoNotLeakIntoGDirectory)
{
    JetHelper::HistoInput3D tool("Histo3D_DirLeak");
    configureHistoTool(tool, "OnlyX");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // cacheProjections() is supposed to call SetDirectory(nullptr) on all projections.
    // Because m_cachedProj was already cleared, projections leak into gDirectory.
    EXPECT_EQ(gDirectory->FindObject("projx_1_1"), nullptr)
        << "Projected histogram leaked into gDirectory instead of SetDirectory(nullptr)";
}

TEST_F(HistoInput3DTest, TwoHistoInput3DInstancesDoNotCorruptEachOther)
{
    // 1. Initialize first HistoInput3D tool
    JetHelper::HistoInput3D tool1("Histo3D_First");
    configureHistoTool(tool1, "OnlyX");
    ASSERT_TRUE(tool1.initialize().isSuccess());

    m_jet.setJetP4(xAOD::JetFourMom_t(100e3, 1.5, 0.0, 10e3));
    m_context.setValue("mu", 8.0f, true);

    const float expectedVal = 6.1f;
    ASSERT_NEAR(tool1.getValue(m_jet, m_context), expectedVal, 1e-5);

    // 2. Initialize a second HistoInput3D tool with the same interpolation mode.
    // Without SetDirectory(nullptr), ROOT sees duplicate "projx_*" names in gDirectory
    // and deletes tool1's underlying TH1 pointers while tool1's unique_ptrs still hold them!
    JetHelper::HistoInput3D tool2("Histo3D_Second");
    configureHistoTool(tool2, "OnlyX");
    ASSERT_TRUE(tool2.initialize().isSuccess());

    // 3. Evaluate tool1 again — if tool1's projections were deleted by ROOT, this reads freed memory
    EXPECT_NEAR(tool1.getValue(m_jet, m_context), expectedVal, 1e-5);
    EXPECT_NEAR(tool2.getValue(m_jet, m_context), expectedVal, 1e-5);
}


TEST_F(HistoInput3DTest, FullInterpolationClampsToBinCentersAtBoundary)
{
    JetHelper::HistoInput3D tool("Histo3D_FullBoundary");
    configureHistoTool(tool, "Full");
    ASSERT_TRUE(tool.initialize().isSuccess());

    // X = 180 GeV is inside axis range, but above last bin center (150 GeV).
    // Y = 2.0 (center), Z = 10.0 (center).
    // Expected clamped value at (150, 2.0, 10.0): 0.01*150 + 0.1*2.0 + 1.0*10.0 = 11.7
    m_jet.setJetP4(xAOD::JetFourMom_t(180e3, 2.0, 0.0, 10e3));
    m_context.setValue("mu", 10.0f, true);

    EXPECT_NEAR(tool.getValue(m_jet, m_context), 11.7, 1e-4);
}
