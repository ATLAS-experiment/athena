/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/
#ifndef InDet_StripDefectsEmulatorAlg_H
#define InDet_StripDefectsEmulatorAlg_H

#include "DefectsEmulatorAlg.h"
#include "InDetRawData/SCT_RDO_Container.h"
#include "StripEmulatedDefects.h"
#include "InDetIdentifier/SCT_ID.h"
#include "SCT_ReadoutGeometry/SCT_ModuleSideDesign.h"

#include <utility>

namespace InDet {

   template <>
   struct DefectsEmulatorTraits<SCT_RDO_Container> {

      using ID_Helper = const  SCT_ID*;

      /** Adapter to adapt DefectEmulatorAlg for strips
       */
      struct IDAdapter {
         ID_Helper m_idHelper;
         static const std::vector<int> s_dummyvector;

         IDAdapter(ID_Helper helper) : m_idHelper(helper) {}
         int row_index(const Identifier &rdoID) const { return m_idHelper->strip(rdoID); }
         int col_index(const Identifier &rdoID) const { return m_idHelper->row(rdoID); }
         template <typename T_ModuleHelper>
         std::unique_ptr<SCT3_RawData> createNoiseHit(const T_ModuleHelper &helper, const Identifier &identifier, unsigned int cell_idx, unsigned int tot) {
            unsigned int row_aka_phi=cell_idx % helper.rows(); // ->strip
            unsigned int col_aka_eta=cell_idx / helper.rows(); // ->sensor row i.e. 1
            constexpr unsigned int group_size =1u;
            constexpr unsigned int errors=0u;
            return std::make_unique<SCT3_RawData>( m_idHelper->strip_id(identifier,col_aka_eta, row_aka_phi),
                                                   makeStripWord( /*time bin */ tot, /*stripIn11bits*/ row_aka_phi, group_size, errors ),
                                                   &s_dummyvector);
         }
         unsigned int nConsecutiveRows(const SCT_RDORawData &rdo) const {
            return rdo.getGroupSize();
         }

         /** Clone, reject or split strip RDOs depending on overlaps with defects.
          */
         unsigned int cloneOrRejectHit( const StripModuleHelper &module_helper,
                                        const StripEmulatedDefects &emulated_defects,
                                        unsigned int idHash,
                                        unsigned int row_idx_aka_phi,
                                        unsigned int col_idx_aka_eta,
                                        const SCT_RDORawData &rdo,
                                        InDetRawDataCollection<SCT_RDORawData> &dest) {
            unsigned int n_new=0u;
            assert( rdo.getGroupSize() > 0);

            // search for all defects starting from the first strip in the group (search is performed in ascending order)
            StripModuleHelper::KEY_TYPE rdo_start_key = module_helper.hardwareCoordinates(row_idx_aka_phi, col_idx_aka_eta);
            auto [defect_iter, end_iter] =emulated_defects.lower_bound(idHash, rdo_start_key);

            // split strip groups if it overlaps with defects:
            //
            // last_strip = start_strip + group_size;
            // 0) defect_iter == end_key;
            //    end_strip = last_strip;
            // 1) *defect_iter != start_key and !isRangeKey(defect_iter);
            //    end_strip = std::min(*defect_iter-1,last_strip);
            //  if start_strip < end_strip :
            //     add(start_strip,end_strip-start_strip)
            //  start_strip=(*defect_iter)+1
            //  if start_strip >= last_strip break;
            //  defect_iter++;
            const SCT3_RawData &sct3_rdo = dynamic_cast<const SCT3_RawData &>(rdo);
            Identifier module_id = m_idHelper->module_id(rdo.identify());
            unsigned int start_strip = module_helper.getRow(rdo_start_key);
            unsigned int last_strip = start_strip + rdo.getGroupSize();
            for (;;) {
               unsigned int end_strip = last_strip;
               if (defect_iter != end_iter) {
                  if (!StripEmulatedDefects::isRangeKey(*defect_iter)) {
                     // end_strip is exclusive
                     end_strip = std::min(static_cast<unsigned int>(module_helper.getRow(*defect_iter)), last_strip);
                  }
                  else {
                     // the strip start till the defect end key is masked
                     // and nothing will be added yet.
                     end_strip = start_strip;
                  }
               }
               if (start_strip<end_strip) {
                  dest.push_back(std::make_unique<SCT3_RawData>( m_idHelper->strip_id(module_id,col_idx_aka_eta, start_strip),
                                                                 makeStripWord( sct3_rdo.getTimeBin(),
                                                                                start_strip,
                                                                                static_cast<unsigned int>(end_strip - start_strip),
                                                                                getErrorBits(rdo) ),
                                                                 &s_dummyvector));
                  ++n_new;
               }
               start_strip = defect_iter != end_iter ? module_helper.getRow(*defect_iter)+1u : end_strip;
               if (start_strip>=last_strip) break;
               assert(defect_iter != end_iter);
               ++defect_iter;
            }
            return n_new;
         }

      protected:
         /** Convenience method to create the strip word from the various components
          * @param time_bin the time bin of the strip cluster (3-bits)
          * @param strip the first strip of the strip cluster
          * @param group_size the number of adjacent strips in this cluster
          * @param error_bits (6-bits)
          * @return the packed word.
          */
         static inline unsigned int makeStripWord( unsigned int time_bin, unsigned int strip, unsigned int group_size, unsigned int error_bits) {
            assert((group_size & (~0x7FFu)) == 0u);
            assert((strip & (~0x7FFu)) == 0u);
            assert((time_bin & (~0x7u)) == 0u);
            assert((error_bits & (~0x3Fu)) == 0u );
            unsigned int word  = group_size | (strip<<11u) | (time_bin<<22u) | (error_bits <<25u);
            return word;
         }
         /** Convenience method to extract the error component from the packed word of the strip RDO.
          */
         static inline unsigned int getErrorBits( const SCT_RDORawData &rdo ) {
            return (rdo.getWord() >>25u) & 0x7u;
         }
      };

      using DefectsData = StripEmulatedDefects;
      using RDORawData =  SCT_RDORawData;
      using ModuleHelper = StripModuleHelper;
      using ModuleDesign = InDetDD::SCT_ModuleSideDesign;
      static constexpr ActsTrk::DetectorType DETECTOR_TYPE = ActsTrk::DetectorType::Sct;
   };

   /** Algorithm which selectively copies hits from an input SCT_RDO_Container.
    *
    * Hits will be copied unless they are marked as defects in the "defects"
    * conditions data. This is a specialization of DefectsEmulatorAlg for SCT_RDOs.
    * RDOs referring to a group of strips are split if overlapping with a
    * defect not covering the full group of strips.
    */
   class StripDefectsEmulatorAlg :public DefectsEmulatorAlg<SCT_RDO_Container>
   {
   public:
      using DefectsEmulatorAlg<SCT_RDO_Container>::DefectsEmulatorAlg;
   };
}
#endif
