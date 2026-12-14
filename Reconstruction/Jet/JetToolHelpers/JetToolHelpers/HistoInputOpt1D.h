/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef JETTOOLHELPERS_HISTOINPUTOPT1D_H
#define JETTOOLHELPERS_HISTOINPUTOPT1D_H

#include "AsgTools/ToolHandle.h"
#include "JetAnalysisInterfaces/IVarTool.h"
#include "JetToolHelpers/HistoInputOptBase.h"

#include <vector>

namespace JetHelper {

/**
 * @class HistoInputOpt1D
 * @brief Memory-optimized 1D histogram reader evaluating @c GridInterp::evalGrid1D
 *        over pre-extracted arrays with zero runtime @c TH1 footprint.
 */
class HistoInputOpt1D : public HistoInputOptBase
{
    ASG_TOOL_CLASS(HistoInputOpt1D, IVarTool)

public:
    HistoInputOpt1D(const std::string& name);

    virtual StatusCode initialize() override;

    virtual float getValue(const xAOD::Jet& jet, const JetContext& event) const override;
    using IVarTool::getValue;

private:
    ToolHandle<IVarTool> m_varTool1{this, "varTool1", "VarTool", "InputVariable 1 instance"};

    std::vector<double> m_xNodes;
    std::vector<double> m_values;
};

} // namespace JetHelper

#endif // JETTOOLHELPERS_HISTOINPUTOPT1D_H
