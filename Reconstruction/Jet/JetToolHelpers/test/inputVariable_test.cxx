// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

#include "JetToolHelpers/InputVariable.h"

#include "xAODJet/Jet.h"

#include <gtest/gtest.h>

class InputVariableTest :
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


struct InputVariableTestCase
{
    std::string variableName;

    std::function<double(const xAOD::Jet&)> expected;
};

class InputVariableParameterizedTest :
    public InputVariableTest,
    public ::testing::WithParamInterface<
        InputVariableTestCase>
{
};


TEST_F(
    InputVariableTest,
    ReadsJetEnergy)
{
    auto variable =
        JetHelper::InputVariable::createVariable(
            "e",
            "float",
            true,
            1.0);

    ASSERT_NE(
        variable,
        nullptr);

    EXPECT_NEAR(
        variable->getValue(
            m_jet,
            m_context),
        m_jet.e(),
        1e-6 * m_jet.e());
}

TEST_F(
    InputVariableTest,
    ScaleIsAppliedOnlyToEnergyAndMassLikeVariables)
{
    constexpr double scale = 2.0;

    auto eVar =
        JetHelper::InputVariable::createVariable(
            "e",
            "float",
            true,
            scale);

    auto etaVar =
        JetHelper::InputVariable::createVariable(
            "abseta",
            "float",
            true,
            scale);

    ASSERT_NE(
        eVar,
        nullptr);

    ASSERT_NE(
        etaVar,
        nullptr);

    EXPECT_NEAR(
        eVar->getValue(
            m_jet,
            m_context),
        scale * m_jet.e(),
        1e-6 * scale * m_jet.e());

    EXPECT_NEAR(
        etaVar->getValue(
            m_jet,
            m_context),
        std::abs(
            m_jet.eta()),
        1e-6 * std::abs(
            m_jet.eta()));
}



TEST_P(
    InputVariableParameterizedTest,
    ReadsVariable)
{
    const auto& tc =
        GetParam();

    auto variable =
        JetHelper::InputVariable::createVariable(
            tc.variableName,
            "float",
            true,
            1.0);

    ASSERT_NE(
        variable,
        nullptr);

    const double expected =
        tc.expected(m_jet);

    EXPECT_NEAR(
        variable->getValue(
            m_jet,
            m_context),
        expected,
        1e-6 * std::abs(expected));
}


INSTANTIATE_TEST_SUITE_P(
    JetVariables,
    InputVariableParameterizedTest,
    ::testing::Values(

        InputVariableTestCase{
            "e",
            [](const xAOD::Jet& jet)
            {
                return jet.e();
            }
        },

        InputVariableTestCase{
            "eta",
            [](const xAOD::Jet& jet)
            {
                return jet.eta();
            }
        },

        InputVariableTestCase{
            "m",
            [](const xAOD::Jet& jet)
            {
                return jet.m();
            }
        },

        InputVariableTestCase{
            "log_m_cap40",
            [](const xAOD::Jet& jet)
            {
                if (jet.m() > 40.0) {
                    return std::log(jet.m());
                } else {
                    return std::log(40.0);
                }
            }
        },

        InputVariableTestCase{
            "D2_forML",
            [](const xAOD::Jet&)
            {
                return 2.5;
            }
        }
    ));


struct ScaleTestCase
{
    std::string variableName;

    std::function<double(
        const xAOD::Jet&)> nominalValue;

    std::function<double(
        const xAOD::Jet&,
        double)> expectedScaledValue;
};



class InputVariableScaleTest :
    public InputVariableTest,
    public ::testing::WithParamInterface<
        ScaleTestCase>
{
};

TEST_P(
    InputVariableScaleTest,
    ScalePolicy)
{
    constexpr double scale = 2.0;

    const auto& tc =
        GetParam();

    auto variable =
        JetHelper::InputVariable::createVariable(
            tc.variableName,
            "float",
            true,
            scale);

    ASSERT_NE(
        variable,
        nullptr);

    const double expected =
        tc.expectedScaledValue(
            m_jet,
            scale);

    EXPECT_NEAR(
        variable->getValue(
            m_jet,
            m_context),
        expected,
        1e-6 *
        std::abs(expected));
}

INSTANTIATE_TEST_SUITE_P(
    ScalePolicy,
    InputVariableScaleTest,
    ::testing::Values(

        ScaleTestCase{
            "e",
            [](const xAOD::Jet& jet)
            {
                return jet.e();
            },
            [](const xAOD::Jet& jet, double scale)
            {
                return scale * jet.e();
            }
        },

        ScaleTestCase{
            "et",
            [](const xAOD::Jet& jet)
            {
                return jet.p4().Et();
            },
            [](const xAOD::Jet& jet, double scale)
            {
                return scale * jet.p4().Et();
            }
        },

        ScaleTestCase{
            "m",
            [](const xAOD::Jet& jet)
            {
                return jet.m();
            },
            [](const xAOD::Jet& jet, double scale)
            {
                return scale * jet.m();
            }
        },

        ScaleTestCase{
            "abseta",
            [](const xAOD::Jet& jet)
            {
                return std::abs(
                    jet.eta());
            },
            [](const xAOD::Jet& jet, double)
            {
                return std::abs(
                    jet.eta());
            }
        },

        ScaleTestCase{
            "rapidity",
            [](const xAOD::Jet& jet)
            {
                return jet.rapidity();
            },
            [](const xAOD::Jet& jet, double)
            {
                return jet.rapidity();
            }
        },

        ScaleTestCase{
            "log_m",

            [](const xAOD::Jet& jet)
            {
                return std::log(
                    jet.m());
            },

            [](const xAOD::Jet& jet,
            double scale)
            {
                return std::log(
                    scale *
                    jet.m());
            }
        }
    ));