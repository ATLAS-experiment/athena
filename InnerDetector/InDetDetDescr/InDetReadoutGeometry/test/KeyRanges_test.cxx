/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
  */
#ifdef NDEBUG
#  undef NDEBUG
#endif

#include "InDetReadoutGeometry/KeyRanges.h"

#include <cassert>
#include <stdexcept>
#include <iostream>
#include <type_traits>
#include <cstring>

// test merging of key ranges
template <std::unsigned_integral T>
int test_mergingOfKeyRanges(bool verbose=false) {
   using KeyRanges_t = KeyRanges<T>;
   KeyRanges_t  build;
   T the_key_mask = KeyRanges_t::s_keyMask;
   T the_range_bit_mask = KeyRanges_t::s_rangeBitMask;
   T the_type_mask = KeyRanges_t::s_typeMask;
   // for debugging
   (void) the_key_mask;
   (void) the_range_bit_mask;
   (void) the_type_mask;

   std::vector< std::pair<unsigned int, unsigned int> > ranges{
      {2u,2u},
      {3u,4u}, // extent top
      {1u,4u}, // extent bottomg
      {0u,5u}, // extent top and bottom
      {10u,10u},
      {21u,21u},
      {15u,15u},
      {17u,17u},
      {19u,19u},
      {12u,12u},
      {12u,15u}, // turn into region
      {12u,21u}, // turn into larger region
      {23u,23u},
      {12u,21u}, // do nothing
      {31u,31u},
      {8u,24u},  // exntent top bottom and turn into larger region
      {29u,30u}, // add top connecting range
      {25u,26u}, // add bottom connecting range
      {27u,28u}, // add top bottom connecting range
      {36u,36u},
      {35u,35u},
      {34u,34u}
   };
   unsigned int max_val = std::accumulate( ranges.begin(), ranges.end(), 0u,
                                           [](unsigned int max_val, auto elm) {
                                              return std::max(max_val,std::max(elm.first,elm.second));
                                           })+1;
   if (verbose){
      std::cout << "upper range for scan " << max_val << std::endl;
   }
   for (auto [new_range,idx] : std::views::zip(ranges,std::views::iota(0ul,ranges.size()))) {
      if (verbose) {
         std::cout << "insert " << std::hex << new_range.first;
         if (new_range.first != new_range.second) {
            std::cout << " .. " << new_range.second;
         }
         std::cout << std::dec << std::endl;
      }
      build.insertKeyRange(new_range.first, new_range.second);
      // test that all numbers which are not excluded by any of the inserted ranges
      // is also excluded by the combined list and vice versa.
      for (unsigned int i=0; i<=max_val; ++i) {
         bool in_one_range=false;
         unsigned int range_idx=std::numeric_limits<unsigned int>::max(); // for debugging.
         for (auto [prev_range,prev_idx] : std::views::zip(ranges,std::views::iota(0ul,ranges.size()))) {
            if (i>=prev_range.first && i<=prev_range.second) {
               in_one_range=true;
               range_idx=prev_idx;
               break;
            }
            if (prev_idx==idx) break;
         }
         (void) range_idx;
         if (build.isInList(i)!= in_one_range) {
            throw std::runtime_error("mismatch individual ranges and merged list.");
         }
      }
   }
   if (verbose) {
      for (auto elm : build) {
         std::cout << " " << (KeyRanges_t::isRangeKey(elm) ? ".." : "") << KeyRanges_t::baseKey(elm) << "[" << std::hex << elm << std::dec << "]";
      }
      std::cout << std::endl;
   }
   return 0;
}

template <std::unsigned_integral T>
int test_mergingOfKeyRanges2(bool verbose=false) {
   using KeyRanges_t = KeyRanges<T>;
   KeyRanges_t  build;
   std::vector< std::pair<unsigned int, unsigned int> > ranges{
      {36u,36u},
      {35u,35u},
      {34u,34u},
      {31u,31u}
   };
   unsigned int max_val = std::accumulate( ranges.begin(), ranges.end(), 0u,
                                           [](unsigned int max_val, auto elm) {
                                              return std::max(max_val,std::max(elm.first,elm.second));
                                           })+1;
   if (verbose){
      std::cout << "upper range for scan " << max_val << std::endl;
   }
   for (auto [new_range,idx] : std::views::zip(ranges,std::views::iota(0ul,ranges.size()))) {
      build.insertKeyRange(new_range.first, new_range.second);
      if (verbose) {
         std::cout << idx << ":";
         for (auto elm : build ) {
            std::cout << " " << elm ;
         }
         std::cout << std::endl;
      }

      // test that all numbers which are not excluded by any of the inserted ranges
      // is also excluded by the combined list and vice versa.
      for (unsigned int i=0; i<=max_val; ++i) {
         bool in_one_range=false;
         for (auto [prev_range,prev_idx] : std::views::zip(ranges,std::views::iota(0ul,ranges.size()))) {
            if (i>=prev_range.first && i<=prev_range.second) {
               in_one_range=true;
               break;
            }
            if (prev_idx==idx) break;
         }
         if (build.isInList(i)!= in_one_range) {
            throw std::runtime_error("mismatch individual ranges and merged list.");
         }
      }
   }
   if (verbose) {
      for (auto elm : build) {
         std::cout << " " << (KeyRanges_t::isRangeKey(elm) ? ".." : "") << KeyRanges_t::baseKey(elm) << "[" << std::hex << elm << std::dec << "]";
      }
      std::cout << std::endl;
   }
   return 0;
}

// test KeyRanges container
template <std::unsigned_integral T>
int test_keyRanges(bool verbose) {
   using KeyRanges_t = KeyRanges<T>;
   std::vector< KeyRanges_t > keys  {
      { 1u, 4u, KeyRanges_t::makeRangeKey(6u), 9u},
      { 1u, KeyRanges_t::makeRangeKey(4u), 6u, 9u},
      { 1u, 4u, 6u, KeyRanges_t::makeRangeKey(9u)}
   };

   std::vector<std::vector<std::pair<unsigned int,bool> > > test{
      { {0u,false}, {1u,true}, {2u,false}, {3u,false}, {4u,true},{5u,true},{6u,true},{7u,false},{8u,false},{9u,true},{10u,false} },
      { {0u,false}, {1u,true}, {2u,true}, {3u,true}, {4u,true},{5u,false},{6u,true},{7u,false},{8u,false},{9u,true},{10u,false} },
      { {0u,false}, {1u,true}, {2u,false}, {3u,false}, {4u,true},{5u,false},{6u,true},{7u,true},{8u,true},{9u,true},{10u,false} }
   };

   if (verbose) {
      std::cout << std::hex << " range bit " << KeyRanges_t::s_rangeBitMask << " key_mask " << KeyRanges_t::s_keyMask <<  std::dec << std::endl;
   }
   if constexpr(std::is_same_v<T,unsigned int>) {
      assert( KeyRanges_t::s_rangeBitMask == (1u<<31));
      assert( KeyRanges_t::s_keyMask == static_cast<unsigned int>((1u<<31)-1));
   }
   else if constexpr(std::is_same_v<T,unsigned short>) {
      assert( KeyRanges_t::s_rangeBitMask == (1u<<15));
      assert( KeyRanges_t::s_keyMask == static_cast<unsigned int>((1u<<15)-1));
   }

   unsigned int n_checks=0;
   unsigned int n_marked=0;
   unsigned int n_unmarked=0;
   // test that inInList returns the expected result
   for (const auto &[key_list, test_list] : std::views::zip(keys,test) ){
      for (auto a_test : test_list) {
         bool is_marked = key_list.isInList(a_test.first);
         if (is_marked != a_test.second) {
            throw std::runtime_error("mismatch.");
         }
         n_marked += is_marked;
         n_unmarked += (!is_marked);
         ++n_checks ;
      }
   }
   if (verbose) {
      std::cout << "checks " << n_checks << " marked " << n_marked << " unmarked " << n_unmarked << std::endl;
   }
   return 0;
}

template <std::unsigned_integral T>
struct KeyHelper {
   static constexpr T COL_SHIFT=8;
   static constexpr T COL_MASK=0x7f<<COL_SHIFT;
   static constexpr T ROW_SHIFT=0;
   static constexpr T ROW_MASK=0x7f<<ROW_SHIFT;
   static T makeKey(T col, T row) { return static_cast<T>(((col<<COL_SHIFT) & COL_MASK)| ((row<<ROW_SHIFT) & ROW_MASK)); }
   static T getColumn(T key) { return ((key & COL_MASK)>>COL_SHIFT);};
   static T getRow(T key) { return ((key & ROW_MASK)>>ROW_SHIFT);};
   enum Limits {
      kColMin,
      kColMax,
      kRowMin,
      kRowMax
   };
   std::array<T,4> limits{1,100,1,100};

   T getMinColumn() const { return limits[kColMin]; }
   T getMaxColumn() const { return limits[kColMax]; }
   T getMinRow() const { return limits[kRowMin]; }
   T getMaxRow() const { return limits[kRowMax]; }
   T prevKey(T key) const {
      auto col = getColumn(key);
      auto row = getRow(key);
      if (row<=this->getMinRow()) {
         if (col>this->getMinColumn()) {
            --col;
            row=this->getMaxRow();
         }
      }
      else {
         --row;
      }
      return makeKey(col,row);
   }
   T nextKey(T key) const {
      auto col = getColumn(key);
      auto row = getRow(key);
      if (row>=this->getMaxRow()) {
         if (col<this->getMaxColumn()) {
            ++col;
            row=this->getMinRow();
         }
      }
      else {
         ++row;
      }
      return makeKey(col,row);
   }
};

template <std::unsigned_integral T>
int test_rowExtension(bool verbose) {
   using KeyRanges_t = KeyRanges<T>;
   KeyHelper<T> helper{1,15,1,15};
   std::vector< std::array<T,4> > coordinate_ranges{
      {3,3,3,3},  // single key
      {3,5,3,7},  // range key
      {4,helper.getMinRow(),4,7},   // range key bottom column
      {4,11,4,helper.getMaxRow()},  // range key top column
      {3,4,3,4},  // merge isolated keys
      {3,11,3,helper.getMaxRow()}, // merge with next column
      {5,helper.getMinColumn(),5,static_cast<T>(helper.getMinColumn()+3)},  // merge with prev column
      {5,9,5,9}, // isolated key
      {5,11,5,13},     // range close to top max row
      {6,helper.getMinRow(),6,5}, // range at bottom
      {6,11,6,helper.getMaxRow()}, // range at top
      {7,3,7,5}, // range close to bottom
      {5,13,5,helper.getMaxRow()}, // merge with next column
      {7,helper.getMinRow(),7,3},  // merge with prev column
      {7,11,7,13}, // close to top
      {8,3,8,5}, // close to bottom
      {7,12,8,4}, // merge
      {8,11,8,13}, // close to top
      {9,3,9,5}, // close to bottom
      {8,11,9,5}, // merge
      {9,11,9,13}, // close to top
      {10,3,10,5}, // close to bottom
      {9,9,10,7} // merge
   };
   std::vector<T> result {
      helper.makeKey(3,3), KeyRanges_t::makeRangeKey(helper.makeKey(3,7)),
      helper.makeKey(3,11), KeyRanges_t::makeRangeKey(helper.makeKey(4,7)),
      helper.makeKey(4,11), KeyRanges_t::makeRangeKey(helper.makeKey(5,4)),
      helper.makeKey(5,9),
      helper.makeKey(5,11), KeyRanges_t::makeRangeKey(helper.makeKey(6,5)),
      helper.makeKey(6,11), KeyRanges_t::makeRangeKey(helper.makeKey(7,5)),
      helper.makeKey(7,11), KeyRanges_t::makeRangeKey(helper.makeKey(8,5)),
      helper.makeKey(8,11), KeyRanges_t::makeRangeKey(helper.makeKey(9,5)),
      helper.makeKey(9,9), KeyRanges_t::makeRangeKey(helper.makeKey(10,7))
   };
   KeyRanges_t ranges;
   auto insert=[](const KeyHelper<T> &helper, T key_start, T key_end, KeyRanges_t &ranges) {
      KeyRanges_t before=ranges;
      bool inserted_something = ranges.insertKeyRange( key_start,key_end, helper.prevKey(key_start), helper.nextKey(key_end));
      assert(inserted_something == (before != ranges));
   };
   for (auto [elm,idx] : std::views::zip(coordinate_ranges,std::views::iota(0ul,coordinate_ranges.size()))) {
      if (verbose) {
         auto key_start = helper.makeKey(elm[0],elm[1]);
         auto key_end = helper.makeKey(elm[2],elm[3]);
         std::cout << "rowExtension test: " << idx << "| insert "
                   << "  " << elm[0] << "," << elm[1] << " .. " << elm[2] << "," << elm[3]
                   << " -> " << std::hex
                   << "(" << helper.prevKey(key_start) << "<)" << key_start << " .. " << key_end << "(<" << helper.nextKey(key_end) << ")"
                   << std::dec
                   << std::endl;
      }
      insert( helper, helper.makeKey(elm[0],elm[1]), helper.makeKey(elm[2],elm[3]), ranges);
      if (verbose) {
         std::cout << "rowExtension test: " << idx << "|" << std::hex;
         for (auto elm : ranges) {
            std::cout << " " << elm;
         }
         std::cout << std::dec << std::endl;
      }
   }
   assert( ranges == result );
   return 0;
}

template <std::unsigned_integral T>
int test_rangeType([[maybe_unused]] bool verbose) {
   static constexpr auto range_bit=std::bit_width(std::numeric_limits<T>::max())-5;
   static constexpr auto range_bit_mask=T{1u}<<range_bit;
   static constexpr auto base_mask=static_cast<T>(range_bit_mask - T{1u});
   using KeyRanges_t = KeyRanges<T, range_bit_mask, base_mask>;
   T the_key_mask = KeyRanges_t::s_keyMask;
   T the_range_bit_mask = KeyRanges_t::s_rangeBitMask;
   T the_type_mask = KeyRanges_t::s_typeMask;
   // for debugging
   (void) the_key_mask;
   (void) the_range_bit_mask;
   (void) the_type_mask;

   static constexpr T maxRow=30; // max valid row (inclusive)
   static constexpr T colShift = 6;
   static constexpr T rowShift = 0;
   static constexpr T colMask = static_cast<unsigned int>(((1<<5)-1)<<colShift);
   static constexpr T rowMask = static_cast<unsigned int>(((1<<6)-1)<<rowShift);
   auto makeKey=[&](T col, T row, T type) {
      assert(row<=maxRow);
      assert(col<(colMask>>colShift));
      T base_key=(col<<colShift)|row;
      assert( KeyRanges_t::baseKey(base_key) == base_key );
      auto type_part = KeyRanges_t::makeTypePart(type);
      assert( KeyRanges_t::getTypePart(type_part) == type_part );
      return KeyRanges_t::updateTypePart(base_key,type_part);
   };
   auto nextKey=[&](T key) {
      T row=(key & rowMask) >> rowShift;
      T col=(key & colMask) >> colShift;
      if (row<rowMask || col<(colMask>>colShift)) {
         ++row;
         if (row >maxRow) {
            row=0;
            ++col;
         }
      }
      return makeKey(col,row,T{});
   };
   auto prevKey=[&](T key) {
      T row=(key & rowMask) >> rowShift;
      T col=(key & colMask) >> colShift;
      if (row>0 || col>0) {
         if (row == 0) {
            row=maxRow;
            --col;
         }
         else {
            --row;
         }
      }
      return makeKey(col,row,T{});
   };
   auto adjacent=[&](T a, T b) -> bool {
      a=KeyRanges_t::baseKey(a);
      b=KeyRanges_t::baseKey(b);
      return a<=b ? b<=nextKey(a) : a<=nextKey(b);
   };
   auto insertKey=[&](T key_start, T key_end, KeyRanges_t &ranges) {
      KeyRanges_t before=ranges;
      assert( KeyRanges_t::baseKey(key_start) <= KeyRanges_t::baseKey(key_end) );
      auto prev_key = prevKey(key_start);
      auto next_key = nextKey(key_start);

      // auto prev_key = (KeyRanges_t::baseKey(key_start)>0 ? KeyRanges_t::baseKey(key_start)-T{1u} : KeyRanges_t::baseKey(key_start));
      // auto next_key = (KeyRanges_t::baseKey(key_end) < KeyRanges_t::s_keyMask ? KeyRanges_t::baseKey(key_end)+T{1u} : KeyRanges_t::baseKey(key_end));
      bool inserted_something = ranges.insertKeyRange( key_start,key_end, prev_key, next_key);
      assert(inserted_something == (before != ranges));
   };

   std::vector<T> insert{
      makeKey(0,10,1),
      makeKey(0,11,2), // increase type of range when top extending
      makeKey(0,12,1),
      makeKey(0,9,3),  // increase type of range when bottom extending
      makeKey(0,8,1),
      makeKey(0,14,1),
      makeKey(0,13,4), // increase type by connecting ranges
      makeKey(0,15,5),
      makeKey(0,14,1), // propagate larger top type of connected range
      makeKey(0,6,5),
      makeKey(0,7,1), // propagate larger bottom type of connected range
      makeKey(0,17,1),
      makeKey(0,16,6), // propagate larger type to top and bottom
      makeKey(0,29,1),
      makeKey(1,0,5),
      makeKey(1,1,6),  // prop to bottom
      makeKey(0,30,2)  // propagate top across gap
   };

   KeyRanges_t defects;
   for (auto [insert_one,idx] : std::views::zip(insert,std::views::iota(0ul,insert.size()))) {

      auto lower_bound = defects.lower_bound(insert_one);
      T upper_key = (lower_bound != defects.end() ? *lower_bound : std::numeric_limits<T>::max());
      T lower_key = (lower_bound != defects.begin() ? *(lower_bound-1) : std::numeric_limits<T>::max());

      T largest_type = KeyRanges_t::getTypePart(insert_one);
      if (lower_bound != defects.end() && KeyRanges_t::isRangeKey(*lower_bound)) {
         largest_type=std::max(largest_type, KeyRanges_t::getTypePart(*lower_bound));
         assert( lower_bound != defects.begin());
         assert( KeyRanges_t::getTypePart(*lower_bound) == KeyRanges_t::getTypePart(*(lower_bound-1)));
      }
      else {
         if (adjacent(upper_key, insert_one)) {
            largest_type=std::max(largest_type, KeyRanges_t::getTypePart(upper_key));
         }
         if (adjacent(lower_key, insert_one)) {
            largest_type=std::max(largest_type, KeyRanges_t::getTypePart(lower_key));
         }
      }

      insertKey(insert_one,insert_one, defects);
      auto defect_iter = defects.lower_bound(insert_one);
      assert(defect_iter != defects.end());
      // the type is larger or equal than the type of the inserted key
      assert(KeyRanges_t::getTypePart(*defect_iter )==largest_type);
   }
   return 0;
}


int main(int argc, char **argv) {
   bool verbose=argc>1 && strcmp(argv[1],"-v")==0;

   int ret=0;
   ret |= test_keyRanges<unsigned int>(verbose);
   ret |= test_keyRanges<unsigned short>(verbose);
   ret |= test_mergingOfKeyRanges<unsigned int>(verbose);
   ret |= test_mergingOfKeyRanges<unsigned short>(verbose);
   ret |= test_mergingOfKeyRanges2<unsigned int>(verbose);
   ret |= test_mergingOfKeyRanges2<unsigned short>(verbose);
   ret |= test_rowExtension<unsigned short>(verbose);
   ret |= test_rowExtension<unsigned int>(verbose);
   ret |= test_rangeType<unsigned short>(verbose);
   ret |= test_rangeType<unsigned int>(verbose);
   return ret;
}
