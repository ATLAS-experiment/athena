/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "JetToolHelpers/HistoInputOpt2D.h"
#include "JetToolHelpers/GridInterpolator.h"

#include <algorithm>

namespace JetHelper {

HistoInputOpt2D::HistoInputOpt2D(const std::string& name)
    : HistoInputOptBase{name}
{
}

StatusCode HistoInputOpt2D::initialize()
{
    ATH_CHECK(m_varTool1.retrieve());
    ATH_CHECK(m_varTool2.retrieve());
    if (m_varTool1.empty() || m_varTool2.empty())
    {
        ATH_MSG_ERROR("Failed to retrieve input variable tool(s)");
        return StatusCode::FAILURE;
    }

    std::unique_ptr<TH1> hist = loadHistogram();
    if (!hist)
    {
        return StatusCode::FAILURE;
    }

    if (hist->GetDimension() != 2)
    {
        ATH_MSG_ERROR("Expected 2D histogram, got dimension " << hist->GetDimension());
        return StatusCode::FAILURE;
    }

    if (m_interpStr == "Full")
        m_interpNum = InterpType::Full;
    else if (m_interpStr == "None")
        m_interpNum = InterpType::None;
    else if (m_interpStr == "OnlyX")
        m_interpNum = InterpType::OnlyX;
    else if (m_interpStr == "OnlyY")
        m_interpNum = InterpType::OnlyY;
    else
    {
        ATH_MSG_FATAL("Unsupported interpolation type for 2D: " << m_interpStr);
        return StatusCode::FAILURE;
    }

    const bool interpX = (m_interpNum == InterpType::Full || m_interpNum == InterpType::OnlyX);
    const bool interpY = (m_interpNum == InterpType::Full || m_interpNum == InterpType::OnlyY);

    std::vector<int> xBinMap, yBinMap;
    buildAxisMapping(*hist->GetXaxis(), interpX, m_xNodes, xBinMap);
    buildAxisMapping(*hist->GetYaxis(), interpY, m_yNodes, yBinMap);

    m_values.assign(m_xNodes.size(), std::vector<double>(m_yNodes.size(), 0.0));
    for (std::size_t ix = 0; ix < m_xNodes.size(); ++ix)
    {
        for (std::size_t iy = 0; iy < m_yNodes.size(); ++iy)
        {
            m_values[ix][iy] = hist->GetBinContent(xBinMap[ix], yBinMap[iy]);
        }
    }

    return StatusCode::SUCCESS;
}

float HistoInputOpt2D::getValue(const xAOD::Jet& jet, const JetContext& event) const
{
    const double varValue1 = std::clamp<double>(
        m_varTool1->getValue(jet, event), m_xNodes.front(), m_xNodes.back());
    const double varValue2 = std::clamp<double>(
        m_varTool2->getValue(jet, event), m_yNodes.front(), m_yNodes.back());

    return static_cast<float>(GridInterp::evalGrid2D(m_xNodes, m_yNodes, m_values, varValue1, varValue2));
}

} // namespace JetHelper
