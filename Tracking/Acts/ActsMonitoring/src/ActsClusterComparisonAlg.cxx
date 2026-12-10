
/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <stdexcept>

#include "ActsClusterComparisonAlg.h"

#include "AthAllocators/DataPool.h"
#include "AthenaBaseComps/AthMsgStreamMacros.h"
#include "InDetReadoutGeometry/SiDetectorDesign.h"
#include "InDetReadoutGeometry/SiDetectorElement.h"
#include "PixelReadoutGeometry/PixelModuleDesign.h"
#include "ReadoutGeometryBase/SiCellId.h"
#include "SCT_ReadoutGeometry/SCT_BarrelModuleSideDesign.h"
#include "SCT_ReadoutGeometry/SCT_ForwardModuleSideDesign.h"
#include "SCT_ReadoutGeometry/SCT_ModuleSideDesign.h"
#include "SCT_ReadoutGeometry/StripStereoAnnulusDesign.h"
#include "StoreGate/ReadHandle.h"
#include "StoreGate/ReadCondHandle.h"
#include "xAODInDetMeasurement/PixelClusterAuxContainer.h"
#include "xAODInDetMeasurement/SpacePoint.h"
#include "xAODInDetMeasurement/SpacePointAuxContainer.h"
#include "xAODInDetMeasurement/StripClusterAuxContainer.h"
#include "xAODMeasurementBase/MeasurementDefs.h"
#include "xAODMeasurementBase/UncalibratedMeasurementContainer.h"


namespace ActsTrk {

StatusCode ActsClusterComparisonAlg::initialize()
{
    ATH_MSG_INFO("ActsClusterComparisonAlg::initialize");

    ATH_CHECK(detStore()->retrieve(m_pixelManager, m_pixelManagerKey));
    ATH_CHECK(detStore()->retrieve(m_stripManager, m_stripManagerKey));

    ATH_CHECK(detStore()->retrieve(m_stripID, "SCT_ID"));

    ATH_CHECK(detStore()->retrieve(m_idMapping, m_geoIdMappingObjectName.value()));
    ATH_CHECK(detStore()->retrieve(m_monDesign, m_monDesignObjectName.value()));

    ATH_CHECK(m_stripLorentzAngleTool.retrieve());
    ATH_CHECK(m_pixelLorentzAngleTool.retrieve());

    ATH_CHECK(m_monitoredPixelClustersKey.initialize());
    ATH_CHECK(m_monitoredStripClustersKey.initialize());

    ATH_CHECK(m_referencePixelClustersKey.initialize());
    ATH_CHECK(m_referenceStripClustersKey.initialize());

    ATH_CHECK(m_monCondKey.initialize());

    ATH_CHECK(m_referenceSpacepointsKey.initialize(m_checkSpacepoints));
    ATH_CHECK(m_monitoredSpacepointsKey.initialize(m_checkSpacepoints));
    ATH_CHECK(m_referenceStripSpacepointsKey.initialize(m_checkStripSpacepoints));
    ATH_CHECK(m_monitoredStripSpacepointsKey.initialize(m_checkStripSpacepoints));
    ATH_CHECK(m_referenceStripOverlapSpacepointsKey.initialize(m_checkStripSpacepoints));
    ATH_CHECK(m_monitoredStripOverlapSpacepointsKey.initialize(m_checkStripSpacepoints));

    ATH_MSG_INFO("ActsClusterComparisonAlg::initialize complete");
    return StatusCode::SUCCESS;
}

std::optional<std::pair<float, float>> ActsClusterComparisonAlg::tracccLorentzShift(
    const Identifier& athenaId,
    const traccc::detector_conditions_description::host& cond) const
{
    const auto detrayId = m_idMapping->athenaToDetray(athenaId);
    if (!detrayId) return std::nullopt;
    const auto condIndex = m_idMapping->detrayToDetDescIndex(*detrayId);
    if (!condIndex || *condIndex >= cond.size()) return std::nullopt;
    const auto& shift = cond.measurement_translation()[*condIndex];
    return std::make_pair(static_cast<float>(shift[0]), static_cast<float>(shift[1]));
}

std::optional<std::array<float, 2>> ActsClusterComparisonAlg::tracccCellPosition(
    const Identifier& athenaId, unsigned int channel0, unsigned int channel1,
    const traccc::detector_design_description::host& design,
    const traccc::detector_conditions_description::host& cond) const
{

    const auto detrayId = m_idMapping->athenaToDetray(athenaId);
    if (!detrayId) return std::nullopt;
    const auto condIndex = m_idMapping->detrayToDetDescIndex(*detrayId);
    if (!condIndex || *condIndex >= cond.size()) return std::nullopt;
    const unsigned int designIndex = cond.module_to_design_id()[*condIndex];
    if (designIndex >= design.size()) return std::nullopt;
    const auto& edgesX = design.bin_edges_x()[designIndex];
    const auto& edgesY = design.bin_edges_y()[designIndex];
    if (channel0 + 1 >= edgesX.size() || channel1 + 1 >= edgesY.size()) return std::nullopt;
    return std::array<float, 2>{
        0.5f * static_cast<float>(edgesX[channel0] + edgesX[channel0 + 1]),
        0.5f * static_cast<float>(edgesY[channel1] + edgesY[channel1 + 1])};
}


StatusCode ActsClusterComparisonAlg::execute(const EventContext& ctx) const
{


    // Create per-event data structures
    std::unordered_map<const xAOD::PixelCluster*, const xAOD::PixelCluster*>
            pixel_cluster_matches;

    std::unordered_map<const xAOD::StripCluster*, const xAOD::StripCluster*>
            strip_cluster_matches;

    
    ATH_CHECK(validateClusters(ctx, pixel_cluster_matches, strip_cluster_matches));

    if (m_checkSpacepoints) {
      ATH_CHECK(validatePixelSpacepoints(ctx, pixel_cluster_matches));
    }
    if (m_checkStripSpacepoints) {
      ATH_CHECK(validateStripSpacepoints(ctx, strip_cluster_matches, false));
      ATH_CHECK(validateStripSpacepoints(ctx, strip_cluster_matches, true));
    }

    return StatusCode::SUCCESS;
}

// Match pixel clusters
void  ActsClusterComparisonAlg::matchPixelClusters(
    std::vector<const xAOD::PixelCluster*>& monitored_list,
    std::vector<const xAOD::PixelCluster*>& reference_list,
    const std::string& module_id,
    std::vector<
        std::pair<const xAOD::PixelCluster*, const xAOD::PixelCluster*>>& pairs) const
{

    // Extract RDO sets
    std::vector<std::set<Identifier>> monitored_rdo_sets;
    std::vector<std::set<Identifier>> reference_rdo_sets;

    for (const auto* c : monitored_list) {
        const auto& rdoListRange = c->rdoList();
        std::vector<Identifier> rdoList(rdoListRange.begin(), rdoListRange.end());
        monitored_rdo_sets.emplace_back(rdoList.begin(), rdoList.end());
    }

    for (const auto* c : reference_list) {
        const auto& rdoListRange = c->rdoList();
        std::vector<Identifier> rdoList(rdoListRange.begin(), rdoListRange.end());
        reference_rdo_sets.emplace_back(rdoList.begin(), rdoList.end());
    }

    // Match clusters
    std::vector<std::pair<int, int>> matched_pairs;
    std::vector<int> unmatched_monitored;
    std::set<int> unmatched_reference;

    for (size_t j = 0; j < reference_rdo_sets.size(); ++j) {
        unmatched_reference.insert(j);
    }

    for (size_t i = 0; i < monitored_rdo_sets.size(); ++i) {

        bool found_match = false;
        for (size_t j = 0; j < reference_rdo_sets.size(); ++j) {
            // each reference cluster can only be matched once
            if (!unmatched_reference.count(j)) continue;
            if (monitored_rdo_sets[i] == reference_rdo_sets[j]) {
                matched_pairs.emplace_back(i, j);
                pairs.emplace_back(monitored_list.at(i), reference_list.at(j));
                found_match = true;
                unmatched_reference.erase(j);
                break;
            }
        }
        if (!found_match) {
            unmatched_monitored.push_back(i);
        }
    }

    // Report mismatches
    if (!unmatched_monitored.empty() || !unmatched_reference.empty()) {
        ATH_MSG_DEBUG("[ERROR] Module " << module_id
                  << ": cluster mismatch detected!");
        if (!unmatched_monitored.empty()) {
            ATH_MSG_DEBUG("  Unmatched monitored clusters ("
                      << unmatched_monitored.size() << "):");
            for (int i : unmatched_monitored) {
                ATH_MSG_DEBUG("    - #" << i);
                const xAOD::PixelCluster* monitored_cluster = monitored_list.at(i);
                const auto& monitored_cov = monitored_cluster->localCovariance<2>();

                ATH_MSG_DEBUG("Detailed print of cluster: ");

                ATH_MSG_DEBUG("Local position: ");
                ATH_MSG_DEBUG(
                    "  Monitored: ("
                    << monitored_cluster->localPosition<2>()[Trk::locX] << ", "
                    << monitored_cluster->localPosition<2>()[Trk::locY] << ")");
                
                ATH_MSG_DEBUG("Cluster cov: ");
                ATH_MSG_DEBUG("  Monitored: (" << monitored_cov(0, 0) << ", "
                                            << monitored_cov(1, 1) << ")");
            }
            m_pix_unmatched_mon+= unmatched_monitored.size();
        }
        if (!unmatched_reference.empty()) {
            ATH_MSG_DEBUG("  Unmatched reference clusters (" << unmatched_reference.size()
                      << "):");
            for (int j : unmatched_reference) {
                ATH_MSG_DEBUG("    - #" << j);
                const xAOD::PixelCluster* reference_cluster = reference_list.at(j);
                const auto& reference_cov = reference_cluster->localCovariance<2>();

                ATH_MSG_DEBUG("Detailed print of cluster: ");
                
                ATH_MSG_DEBUG("Local position: ");
                
                ATH_MSG_DEBUG("  Reference: ("
                            << reference_cluster->localPosition<2>()[Trk::locX] << ", "
                            << reference_cluster->localPosition<2>()[Trk::locY]
                            << ")");
                
                ATH_MSG_DEBUG("Cluster cov: ");
                
                ATH_MSG_DEBUG("  Reference: (" << reference_cov(0, 0) << ", "
                                        << reference_cov(1, 1) << ")");
            }
            m_pix_unmatched_ref+= unmatched_reference.size();
        }
        ATH_MSG_DEBUG("------------------------------------------------------------");
    }
}

// Match strip clusters
void  ActsClusterComparisonAlg::matchStripClusters(
    std::vector<const xAOD::StripCluster*>& monitored_list,
    std::vector<const xAOD::StripCluster*>& reference_list,
    const std::string& module_id,
    std::vector<
        std::pair<const xAOD::StripCluster*, const xAOD::StripCluster*>>& pairs) const
{

    // Extract RDO sets
    std::vector<std::set<Identifier>> monitored_rdo_sets;
    std::vector<std::set<Identifier>> reference_rdo_sets;

    for (const auto* c : monitored_list) {
        const auto& rdoListRange = c->rdoList();
        std::vector<Identifier> rdoList(rdoListRange.begin(), rdoListRange.end());
        monitored_rdo_sets.emplace_back(rdoList.begin(), rdoList.end());
    }

    for (const auto* c : reference_list) {
        const auto& rdoListRange = c->rdoList();
        std::vector<Identifier> rdoList(rdoListRange.begin(), rdoListRange.end());
        reference_rdo_sets.emplace_back(rdoList.begin(), rdoList.end());
    }

    // Match clusters
    std::vector<std::pair<int, int>> matched_pairs;
    std::vector<int> unmatched_monitored;
    std::set<int> unmatched_reference;

    for (size_t j = 0; j < reference_rdo_sets.size(); ++j) {
        unmatched_reference.insert(j);
    }

    for (size_t i = 0; i < monitored_rdo_sets.size(); ++i) {
        bool found_match = false;
        for (size_t j = 0; j < reference_rdo_sets.size(); ++j) {
            // each reference cluster can only be matched once
            if (!unmatched_reference.count(j)) continue;
            if (monitored_rdo_sets[i] == reference_rdo_sets[j]) {
                matched_pairs.emplace_back(i, j);
                pairs.emplace_back(monitored_list.at(i), reference_list.at(j));
                found_match = true;
                unmatched_reference.erase(j);
                break;
            }
        }
        if (!found_match) {
            unmatched_monitored.push_back(i);
        }
    }

    // Report mismatches
    if (!unmatched_monitored.empty() || !unmatched_reference.empty()) {
        ATH_MSG_DEBUG("[ERROR] Module " << module_id
                  << ": cluster mismatch detected!");
        if (!unmatched_monitored.empty()) {
            ATH_MSG_DEBUG("  Unmatched monitored clusters ("
                      << unmatched_monitored.size() << "):");
            for (int i : unmatched_monitored) {
                ATH_MSG_DEBUG("    - #" << i);
                const xAOD::StripCluster* monitored_cluster = monitored_list.at(i);
                const auto& monitored_cov = monitored_cluster->localCovariance<1>();

                ATH_MSG_DEBUG("Detailed print of cluster: ");

                ATH_MSG_DEBUG("Local position: ");
                ATH_MSG_DEBUG(
                    "  Monitored: ("
                    << monitored_cluster->localPosition<1>()[Trk::locX] << ")");
                
                ATH_MSG_DEBUG("Cluster cov: ");
                ATH_MSG_DEBUG("  Monitored: (" << monitored_cov(0, 0) << ")");
            }
            m_strip_unmatched_mon+= unmatched_monitored.size();
        }
        if (!unmatched_reference.empty()) {
            ATH_MSG_DEBUG("  Unmatched reference clusters (" << unmatched_reference.size()
                      << "):");
            for (int j : unmatched_reference) {
                ATH_MSG_DEBUG("    - #" << j);
                const xAOD::StripCluster* reference_cluster = reference_list.at(j);
                const auto& reference_cov = reference_cluster->localCovariance<1>();

                ATH_MSG_DEBUG("Detailed print of cluster: ");
                
                ATH_MSG_DEBUG("Local position: ");
                
                ATH_MSG_DEBUG("  Reference: ("
                            << reference_cluster->localPosition<1>()[Trk::locX] << ")");
                
                ATH_MSG_DEBUG("Cluster cov: ");
                
                ATH_MSG_DEBUG("  Reference: (" << reference_cov(0, 0) << ")");
            }
            m_strip_unmatched_ref+= unmatched_reference.size();
        }
        ATH_MSG_DEBUG("------------------------------------------------------------");
    }
}

StatusCode ActsClusterComparisonAlg::validateClusters(
    const EventContext& eventContext, std::unordered_map<const xAOD::PixelCluster*, const xAOD::PixelCluster*>& pixel_cluster_matches, std::unordered_map<const xAOD::StripCluster*, const xAOD::StripCluster*>& strip_cluster_matches) const
{

    ATH_MSG_DEBUG(
        "============================================================");
    // retrieve the clusters in form of xAOD containers
    ATH_MSG_DEBUG("Reading monitored clusters: " << m_monitoredPixelClustersKey.key() << " and "
                                                 << m_monitoredStripClustersKey.key());
    ATH_MSG_DEBUG("Reading reference clusters: " << m_referencePixelClustersKey.key() << " and "
                                                 << m_referenceStripClustersKey.key());
    ATH_MSG_DEBUG(
        "============================================================");

    SG::ReadHandle<xAOD::PixelClusterContainer> monitoredPixelClustersHandle =
        SG::makeHandle(m_monitoredPixelClustersKey, eventContext);
    ATH_CHECK(monitoredPixelClustersHandle.isValid());
    const xAOD::PixelClusterContainer* monitoredPixelClusters =
        monitoredPixelClustersHandle.cptr();

    SG::ReadHandle<xAOD::StripClusterContainer> monitoredStripClustersHandle =
        SG::makeHandle(m_monitoredStripClustersKey, eventContext);
    ATH_CHECK(monitoredStripClustersHandle.isValid());
    const xAOD::StripClusterContainer* monitoredStripClusters =
        monitoredStripClustersHandle.cptr();

    SG::ReadHandle<xAOD::PixelClusterContainer> referencePixelClustersHandle =
        SG::makeHandle(m_referencePixelClustersKey, eventContext);
    ATH_CHECK(referencePixelClustersHandle.isValid());
    const xAOD::PixelClusterContainer* referencePixelClusters =
        referencePixelClustersHandle.cptr();

    SG::ReadHandle<xAOD::StripClusterContainer> referenceStripClustersHandle =
        SG::makeHandle(m_referenceStripClustersKey, eventContext);
    ATH_CHECK(referenceStripClustersHandle.isValid());
    const xAOD::StripClusterContainer* referenceStripClusters =
        referenceStripClustersHandle.cptr();

    const traccc::detector_conditions_description::host* monCond{};
    ATH_CHECK(SG::get(monCond,m_monCondKey, eventContext));  

    size_t t_n_pixel = monitoredPixelClusters->size();
    size_t t_n_strip = monitoredStripClusters->size();
    size_t a_n_pixel = referencePixelClusters->size();
    size_t a_n_strip = referenceStripClusters->size();

    ATH_MSG_DEBUG("  Monitored/reference pixel clusters " << t_n_pixel << " / "
                                                  << a_n_pixel);
    ATH_MSG_DEBUG("  Monitored/reference strip clusters " << t_n_strip << " / "
                                                  << a_n_strip);

    if (t_n_pixel != a_n_pixel) {
        ATH_MSG_ERROR("Mismatched pixel cluster numbers found!");
        ATH_MSG_ERROR("  Monitored/reference clusters " << t_n_pixel << " / "
                                                << a_n_pixel);
        return StatusCode::FAILURE;
    }
    if (t_n_strip != a_n_strip) {
        ATH_MSG_ERROR("Mismatched strip cluster numbers found!");
        ATH_MSG_ERROR("  Monitored/reference clusters " << t_n_strip << " / "
                                                << a_n_strip);
        return StatusCode::FAILURE;                                        
    }

    // Group by module
    std::map<std::string, std::vector<const xAOD::PixelCluster*>>
        monitored_pixel_map, reference_pixel_map;
    std::map<std::string, std::vector<const xAOD::StripCluster*>>
        monitored_strip_map, reference_strip_map;

    for (const auto* c : *monitoredPixelClusters) {
        monitored_pixel_map[std::to_string(c->identifierHash())].push_back(c);
    }
    for (const auto* c : *monitoredStripClusters) {
        monitored_strip_map[std::to_string(c->identifierHash())].push_back(c);
    }
    for (const auto* c : *referencePixelClusters) {
        reference_pixel_map[std::to_string(c->identifierHash())].push_back(c);
    }
    for (const auto* c : *referenceStripClusters) {
        reference_strip_map[std::to_string(c->identifierHash())].push_back(c);
    }

    // Collect all module IDs
    std::set<std::string> pixel_modules, strip_modules;
    for (const auto& [key, _] : monitored_pixel_map)
        pixel_modules.insert(key);
    for (const auto& [key, _] : reference_pixel_map)
        pixel_modules.insert(key);
    for (const auto& [key, _] : monitored_strip_map)
        strip_modules.insert(key);
    for (const auto& [key, _] : reference_strip_map)
        strip_modules.insert(key);

    int pixel_unequal = 0, strip_unequal = 0;
    int matched_pixel = 0, matched_strip = 0;
    int pixel_pos_diff_0p5sig = 0;
    int pixel_pos_diff_0p25sig = 0;
    int pixel_pos_diff_1sig = 0;
    int strip_pos_diff_0p5sig = 0;
    int strip_pos_diff_0p25sig = 0;
    int strip_pos_diff_1sig = 0;
    int strip_pos_diff_barrel = 0;
    int strip_pos_diff_EC = 0;

    ATH_MSG_DEBUG("Pixel/Strip modules " << pixel_modules.size() << " / "
                                           << strip_modules.size());
    ATH_MSG_DEBUG("Pixel cluster validation: ");
    ATH_MSG_DEBUG(
        "============================================================");

    // Process pixel modules
    for (const auto& hid : pixel_modules) {
        auto& tpixel = monitored_pixel_map[hid];
        auto& apixel = reference_pixel_map[hid];

        if (tpixel.empty() && apixel.empty())
            continue;

        if (tpixel.size() != apixel.size()) {
            ATH_MSG_DEBUG("[ERROR] Pixel Module " << hid
                      << ": mismatched clusters found!");
            ATH_MSG_DEBUG("  Reference found " << apixel.size()
                      << " and monitored found " << tpixel.size() << " clusters!");
            pixel_unequal++;
            continue;
        }

        std::vector<
            std::pair<const xAOD::PixelCluster*, const xAOD::PixelCluster*>>
            pixel_pairs;
        matchPixelClusters(tpixel, apixel, hid, pixel_pairs);

        matched_pixel += pixel_pairs.size();

        // Add matched pairs and check position differences
        for (const auto& pair : pixel_pairs) {
            const xAOD::PixelCluster* monitored_cluster = pair.first;
            const xAOD::PixelCluster* reference_cluster = pair.second;

            (pixel_cluster_matches)[pair.first] = pair.second;

            // Calculate local position difference
            double l_dx = monitored_cluster->localPosition<2>()[Trk::locX] -
                          reference_cluster->localPosition<2>()[Trk::locX];
            double l_dy = monitored_cluster->localPosition<2>()[Trk::locY] -
                          reference_cluster->localPosition<2>()[Trk::locY];
            double l_pos_diff = std::sqrt(l_dx * l_dx + l_dy * l_dy);

            // Calculate global position difference
            float g_dx = (monitored_cluster->globalPosition()).x() -
                         (reference_cluster->globalPosition()).x();
            float g_dy = (monitored_cluster->globalPosition()).y() -
                         (reference_cluster->globalPosition()).y();
            float g_dz = (monitored_cluster->globalPosition()).z() -
                         (reference_cluster->globalPosition()).z();
            float g_pos_diff =
                std::sqrt(g_dx * g_dx + g_dy * g_dy + g_dz * g_dz);

            // Calculate error difference
            Eigen::Matrix<float, 2, 2> monitored_cov =
                monitored_cluster->localCovariance<2>();
            Eigen::Matrix<float, 2, 2> reference_cov =
                reference_cluster->localCovariance<2>();

            const InDetDD::SiDetectorElement* monitored_element =
                m_pixelManager->getDetectorElement(
                    monitored_cluster->identifierHash());
            const InDetDD::PixelModuleDesign& design =
                static_cast<const InDetDD::PixelModuleDesign&>(
                    monitored_element->design());

            const Identifier monitored_Pixel_ModuleID =
                monitored_element->identify();
            double monitored_lorentz_shift =
                m_pixelLorentzAngleTool->getLorentzShift(
                    monitored_element->identifyHash(), eventContext);
        

            if (std::abs(l_dx / (std::sqrt(reference_cov(0, 0)))) > 0.25 ||
                std::abs(l_dy / (std::sqrt(reference_cov(1, 1)))) > 0.25) {
                pixel_pos_diff_0p25sig++;

                ATH_MSG_DEBUG("Detailed print of cluster discrepancy: ");
                ATH_MSG_DEBUG("On module: " << monitored_Pixel_ModuleID);
                ATH_MSG_DEBUG("Lorentz shift: " << std::setprecision(9) << monitored_lorentz_shift << std::setprecision(6));
                if (auto tracccShift = tracccLorentzShift(monitored_Pixel_ModuleID, *monCond)) {
                    ATH_MSG_DEBUG("Lorentz shift (traccc conditions): " << tracccShift->first);
                    ATH_MSG_DEBUG(" Δshift = " << tracccShift->first - monitored_lorentz_shift);
                } else {
                    ATH_MSG_DEBUG("Lorentz shift (traccc conditions): not found for module " << monitored_Pixel_ModuleID);
                }


                ATH_MSG_DEBUG("Local position: ");
                ATH_MSG_DEBUG(
                    "  Monitored: ("
                    << monitored_cluster->localPosition<2>()[Trk::locX] << ", "
                    << monitored_cluster->localPosition<2>()[Trk::locY] << ")");
                ATH_MSG_DEBUG("  Reference: ("
                            << reference_cluster->localPosition<2>()[Trk::locX] << ", "
                            << reference_cluster->localPosition<2>()[Trk::locY]
                            << ")");
                ATH_MSG_DEBUG("  Δx = " << l_dx << ", Δy = " << l_dy
                                        << ", Δr = " << l_pos_diff);
                ATH_MSG_DEBUG("Cluster cov: ");
                ATH_MSG_DEBUG("  Monitored: (" << monitored_cov(0, 0) << ", "
                                            << monitored_cov(1, 1) << ")");
                ATH_MSG_DEBUG("  Reference: (" << reference_cov(0, 0) << ", "
                                        << reference_cov(1, 1) << ")");
                ATH_MSG_DEBUG("  Δx = " << monitored_cov(0, 0) - reference_cov(0, 0)
                                        << ", Δy = "
                                        << monitored_cov(1, 1) - reference_cov(1, 1));


                const auto& rdoListRange = monitored_cluster->rdoList();
                std::vector<Identifier> monitored_rdoList(
                    rdoListRange.begin(), rdoListRange.end());
                for (auto rdoIter : monitored_rdoList) {
                    const InDetDD::SiCellId& chargeCellId =
                        monitored_element->cellIdFromIdentifier(rdoIter);
                    std::array<InDetDD::PixelDiodeTree::CellIndexType, 2>
                        diode_idx = InDetDD::PixelDiodeTree::makeCellIndex(
                            chargeCellId.phiIndex(), chargeCellId.etaIndex());

                    InDetDD::PixelDiodeTree::DiodeProxyWithPosition si_param(
                        design.diodeProxyFromIdxCachePosition(diode_idx));
                    ATH_MSG_DEBUG("hit id for this cell: "
                                  << chargeCellId
                                  << ", position: " << si_param.position()[0]
                                  << ", " << si_param.position()[1]);
                    // traccc cells use channel0 = phi index, channel1 = eta index for pixels
                    if (auto tracccPos = tracccCellPosition(monitored_Pixel_ModuleID,
                                                            chargeCellId.phiIndex(), chargeCellId.etaIndex(),
                                                            *m_monDesign, *monCond)) {
                        ATH_MSG_DEBUG("  traccc position for this cell: " << (*tracccPos)[0]
                                      << ", " << (*tracccPos)[1]
                                      << "  (Δ = " << (*tracccPos)[0] - si_param.position()[0]
                                      << ", " << (*tracccPos)[1] - si_param.position()[1] << ")");
                    } else {
                        ATH_MSG_DEBUG("  traccc position for this cell: not found");
                    }
                }

                // Calculate width difference
                ATH_MSG_DEBUG("Cluster width: ");
                ATH_MSG_DEBUG("  Monitored phi/eta channels, eta width: ("
                            << monitored_cluster->channelsInPhi() << ", "
                            << monitored_cluster->channelsInEta() << ", "
                            << monitored_cluster->widthInEta() << ")");
                ATH_MSG_DEBUG("  Reference phi/eta channels, eta width: ("
                            << reference_cluster->channelsInPhi() << ", "
                            << reference_cluster->channelsInEta() << ", "
                            << reference_cluster->widthInEta() << ")");

                ATH_MSG_DEBUG(" Δphi = " << monitored_cluster->channelsInPhi() -
                                                reference_cluster->channelsInPhi()
                                        << ",  Δeta = "
                                        << monitored_cluster->channelsInEta() -
                                                reference_cluster->channelsInEta()
                                        << ", Δwidth = "
                                        << monitored_cluster->widthInEta() -
                                                reference_cluster->widthInEta());
            }
            if (std::abs(l_dx / (std::sqrt(reference_cov(0, 0)))) > 0.5 ||
                std::abs(l_dy / (std::sqrt(reference_cov(1, 1)))) > 0.5) {
                pixel_pos_diff_0p5sig++;
            }
            if (std::abs(l_dx / (std::sqrt(reference_cov(0, 0)))) > 1 ||
                std::abs(l_dy / (std::sqrt(reference_cov(1, 1)))) > 1) {
                pixel_pos_diff_1sig++;
            }


            ATH_MSG_VERBOSE("Global position: ");
            ATH_MSG_VERBOSE("  Monitored: ("
                          << (monitored_cluster->globalPosition()).x() << ", "
                          << (monitored_cluster->globalPosition()).y() << ", "
                          << (monitored_cluster->globalPosition()).z() << ")");
            ATH_MSG_VERBOSE("  Reference: ("
                          << (reference_cluster->globalPosition()).x() << ", "
                          << (reference_cluster->globalPosition()).y() << ", "
                          << (reference_cluster->globalPosition()).z() << ")");
            ATH_MSG_VERBOSE("  Δx = " << g_dx << ", Δy = " << g_dy << ", Δz = "
                                    << g_dz << ", Δr = " << g_pos_diff);

        }
    }

    ATH_MSG_DEBUG(
        "============================================================");
    ATH_MSG_DEBUG("Strip cluster validation: ");
        ATH_MSG_DEBUG(
        "============================================================");
    // Process strip modules
    for (const auto& hid : strip_modules) {
        auto& tstrip = monitored_strip_map[hid];
        auto& astrip = reference_strip_map[hid];

        if (tstrip.empty() && astrip.empty())
            continue;

        if (tstrip.size() != astrip.size()) {
            ATH_MSG_DEBUG("[ERROR] Strip Module "
                          << hid << ": mismatched clusters found!");
            ATH_MSG_DEBUG("  Reference found " << astrip.size()
                                          << " and monitored found "
                                          << tstrip.size() << " clusters!");
            strip_unequal++;
            continue;
        }

        std::vector<
            std::pair<const xAOD::StripCluster*, const xAOD::StripCluster*>>
            strip_pairs;
        matchStripClusters(tstrip, astrip, hid, strip_pairs);

        matched_strip += strip_pairs.size();

        // Add matched pairs and check position differences
        for (const auto& pair : strip_pairs) {
            const xAOD::StripCluster* monitored_cluster = pair.first;
            const xAOD::StripCluster* reference_cluster = pair.second;

            (strip_cluster_matches)[pair.first] = pair.second;

            // Calculate position difference
            double pos_diff = monitored_cluster->localPosition<1>()[Trk::locX] -
                              reference_cluster->localPosition<1>()[Trk::locX];


            // Calculate error difference
            Eigen::Matrix<float, 1, 1> monitored_cov =
                monitored_cluster->localCovariance<1>();
            Eigen::Matrix<float, 1, 1> reference_cov =
                reference_cluster->localCovariance<1>();

            const InDetDD::SiDetectorElement* monitored_element =
                m_stripManager->getDetectorElement(monitored_cluster->identifierHash());


            if (std::abs(pos_diff / (std::sqrt(reference_cov(0, 0)))) > 0.25) {
                strip_pos_diff_0p25sig++;

                // conditions object is keyed by the wafer (side) id, as in DeviceDetectorDescriptionCondAlg
                const Identifier strip_waferID = monitored_element->identify();
                const Identifier strip_moduleID = m_stripID->module_id(strip_waferID);

                if (m_stripID->barrel_ec(strip_moduleID) == 0) strip_pos_diff_barrel++;
                else strip_pos_diff_EC++;

                double monitored_lorentz_shift =
                    m_stripLorentzAngleTool->getLorentzShift(monitored_element->identifyHash(), eventContext);

                ATH_MSG_DEBUG("Detailed print of cluster discrepancy: ");
                ATH_MSG_DEBUG("On module: " << strip_moduleID << ", side: " << m_stripID->side(strip_waferID));
                ATH_MSG_DEBUG("Lorentz shift: " << std::setprecision(9) << monitored_lorentz_shift << std::setprecision(6));
                if (auto tracccShift = tracccLorentzShift(strip_waferID, *monCond)) {
                    ATH_MSG_DEBUG("Lorentz shift (traccc conditions): " << tracccShift->first);
                    ATH_MSG_DEBUG(" Δshift = " << tracccShift->first - monitored_lorentz_shift);
                } else {
                    ATH_MSG_DEBUG("Lorentz shift (traccc conditions): not found for wafer " << strip_waferID);
                }


                ATH_MSG_DEBUG("Local position: ");
                ATH_MSG_DEBUG(
                    "  Monitored: ("
                    << monitored_cluster->localPosition<1>()[Trk::locX] << ")");
                ATH_MSG_DEBUG("  Reference: ("
                            << reference_cluster->localPosition<1>()[Trk::locX] <<  ")");
                ATH_MSG_DEBUG("  Δx = " << pos_diff );
                ATH_MSG_DEBUG("Cluster cov: ");
                ATH_MSG_DEBUG("  Monitored: (" << monitored_cov(0, 0) << ")");
                ATH_MSG_DEBUG("  Reference: (" << reference_cov(0, 0) << ")");
                ATH_MSG_DEBUG("  Δx = " << monitored_cov(0, 0) - reference_cov(0, 0));

                const auto& rdoListRange = monitored_cluster->rdoList();
                std::vector<Identifier> monitored_rdoList(
                    rdoListRange.begin(), rdoListRange.end());

                if (monitored_element->isBarrel()) {
                    // ITk strip barrel modules are StripBoxDesign, localPositionOfCell is virtual so no cast needed
                    const InDetDD::SiDetectorDesign& s_design = monitored_element->design();

                    for (auto rdoIter : monitored_rdoList) {
                        const InDetDD::SiCellId& chargeCellId =
                            monitored_element->cellIdFromIdentifier(rdoIter);
                        InDetDD::SiLocalPosition si_pos =
                            s_design.localPositionOfCell(chargeCellId);
                        Amg::Vector2D loc_pos(si_pos.xPhi(), si_pos.xEta());
                        ATH_MSG_DEBUG("hit id for this cell: "
                                    << chargeCellId
                                    << ", position: " << loc_pos[0]
                                    << ", " << loc_pos[1]);
                        // barrel: traccc channel0 = strip, measured coordinate is local x
                        const int strip = m_stripID->strip(rdoIter);
                        if (auto tracccPos = tracccCellPosition(strip_waferID, strip, 0, *m_monDesign, *monCond)) {
                            ATH_MSG_DEBUG("  traccc position for this cell (strip " << strip << "): "
                                          << (*tracccPos)[0]
                                          << "  (Δ = " << (*tracccPos)[0] - loc_pos[0] << ")");
                        } else {
                            ATH_MSG_DEBUG("  traccc position for this cell (strip " << strip << "): not found");
                        }
                    }

                }else{

                    const InDetDD::StripStereoAnnulusDesign* annulus_design = (static_cast<const InDetDD::StripStereoAnnulusDesign*>(&monitored_element->design()));

                    for (auto rdoIter : monitored_rdoList) {
                        const InDetDD::SiCellId& chargeCellId =
                            monitored_element->cellIdFromIdentifier(rdoIter);

                        InDetDD::SiLocalPosition si_pos =
                            annulus_design->localPositionOfCell(chargeCellId);
                        Amg::Vector2D loc_pos(si_pos.xPhi(), si_pos.xEta());
                        // polar-coordinate position, i.e. the frame the cluster localPosition is stored in
                        const InDetDD::SiLocalPosition pc_pos =
                            annulus_design->localPositionOfCellPC(chargeCellId);
                        ATH_MSG_DEBUG("hit id for this cell: "
                                    << chargeCellId
                                    << ", position: " << loc_pos[0]
                                    << ", " << loc_pos[1]
                                    << ", polar (phi, r): " << pc_pos.xPhi()
                                    << ", " << pc_pos.xEta());
                        // endcap: traccc channel1 = strip, measured coordinate is local y (phi)
                        const int strip = m_stripID->strip(rdoIter);
                        if (auto tracccPos = tracccCellPosition(strip_waferID, 0, strip, *m_monDesign, *monCond)) {
                            ATH_MSG_DEBUG("  traccc position for this cell (strip " << strip << "): "
                                          << (*tracccPos)[1]
                                          << "  (Δphi = " << (*tracccPos)[1] - pc_pos.xPhi() << ")");
                        } else {
                            ATH_MSG_DEBUG("  traccc position for this cell (strip " << strip << "): not found");
                        }
                    }

                }

                // Calculate width difference
                ATH_MSG_DEBUG("Cluster width: ");
                ATH_MSG_DEBUG("  Monitored phi channels: ("
                            << monitored_cluster->channelsInPhi() << ")");
                ATH_MSG_DEBUG("  Reference phi channels: ("
                            << reference_cluster->channelsInPhi() << ")");

                ATH_MSG_DEBUG(" Δphi = " << monitored_cluster->channelsInPhi() -
                                            reference_cluster->channelsInPhi());

            }
            if (std::abs(pos_diff / (std::sqrt(reference_cov(0, 0)))) > 0.5) {
                strip_pos_diff_0p5sig++;
            }
            if (std::abs(pos_diff / (std::sqrt(reference_cov(0, 0)))) > 1) {
                strip_pos_diff_1sig++;
            }

        }
    }

    ATH_MSG_DEBUG(
        "============================================================");

    // Print statistics
    ATH_MSG_DEBUG(
        "============================================================");
    ATH_MSG_DEBUG("PIXEL CLUSTER MATCHING STATISTICS: ");
    ATH_MSG_DEBUG("  Total matched clusters: " << matched_pixel);
    ATH_MSG_DEBUG("  Clusters with pos diff > 1 sigma: "
                  << pixel_pos_diff_1sig << " ("
                  << (matched_pixel > 0
                          ? 100.0 * pixel_pos_diff_1sig / matched_pixel
                          : 0.0)
                  << "%)");
    ATH_MSG_DEBUG("  Clusters with pos diff > 0.5 sigma: "
                  << pixel_pos_diff_0p5sig << " ("
                  << (matched_pixel > 0
                          ? 100.0 * pixel_pos_diff_0p5sig / matched_pixel
                          : 0.0)
                  << "%)");
    ATH_MSG_DEBUG("  Clusters with pos diff > 0.25 sigma: "
                  << pixel_pos_diff_0p25sig << " ("
                  << (matched_pixel > 0
                          ? 100.0 * pixel_pos_diff_0p25sig / matched_pixel
                          : 0.0)
                  << "%)");
    ATH_MSG_DEBUG(
        "============================================================");
    ATH_MSG_DEBUG(
        "============================================================");
    ATH_MSG_DEBUG("STRIP CLUSTER MATCHING STATISTICS:");
    ATH_MSG_DEBUG("  Total matched clusters: " << matched_strip);
    ATH_MSG_DEBUG("  Clusters with pos diff > 1 sigma: "
                  << strip_pos_diff_1sig << " ("
                  << (matched_strip > 0
                          ? 100.0 * strip_pos_diff_1sig / matched_strip
                          : 0.0)
                  << "%)");
    ATH_MSG_DEBUG("  Clusters with pos diff > 0.5 sigma: "
                  << strip_pos_diff_0p5sig << " ("
                  << (matched_strip > 0
                          ? 100.0 * strip_pos_diff_0p5sig / matched_strip
                          : 0.0)
                  << "%)");
    ATH_MSG_DEBUG("  Clusters with pos diff > 0.25 sigma: "
                  << strip_pos_diff_0p25sig << " ("
                  << (matched_strip > 0
                          ? 100.0 * strip_pos_diff_0p25sig / matched_strip
                          : 0.0)
                  << "%)");
    ATH_MSG_DEBUG(
        "============================================================");

    m_pixel_unequal += pixel_unequal;
    m_strip_unequal += strip_unequal;
    m_matched_pixel += matched_pixel;
    m_matched_strip += matched_strip;
    m_pixel_pos_diff_1sig += pixel_pos_diff_1sig;
    m_pixel_pos_diff_0p5sig += pixel_pos_diff_0p5sig;
    m_pixel_pos_diff_0p25sig += pixel_pos_diff_0p25sig;
    m_strip_pos_diff_1sig += strip_pos_diff_1sig;
    m_strip_pos_diff_0p5sig += strip_pos_diff_0p5sig;
    m_strip_pos_diff_0p25sig += strip_pos_diff_0p25sig;
    m_strip_pos_diff_EC += strip_pos_diff_EC;
    m_strip_pos_diff_barrel += strip_pos_diff_barrel;

    return StatusCode::SUCCESS;
}

StatusCode ActsClusterComparisonAlg::validatePixelSpacepoints(
    const EventContext& eventContext, std::unordered_map<const xAOD::PixelCluster*, const xAOD::PixelCluster*>& pixel_cluster_matches) const
{

    // retrieve the spacepoints in form of xAOD containers
    ATH_MSG_DEBUG("Reading monitored spacepoints: " << m_monitoredSpacepointsKey.key());
    ATH_MSG_DEBUG("Reading reference spacepoints: " << m_referenceSpacepointsKey.key());

    SG::ReadHandle<xAOD::SpacePointContainer> monitoredSpacepointsHandle =
        SG::makeHandle(m_monitoredSpacepointsKey, eventContext);
    ATH_CHECK(monitoredSpacepointsHandle.isValid());
    const xAOD::SpacePointContainer* monitoredSpacepoints =
        monitoredSpacepointsHandle.cptr();

    SG::ReadHandle<xAOD::SpacePointContainer> referenceSpacepointsHandle =
        SG::makeHandle(m_referenceSpacepointsKey, eventContext);
    ATH_CHECK(referenceSpacepointsHandle.isValid());
    const xAOD::SpacePointContainer* referenceSpacepoints =
        referenceSpacepointsHandle.cptr();

    size_t t_n_sp = monitoredSpacepoints->size();
    size_t a_n_sp = referenceSpacepoints->size();

    ATH_MSG_DEBUG(" Monitored/reference spacepoints " << t_n_sp << " / " << a_n_sp);

    if (t_n_sp != a_n_sp) {
        ATH_MSG_DEBUG("[ERROR] mismatched spacepoint numbers found!");
        ATH_MSG_DEBUG("  Monitored/reference spacepoints " << t_n_sp << " / "
                                                   << a_n_sp);
    }

    // Now match spacepoints based on their constituent clusters
    int matched_sp = 0;
    int unmatched_monitored_sp = 0;
    int unmatched_reference_sp = 0;
    int sp_global_pos_diff_1mm = 0;
    int sp_global_pos_diff_5mm = 0;
    int sp_variance_r_diff = 0;
    int sp_variance_z_diff = 0;

    std::vector<std::pair<const xAOD::SpacePoint*, const xAOD::SpacePoint*>>
        sp_matches;
    std::set<const xAOD::SpacePoint*> matched_reference_sp;

    for (const auto* monitored_sp : *monitoredSpacepoints) {

        const auto& monitored_measurements = monitored_sp->measurements();

        // Find matching ACTS spacepoint by comparing cluster content
        bool found_match = false;
        for (const auto* reference_sp : *referenceSpacepoints) {
          if (matched_reference_sp.contains(reference_sp)) {
            continue;
          }

            const auto& reference_measurements = reference_sp->measurements();

            // Check if measurements sizes match
            if (monitored_measurements.size() != reference_measurements.size())
                continue;

            // Check if all clusters match
            bool all_clusters_match = true;
            for (size_t i = 0; i < monitored_measurements.size(); ++i) {
                const xAOD::UncalibratedMeasurement* monitored_meas =
                    monitored_measurements[i];
                const xAOD::UncalibratedMeasurement* reference_meas =
                    reference_measurements[i];

                // Try pixel cluster matching
                auto monitored_pixel =
                    dynamic_cast<const xAOD::PixelCluster*>(monitored_meas);
                auto reference_pixel =
                    dynamic_cast<const xAOD::PixelCluster*>(reference_meas);

                if (monitored_pixel && reference_pixel) {
                    auto it = pixel_cluster_matches.find(monitored_pixel);
                    if (monitored_pixel != reference_pixel &&
                        (it == pixel_cluster_matches.end() || it->second != reference_pixel)) {
                      all_clusters_match = false;
                      break;
                    }
                } else {
                    // Only pixel spacepoints are supported for now
                    ATH_MSG_WARNING("Non-pixel measurement in spacepoint comparison — "
                                    "strip spacepoints are not yet handled, skipping pair");
                    all_clusters_match = false;
                    break;
                }
            }

            if (all_clusters_match) {

                // Found matching spacepoint pair
                matched_sp++;
                sp_matches.push_back(std::make_pair(monitored_sp, reference_sp));
                matched_reference_sp.insert(reference_sp);
                found_match = true;

                break;
            }
        }

        if (!found_match) {
            unmatched_monitored_sp++;
        }
    }

    for (auto& sp_pair : sp_matches) {

        const xAOD::SpacePoint* monitored_sp = sp_pair.first;
        const xAOD::SpacePoint* reference_sp = sp_pair.second;

        double dx = monitored_sp->x() - reference_sp->x();
        double dy = monitored_sp->y() - reference_sp->y();
        double dz = monitored_sp->z() - reference_sp->z();
        double pos_diff = std::sqrt(dx * dx + dy * dy + dz * dz);

        // Calculate global position difference
        ATH_MSG_DEBUG("Spacepoint global position: ");
        ATH_MSG_DEBUG("  Monitored: (" << monitored_sp->x() << ", " << monitored_sp->y()
                                    << ", " << monitored_sp->z() << ")");
        ATH_MSG_DEBUG("  Reference: (" << reference_sp->x() << ", " << reference_sp->y()
                                  << ", " << reference_sp->z() << ")");
        ATH_MSG_DEBUG("  Δx = " << dx << ", Δy = " << dy << ", Δz = " << dz
                                << ", Δr = " << pos_diff);

        if (pos_diff > 1.0)
            sp_global_pos_diff_1mm++;
        if (pos_diff > 5.0)
            sp_global_pos_diff_5mm++;

        // Calculate covariance difference
        ATH_MSG_DEBUG("Spacepoint cov and radius: ");
        ATH_MSG_DEBUG("  Monitored r/z and radius: ("
                      << monitored_sp->varianceR() << ", "
                      << monitored_sp->varianceZ() << ", " << monitored_sp->radius()
                      << ")");
        ATH_MSG_DEBUG("  Reference r/z and radius: (" << reference_sp->varianceR() << ", "
                                                 << reference_sp->varianceZ() << ", "
                                                 << reference_sp->radius() << ")");
        ATH_MSG_DEBUG("  Δcov_r = "
                      << monitored_sp->varianceR() - reference_sp->varianceR()
                      << ", Δcov_z = "
                      << monitored_sp->varianceZ() - reference_sp->varianceZ()
                      << ", Δradius = "
                      << monitored_sp->radius() - reference_sp->radius());

        if (reference_sp->varianceR() > 0 &&
            std::abs(monitored_sp->varianceR() - reference_sp->varianceR()) /
                reference_sp->varianceR() > 0.1)
            sp_variance_r_diff++;
        if (reference_sp->varianceZ() > 0 &&
            std::abs(monitored_sp->varianceZ() - reference_sp->varianceZ()) /
                reference_sp->varianceZ() > 0.1)
            sp_variance_z_diff++;

    }

    unmatched_reference_sp = referenceSpacepoints->size() - matched_reference_sp.size();

    // Print statistics
    ATH_MSG_DEBUG("============================================================");
    ATH_MSG_DEBUG("PIXEL SPACEPOINT MATCHING STATISTICS:");
    ATH_MSG_DEBUG("  Total monitored spacepoints: " << t_n_sp);
    ATH_MSG_DEBUG("  Total reference spacepoints: " << a_n_sp);
    ATH_MSG_DEBUG("  Matched spacepoints: " << matched_sp);
    ATH_MSG_DEBUG("  Unmatched monitored spacepoints: " << unmatched_monitored_sp);
    ATH_MSG_DEBUG("  Unmatched reference spacepoints: " << unmatched_reference_sp);
    ATH_MSG_DEBUG("============================================================");
    ATH_MSG_DEBUG("PIXEL SPACEPOINT POSITION COMPARISON:");
    ATH_MSG_DEBUG("  Spacepoints with global pos diff > 1 mm: "
                  << sp_global_pos_diff_1mm << " ("
                  << (matched_sp > 0 ? 100.0 * sp_global_pos_diff_1mm / matched_sp : 0.0) << "%)");
    ATH_MSG_DEBUG("  Spacepoints with global pos diff > 5 mm: "
                  << sp_global_pos_diff_5mm << " ("
                  << (matched_sp > 0 ? 100.0 * sp_global_pos_diff_5mm / matched_sp : 0.0) << "%)");
    ATH_MSG_DEBUG("============================================================");
    ATH_MSG_DEBUG("PIXEL SPACEPOINT VARIANCE COMPARISON:");
    ATH_MSG_DEBUG("  Spacepoints with >10% variance R difference: "
                  << sp_variance_r_diff << " (" << (matched_sp > 0 ? 100.0 * sp_variance_r_diff / matched_sp : 0.0)
                  << "%)");
    ATH_MSG_DEBUG("  Spacepoints with >10% variance Z difference: "
                  << sp_variance_z_diff << " (" << (matched_sp > 0 ? 100.0 * sp_variance_z_diff / matched_sp : 0.0)
                  << "%)");
    ATH_MSG_DEBUG("============================================================");

    m_nMonSp += t_n_sp;
    m_nRefSp += a_n_sp;
    m_nMatchedSp += matched_sp;
    m_nUnmatchedMonSp += unmatched_monitored_sp;
    m_nUnmatchedRefSp += unmatched_reference_sp;
    m_nSpPosDiff1mm += sp_global_pos_diff_1mm;
    m_nSpPosDiff5mm += sp_global_pos_diff_5mm;
    m_nSpVarRDiff += sp_variance_r_diff;
    m_nSpVarZDiff += sp_variance_z_diff;

    return StatusCode::SUCCESS;
}

StatusCode ActsClusterComparisonAlg::validateStripSpacepoints(
    const EventContext& eventContext,
    const std::unordered_map<const xAOD::StripCluster*, const xAOD::StripCluster*>& strip_cluster_matches,
    bool overlap) const {
  const auto& monitoredKey = overlap ? m_monitoredStripOverlapSpacepointsKey : m_monitoredStripSpacepointsKey;
  const auto& referenceKey = overlap ? m_referenceStripOverlapSpacepointsKey : m_referenceStripSpacepointsKey;
  const std::string label = overlap ? "OVERLAP STRIP" : "STANDARD STRIP";

  SG::ReadHandle<xAOD::SpacePointContainer> monitoredHandle = SG::makeHandle(monitoredKey, eventContext);
  ATH_CHECK(monitoredHandle.isValid());
  SG::ReadHandle<xAOD::SpacePointContainer> referenceHandle = SG::makeHandle(referenceKey, eventContext);
  ATH_CHECK(referenceHandle.isValid());

  const xAOD::SpacePointContainer* monitored = monitoredHandle.cptr();
  const xAOD::SpacePointContainer* reference = referenceHandle.cptr();
  // Match by both constituent clusters, accepting either storage order.
  // Pointer identity handles shared GPU-cluster inputs; the RDO-derived map
  // also allows comparisons between independently reconstructed clusters.
  std::vector<std::pair<const xAOD::SpacePoint*, const xAOD::SpacePoint*>> matches;
  std::set<const xAOD::SpacePoint*> matchedReference;
  std::size_t unmatchedMonitored = 0;

  for (const xAOD::SpacePoint* monitoredSp : *monitored) {
    const auto& monitoredMeasurements = monitoredSp->measurements();
    if (monitoredMeasurements.size() != 2u) {
      ATH_MSG_DEBUG(label << " SP has " << monitoredMeasurements.size() << " constituent clusters instead of two");
      ++unmatchedMonitored;
      continue;
    }
    const auto* monitoredFirst = dynamic_cast<const xAOD::StripCluster*>(monitoredMeasurements[0]);
    const auto* monitoredSecond = dynamic_cast<const xAOD::StripCluster*>(monitoredMeasurements[1]);
    if (!monitoredFirst || !monitoredSecond) {
      ++unmatchedMonitored;
      continue;
    }
    const auto firstMatch = strip_cluster_matches.find(monitoredFirst);
    const auto secondMatch = strip_cluster_matches.find(monitoredSecond);
    bool found = false;
    for (const xAOD::SpacePoint* referenceSp : *reference) {
      if (matchedReference.contains(referenceSp)) {
        continue;
      }
      const auto& referenceMeasurements = referenceSp->measurements();
      if (referenceMeasurements.size() != 2u) {
        continue;
      }
      const auto* referenceFirst = dynamic_cast<const xAOD::StripCluster*>(referenceMeasurements[0]);
      const auto* referenceSecond = dynamic_cast<const xAOD::StripCluster*>(referenceMeasurements[1]);
      if (!referenceFirst || !referenceSecond) {
        continue;
      }

      // Both constituent clusters must match. Accept either storage order;
      // this is an AND match in both the direct and swapped cases.
      const bool haveClusterMatches =
          firstMatch != strip_cluster_matches.end() && secondMatch != strip_cluster_matches.end();
      const bool mappedDirect =
          haveClusterMatches && firstMatch->second == referenceFirst && secondMatch->second == referenceSecond;
      const bool mappedSwapped =
          haveClusterMatches && firstMatch->second == referenceSecond && secondMatch->second == referenceFirst;
      const bool identicalDirect = monitoredFirst == referenceFirst && monitoredSecond == referenceSecond;
      const bool identicalSwapped = monitoredFirst == referenceSecond && monitoredSecond == referenceFirst;
      if (mappedDirect || mappedSwapped || identicalDirect || identicalSwapped) {
        matches.emplace_back(monitoredSp, referenceSp);
        matchedReference.insert(referenceSp);
        found = true;
        break;
      }
    }
    if (!found) {
      ATH_MSG_DEBUG(label << " unmatched monitored SP: position=(" << monitoredSp->x() << ", " << monitoredSp->y()
                          << ", " << monitoredSp->z() << "), cluster hashes=(" << monitoredFirst->identifierHash()
                          << ", " << monitoredSecond->identifierHash() << ")");
      ++unmatchedMonitored;
    }
  }

  // Coordinate/variance checks are separate from cluster-pair matching:
  // a matched pair can still expose a numerical difference in SP formation.
  std::size_t posDiff1mm = 0;
  std::size_t posDiff5mm = 0;
  std::size_t varianceRDiff = 0;
  std::size_t varianceZDiff = 0;
  double distanceSum = 0.;
  double distanceSquaredSum = 0.;
  double maxDistance = 0.;
  for (const auto& [monitoredSp, referenceSp] : matches) {
    const double dx = monitoredSp->x() - referenceSp->x();
    const double dy = monitoredSp->y() - referenceSp->y();
    const double dz = monitoredSp->z() - referenceSp->z();
    const double distance = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (!std::isfinite(distance)) {
      ATH_MSG_ERROR(label << " SP has a non-finite position difference");
      return StatusCode::FAILURE;
    }
    distanceSum += distance;
    distanceSquaredSum += distance * distance;
    maxDistance = std::max(maxDistance, distance);
    ATH_MSG_DEBUG(label << " SP difference: dx=" << dx << ", dy=" << dy << ", dz=" << dz << ", distance=" << distance);
    if (distance > 1.0) {
      const auto& monitoredMeasurements = monitoredSp->measurements();
      const auto& referenceMeasurements = referenceSp->measurements();
      const auto* monitoredFirst = dynamic_cast<const xAOD::StripCluster*>(monitoredMeasurements[0]);
      const auto* monitoredSecond = dynamic_cast<const xAOD::StripCluster*>(monitoredMeasurements[1]);
      const auto* referenceFirst = dynamic_cast<const xAOD::StripCluster*>(referenceMeasurements[0]);
      const auto* referenceSecond = dynamic_cast<const xAOD::StripCluster*>(referenceMeasurements[1]);
      if (!monitoredFirst || !monitoredSecond ||!referenceFirst || !referenceSecond) {
        ATH_MSG_WARNING("A nullptr was detected for monitored or reference measurements.");
        continue;
      }
      ATH_MSG_DEBUG(label << " matched SP position difference > 1 mm: distance=" << distance << ", delta=(" << dx
                          << ", " << dy << ", " << dz << "), monitored position=(" << monitoredSp->x() << ", "
                          << monitoredSp->y() << ", " << monitoredSp->z() << "), reference position=("
                          << referenceSp->x() << ", " << referenceSp->y() << ", " << referenceSp->z()
                          << "), monitored cluster hashes=(" << monitoredFirst->identifierHash() << ", "
                          << monitoredSecond->identifierHash() << "), reference cluster hashes=("
                          << referenceFirst->identifierHash() << ", " << referenceSecond->identifierHash() << ")");
    }
    posDiff1mm += distance > 1.0;
    posDiff5mm += distance > 5.0;
    if (referenceSp->varianceR() > 0.f) {
      varianceRDiff += std::abs(monitoredSp->varianceR() - referenceSp->varianceR()) / referenceSp->varianceR() > 0.1;
    }
    if (referenceSp->varianceZ() > 0.f) {
      varianceZDiff += std::abs(monitoredSp->varianceZ() - referenceSp->varianceZ()) / referenceSp->varianceZ() > 0.1;
    }
  }

  const std::size_t unmatchedReference = reference->size() - matchedReference.size();
  const auto percentage = [matched = matches.size()](std::size_t count) {
    return matched > 0u ? 100. * count / matched : 0.;
  };
  ATH_MSG_DEBUG("============================================================");
  ATH_MSG_DEBUG(label << " SPACEPOINT MATCHING STATISTICS:");
  ATH_MSG_DEBUG("  Total monitored spacepoints: " << monitored->size());
  ATH_MSG_DEBUG("  Total reference spacepoints: " << reference->size());
  ATH_MSG_DEBUG("  Matched spacepoints: " << matches.size());
  ATH_MSG_DEBUG("  Unmatched monitored spacepoints: " << unmatchedMonitored);
  ATH_MSG_DEBUG("  Unmatched reference spacepoints: " << unmatchedReference);
  ATH_MSG_DEBUG("  Position difference [mm]: max="
                << maxDistance << ", mean=" << (matches.empty() ? 0. : distanceSum / matches.size())
                << ", RMS=" << (matches.empty() ? 0. : std::sqrt(distanceSquaredSum / matches.size())));
  ATH_MSG_DEBUG("  Spacepoints with global pos diff > 1 mm: " << posDiff1mm << " (" << percentage(posDiff1mm) << "%)");
  ATH_MSG_DEBUG("  Spacepoints with global pos diff > 5 mm: " << posDiff5mm << " (" << percentage(posDiff5mm) << "%)");
  ATH_MSG_DEBUG("  Spacepoints with >10% variance R difference: " << varianceRDiff << " (" << percentage(varianceRDiff)
                                                                  << "%)");
  ATH_MSG_DEBUG("  Spacepoints with >10% variance Z difference: " << varianceZDiff << " (" << percentage(varianceZDiff)
                                                                  << "%)");
  ATH_MSG_DEBUG("============================================================");

  if (overlap) {
    m_nMonStripOverlapSp += monitored->size();
    m_nRefStripOverlapSp += reference->size();
    m_nMatchedStripOverlapSp += matches.size();
    m_nUnmatchedMonStripOverlapSp += unmatchedMonitored;
    m_nUnmatchedRefStripOverlapSp += unmatchedReference;
    m_nStripOverlapSpPosDiff1mm += posDiff1mm;
    m_nStripOverlapSpPosDiff5mm += posDiff5mm;
    m_nStripOverlapSpVarRDiff += varianceRDiff;
    m_nStripOverlapSpVarZDiff += varianceZDiff;
  } else {
    m_nMonStripSp += monitored->size();
    m_nRefStripSp += reference->size();
    m_nMatchedStripSp += matches.size();
    m_nUnmatchedMonStripSp += unmatchedMonitored;
    m_nUnmatchedRefStripSp += unmatchedReference;
    m_nStripSpPosDiff1mm += posDiff1mm;
    m_nStripSpPosDiff5mm += posDiff5mm;
    m_nStripSpVarRDiff += varianceRDiff;
    m_nStripSpVarZDiff += varianceZDiff;
  }
  return StatusCode::SUCCESS;
}

StatusCode ActsClusterComparisonAlg::finalize()
{

    // Print cluster statistics
    ATH_MSG_INFO("Validation Summary");
    ATH_MSG_INFO("ValSum ============================================================");
    ATH_MSG_INFO("ValSum PIXEL CLUSTER MATCHING STATISTICS: ");
    ATH_MSG_INFO("ValSum   Total unmatched clusters mon/ref: " << m_pix_unmatched_mon << " / " << m_pix_unmatched_ref);
    ATH_MSG_INFO("ValSum   Total matched clusters: " << m_matched_pixel);
    ATH_MSG_INFO("ValSum   Clusters with pos diff > 1 sigma: "
                 << m_pixel_pos_diff_1sig << " ("
                 << (m_matched_pixel.value() > 0
                         ? 100.0 * m_pixel_pos_diff_1sig.value() / m_matched_pixel.value()
                         : 0.0)
                 << "%)");
    ATH_MSG_INFO("ValSum  Clusters with pos diff > 0.5 sigma: "
                 << m_pixel_pos_diff_0p5sig << " ("
                 << (m_matched_pixel.value() > 0
                         ? 100.0 * m_pixel_pos_diff_0p5sig.value() / m_matched_pixel.value()
                         : 0.0)
                 << "%)");
    ATH_MSG_INFO("ValSum Clusters with pos diff > 0.25 sigma: "
                 << m_pixel_pos_diff_0p25sig << " ("
                 << (m_matched_pixel.value() > 0
                         ? 100.0 * m_pixel_pos_diff_0p25sig.value() / m_matched_pixel.value()
                         : 0.0)
                 << "%)");
    ATH_MSG_INFO("ValSum ============================================================");
    ATH_MSG_INFO("ValSum ============================================================");
    ATH_MSG_INFO("ValSum STRIP CLUSTER MATCHING STATISTICS:");
    ATH_MSG_INFO("ValSum Total unmatched clusters mon/ref: " << m_strip_unmatched_mon << " / " << m_strip_unmatched_ref);
    ATH_MSG_INFO("ValSum Total matched clusters: " << m_matched_strip);
    ATH_MSG_INFO("ValSum Clusters with pos diff > 1 sigma: "
                 << m_strip_pos_diff_1sig << " ("
                 << (m_matched_strip.value() > 0
                         ? 100.0 * m_strip_pos_diff_1sig.value() / m_matched_strip.value()
                         : 0.0)
                 << "%)");
    ATH_MSG_INFO("ValSum Clusters with pos diff > 0.5 sigma: "
                 << m_strip_pos_diff_0p5sig << " ("
                 << (m_matched_strip.value() > 0
                         ? 100.0 * m_strip_pos_diff_0p5sig.value() / m_matched_strip.value()
                         : 0.0)
                 << "%)");
    ATH_MSG_INFO("ValSum Clusters with pos diff > 0.25 sigma: "
                 << m_strip_pos_diff_0p25sig << " ("
                 << (m_matched_strip.value() > 0
                         ? 100.0 * m_strip_pos_diff_0p25sig.value() / m_matched_strip.value()
                         : 0.0)
                 << "%)");
    ATH_MSG_INFO("ValSum Distribution of clusters with poss diff > 0.25 sigma (barrel/EC): "
                << m_strip_pos_diff_barrel << " / " << m_strip_pos_diff_EC);             
    ATH_MSG_INFO("ValSum ============================================================");

    if(m_checkSpacepoints){
        ATH_MSG_INFO("ValSum ============================================================");
        ATH_MSG_INFO("ValSum PIXEL SPACEPOINT MATCHING STATISTICS:");
        ATH_MSG_INFO("ValSum   Total monitored spacepoints: " << m_nMonSp);
        ATH_MSG_INFO("ValSum   Total reference spacepoints: " << m_nRefSp);
        ATH_MSG_INFO("ValSum   Matched spacepoints: " << m_nMatchedSp);
        ATH_MSG_INFO("ValSum   Unmatched monitored spacepoints: " << m_nUnmatchedMonSp);
        ATH_MSG_INFO("ValSum   Unmatched reference spacepoints: " << m_nUnmatchedRefSp);
        ATH_MSG_INFO("ValSum ============================================================");
        ATH_MSG_INFO("ValSum PIXEL SPACEPOINT POSITION COMPARISON:");
        ATH_MSG_INFO("ValSum   Spacepoints with global pos diff > 1 mm: "
                    << m_nSpPosDiff1mm << " ("
                    << (m_nMatchedSp.value() > 0 ? 100.0 * m_nSpPosDiff1mm.value() / m_nMatchedSp.value() : 0.0)
                    << "%)");
        ATH_MSG_INFO("ValSum  Spacepoints with global pos diff > 5 mm: "
                    << m_nSpPosDiff5mm << " ("
                    << (m_nMatchedSp.value() > 0 ? 100.0 * m_nSpPosDiff5mm.value() / m_nMatchedSp.value() : 0.0)
                    << "%)");
        ATH_MSG_INFO("ValSum ============================================================");
        ATH_MSG_INFO("ValSum PIXEL SPACEPOINT VARIANCE COMPARISON:");
        ATH_MSG_INFO("ValSum   Spacepoints with >10% variance R difference: "
                    << m_nSpVarRDiff << " ("
                    << (m_nMatchedSp.value() > 0 ? 100.0 * m_nSpVarRDiff.value() / m_nMatchedSp.value() : 0.0)
                    << "%)");
        ATH_MSG_INFO("ValSum  Spacepoints with >10% variance Z difference: "
                    << m_nSpVarZDiff << " ("
                    << (m_nMatchedSp.value() > 0 ? 100.0 * m_nSpVarZDiff.value() / m_nMatchedSp.value() : 0.0)
                    << "%)");
        ATH_MSG_INFO("ValSum ============================================================");
    }
    if (m_checkStripSpacepoints) {
      const auto printStripSpacepointSummary =
          [this](const char* label, const auto& monitored, const auto& reference, const auto& matched,
                 const auto& unmatchedMonitored, const auto& unmatchedReference, const auto& posDiff1mm,
                 const auto& posDiff5mm, const auto& varianceRDiff, const auto& varianceZDiff) {
            const auto percentage = [&matched](const auto& count) {
              return matched.value() > 0 ? 100. * count.value() / matched.value() : 0.;
            };
            ATH_MSG_INFO(
                "ValSum "
                "============================================================");
            ATH_MSG_INFO("ValSum " << label << " SPACEPOINT MATCHING STATISTICS:");
            ATH_MSG_INFO("ValSum   Total monitored spacepoints: " << monitored);
            ATH_MSG_INFO("ValSum   Total reference spacepoints: " << reference);
            ATH_MSG_INFO("ValSum   Matched spacepoints: " << matched);
            ATH_MSG_INFO("ValSum   Unmatched monitored spacepoints: " << unmatchedMonitored);
            ATH_MSG_INFO("ValSum   Unmatched reference spacepoints: " << unmatchedReference);
            ATH_MSG_INFO("ValSum   Spacepoints with global pos diff > 1 mm: " << posDiff1mm << " ("
                                                                              << percentage(posDiff1mm) << "%)");
            ATH_MSG_INFO("ValSum   Spacepoints with global pos diff > 5 mm: " << posDiff5mm << " ("
                                                                              << percentage(posDiff5mm) << "%)");
            ATH_MSG_INFO("ValSum   Spacepoints with >10% variance R difference: " << varianceRDiff << " ("
                                                                                  << percentage(varianceRDiff) << "%)");
            ATH_MSG_INFO("ValSum   Spacepoints with >10% variance Z difference: " << varianceZDiff << " ("
                                                                                  << percentage(varianceZDiff) << "%)");
            ATH_MSG_INFO(
                "ValSum "
                "============================================================");
          };
      printStripSpacepointSummary("STANDARD STRIP", m_nMonStripSp, m_nRefStripSp, m_nMatchedStripSp,
                                  m_nUnmatchedMonStripSp, m_nUnmatchedRefStripSp, m_nStripSpPosDiff1mm,
                                  m_nStripSpPosDiff5mm, m_nStripSpVarRDiff, m_nStripSpVarZDiff);
      printStripSpacepointSummary("OVERLAP STRIP", m_nMonStripOverlapSp, m_nRefStripOverlapSp, m_nMatchedStripOverlapSp,
                                  m_nUnmatchedMonStripOverlapSp, m_nUnmatchedRefStripOverlapSp,
                                  m_nStripOverlapSpPosDiff1mm, m_nStripOverlapSpPosDiff5mm, m_nStripOverlapSpVarRDiff,
                                  m_nStripOverlapSpVarZDiff);
    }

    return StatusCode::SUCCESS;
}

} // namespace ActsTrk
