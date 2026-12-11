// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

#include "JetToolHelpers/FuncInput1D.h"
#include "xAODJet/Jet.h"

#include "Gaudi/Interfaces/IOptionsSvc.h"
#include "GaudiKernel/ISvcLocator.h"
#include "GaudiKernel/ServiceHandle.h"
#include "TestTools/initGaudi.h"

#include <gtest/gtest.h>
#include <map>
#include <string>

class FuncInput1DTest :
    public ::testing::Test
{
protected:

    xAOD::Jet m_jet;
    JetHelper::JetContext m_context;

    static void SetUpTestSuite()
    {
        ISvcLocator* svcLoc = nullptr;
        ASSERT_TRUE(Athena_test::initGaudi(svcLoc));
    }

    void SetUp() override
    {
        m_jet.makePrivateStore();

        m_jet.setJetP4(
            xAOD::JetFourMom_t(
                100e3,
                0.5,
                0.0,
                120e3));
    }


    void attachVarTool(
        JetHelper::FuncInput1D& tool,
        const std::string& propertyName,
        const std::string& subToolName,
        const std::map<std::string, std::string>& props)
    {
        const std::string subToolPath = tool.name() + "." + subToolName;

        ServiceHandle<Gaudi::Interfaces::IOptionsSvc> opts(
            "JobOptionsSvc",
            subToolPath);
        ASSERT_TRUE(opts.retrieve().isSuccess());

        for (const auto& [key, value] : props)
        {
            opts->set(subToolPath + "." + key, value);
        }

        ASSERT_TRUE(
            tool.setProperty(
                propertyName,
                "JetHelper::VarTool/" + subToolName)
            .isSuccess());
    }

    void attachDefaultPtTool(JetHelper::FuncInput1D& tool)
    {
        attachVarTool(
            tool,
            "varTool1",
            "PtTool",
            {
                {"Name",     "'pt'"},
                {"Type",     "'float'"},
                {"Scale",    "0.001"},
                {"isJetVar", "True"}
            });
    }
};



TEST_F(
    FuncInput1DTest,
    ConstantFormula)
{

    JetHelper::FuncInput1D tool("ConstantFormula");

    attachDefaultPtTool(tool);

    ASSERT_TRUE(
        tool.setProperty(
            "Formula",
            std::string("1.5"))
        .isSuccess());

    ASSERT_TRUE(
        tool.setProperty(
            "Parameters",
            std::vector<double>{})
        .isSuccess());

    ASSERT_TRUE(
        tool.setProperty(
            "XMin",
            0.0)
        .isSuccess());

    ASSERT_TRUE(
        tool.setProperty(
            "XMax",
            1000.0)
        .isSuccess());

    ASSERT_TRUE(
        tool.initialize()
        .isSuccess());

    EXPECT_NEAR(
        tool.getValue(
            m_jet,
            m_context),
        1.5,
        1e-12);
}


TEST_F(
    FuncInput1DTest,
    LinearFormula)
{
    JetHelper::FuncInput1D tool("LinearFormula");

    attachDefaultPtTool(tool);

    ASSERT_TRUE(
        tool.setProperty("Formula", std::string("100. + 2.0*x")).isSuccess());

    ASSERT_TRUE(
        tool.setProperty("Parameters", std::vector<double>{}).isSuccess());

    ASSERT_TRUE(
        tool.setProperty("XMin", 0.0).isSuccess());

    ASSERT_TRUE(
        tool.setProperty("XMax", 1000.0).isSuccess());

    ASSERT_TRUE(
        tool.initialize().isSuccess());

    EXPECT_NEAR(
        tool.getValue(m_jet, m_context),
        100.0 + 2.0 * m_jet.pt() * 1e-3,
        1e-5);
}

