/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef JETTOOLHELPERS_GRIDINTERPOLATOR_H
#define JETTOOLHELPERS_GRIDINTERPOLATOR_H

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace GridInterp {

// ============================================================================
// 1. Elementary Cell Primitives (inline double precision, minimal divisions)
// ============================================================================

/// Computes normalized interpolation weight t in [0, 1] with relative zero-width protection
inline double computeWeight(double v, double lo, double hi)
{
    const double d = hi - lo;
    const double maxScale = std::max(std::abs(lo), std::abs(hi));
    if (std::abs(d) <= maxScale * 1.e-6)
    {
        return 0.0;
    }
    return (v - lo) / d;
}

/// 1D linear interpolation between (x1, y1) and (x2, y2)
inline double interpolate1D(
    double x,
    double x1,
    double y1,
    double x2,
    double y2)
{
    const double tx = computeWeight(x, x1, x2);
    return y1 + tx * (y2 - y1);
}

/// 2D bilinear interpolation on rectangle [x1, x2] x [y1, y2] (2 divisions total)
/// Corner values ordered from x to y: z11=(x1,y1), z21=(x2,y1), z12=(x1,y2), z22=(x2,y2)
inline double interpolate2D(
    double x,
    double y,
    double x1,
    double y1,
    double x2,
    double y2,
    double z11,
    double z21,
    double z12,
    double z22)
{
    const double tx = computeWeight(x, x1, x2);
    const double ty = computeWeight(y, y1, y2);

    const double r1 = z11 + tx * (z21 - z11);
    const double r2 = z12 + tx * (z22 - z12);

    return r1 + ty * (r2 - r1);
}

/// 3D trilinear interpolation on box [x1, x2] x [y1, y2] x [z1, z2] (3 divisions total)
/// Corner values ordered from x to z: v111, v211, v121, v112, v221, v212, v122, v222
inline double interpolate3D(
    double x,
    double y,
    double z,
    double x1,
    double y1,
    double z1,
    double x2,
    double y2,
    double z2,
    double v111,
    double v211,
    double v121,
    double v112,
    double v221,
    double v212,
    double v122,
    double v222)
{
    const double tx = computeWeight(x, x1, x2);
    const double ty = computeWeight(y, y1, y2);
    const double tz = computeWeight(z, z1, z2);

    const double c00 = v111 + tx * (v211 - v111);
    const double c10 = v121 + tx * (v221 - v121);
    const double c01 = v112 + tx * (v212 - v112);
    const double c11 = v122 + tx * (v222 - v122);

    const double c0 = c00 + ty * (c10 - c00);
    const double c1 = c01 + ty * (c11 - c01);

    return c0 + tz * (c1 - c0);
}

// ============================================================================
// 2. Domain-Checked Axis Index Lookup Helper
// ============================================================================

/**
 * @brief Returns lower cell index i in [0, nodes.size() - 2], or std::nullopt if outside [front, back].
 * @throws std::invalid_argument if @p nodes contains fewer than 2 points.
 */
inline std::optional<std::size_t> findLowerIndex(
    std::span<const double> nodes,
    double val)
{
    if (nodes.size() < 2)
    {
        throw std::invalid_argument(
            "GridInterp::findLowerIndex: nodes must contain at least 2 points (got "
            + std::to_string(nodes.size()) + ")");
    }
    if (val < nodes.front() || val > nodes.back())
    {
        std::cerr << "ERROR: Cannot interpolate outside grid domain ("
                  << val << " vs [" << nodes.front() << ", " << nodes.back() << "])\n";
        return std::nullopt;
    }

    auto it = std::upper_bound(nodes.begin() + 1, nodes.end() - 1, val);
    return static_cast<std::size_t>(std::distance(nodes.begin(), it)) - 1;
}

// ============================================================================
// 3. Nested Array Grid Evaluators (1D, 2D, 3D)
// ============================================================================

/**
 * @brief 1D grid evaluation: values[ix].
 * @throws std::invalid_argument if @p values size does not match @p xNodes size.
 */
inline double evalGrid1D(
    std::span<const double> xNodes,
    const std::vector<double>& values,
    double x)
{
    if (xNodes.size() != values.size())
    {
        throw std::invalid_argument(
            "GridInterp::evalGrid1D: xNodes size (" + std::to_string(xNodes.size())
            + ") != values size (" + std::to_string(values.size()) + ")");
    }
    const auto ix = findLowerIndex(xNodes, x);
    if (!ix)
    {
        return 0.0;
    }

    return interpolate1D(
        x,
        xNodes[*ix], values[*ix],
        xNodes[*ix + 1], values[*ix + 1]);
}

/**
 * @brief 2D grid evaluation: values[ix][iy].
 * @throws std::invalid_argument if @p values outer dimension does not match @p xNodes size.
 */
inline double evalGrid2D(
    std::span<const double> xNodes,
    std::span<const double> yNodes,
    const std::vector<std::vector<double>>& values,
    double x,
    double y)
{
    if (values.size() != xNodes.size())
    {
        throw std::invalid_argument(
            "GridInterp::evalGrid2D: values outer size (" + std::to_string(values.size())
            + ") != xNodes size (" + std::to_string(xNodes.size()) + ")");
    }
    const auto ix = findLowerIndex(xNodes, x);
    const auto iy = findLowerIndex(yNodes, y);
    if (!ix || !iy)
    {
        return 0.0;
    }

    return interpolate2D(
        x, y,
        xNodes[*ix], yNodes[*iy],
        xNodes[*ix + 1], yNodes[*iy + 1],
        values[*ix][*iy],          // z11
        values[*ix + 1][*iy],      // z21
        values[*ix][*iy + 1],      // z12
        values[*ix + 1][*iy + 1]); // z22
}

/**
 * @brief 3D grid evaluation: values[ix][iy][iz].
 * @throws std::invalid_argument if @p values outer dimension does not match @p xNodes size.
 */
inline double evalGrid3D(
    std::span<const double> xNodes,
    std::span<const double> yNodes,
    std::span<const double> zNodes,
    const std::vector<std::vector<std::vector<double>>>& values,
    double x,
    double y,
    double z)
{
    if (values.size() != xNodes.size())
    {
        throw std::invalid_argument(
            "GridInterp::evalGrid3D: values outer size (" + std::to_string(values.size())
            + ") != xNodes size (" + std::to_string(xNodes.size()) + ")");
    }
    const auto ix = findLowerIndex(xNodes, x);
    const auto iy = findLowerIndex(yNodes, y);
    const auto iz = findLowerIndex(zNodes, z);
    if (!ix || !iy || !iz)
    {
        return 0.0;
    }

    return interpolate3D(
        x, y, z,
        xNodes[*ix], yNodes[*iy], zNodes[*iz],
        xNodes[*ix + 1], yNodes[*iy + 1], zNodes[*iz + 1],
        values[*ix][*iy][*iz],              // v111
        values[*ix + 1][*iy][*iz],          // v211
        values[*ix][*iy + 1][*iz],          // v121
        values[*ix][*iy][*iz + 1],          // v112
        values[*ix + 1][*iy + 1][*iz],      // v221
        values[*ix + 1][*iy][*iz + 1],      // v212
        values[*ix][*iy + 1][*iz + 1],      // v122
        values[*ix + 1][*iy + 1][*iz + 1]); // v222
}

} // namespace GridInterp

#endif // JETTOOLHELPERS_GRIDINTERPOLATOR_H
