/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "JetToolHelpers/HistoInputOpt1D.h"
#include "JetToolHelpers/GridInterpolator.h"

#include <algorithm>

namespace JetHelper {

HistoInputOpt1D::HistoInputOpt1D(const std::string& name)
    : HistoInputOptBase{name}
{
}

StatusCode HistoInputOpt1D::initialize()
{
    ATH_CHECK(m_varTool1.retrieve());
    if (m_varTool1.empty())
    {
        ATH_MSG_ERROR("Failed to retrieve varTool1");
        return StatusCode::FAILURE;
    }

    std::unique_ptr<TH1> hist = loadHistogram();
    if (!hist)
    {
        return StatusCode::FAILURE;
    }

    if (hist->GetDimension() != 1)
    {
        ATH_MSG_ERROR("Expected 1D histogram, got dimension " << hist->GetDimension());
        return StatusCode::FAILURE;
    }

    if (m_interpStr == "Full" || m_interpStr == "OnlyX")
        m_interpNum = InterpType::Full;
    else if (m_interpStr == "None")
        m_interpNum = InterpType::None;
    else
    {
        ATH_MSG_FATAL("Unsupported interpolation type for 1D: " << m_interpStr);
        return StatusCode::FAILURE;
    }

    std::vector<int> xBinMap;
    buildAxisMapping(*hist->GetXaxis(), m_interpNum == InterpType::Full, m_xNodes, xBinMap);

    m_values.resize(m_xNodes.size());
    for (std::size_t ix = 0; ix < m_xNodes.size(); ++ix)
    {
        m_values[ix] = hist->GetBinContent(xBinMap[ix]);
    }

    return StatusCode::SUCCESS;
}

float HistoInputOpt1D::getValue(const xAOD::Jet& jet, const JetContext& event) const
{
    const double varValue1 = std::clamp<double>(
        m_varTool1->getValue(jet, event), m_xNodes.front(), m_xNodes.back());

    return static_cast<float>(GridInterp::evalGrid1D(m_xNodes, m_values, varValue1));
}

} // namespace JetHelper
