// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

#include "JetToolHelpers/VarTool.h"

#include "xAODJet/Jet.h"
#include "xAODJet/JetContainer.h"

#include <gtest/gtest.h>

class VarToolTest :
    public ::testing::Test
{
protected:

    xAOD::Jet m_jet;

    JetHelper::JetContext m_context;

    void SetUp() override
    {
        m_jet.makePrivateStore();

        m_jet.setJetP4(
            xAOD::JetFourMom_t(
                100e3,
                0.5,
                0.0,
                120e3));

        static const SG::AuxElement::Decorator<float>
            decD2("D2");

        decD2(m_jet) = 2.5f;
    }
};


TEST_F(
    VarToolTest,
    InitializeForJetVariable)
{
    JetHelper::VarTool tool(
        "PtTool");

    ASSERT_TRUE(
        tool.setProperty(
            "Name",
            std::string("pt")).isSuccess());

    ASSERT_TRUE(
        tool.setProperty(
            "Type",
            std::string("float")).isSuccess());

    ASSERT_TRUE(
        tool.setProperty(
            "isJetVar",
            true).isSuccess());

    EXPECT_TRUE(
        tool.initialize().isSuccess());
}

TEST_F(
    VarToolTest,
    ReadsJetPt)
{
    JetHelper::VarTool tool(
        "PtTool");

    ASSERT_TRUE(
        tool.setProperty(
            "Name",
            std::string("pt")).isSuccess());

    ASSERT_TRUE(
        tool.setProperty(
            "Type",
            std::string("float")).isSuccess());

    ASSERT_TRUE(
        tool.setProperty(
            "Scale",
            1.e-3f).isSuccess());

    ASSERT_TRUE(
        tool.setProperty(
            "isJetVar",
            true).isSuccess());

    ASSERT_TRUE(
        tool.initialize().isSuccess());

    EXPECT_NEAR(
        tool.getValue(
            m_jet,
            m_context),
        m_jet.pt() * 1e-3,
        1e-6 * m_jet.pt() * 1e-3);
}


TEST_F(
    VarToolTest,
    InitializeForContextVariable)
{
    JetHelper::VarTool tool(
        "MuTool");

    ASSERT_TRUE(
        tool.setProperty(
            "Name",
            std::string("mu")).isSuccess());

    ASSERT_TRUE(
        tool.setProperty(
            "Type",
            std::string("float")).isSuccess());

    ASSERT_TRUE(
        tool.setProperty(
            "isJetVar",
            false).isSuccess());

    EXPECT_TRUE(
        tool.initialize().isSuccess());
}


TEST_F(
    VarToolTest,
    InitializeFailsForUnsupportedType)
{
    JetHelper::VarTool tool(
        "UnknownTool");

    ASSERT_TRUE(
        tool.setProperty(
            "Name",
            std::string("DefinitelyDoesNotExist"))
        .isSuccess());

    ASSERT_TRUE(
        tool.setProperty(
            "Type",
            std::string("double"))
        .isSuccess());

    ASSERT_TRUE(
        tool.setProperty(
            "isJetVar",
            true)
        .isSuccess());

    EXPECT_TRUE(
        tool.initialize().isFailure());
}

TEST_F(
    VarToolTest,
    InitializeSucceedsForGenericFloatAttribute)
{
    JetHelper::VarTool tool(
        "GenericAttributeTool");

    ASSERT_TRUE(
        tool.setProperty(
            "Name",
            std::string("DefinitelyDoesNotExist"))
        .isSuccess());

    ASSERT_TRUE(
        tool.setProperty(
            "Type",
            std::string("float"))
        .isSuccess());

    ASSERT_TRUE(
        tool.setProperty(
            "isJetVar",
            true)
        .isSuccess());

    EXPECT_TRUE(
        tool.initialize().isSuccess());
}

