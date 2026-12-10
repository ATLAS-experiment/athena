/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
  */
#ifndef KEYRANGES_H
#define KEYRANGES_H

#include <algorithm>
#include <vector>
#include <ranges>
#include <bit>
#include <limits>
#include <concepts>
#include <cassert>
#include <numeric>

namespace detail {
// convenience method to create a mask with only the last bit set
template <std::unsigned_integral T>
constexpr T lastBitMask() {
   auto last_bit = static_cast<T>(std::bit_width(std::numeric_limits<T>::max())-1);
   auto last_bit_mask = T{1}<<last_bit;
   return last_bit_mask;
}

// convenience method to invert a mask respecting the type
template <std::unsigned_integral T>
constexpr T invertMask(T val) {
   return static_cast<T>((~val) & std::numeric_limits<T>::max());
}
}

/// container for individual keys or contiguous ranges of keys.
///
/// @tparam T_Key the type of the keys (unsigned integral type).
/// @tparam RANGE_BIT_MASK a MASK to project out the bit which indicates whether a key marks the upper end of a range (default: last bit only).
/// @tparam MASK a MASK to project out the part of the key that should be used for ordering (default: inverted RANGE_BIT_MASK).
/// Keys have to be in ascending order where the order is defined by the
/// base key, which is the key with a mask applied. Contiguous ranges
/// are defined by the start key and an inclusive end key, where the end
/// key has a range bit set e.g. {1,makeRangeKey(3)} defines a continues
/// range of keys which is identical to {1,2,3}.
template <std::unsigned_integral T_Key,
          T_Key RANGE_BIT_MASK=detail::lastBitMask<T_Key>(),
          T_Key MASK = static_cast<T_Key>(RANGE_BIT_MASK-T_Key{1u})
          >
struct KeyRanges : std::vector<T_Key>  {
   using BASE = std::vector<T_Key>;
   using BASE::BASE;
   static constexpr T_Key s_keyMask = MASK;
   static constexpr T_Key s_rangeBitMask = RANGE_BIT_MASK;
   static constexpr T_Key s_typeMask = detail::invertMask<T_Key>(MASK|RANGE_BIT_MASK); // top bits which can be used to store a hierarchical range type
   static constexpr T_Key s_typeShift = std::bit_width(static_cast<T_Key>(MASK|RANGE_BIT_MASK));

   /// Apply the mask to key, which is the key used for ordering.
   static constexpr T_Key baseKey(T_Key key) {
      return (key & s_keyMask);
   }
   /// Just remove the range bit of the key.
   /// If the mask excludes more bits than the range key, then removeRangeBit
   /// will be different from @ref baseKey.
   static constexpr T_Key removeRangeBit(T_Key key) {
      return (key & (~s_rangeBitMask));
   }
   /// Turn a key into the key which marks the end of a range.
   static constexpr T_Key makeRangeKey(T_Key key) {
      return (key | s_rangeBitMask);
   }
   /// Return true if the key marks the end of a contiguous range.
   static constexpr T_Key isRangeKey(T_Key key) {
      return (key & s_rangeBitMask);
   }
   /// Extract the key type
   /// @return the largest type of all types a range is composed of.
   static constexpr T_Key getType(T_Key key) {
      return (key & s_typeMask) >> s_typeShift;
   }
   /// Convenience method to mask off non type  bits
   static constexpr T_Key getTypePart(T_Key key) {
      return (key & s_typeMask);
   }
   /// Convenience method to update the type part of a key.
   static constexpr T_Key updateTypePart(T_Key key, T_Key type_part) {
      assert(getTypePart(type_part) == type_part);
      return (key & detail::invertMask(s_typeMask)) | type_part;
   }
   /// Convenience method to make the type part for a key
   static constexpr T_Key makeTypePart(T_Key type) {
      assert( type == getType( (type<<s_typeShift) & s_typeMask) );
      return ((type<<s_typeShift) & s_typeMask);
   }

   // special comparator which masks out bits in particular the range bit
   // which is used to mark the end of a contiguous range.
   struct MaskedLess {
      constexpr static bool operator()(T_Key a, T_Key b) {
         return baseKey(a)<baseKey(b);
      }
   };
   /// Insert the inclusive key range and remove overlapping keys
   /// @param key_start the start key of the range
   /// @param key_end the end key of the range
   /// @param key_prev the key before the start key (e.g. key_start -1)
   /// @param key_next the key after the end key (e.g. key_end +1)
   /// @return true if something was inserted.
   bool insertKeyRange(T_Key key_start, T_Key key_end, T_Key key_prev, T_Key key_next);

   /// Convenience method to insert a key range.
   /// @param key_start containing the start and inclusive end_key defining the range.
   /// @return true if something was inserted.
   bool insertKeyRange(T_Key key_start, T_Key key_end) {
      return insertKeyRange(key_start,key_end,
                            key_start > 0 ? static_cast<T_Key>(baseKey(key_start) - 1) : T_Key{0},
                            key_end < std::numeric_limits<T_Key>::max() ? baseKey(static_cast<T_Key>(baseKey(key_end)+1)) : baseKey(key_end));
   }

   /// Convenience method to insert a key range from a pair.
   /// @param pair containing the start and inclusive end_key defining the range.
   /// @return true if something was inserted.
   bool insertKeyRange(const std::pair<T_Key,T_Key> &key_range) {
      return insertKeyRange(key_range.first,key_range.second);
   }


   /// Convenience method to insert a single key i.e. a range of length 1.
   /// @param key the key to be inserted.
   /// @return true if something was inserted.
   bool insertKey(T_Key a_key) {
      return insertKeyRange(a_key,a_key);
   }

   /// Convenience method to find the lower bound for a key i.e. the first key that is not ordered before.
   /// @param a_key a key with or without type part or range bit
   auto lower_bound(T_Key a_key) const {
      return std::lower_bound(this->begin(),this->end(), a_key, MaskedLess());
   }

   /// Convenience method to find the lower bound for a key i.e. the first key that is not ordered before (non-const)
   /// @param a_key a key with or without type part or range bit
   auto lower_bound(T_Key a_key) {
      return std::lower_bound(this->begin(),this->end(), a_key, MaskedLess());
   }

   /// Return true if the given key is in the list or inside a contiguous range.
   /// @param a_key a key with or without type part or range bit
   bool isInList(T_Key a_key) const {
      auto iter = std::lower_bound(this->begin(),this->end(), a_key, MaskedLess());
      return  (iter != this->end() && (baseKey(*iter) == a_key || isRangeKey(*iter)));
   }
};

template <std::unsigned_integral T_Key,
          T_Key RANGE_BIT_MASK,
          T_Key MASK>
inline bool KeyRanges<T_Key,RANGE_BIT_MASK,MASK>::insertKeyRange(T_Key key_start, T_Key key_end, T_Key key_prev, T_Key key_next) {
   assert( this->getTypePart(key_start) == this->getTypePart(key_end) );

   auto lower_bound = [this](T_Key a_key) {
      return std::lower_bound(this->begin(), this->end(), baseKey(a_key), MaskedLess());
   };
   auto updateTypeAndInserted=[](std::pair<T_Key,bool> type_and_inserted_flag, T_Key a_key) {
      T_Key type_part = KeyRanges<T_Key,RANGE_BIT_MASK,MASK>::getTypePart(a_key);
      if (type_part>type_and_inserted_flag.first) {
         type_and_inserted_flag.first=type_part;
      }
      else {
         // treat type changes as insertion.
         type_and_inserted_flag.second=true;
      }
      return type_and_inserted_flag;
   };

   assert( baseKey(key_start) <= baseKey(key_end) );

   std::pair<T_Key,bool> type_and_inserted_flag=std::make_pair(this->getTypePart(key_end),false);

   // insert the start key if it is not adjacent to the previous key
   // and if the next key is neither a range nor before the end key.
   // if the next key is before the end key then replace it by the
   // start key.
   auto bound_for_start = lower_bound(key_start);

   // a) bound_for_start == end -> insert
   // b) *bound_for_start = start, or isRange(*bound_for_start) -> nothing
   // c) *bound_for_start != begin && *bound_for_start+1 = start  -> start =  *bound_for_start, inserted_something=true
   // c) *bound_for_start<end_key -> *bound_for_start = start, inserted_something=true
   // d)    insert
   //      *bound_for_start = start +1 and end_key==start -> *bound_for_start = makeRangeKey(*bound_for_start) ?

   // if the start key is adjacent to its upper bound, and this is a single element, than treat it  as the insertion of a range with 2 elements
   if (baseKey(key_end) == baseKey(key_start) &&  bound_for_start != this->end() && baseKey(*bound_for_start) == key_next) {
      key_end=key_next;
   }
   // inherit type of connected bound if type is larger.
   if (bound_for_start != this->end() && (isRangeKey(*bound_for_start) || key_next>=baseKey(*bound_for_start))) {
      type_and_inserted_flag = updateTypeAndInserted(type_and_inserted_flag, *bound_for_start);
   }

   // if there is no bound for the start key, the bound is not a range and the bound is not identical to it, then
   // a new key needs to be inserted, unless the bound can be moved to start key, or start key is adjacent to the
   // previous key.
   if (bound_for_start == this->end() || (!isRangeKey(*bound_for_start) && baseKey(*bound_for_start) != baseKey(key_start))) {
      // if no previous key exist or if the previous key is not adjacent then insert a new key for key_start
      if (bound_for_start != this->begin() && baseKey(*(bound_for_start-1)) == key_prev) {
         --bound_for_start;
         if (isRangeKey(*bound_for_start)) {
            // a range end needs to be erased
            assert(bound_for_start != this->begin());
            --bound_for_start;
         }
         type_and_inserted_flag = std::make_pair(std::max(type_and_inserted_flag.first, this->getTypePart(*bound_for_start)),
                                                 true);
         key_start = baseKey(*bound_for_start);
         // key_end is now larger than key_start and this will be treated as the insertion of a range that
         // is one element larger.
      }
      else if (bound_for_start != this->end()
               && (baseKey(*bound_for_start) < baseKey(key_end)
                   || (key_next >= baseKey(*bound_for_start)
                       && bound_for_start+1 != this->end()
                       && isRangeKey(*(bound_for_start+1))))) {
         // move bound backward
         assert( type_and_inserted_flag.first == std::max(type_and_inserted_flag.first, this->getTypePart(*bound_for_start)) );
         *bound_for_start = key_start;
         type_and_inserted_flag.second=true;
      }
      else {
         bound_for_start = this->insert(bound_for_start, key_start);
         type_and_inserted_flag.second=true;
      }
   }
   else if (isRangeKey(*bound_for_start)) {
      // new range will extend all the way down to the start of the existing range.
      assert(bound_for_start != this->begin());
      // but something will only be "inserted" if the end key is not included in this range
      type_and_inserted_flag.second=baseKey(key_end)>baseKey(*bound_for_start);
      --bound_for_start;
      assert( type_and_inserted_flag.first == std::max(type_and_inserted_flag.first, this->getTypePart(*bound_for_start)) );
   }
   // insert the end key if it is different from the start key,
   if (baseKey(key_start) != baseKey(key_end)) {
      auto bound_for_end = lower_bound(key_end);
      // at least the start key must have been inserted and its bound can not
      // be the bound of the start key since the start key is smaller.
      assert( !this->empty() && bound_for_end != this->begin());

      // if the next key is neither a range key nor identical to the end key,
      // and if the previous key is identical to the start key. Otherwise
      // if the next key is not a range, not identical to the end key,
      // replace the previous key with the end key.
      // Finally temove all keys between the start key and the end key.


      // 1) bound_for_end == end -> insert key_end or move prev key, inserted_something=true, erase keys in between
      // 2) isRange(bound_for_end) -> nothing (are there keys in between, to be removed ?)
      // 2+3) *bound_for_end <= key_end+1 -> makeRangeKey, inserted something
      // 4) *bound_for_end > key_end+1 -> insert

      assert( !this->empty() && bound_for_end != this->begin());
      if (bound_for_end == this->end() || !isRangeKey(*bound_for_end)) {
         if (bound_for_end != this->end() && baseKey(*bound_for_end) <= key_next) {
            type_and_inserted_flag = updateTypeAndInserted(type_and_inserted_flag,*bound_for_end);

            if (bound_for_end+1 != this->end() && isRangeKey(*(bound_for_end+1))) {
               // this is the end_key of a range
               // this key only needs to be removed
               type_and_inserted_flag.second |= (bound_for_end != bound_for_start); // the range was extended unless this end and the start agree.
               ++bound_for_end;
               assert( type_and_inserted_flag.first == std::max(type_and_inserted_flag.first, this->getTypePart(*bound_for_end)) );
            }
            else {
               // must be a range now,
               // something was inserted if the distance between the bound (which was not a
               // range) and the start is larger than 2 elements, otherwise the key_end
               // existed already and is just turned into a range key now.
               type_and_inserted_flag.second |= baseKey(*bound_for_end)>baseKey(key_start)+2u;
               *bound_for_end=makeRangeKey(*bound_for_end);
            }
            *bound_for_end = this->updateTypePart(*bound_for_end,type_and_inserted_flag.first);
         }
         else if (bound_for_end-1 != bound_for_start ) {
            // advance the previous element and repurposed as new range end
            --bound_for_end;
            type_and_inserted_flag = std::make_pair(std::max(type_and_inserted_flag.first, this->getTypePart(*bound_for_end)),
                                                    true);
            *bound_for_end = makeRangeKey(this->updateTypePart(key_end, type_and_inserted_flag.first));
         }
         else {
            bound_for_end = this->insert(bound_for_end, makeRangeKey(key_end));
            bound_for_start=bound_for_end-1; // nothing should be erased
            type_and_inserted_flag.second=true;
         }
      }
      T_Key largest_erased_type = std::accumulate(bound_for_start,bound_for_end,type_and_inserted_flag.first,[](T_Key largest_type_part, T_Key a_key) {
         return std::max(largest_type_part, KeyRanges<T_Key,RANGE_BIT_MASK,MASK>::getTypePart(a_key));
      });
      if (largest_erased_type>type_and_inserted_flag.first) {
         type_and_inserted_flag = std::make_pair(largest_erased_type,true);
         *bound_for_end =this->updateTypePart(*bound_for_end,type_and_inserted_flag.first);
      }
      type_and_inserted_flag.second |= (bound_for_start+1 != bound_for_end);
      *bound_for_start = this->updateTypePart(*bound_for_start,type_and_inserted_flag.first);

      this->erase(bound_for_start+1,bound_for_end);
   }
   return type_and_inserted_flag.second;
}

#endif
