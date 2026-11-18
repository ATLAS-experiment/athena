/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "InDetReadoutGeometry/SiDetectorElementStatus.h"
#include <stdexcept>
#include <sstream>

#ifdef DO_VALIDATE_STATUS_ARRAY
#include "GaudiKernel/ThreadLocalContext.h"
#include <iostream>
namespace dbg {
   void break_point( bool input1, bool input2, const char *label)  {
      const EventContext& ctx = Gaudi::Hive::currentContext();
      std::cout << "DEBUG " << ctx.evt() << " " << "inconsistent information:" << input1 << " != " << input2 << " = " << label << std::endl;
   }
   void break_point( double input1, double input2, const char *label)  {
      const EventContext& ctx = Gaudi::Hive::currentContext();
      std::cout << "DEBUG " << ctx.evt() << " " << "inconsistent information:" << input1 << " != " << input2 << " = " << label << std::endl;
   }
   void break_point( uint64_t input1, uint64_t input2, const char *label)  {
      const EventContext& ctx = Gaudi::Hive::currentContext();
      std::cout << "DEBUG " << ctx.evt() << " " << "inconsistent information:" << input1 << " != " << input2 << " = " << label << std::endl;
   }
}
#endif

namespace InDet {
   SiDetectorElementStatus &SiDetectorElementStatus::merge(const SiDetectorElementStatus  &b) {
      if (   (!getElementStatus().empty()     && !b.getElementStatus().empty()     && getElementStatus().size()     != b.getElementStatus().size())
          || (!getElementChipStatus().empty() && !b.getElementChipStatus().empty() && getElementChipStatus().size() != b.getElementChipStatus().size())) {
         std::stringstream msg;
         msg << "Status array sizes do not match:"
             << getElementStatus().size()     << " != " << b.getElementStatus().size()     << " || "
             << getElementChipStatus().size() << " != " << b.getElementChipStatus().size();
         throw std::runtime_error(msg.str());
      }

      if (!getElementStatus().empty()      && !b.getElementStatus().empty()) {
         for (std::size_t elm_i=0; elm_i < m_elementStatus.size(); ++elm_i) {
            m_elementStatus[elm_i] = m_elementStatus[elm_i] && b.m_elementStatus[elm_i];
         }
      }
      else if (!b.getElementStatus().empty()) {
         m_elementStatus = b.m_elementStatus;
      }

      if (!getElementChipStatus().empty() && !b.getElementChipStatus().empty()) {
         for (std::size_t elm_i=0; elm_i < m_elementChipStatus.size(); ++elm_i) {
            m_elementChipStatus[elm_i] &= b.m_elementChipStatus[elm_i];
         }
      }
      else if (!b.getElementChipStatus().empty()) {
         m_elementChipStatus = b.m_elementChipStatus;
      }
      if (&getBadCells() != &b.getBadCells()) {
         if (!m_owner) notOwningBadCells();
         if (!getBadCells().empty() && !b.getBadCells().empty()) {
            // merge bad cell continer
            assert( getBadCells().size() == b.getBadCells().size());
            unsigned int element_i=0;
            for (const ModuleBadCellContainer_t &bad_module_strips :  b.getBadCells()) {
               std::visit([&dest=getBadCells().at(element_i)](const auto &other_bad_cells){
                  using cell_container_t = std::decay_t<decltype(other_bad_cells)>;
                  cell_container_t  &dest_bad_cells = std::get<cell_container_t>(dest);
                  // if the destination is empty just copy the source
                  if (dest_bad_cells.empty()) {
                     dest=other_bad_cells;
                  }
                  else {
                     // otherwise to merge, insert keys or key ranges one by one
                     for (typename std::vector<typename cell_container_t::value_type>::const_iterator iter = other_bad_cells.begin();
                          iter != other_bad_cells.end();
                          ++iter) {
                        auto key = *iter;
                        if (iter+1 != other_bad_cells.end() && cell_container_t::isRangeKey(*(iter+1))) {
                           ++iter;
                        }
                        // @TODO for better merging would need helper to compute prev and next key.
                        dest_bad_cells.insertKeyRange(key, *iter);
                     }
                  }
               },bad_module_strips);
               ++element_i;
            }
         }
         else if (!b.getBadCells().empty()){
            *m_badCells = b.getBadCells();
         }
      }
      return *this;
   }

   void SiDetectorElementStatus::notOwningBadCells() { throw std::logic_error("Bad cells not owned by this  instance, cannot return non const bad cell pointer."); }
} // namespace InDetDD
