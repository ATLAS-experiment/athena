/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
  */
#ifndef CELLSTATUSCONTAINERPROXY_H
#define CELLSTATUSCONTAINERPROXY_H

#include "KeyRanges.h"

namespace InDet {

template <typename Key_t>
class CellStatusContainerProxy
{
public:
   CellStatusContainerProxy(const KeyRanges<Key_t> &bad_cells) :m_badCells(&bad_cells) {}
   CellStatusContainerProxy() = default;

   /// test whether the cell referenced by cell_key is good
   /// @param cell_key base key of a cell
   bool isGood(Key_t cell_key) const {
      return !m_badCells || !m_badCells->isInList(cell_key);
   }
public:
   /// make key or the upper end of a range
   static constexpr Key_t makeKey(Key_t cell_key, bool is_upper_end_of_range) {
      return   is_upper_end_of_range ? KeyRanges<Key_t>::makeRangeKey(cell_key) : KeyRanges<Key_t>::removeRangeBit(cell_key);
   }
protected:
   const KeyRanges<Key_t> *m_badCells{};
};

}
#endif
