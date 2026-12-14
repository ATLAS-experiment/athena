#include "JetToolHelpers/HistoInput3D.h"
#include "JetToolHelpers/HistoInputOpt3D.h"
#include "JetToolHelpers/JetContext.h"
#include "xAODJet/Jet.h"

#include "Gaudi/Interfaces/IOptionsSvc.h"
#include "GaudiKernel/ISvcLocator.h"
#include "GaudiKernel/ServiceHandle.h"
#include "TestTools/initGaudi.h"

#include "TDirectory.h"
#include "TFile.h"
#include "TH3D.h"

#include <cstdio>
#include <gtest/gtest.h>
#include <map>
#include <string>
#include <tuple>
#include <vector>

class HistoInputOpt3DTest : public ::testing::Test
{
protected:
    inline static const std::string s_rootFilePath = "/tmp/test_HistoInputOpt3D.root";
    inline static const std::string s_histName = "h3_opt_test";

    xAOD::Jet m_jet;
    JetHelper::JetContext m_context;

    static void SetUpTestSuite()
    {
        ISvcLocator* svcLoc = nullptr;
        ASSERT_TRUE(Athena_test::initGaudi(svcLoc));

        TFile f(s_rootFilePath.c_str(), "RECREATE");
        TH3D h3(s_histName.c_str(), "Test 3D Histo", 3, 0.0, 300.0, 3, 0.0, 3.0, 3, 0.0, 30.0);
        h3.SetDirectory(&f);

        for (int ix = 1; ix <= 3; ++ix)
        {
            const double x = h3.GetXaxis()->GetBinCenter(ix);
            for (int iy = 1; iy <= 3; ++iy)
            {
                const double y = h3.GetYaxis()->GetBinCenter(iy);
                for (int iz = 1; iz <= 3; ++iz)
                {
                    const double z = h3.GetZaxis()->GetBinCenter(iz);
                    h3.SetBinContent(ix, iy, iz, 0.01 * x + 0.5 * y + 0.1 * z);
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

TEST_F(HistoInputOpt3DTest, MatchesReferenceAcrossAllModesAndBoundaries)
{
    const std::vector<std::string> modes = {"None", "OnlyX", "OnlyY", "OnlyZ", "Full"};
    const std::vector<std::tuple<double, double, double>> testPoints = {
        {100.0, 1.0, 10.0},  // Interior
        {210.0, 2.2, 22.0},  // Second interior cell
        {20.0,  1.2, 12.0},  // Single-axis lower X boundary
        {280.0, 1.5, 15.0},  // Single-axis upper X boundary
        {150.0, 0.2, 15.0},  // Single-axis lower Y boundary
        {150.0, 1.5, 28.0},  // Single-axis upper Z boundary
        {-20.0, 4.0, 50.0}   // Out-of-range clamping on all axes
    };

    for (const auto& mode : modes)
    {
        JetHelper::HistoInput3D refTool("Ref3D_" + mode);
        JetHelper::HistoInputOpt3D optTool("Opt3D_" + mode);

        configureTool(refTool, mode);
        configureTool(optTool, mode);

        ASSERT_TRUE(refTool.initialize().isSuccess()) << "Mode: " << mode;
        ASSERT_TRUE(optTool.initialize().isSuccess()) << "Mode: " << mode;

        for (const auto& [ptGeV, eta, mu] : testPoints)
        {
            m_jet.setJetP4(xAOD::JetFourMom_t(ptGeV * 1e3, eta, 0.0, 10e3));
            m_context.setValue("mu", static_cast<float>(mu), true);

            const float refVal = refTool.getValue(m_jet, m_context);
            const float optVal = optTool.getValue(m_jet, m_context);

            EXPECT_NEAR(optVal, refVal, 1e-5)
                << "Mismatch in mode=" << mode
                << " at (pt=" << ptGeV << ", eta=" << eta << ", mu=" << mu << ")";
        }
    }
}

TEST_F(HistoInputOpt3DTest, MultipleInstancesLeaveNothingInGDirectory)
{
    JetHelper::HistoInputOpt3D opt1("Opt3D_Clean1");
    JetHelper::HistoInputOpt3D opt2("Opt3D_Clean2");

    configureTool(opt1, "OnlyX");
    configureTool(opt2, "OnlyX");

    ASSERT_TRUE(opt1.initialize().isSuccess());
    ASSERT_TRUE(opt2.initialize().isSuccess());

    EXPECT_EQ(gDirectory->GetList()->GetSize(), 0);
}
