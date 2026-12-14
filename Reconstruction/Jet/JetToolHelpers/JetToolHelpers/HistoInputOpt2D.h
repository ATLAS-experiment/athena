/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef JETTOOLHELPERS_HISTOINPUTOPT2D_H
#define JETTOOLHELPERS_HISTOINPUTOPT2D_H

#include "AsgTools/ToolHandle.h"
#include "JetAnalysisInterfaces/IVarTool.h"
#include "JetToolHelpers/HistoInputOptBase.h"

#include <vector>

namespace JetHelper {

/**
 * @class HistoInputOpt2D
 * @brief Memory-optimized 2D histogram reader evaluating @c GridInterp::evalGrid2D
 *        over pre-extracted 2D arrays across @c Full, @c None, @c OnlyX, and @c OnlyY modes.
 */
class HistoInputOpt2D : public HistoInputOptBase
{
    ASG_TOOL_CLASS(HistoInputOpt2D, IVarTool)

public:
    HistoInputOpt2D(const std::string& name);

    virtual StatusCode initialize() override;

    virtual float getValue(const xAOD::Jet& jet, const JetContext& event) const override;
    using IVarTool::getValue;

private:
    ToolHandle<IVarTool> m_varTool1{this, "varTool1", "VarTool", "InputVariable 1 instance"};
    ToolHandle<IVarTool> m_varTool2{this, "varTool2", "VarTool", "InputVariable 2 instance"};

    std::vector<double> m_xNodes;
    std::vector<double> m_yNodes;
    std::vector<std::vector<double>> m_values;
};

} // namespace JetHelper

#endif // JETTOOLHELPERS_HISTOINPUTOPT2D_H
