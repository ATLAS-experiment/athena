// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

#include "JetToolHelpers/RootHelpers.h"

#include "TH3D.h"

#include <gtest/gtest.h>

class Interpolate2DTest :
    public ::testing::Test
{
protected:

    TH3D m_hist{
        "h",
        "",
        2, 0., 2.,
        2, 0., 2.,
        2, 0., 2.
    };

    void SetUp() override
    {
        // z bin = 1

        m_hist.SetBinContent(
            m_hist.GetBin(1,1,1),
            1.);

        m_hist.SetBinContent(
            m_hist.GetBin(2,1,1),
            2.);

        m_hist.SetBinContent(
            m_hist.GetBin(1,2,1),
            3.);

        m_hist.SetBinContent(
            m_hist.GetBin(2,2,1),
            4.);
    }
};


TEST_F(
    Interpolate2DTest,
    ReturnsQ11AtCorner)
{
    EXPECT_DOUBLE_EQ(
        RootHelpers::Interpolate2D(
            &m_hist,
            0.5,
            0.5,
            1,
            2,
            1),
        1.0);
}


TEST_F(
    Interpolate2DTest,
    ReturnsQ22AtCorner)
{
    EXPECT_DOUBLE_EQ(
        RootHelpers::Interpolate2D(
            &m_hist,
            1.5,
            1.5,
            1,
            2,
            1),
        4.0);
}


TEST_F(
    Interpolate2DTest,
    BicubicCenterAverage)
{
    EXPECT_NEAR(
        RootHelpers::Interpolate2D(
            &m_hist,
            1.0,
            1.0,
            1,
            2,
            1),
        2.5,
        1e-12);
}

class InterpolateAxisPermutationTest :
    public ::testing::Test
{
protected:

    TH3D m_hist{
        "h",
        "",
        2, 0., 2.,
        2, 0., 2.,
        2, 0., 2.
    };

    void SetUp() override
    {
        for (int ix = 1; ix <= 2; ++ix)
        {
            for (int iy = 1; iy <= 2; ++iy)
            {
                for (int iz = 1; iz <= 2; ++iz)
                {
                    const double value =
                        100. * ix +
                        10. * iy +
                        iz;

                    m_hist.SetBinContent(
                        ix,
                        iy,
                        iz,
                        value);
                }
            }
        }
    }
};


TEST_F(
    InterpolateAxisPermutationTest,
    AxisPermutations)
{
    // XY slice at Z=1
    EXPECT_NEAR(
        RootHelpers::Interpolate2D(
            &m_hist,
            1.0,
            1.0,
            1,
            2,
            1),
        (111. + 121. + 211. + 221.) / 4.,
        1e-12);

    // YX slice at Z=1
    EXPECT_NEAR(
        RootHelpers::Interpolate2D(
            &m_hist,
            1.0,
            1.0,
            2,
            1,
            1),
        (111. + 121. + 211. + 221.) / 4.,
        1e-12);

    // XZ slice at Y=1
    EXPECT_NEAR(
        RootHelpers::Interpolate2D(
            &m_hist,
            1.0,
            1.0,
            1,
            3,
            1),
        (111. + 112. + 211. + 212.) / 4.,
        1e-12);

    // ZX slice at Y=1
    EXPECT_NEAR(
        RootHelpers::Interpolate2D(
            &m_hist,
            1.0,
            1.0,
            3,
            1,
            1),
        (111. + 112. + 211. + 212.) / 4.,
        1e-12);

    // YZ slice at X=1
    EXPECT_NEAR(
        RootHelpers::Interpolate2D(
            &m_hist,
            1.0,
            1.0,
            2,
            3,
            1),
        (111. + 112. + 121. + 122.) / 4.,
        1e-12);

    // ZY slice at X=1
    EXPECT_NEAR(
        RootHelpers::Interpolate2D(
            &m_hist,
            1.0,
            1.0,
            3,
            2,
            1),
        (111. + 112. + 121. + 122.) / 4.,
        1e-12);
}


class Interpolate3DTest :
    public InterpolateAxisPermutationTest
{
};

TEST_F(
    Interpolate3DTest,
    MatchesRootInsideHistogram)
{
    const double x = 1.2;
    const double y = 1.3;
    const double z = 1.4;

    EXPECT_NEAR(
        RootHelpers::Interpolate(
            &m_hist,
            x,
            y,
            z),
        m_hist.Interpolate(
            x,
            y,
            z),
        1e-12);
}


TEST_F(
    Interpolate3DTest,
    HandlesLowerXEdge)
{
    EXPECT_NEAR(
        RootHelpers::Interpolate(
            &m_hist,
            0.25,
            1.0,
            1.0),
        116.5,
        1e-12);
}

TEST_F(
    Interpolate3DTest,
    HandlesUpperXEdge)
{
    EXPECT_NEAR(
        RootHelpers::Interpolate(
            &m_hist,
            1.75,
            1.0,
            1.0),
        216.5,
        1e-12);
}

TEST_F(
    Interpolate3DTest,
    HandlesLowerYEdge)
{
    EXPECT_NEAR(
        RootHelpers::Interpolate(
            &m_hist,
            1.0,
            0.25,
            1.0),
        161.5,
        1e-12);
}

TEST_F(
    Interpolate3DTest,
    HandlesUpperYEdge)
{
    EXPECT_NEAR(
        RootHelpers::Interpolate(
            &m_hist,
            1.0,
            1.75,
            1.0),
        171.5,
        1e-12);
}

TEST_F(
    Interpolate3DTest,
    HandlesLowerZEdge)
{
    EXPECT_NEAR(
        RootHelpers::Interpolate(
            &m_hist,
            1.0,
            1.0,
            0.25),
        166.0,
        1e-12);
}

TEST_F(
    Interpolate3DTest,
    HandlesUpperZEdge)
{
    EXPECT_NEAR(
        RootHelpers::Interpolate(
            &m_hist,
            1.0,
            1.0,
            1.75),
        167.0,
        1e-12);
}
