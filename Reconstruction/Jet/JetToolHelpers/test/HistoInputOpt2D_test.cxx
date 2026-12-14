#include "JetToolHelpers/HistoInput2D.h"
#include "JetToolHelpers/HistoInputOpt2D.h"
#include "JetToolHelpers/JetContext.h"
#include "xAODJet/Jet.h"

#include "Gaudi/Interfaces/IOptionsSvc.h"
#include "GaudiKernel/ISvcLocator.h"
#include "GaudiKernel/ServiceHandle.h"
#include "TestTools/initGaudi.h"

#include "TFile.h"
#include "TH2D.h"

#include <cstdio>
#include <gtest/gtest.h>
#include <map>
#include <string>
#include <utility>
#include <vector>

class HistoInputOpt2DTest : public ::testing::Test
{
protected:
    inline static const std::string s_rootFilePath = "/tmp/test_HistoInputOpt2D.root";
    inline static const std::string s_histName = "h2_opt_test";

    xAOD::Jet m_jet;
    JetHelper::JetContext m_context;

    static void SetUpTestSuite()
    {
        ISvcLocator* svcLoc = nullptr;
        ASSERT_TRUE(Athena_test::initGaudi(svcLoc));

        TFile f(s_rootFilePath.c_str(), "RECREATE");
        TH2D h2(s_histName.c_str(), "Test 2D Histo", 3, 0.0, 300.0, 3, 0.0, 3.0);
        h2.SetDirectory(&f);

        for (int ix = 1; ix <= 3; ++ix)
        {
            const double x = h2.GetXaxis()->GetBinCenter(ix);
            for (int iy = 1; iy <= 3; ++iy)
            {
                const double y = h2.GetYaxis()->GetBinCenter(iy);
                h2.SetBinContent(ix, iy, 0.01 * x + 0.4 * y + 0.2);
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

    template <typename ToolT>
    void configureTool(ToolT& tool, const std::string& interpType)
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

TEST_F(HistoInputOpt2DTest, MatchesReferenceAcrossAllModesAndCorners)
{
    const std::vector<std::string> modes = {"None", "OnlyX", "OnlyY", "Full"};
    const std::vector<std::pair<double, double>> testPoints = {
        {100.0, 1.0},  // Interior
        {210.0, 2.2},  // Second interior cell
        {20.0,  1.2},  // Single-axis lower X edge
        {280.0, 1.5},  // Single-axis upper X edge
        {150.0, 0.2},  // Single-axis lower Y edge
        {150.0, 2.8},  // Single-axis upper Y edge
        {15.0,  0.1},  // Lower-left corner
        {285.0, 2.9},  // Upper-right corner
        {-10.0, 4.0}   // Out-of-range clamping on both axes
    };

    for (const auto& mode : modes)
    {
        JetHelper::HistoInput2D refTool("Ref2D_" + mode);
        JetHelper::HistoInputOpt2D optTool("Opt2D_" + mode);

        configureTool(refTool, mode);
        configureTool(optTool, mode);

        ASSERT_TRUE(refTool.initialize().isSuccess()) << "Mode: " << mode;
        ASSERT_TRUE(optTool.initialize().isSuccess()) << "Mode: " << mode;

        for (const auto& [ptGeV, eta] : testPoints)
        {
            m_jet.setJetP4(xAOD::JetFourMom_t(ptGeV * 1e3, eta, 0.0, 10e3));
            const float refVal = refTool.getValue(m_jet, m_context);
            const float optVal = optTool.getValue(m_jet, m_context);

            EXPECT_NEAR(optVal, refVal, 1e-5)
                << "Mismatch in mode=" << mode << " at (pt=" << ptGeV << ", eta=" << eta << ")";
        }
    }
}

TEST_F(HistoInputOpt2DTest, RejectsInvalidInterpolationTypes)
{
    JetHelper::HistoInputOpt2D toolOnlyZ("Opt2D_InvalidZ");
    configureTool(toolOnlyZ, "OnlyZ");
    EXPECT_TRUE(toolOnlyZ.initialize().isFailure());
}
