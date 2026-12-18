#include "JetToolHelpers/GridInterpolator.h"
#include "JetToolHelpers/RootHelpers.h"

#include "TH3D.h"
#include <gtest/gtest.h>
#include <vector>
#include <chrono>
#include <iostream>
#include <random>

class GridInterpolatorTest : public ::testing::Test
{
protected:
    // Helper to build a ghost-padded 3D grid from a TH3
    static void buildGhostGrid3D(
        const TH3& hist,
        std::vector<double>& xNodes,
        std::vector<double>& yNodes,
        std::vector<double>& zNodes,
        std::vector<std::vector<std::vector<double>>>& values)
    {
        auto buildAxis = [](const TAxis& ax, std::vector<double>& nodes) {
            const int n = ax.GetNbins();
            nodes.resize(n + 2);
            nodes[0] = ax.GetBinLowEdge(1);
            for (int i = 1; i <= n; ++i)
            {
                nodes[i] = ax.GetBinCenter(i);
            }
            nodes[n + 1] = ax.GetBinUpEdge(n);
        };

        buildAxis(*hist.GetXaxis(), xNodes);
        buildAxis(*hist.GetYaxis(), yNodes);
        buildAxis(*hist.GetZaxis(), zNodes);

        const int nx = hist.GetNbinsX();
        const int ny = hist.GetNbinsY();
        const int nz = hist.GetNbinsZ();

        values.assign(
            nx + 2,
            std::vector<std::vector<double>>(
                ny + 2,
                std::vector<double>(nz + 2, 0.0)));

        for (int ix = 0; ix <= nx + 1; ++ix)
        {
            const int bx = std::clamp(ix, 1, nx);
            for (int iy = 0; iy <= ny + 1; ++iy)
            {
                const int by = std::clamp(iy, 1, ny);
                for (int iz = 0; iz <= nz + 1; ++iz)
                {
                    const int bz = std::clamp(iz, 1, nz);
                    values[ix][iy][iz] = hist.GetBinContent(bx, by, bz);
                }
            }
        }
    }
    
};

// ============================================================================
// 1. Elementary Primitives Tests
// ============================================================================

TEST_F(GridInterpolatorTest, ElementaryPrimitives1D2D3D)
{
    // 1D linear: (10, 2.0) to (20, 6.0) at x = 12.5 -> 3.0
    EXPECT_DOUBLE_EQ(GridInterp::interpolate1D(12.5, 10.0, 2.0, 20.0, 6.0), 3.0);

    // Degenerate / near-zero dx returns y1 safely (including negative coordinates)
    EXPECT_DOUBLE_EQ(GridInterp::interpolate1D(-2.5, -2.5, 4.2, -2.5 + 1e-10, 9.9), 4.2);

    // 2D bilinear: f(x, y) = 2*x + 3*y on [0, 10] x [0, 4]
    // Corners (x-to-y): z11=(0,0)->0, z21=(10,0)->20, z12=(0,4)->12, z22=(10,4)->32
    // At (x=2.5, y=1.0): 2*2.5 + 3*1.0 = 8.0
    EXPECT_DOUBLE_EQ(
        GridInterp::interpolate2D(2.5, 1.0, 0.0, 0.0, 10.0, 4.0, 0.0, 20.0, 12.0, 32.0),
        8.0);

    // 3D trilinear: f(x, y, z) = 1*x + 2*y + 3*z on [0, 2] x [0, 2] x [0, 2]
    // Corner order: 111, 211, 121, 112, 221, 212, 122, 222
    const double v111 = 0.0;  // (0,0,0)
    const double v211 = 2.0;  // (2,0,0)
    const double v121 = 4.0;  // (0,2,0)
    const double v112 = 6.0;  // (0,0,2)
    const double v221 = 6.0;  // (2,2,0)
    const double v212 = 8.0;  // (2,0,2)
    const double v122 = 10.0; // (0,2,2)
    const double v222 = 12.0; // (2,2,2)

    // At (x=0.5, y=1.0, z=1.5): 1*0.5 + 2*1.0 + 3*1.5 = 7.0
    EXPECT_DOUBLE_EQ(
        GridInterp::interpolate3D(
            0.5, 1.0, 1.5,
            0.0, 0.0, 0.0,
            2.0, 2.0, 2.0,
            v111, v211, v121, v112, v221, v212, v122, v222),
        7.0);
}

// ============================================================================
// 2. Ghost-Node Grid & Out-of-Domain Tests
// ============================================================================

TEST_F(GridInterpolatorTest, GhostNodesClampBoundariesAndRejectOutOfDomain)
{
    // 2 bins [0, 100, 200] -> centers at 50, 150 -> ghost nodes [0, 50, 150, 200]
    const std::vector<double> xNodes = {0.0, 50.0, 150.0, 200.0};
    const std::vector<double> values = {1.0, 1.0, 3.0, 3.0};

    // Interior interpolation
    EXPECT_DOUBLE_EQ(GridInterp::evalGrid1D(xNodes, values, 100.0), 2.0);

    // Lower ghost region [0, 50] stays clamped to 1.0
    EXPECT_DOUBLE_EQ(GridInterp::evalGrid1D(xNodes, values, 0.0), 1.0);
    EXPECT_DOUBLE_EQ(GridInterp::evalGrid1D(xNodes, values, 25.0), 1.0);

    // Upper ghost region [150, 200] stays clamped to 3.0
    EXPECT_DOUBLE_EQ(GridInterp::evalGrid1D(xNodes, values, 175.0), 3.0);
    EXPECT_DOUBLE_EQ(GridInterp::evalGrid1D(xNodes, values, 200.0), 3.0);

    // Strictly outside domain -> interrupts and returns 0.0
    EXPECT_DOUBLE_EQ(GridInterp::evalGrid1D(xNodes, values, -0.01), 0.0);
    EXPECT_DOUBLE_EQ(GridInterp::evalGrid1D(xNodes, values, 200.01), 0.0);
}

// ============================================================================
// 3. Direct Comparison Against RootHelpers::Interpolate on TH3D
// ============================================================================

TEST_F(GridInterpolatorTest, MatchesRootHelpersInterpolateAcrossInteriorAndEdges)
{
    // Build a 3x3x3 TH3D: X in [0, 300] (centers 50, 150, 250),
    //                     Y in [0, 3]   (centers 0.5, 1.5, 2.5),
    //                     Z in [0, 30]  (centers 5, 15, 25)
    TH3D hist("h3_comp", "Comparison Histo", 3, 0.0, 300.0, 3, 0.0, 3.0, 3, 0.0, 30.0);
    hist.SetDirectory(nullptr);

    for (int ix = 1; ix <= 3; ++ix)
    {
        const double x = hist.GetXaxis()->GetBinCenter(ix);
        for (int iy = 1; iy <= 3; ++iy)
        {
            const double y = hist.GetYaxis()->GetBinCenter(iy);
            for (int iz = 1; iz <= 3; ++iz)
            {
                const double z = hist.GetZaxis()->GetBinCenter(iz);
                // Smooth trilinear field
                hist.SetBinContent(ix, iy, iz, 0.01 * x + 0.5 * y + 0.1 * z);
            }
        }
    }

    std::vector<double> xNodes, yNodes, zNodes;
    std::vector<std::vector<std::vector<double>>> values;
    buildGhostGrid3D(hist, xNodes, yNodes, zNodes, values);

    struct QueryPoint {
        double x;
        double y;
        double z;
        const char* label;
    };

    const std::vector<QueryPoint> testPoints = {
        {100.0, 1.0,  10.0, "Pure interior point"},
        {200.0, 2.0,  20.0, "Second interior cell"},
        {20.0,  1.0,  10.0, "Single-axis lower boundary (X < center 1)"},
        {280.0, 1.5,  15.0, "Single-axis upper boundary (X > center 3)"},
        {150.0, 0.2,  15.0, "Single-axis lower boundary (Y < center 1)"},
        {150.0, 1.5,  28.0, "Single-axis upper boundary (Z > center 3)"},
        {20.0,  2.8,  15.0, "Two-axis boundary edge (X low, Y high)"},
        {20.0,  0.2,  2.0,  "Three-axis lower corner"},
        {280.0, 2.8,  28.0, "Three-axis upper corner"}
    };

    for (const auto& pt : testPoints)
    {
        const double gridVal = GridInterp::evalGrid3D(xNodes, yNodes, zNodes, values, pt.x, pt.y, pt.z);
        const double rootHelperVal = RootHelpers::Interpolate(&hist, pt.x, pt.y, pt.z);

        EXPECT_NEAR(gridVal, rootHelperVal, 1e-6)
            << "Mismatch at " << pt.label
            << " (" << pt.x << ", " << pt.y << ", " << pt.z << ")";
    }

    // Also verify out-of-domain behavior matches RootHelpers (both return 0.0)
    EXPECT_DOUBLE_EQ(GridInterp::evalGrid3D(xNodes, yNodes, zNodes, values, -10.0, 1.5, 15.0), 0.0);
    EXPECT_DOUBLE_EQ(RootHelpers::Interpolate(&hist, -10.0, 1.5, 15.0), 0.0);
}

TEST_F(GridInterpolatorTest, Benchmark10MPointsZeroAlloc)
{
    constexpr int nBinsX = 50;
    constexpr int nBinsY = 25;
    constexpr int nBinsZ = 20;
    constexpr std::size_t nQueries = 10'000'000;

    TH3D hist(
        "h3_bench", "Benchmark 3D Histo",
        nBinsX, 15.0, 3000.0,
        nBinsY, 0.0, 4.5,
        nBinsZ, 0.0, 100.0);
    hist.SetDirectory(nullptr);

    for (int ix = 1; ix <= nBinsX; ++ix)
    {
        const double x = hist.GetXaxis()->GetBinCenter(ix);
        for (int iy = 1; iy <= nBinsY; ++iy)
        {
            const double y = hist.GetYaxis()->GetBinCenter(iy);
            for (int iz = 1; iz <= nBinsZ; ++iz)
            {
                const double z = hist.GetZaxis()->GetBinCenter(iz);
                hist.SetBinContent(ix, iy, iz, 0.0001 * x + 0.02 * y + 0.001 * z);
            }
        }
    }

    std::vector<double> xNodes, yNodes, zNodes;
    std::vector<std::vector<std::vector<double>>> values;
    buildGhostGrid3D(hist, xNodes, yNodes, zNodes, values);

    // Deterministic, zero-allocation coordinate generators (1 integer mul/add per axis)
    constexpr double invScale = 1.0 / 4294967296.0; // 2^-32
    auto nextCoords = [&](std::uint64_t& state, double& x, double& y, double& z) {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        x = 15.0 + ((state >> 32) * invScale) * (3000.0 - 15.0);
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        y = ((state >> 32) * invScale) * 4.5;
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        z = ((state >> 32) * invScale) * 100.0;
    };

    // Warm-up
    volatile double sink = 0.0;
    std::uint64_t state = 123456789ULL;
    for (std::size_t i = 0; i < 10'000; ++i)
    {
        double x, y, z;
        nextCoords(state, x, y, z);
        sink += GridInterp::evalGrid3D(xNodes, yNodes, zNodes, values, x, y, z);
        sink += RootHelpers::Interpolate(&hist, x, y, z);
    }

    // 1. Time GridInterp::evalGrid3D
    double sumGrid = 0.0;
    state = 123456789ULL;
    const auto t0Grid = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < nQueries; ++i)
    {
        double x, y, z;
        nextCoords(state, x, y, z);
        sumGrid += GridInterp::evalGrid3D(xNodes, yNodes, zNodes, values, x, y, z);
    }
    const auto t1Grid = std::chrono::steady_clock::now();

    // 2. Time RootHelpers::Interpolate
    double sumRoot = 0.0;
    state = 123456789ULL;
    const auto t0Root = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < nQueries; ++i)
    {
        double x, y, z;
        nextCoords(state, x, y, z);
        sumRoot += RootHelpers::Interpolate(&hist, x, y, z);
    }
    const auto t1Root = std::chrono::steady_clock::now();

    sink += sumGrid + sumRoot;

    const double msGrid = std::chrono::duration<double, std::milli>(t1Grid - t0Grid).count();
    const double msRoot = std::chrono::duration<double, std::milli>(t1Root - t0Root).count();

    std::cout << "[BENCHMARK 100M 3D Interpolations (Zero-Alloc)]\n"
              << "  GridInterp::evalGrid3D   : " << msGrid << " ms (" << (msGrid * 1e6 / nQueries) << " ns/call)\n"
              << "  RootHelpers::Interpolate : " << msRoot << " ms (" << (msRoot * 1e6 / nQueries) << " ns/call)\n"
              << "  Speedup                  : " << (msRoot / msGrid) << "x\n";

    EXPECT_NEAR(sumGrid, sumRoot, 1e-2);
#ifndef DEBUGBUILD
    EXPECT_LT(msGrid, msRoot);
#endif
}

