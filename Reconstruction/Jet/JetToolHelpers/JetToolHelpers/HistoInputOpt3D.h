/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef JETTOOLHELPERS_HISTOINPUTOPT3D_H
#define JETTOOLHELPERS_HISTOINPUTOPT3D_H

#include "AsgTools/ToolHandle.h"
#include "JetAnalysisInterfaces/IVarTool.h"
#include "JetToolHelpers/HistoInputOptBase.h"

#include <vector>

namespace JetHelper {

/**
 * @class HistoInputOpt3D
 * @brief Memory-optimized 3D histogram reader evaluating @c GridInterp::evalGrid3D
 *        over pre-extracted 3D arrays across @c Full, @c None, @c OnlyX, @c OnlyY, and @c OnlyZ modes.
 */
class HistoInputOpt3D : public HistoInputOptBase
{
    ASG_TOOL_CLASS(HistoInputOpt3D, IVarTool)

public:
    HistoInputOpt3D(const std::string& name);

    virtual StatusCode initialize() override;

    virtual float getValue(const xAOD::Jet& jet, const JetContext& event) const override;
    using IVarTool::getValue;

private:
    ToolHandle<IVarTool> m_varTool1{this, "varTool1", "VarTool", "InputVariable 1 instance"};
    ToolHandle<IVarTool> m_varTool2{this, "varTool2", "VarTool", "InputVariable 2 instance"};
    ToolHandle<IVarTool> m_varTool3{this, "varTool3", "VarTool", "InputVariable 3 instance"};

    std::vector<double> m_xNodes;
    std::vector<double> m_yNodes;
    std::vector<double> m_zNodes;
    std::vector<std::vector<std::vector<double>>> m_values;
};

} // namespace JetHelper

#endif // JETTOOLHELPERS_HISTOINPUTOPT3D_H
