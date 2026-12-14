#include "JetToolHelpers/HistoInput1D.h"
#include "JetToolHelpers/HistoInputOpt1D.h"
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
#include <vector>

class HistoInputOpt1DTest : public ::testing::Test
{
protected:
    inline static const std::string s_rootFilePath = "/tmp/test_HistoInputOpt1D.root";
    inline static const std::string s_histName = "h1_opt_test";

    xAOD::Jet m_jet;
    JetHelper::JetContext m_context;

    static void SetUpTestSuite()
    {
        ISvcLocator* svcLoc = nullptr;
        ASSERT_TRUE(Athena_test::initGaudi(svcLoc));

        TFile f(s_rootFilePath.c_str(), "RECREATE");
        TH1D h1(s_histName.c_str(), "Test 1D Histo", 4, 0.0, 400.0);
        h1.SetDirectory(&f);

        for (int ix = 1; ix <= 4; ++ix)
        {
            const double x = h1.GetXaxis()->GetBinCenter(ix);
            h1.SetBinContent(ix, 0.015 * x + 0.5);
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

        ASSERT_TRUE(tool.setProperty("varTool1", "JetHelper::VarTool/VarX").isSuccess());
        ASSERT_TRUE(tool.setProperty("inputfile", s_rootFilePath).isSuccess());
        ASSERT_TRUE(tool.setProperty("histName", s_histName).isSuccess());
        ASSERT_TRUE(tool.setProperty("InterpType", interpType).isSuccess());
    }
};

TEST_F(HistoInputOpt1DTest, MatchesReferenceAcrossAllModesAndBoundaries)
{
    const std::vector<std::string> modes = {"None", "Full", "OnlyX"};
    // Test lower out-of-range, lower half-bin, bin centers, interior points, upper half-bin, upper out-of-range
    const std::vector<double> testPtsGeV = {-20.0, 10.0, 50.0, 125.0, 275.0, 390.0, 500.0};

    for (const auto& mode : modes)
    {
        JetHelper::HistoInput1D refTool("Ref1D_" + mode);
        JetHelper::HistoInputOpt1D optTool("Opt1D_" + mode);

        configureTool(refTool, mode);
        configureTool(optTool, mode);

        ASSERT_TRUE(refTool.initialize().isSuccess()) << "Mode: " << mode;
        ASSERT_TRUE(optTool.initialize().isSuccess()) << "Mode: " << mode;

        for (double ptGeV : testPtsGeV)
        {
            m_jet.setJetP4(xAOD::JetFourMom_t(ptGeV * 1e3, 0.5, 0.0, 10e3));
            const float refVal = refTool.getValue(m_jet, m_context);
            const float optVal = optTool.getValue(m_jet, m_context);

            EXPECT_NEAR(optVal, refVal, 1e-5)
                << "Mismatch in mode=" << mode << " at pt=" << ptGeV << " GeV";
        }
    }
}

TEST_F(HistoInputOpt1DTest, RejectsInvalidInterpolationTypes)
{
    JetHelper::HistoInputOpt1D toolOnlyY("Opt1D_InvalidY");
    configureTool(toolOnlyY, "OnlyY");
    EXPECT_TRUE(toolOnlyY.initialize().isFailure());

    JetHelper::HistoInputOpt1D toolUnknown("Opt1D_Unknown");
    configureTool(toolUnknown, "BadInterp");
    EXPECT_TRUE(toolUnknown.initialize().isFailure());
}
