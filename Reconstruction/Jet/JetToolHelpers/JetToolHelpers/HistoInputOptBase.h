/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef JETTOOLHELPERS_HISTOINPUTOPTBASE_H
#define JETTOOLHELPERS_HISTOINPUTOPTBASE_H

#include "AsgTools/AsgTool.h"
#include "AsgTools/PropertyWrapper.h"
#include "JetAnalysisInterfaces/IVarTool.h"

#include "TAxis.h"
#include "TH1.h"

#include <memory>
#include <string>
#include <vector>

namespace JetHelper {

/**
 * @class HistoInputOptBase
 * @brief Base class for memory-optimized histogram input tools.
 *
 * Loads ROOT histograms temporarily during @c initialize() (sharing open
 * @c TFile handles via a thread-safe @c weak_ptr cache to minimize network
 * filesystem I/O) and converts axes into ghost-padded center nodes or
 * step-function edge nodes without retaining @c TH1 objects in memory.
 */
class HistoInputOptBase : public asg::AsgTool, virtual public IVarTool
{
    ASG_TOOL_CLASS(HistoInputOptBase, IVarTool)

public:
    HistoInputOptBase(const std::string& name);
    virtual ~HistoInputOptBase() = default;

    std::string getFileName() const { return m_fileName; }
    std::string getHistName() const { return m_histName; }

protected:
    /// Supported axis interpolation strategies.
    enum class InterpType
    {
        UNKNOWN = 0,
        Full,
        None,
        OnlyX,
        OnlyY,
        OnlyZ
    };

    /// Resolves and opens @c inputfile, clones @c histName detached from @c gDirectory, and returns it.
    std::unique_ptr<TH1> loadHistogram() const;

    /**
     * @brief Populates coordinate nodes and 1-based ROOT bin indices for a single axis.
     * @param axis        Source ROOT histogram axis.
     * @param interpolate If @c true, builds ghost-padded bin centers (@c N+2 nodes) matching
     *                    @c TH1::Interpolate boundary clamping; if @c false, builds step-function
     *                    bin-edge pairs (@c 2*N nodes).
     * @param nodes       Output monotonically non-decreasing coordinate array.
     * @param binMap      Output 1-based ROOT bin index corresponding to each node.
     */
    static void buildAxisMapping(
        const TAxis& axis,
        bool interpolate,
        std::vector<double>& nodes,
        std::vector<int>& binMap);

    Gaudi::Property<std::string> m_fileName{
        this,
        "inputfile",
        "JetUncertainties/CalibArea-08/rel21/Summer2019/R4_AllComponents.root",
        "ROOT file containing calibration histograms"
    };

    Gaudi::Property<std::string> m_histName{
        this,
        "histName",
        "Zjet_MuStat3_AntiKt4EMPFlow",
        "Histogram path/name inside inputfile"
    };

    Gaudi::Property<std::string> m_interpStr{
        this,
        "InterpType",
        "Full",
        "Interpolation strategy: Full/None/OnlyX/OnlyY/OnlyZ"
    };

    InterpType m_interpNum{InterpType::UNKNOWN};
};

} // namespace JetHelper

#endif // JETTOOLHELPERS_HISTOINPUTOPTBASE_H
