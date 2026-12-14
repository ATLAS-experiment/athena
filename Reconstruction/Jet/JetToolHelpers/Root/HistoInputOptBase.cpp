/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "JetToolHelpers/HistoInputOptBase.h"
#include "PathResolver/PathResolver.h"
#include "CxxUtils/checker_macros.h"
#include "TFile.h"
#include <filesystem>
#include <mutex>
#include <unordered_map>

namespace JetHelper {

HistoInputOptBase::HistoInputOptBase(const std::string& name)
    : asg::AsgTool(name)
{
}

std::unique_ptr<TH1> HistoInputOptBase::loadHistogram() const
{
    // Cache open TFiles via weak_ptr during initialization so all ~200+ HistoInputOpt*
    // instances reading the same calibration file share a single file open (avoiding
    // repeated network filesystem RPCs/locks on NFS/CVMFS), while automatically closing
    // the TFile and releasing its memory once the last tool finishes initialize().

    static std::mutex s_fileMutex;
    static std::unordered_map<std::string, std::weak_ptr<TFile>> s_openFiles ATLAS_THREAD_SAFE;

    std::lock_guard<std::mutex> lock(s_fileMutex);

    auto& weakFile = s_openFiles[m_fileName.value()];
    std::shared_ptr<TFile> file = weakFile.lock();

    if (!file)
    {
        const std::string resolvedPath = std::filesystem::exists(m_fileName.value())
            ? m_fileName.value()
            : PathResolverFindCalibFile(m_fileName);

        if (resolvedPath.empty())
        {
            ATH_MSG_ERROR("Could not resolve input file: " << m_fileName);
            return nullptr;
        }

        TFile* rawFile = TFile::Open(resolvedPath.c_str(), "READ");
        if (!rawFile || rawFile->IsZombie())
        {
            ATH_MSG_ERROR("Failed to open ROOT file: " << resolvedPath);
            delete rawFile;
            return nullptr;
        }

        file = std::shared_ptr<TFile>(rawFile, [](TFile* f) {
            f->Close();
            delete f;
        });
        weakFile = file;
    }

    TH1* rawHist = nullptr;
    file->GetObject(m_histName.value().c_str(), rawHist);
    if (!rawHist)
    {
        ATH_MSG_ERROR("Histogram '" << m_histName << "' not found in " << m_fileName);
        return nullptr;
    }

    std::unique_ptr<TH1> hist(static_cast<TH1*>(rawHist->Clone()));
    hist->SetDirectory(nullptr);
    return hist;
}

void HistoInputOptBase::buildAxisMapping(
    const TAxis& axis,
    bool interpolate,
    std::vector<double>& nodes,
    std::vector<int>& binMap)
{
    const int nBins = axis.GetNbins();
    if (interpolate)
    {
        nodes.resize(nBins + 2);
        binMap.resize(nBins + 2);

        nodes[0] = axis.GetBinLowEdge(1);
        binMap[0] = 1;

        for (int i = 1; i <= nBins; ++i)
        {
            nodes[i] = axis.GetBinCenter(i);
            binMap[i] = i;
        }

        nodes[nBins + 1] = axis.GetBinUpEdge(nBins);
        binMap[nBins + 1] = nBins;
    }
    else
    {
        nodes.resize(2 * nBins);
        binMap.resize(2 * nBins);

        for (int i = 1; i <= nBins; ++i)
        {
            nodes[2 * (i - 1)]      = axis.GetBinLowEdge(i);
            binMap[2 * (i - 1)]     = i;
            nodes[2 * (i - 1) + 1]  = axis.GetBinUpEdge(i);
            binMap[2 * (i - 1) + 1] = i;
        }
    }
}

} // namespace JetHelper
