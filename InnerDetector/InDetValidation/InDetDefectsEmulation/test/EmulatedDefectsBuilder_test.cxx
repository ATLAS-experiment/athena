/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
  */
// test building emulated defects.
// will test that connected or overlapping defects and defect ranges are correctly merged
// into larger ranges.
// also test that defects which are marked as defect in the defect-range container are really identified
// as defects and cells outside this range are not identified as defects.
#ifdef NDEBUG
#  undef NDEBUG
#endif
#include <utility>
#include <vector>
#include <algorithm>
#include <ranges>
#include "CxxUtils/checker_macros.h"

// not executed in MT and only changed in main by arg
bool gVerbose ATLAS_THREAD_SAFE=false;

// for compatibility with SiDetectorElement
#include "ReadoutGeometryBase/InDetDD_Defs.h"
#include "ReadoutGeometryBase/DetectorDesign.h"
#include "PixelReadoutGeometry/PixelModuleDesign.h"
#include "PixelReadoutGeometry/PixelCircuitCoordinateTransforms.h"

#include <cstdint>
#include <limits>
#include <tuple>
#include <iostream>
#include <cstring>

#include "../src/PixelModuleHelper.h"
#include "../src/ModuleKeyHelper.h"
#include "../src/EmulatedDefects.h"

template <class T_KeyHelper, class T_Coordinates>
auto makeKey(const T_KeyHelper &helper, const T_Coordinates &coordinates) {
   if constexpr(std::is_same_v<T_Coordinates, std::array<int16_t,2> >) {
      assert(coordinates[0]>=0 && coordinates[1]>=0);
      return helper.makeDefectKey(static_cast<unsigned int>(coordinates[0]),static_cast<unsigned int>(coordinates[1]));
   }
   if constexpr(std::is_same_v<T_Coordinates, std::array<uint16_t,2> >) {
      return helper.makeDefectKey(coordinates[0],coordinates[1]);
   }
   else if constexpr(std::is_same_v<T_Coordinates, std::array<int16_t,1> >) {
      assert(coordinates[0]>=0);
      return helper.makeDefectKey(static_cast<unsigned int>(coordinates[0]),0u);
   }
   else if constexpr(std::is_same_v<T_Coordinates, std::array<uint16_t,1> >) {
      return helper.makeDefectKey(coordinates[0],0u);
   }
   else if constexpr(std::is_same_v<T_Coordinates, int16_t>) {
      assert( coordinates>=0);
      return helper.makeDefectKey(static_cast<unsigned int>(coordinates), 0u);
   }
   else if constexpr(std::is_same_v<T_Coordinates, uint16_t>) {
      return helper.makeDefectKey(coordinates, 0u);
   }
}

template <typename T_ModuleHelper>
struct Traits {
   using KeyRanges_t = KeyRanges< typename T_ModuleHelper::KEY_TYPE,
                                  T_ModuleHelper::RANGE_FLAG_MASK,
                                  T_ModuleHelper::CHIP_MASK | T_ModuleHelper::ROW_MASK | T_ModuleHelper::COL_MASK>;
};


template <class T_KeyHelper, typename T_Coordinates>
void addSingleDefect(const T_KeyHelper &key_helper, const T_Coordinates &coordinates, typename Traits<T_KeyHelper>::KeyRanges_t  &defects) {
   auto key = makeKey(key_helper, coordinates) | T_KeyHelper::makeDefectTypeKey(0u);
   if (gVerbose) {
      std::cout << std::hex << "add single defect (" << key_helper.prevKey(key) << "<) " << key << " (<" <<  key_helper.nextKey(key) <<")" << std::endl;;
   }
   defects.insertKeyRange(key, key, key_helper.prevKey(key),key_helper.nextKey(key));
}

template <class T_KeyHelper, typename T_Coordinates>
void addRangeDefect(const T_KeyHelper &key_helper,
                    T_Coordinates coordinates_start,
                    T_Coordinates coordinates_end,
                    unsigned int defect_type,
                    typename Traits<T_KeyHelper>::KeyRanges_t &defects) {
   auto defect_type_key = T_KeyHelper::makeDefectTypeKey(defect_type);
   std::pair<typename T_KeyHelper::KEY_TYPE,typename  T_KeyHelper::KEY_TYPE> keys {
      makeKey(key_helper, coordinates_start) | defect_type_key,
      makeKey(key_helper, coordinates_end) | defect_type_key
   };
   if (key_helper.makeBaseKey(keys.first)>key_helper.makeBaseKey(keys.second)) {
      std::swap(keys.first,keys.second);
      std::swap(coordinates_start,coordinates_end);
   }
   if (gVerbose) {
      std::cout << "Insert range defect " << std::hex << "(" << key_helper.prevKey(keys.first) << ")" << keys.first
                << " .. " << keys.second << "(" << key_helper.nextKey(keys.second) << ")" << std::dec
                << " | " << coordinates_start[0] << "," << coordinates_start[1] << coordinates_end[0] << "," << coordinates_end[1]
                << std::endl;
   }
   defects.insertKeyRange(keys.first,
                          keys.second,
                          key_helper.prevKey(keys.first),
                          key_helper.nextKey(keys.second));
}


template <class T_KeyHelper, typename T_Coordinates>
void addCoreColumnDefect(const T_KeyHelper &key_helper, const T_Coordinates &coordinates, typename Traits<T_KeyHelper>::KeyRanges_t &defects) {
   auto defect_type = T_KeyHelper::makeDefectTypeKey(2u);
   auto key = T_KeyHelper::makeRangeForMask(makeKey(key_helper, coordinates),key_helper.masks()[1] ) | defect_type;
   defects.insertKeyRange(key);
}

template <class T_KeyHelper>
void dumpDefects(const T_KeyHelper &key_helper, const typename Traits<T_KeyHelper>::KeyRanges_t &defects) {
   for (auto iter = defects.begin(); iter != defects.end(); ++iter) {
      auto key = *iter;
      std::cout << (iter != defects.begin() && !key_helper.isRangeKey(key) ? "\n" : "" )
                << (iter - defects.begin()) << " : "
                << (key_helper.isRangeKey(key) ? " .. " : "")
                << key_helper.getChip(key) << " " << key_helper.getColumn(key) << " " << key_helper.getRow(key)
                << " (" << key_helper.getDefectType(key) << ")";
   }
   if (!defects.empty()) {
      std::cout << std::endl;
   }
}

namespace Dbg {
   void dump( const InDet::PixelModuleHelper &helper, const Traits<InDet::PixelModuleHelper>::KeyRanges_t &defects) {
      dumpDefects(helper, defects);
   }

   void dumpCoords( const std::vector<std::array< int16_t,2> > &coords) {
      for (const auto &elm : coords) {
         std::cout << elm[0] << " " << elm[1] << std::endl;
      }
   }
}

std::array<int16_t,2> makeCoordinates(unsigned int row, unsigned int col) {
   assert( row < std::numeric_limits<int16_t>::max() && col < std::numeric_limits<int16_t>::max());
   return std::array<int16_t,2>{static_cast<int16_t>(row),static_cast<int16_t>(col)};
}

void singleInsertTest(const InDet::PixelModuleHelper &helper,
                      const std::vector< std::array<int16_t,2> > &insert,
                      const std::vector<InDet::PixelModuleHelper::KEY_TYPE>  &result) {
   Traits<InDet::PixelModuleHelper>::KeyRanges_t  defects;
   for (const auto &coord : insert) {
      if (gVerbose)  {
         std::cout << "insert " << coord[0] << " " << coord[1] << std::endl;
      }
      addSingleDefect( helper, coord, defects );
   }
   if (gVerbose) {
      dumpDefects(helper, defects);
   }
   assert( defects == result);
   for (const auto &coord : insert) {
      InDet::PixelModuleHelper::KEY_TYPE key = makeKey(helper, coord);
      assert(defects.isInList(key));
   }
}

void rangeInsertTest(const InDet::PixelModuleHelper &helper,
                     const std::vector< std::tuple< std::array<int16_t,2>, std::array<int16_t,2>, unsigned int > > &insert,
                     const std::vector<InDet::PixelModuleHelper::KEY_TYPE> &result) {
   if (gVerbose) {
      std::cout << "rangeInsertTest" << std::endl;
   }
   Traits<InDet::PixelModuleHelper>::KeyRanges_t defects;
   for (const auto &coord : insert) {
      if (gVerbose)  {
         if (std::get<0>(coord) == std::get<1>(coord) ) {
            std::cout << "insert " << std::get<0>(coord)[0] << " " << std::get<0>(coord)[1] << " type " << std::get<2>(coord) << std::endl;
         }
         else {
            std::cout << "insert " << std::get<0>(coord)[0] << " " << std::get<0>(coord)[1]
                      << " .. " << std::get<1>(coord)[0] << " " << std::get<1>(coord)[1]
                      << " type " << std::get<2>(coord) << std::endl;
         }
      }
      addRangeDefect( helper, std::get<0>(coord), std::get<1>(coord), std::get<2>(coord), defects );
   }
   if (gVerbose) {
      dumpDefects(helper, defects);
   }
   if (defects != result ) {
      if (defects.size() != result.size()) {
          assert( defects == result);
      }
      else {
         bool defect_type_differs=false;
         for (auto [ref,test] : std::views::zip(result,defects) ) {
            if (ref != test) {
               if (   helper.makeBaseKey(ref)!=helper.makeBaseKey(test)
                   || helper.isRangeKey(ref)!=helper.isRangeKey(test)) {
                  assert(ref == test);
               }
               else {
                  defect_type_differs=true;
               }
            }
         }
         if (defect_type_differs) {
            std::cout << "WARNING defect type differ. Ref: ";
            for (const auto ptr : std::array<const std::vector< InDet::PixelModuleHelper::KEY_TYPE> *,2>{&result, &defects}) {
               for (auto key : *ptr) {
                  std::cout << (helper.isRangeKey(key) ? " .. " : " ")
                            << std::hex << key << std::dec
                            << "(" << helper.getDefectType(key) << ")";
               }
               std::cout << std::endl;
            }
         }
      }

   }
   // assert( defects == result);

   // test that coords inside an inserted range are marked defect and that coords just outside those ranges are not defect
   // (provided they are not enclosed by some other range)
   for (const auto &coord : insert) {
      {
         InDet::PixelModuleHelper::KEY_TYPE key = makeKey(helper, std::get<0>(coord));
         assert(defects.isInList(key));
      }
      {
         InDet::PixelModuleHelper::KEY_TYPE key = makeKey(helper, std::get<1>(coord));
         assert(defects.isInList(key));
      }

      // compute coordinates just outside this range
      std::array<std::array<int16_t,2>, 2> outside_range{
         std::get<0>(coord),
         std::get<1>(coord)
      };
      // order by larger column or smaller row (hw rows are inverted)
      if (   outside_range[0][1]>outside_range[1][1]
          || (   outside_range[0][1]==outside_range[1][1]
              && outside_range[0][0]<outside_range[1][0])) {
         std::swap(outside_range[0],outside_range[1]);
      }

      if (static_cast<unsigned int>(outside_range[0][0])==helper.rowsPerCircuit()) {
         if (outside_range[0][1]>0) {
            outside_range[0][0]=helper.rowsPerCircuit()-1;
            outside_range[0][1]-=1;
         }
      }
      else {
         outside_range[0][0]-=1;
      }
      outside_range[1][0]+=1;
      if (outside_range[1][0]==0) {
         if (static_cast<unsigned int>(outside_range[1][1])<helper.columnsPerCircuit()) {
            outside_range[1][0]=0;
            outside_range[1][1]+=1;
         }
         else {
            // otherwise ignore
            outside_range[1][0]-=1;
         }
      }
      for (auto test_coord : outside_range) {
         if (outside_range[0][0]<0 || outside_range[1][0]<0) continue;
         bool in_a_range=false;
         InDet::PixelModuleHelper::KEY_TYPE key = makeKey(helper, test_coord);
         if (gVerbose) {
            std::cout << " test  key " << std::hex << key << std::dec << std::endl;
            for (const auto &other : insert) {
               InDet::PixelModuleHelper::KEY_TYPE start_key = makeKey(helper, std::get<0>(other));
               InDet::PixelModuleHelper::KEY_TYPE end_key = makeKey(helper, std::get<1>(other));
               if (std::get<0>(other) == std::get<1>(other) ) {
                  std::cout << "inserted " << std::get<0>(other)[0] << " " << std::get<0>(coord)[1] << " type " << std::get<2>(other)
                            << " -> " << std::hex << start_key << std::dec << std::endl;
               }
               else {
                  std::cout << "inserted " << std::get<0>(other)[0] << " " << std::get<0>(other)[1]
                            << " .. " << std::get<1>(other)[0] << " " << std::get<1>(other)[1]
                            << " type " << std::get<2>(other)
                            << " -> " << std::hex << start_key << " .. " << end_key
                            << std::dec << std::endl;
               }
            }
         }
         for (const auto &other : insert) {
            InDet::PixelModuleHelper::KEY_TYPE start_key = makeKey(helper, std::get<0>(other));
            InDet::PixelModuleHelper::KEY_TYPE end_key = makeKey(helper, std::get<1>(other));
            if (helper.makeBaseKey(start_key)>helper.makeBaseKey(end_key)) {
               std::swap(end_key,start_key);
            }
            in_a_range |= (key>=start_key && key<=end_key);
            if (gVerbose) {
               std::cout << std::hex << key << " | " << start_key
                         << (Traits<InDet::PixelModuleHelper>::KeyRanges_t::isRangeKey(start_key) ? "*" : "")
                         << " .. " << end_key
                         << (Traits<InDet::PixelModuleHelper>::KeyRanges_t::isRangeKey(end_key) ? "*" : "")
                         << " -> " << in_a_range << std::endl;
            }
            if (in_a_range) break;
         }
         assert(defects.isInList(key) == in_a_range);
      }
   }

}

template <typename T>
std::ostream &operator << (std::ostream &out, const std::array<T,2> &coords) {
   for (auto [elm,idx] : std::views::zip(coords,std::views::iota(0ul,coords.size())) ) {
      out << (idx>0 ? "," : "") << elm;
   }
   return out;
}

template <typename T>
std::ostream &operator << (std::ostream &out, const std::tuple<std::array<T,2>, std::array<T,2>, unsigned int> &triplet) {
   out << std::get<0>(triplet) << " " << std::get<1>(triplet) << " " << std::get<2>(triplet);
   return out;
}

template <typename T>
std::vector<T> extend(bool at_start, const T &start_elm, bool at_end, const T &end_elm, unsigned int option, std::vector<T> &&in) {
   if (option & 1) {
      if (gVerbose) {
         std::cout << "extend by start element " << (at_start ? " at start " : "") << start_elm << " |";
      }
      in.insert( (at_start ? in.begin() : in.end()), start_elm);
   }
   if (option & 2) {
      if (gVerbose) {
         std::cout << "extend by end element " << (at_end ? " at end " : "") << end_elm << " |";
      }
      in.insert( (at_end ? in.end() : in.begin()), end_elm);
   }
   if (gVerbose) {
      for (auto elm : in) {
         std::cout << " " << std::hex << elm << std::dec;
      }
      std::cout << std::endl << std::flush;
   }
   return in;
}

std::array<int16_t,2> shiftRow( const InDet::PixelModuleHelper &helper,
                                int row_offset,
                                std::array<int16_t,2> coordinates
                                ) {
   std::array<int16_t,2> tmp { static_cast<int16_t>(coordinates[0] + static_cast<int16_t>(row_offset)) ,coordinates[1] };
   if (tmp[0]<0) {
      tmp[0]+=helper.rowsPerCircuit();
      tmp[1]+=1;
   }
   else if (static_cast<unsigned int>(tmp[0])>=helper.rowsPerCircuit()) {
      tmp[0]-=helper.rowsPerCircuit();
      tmp[1]-=1;
   }
   assert( tmp[0]>=0 && tmp[1]>=0 );
   return tmp;
}

int main(int argc, char **argv) {
   for (unsigned int arg_i=1; arg_i<static_cast<unsigned int>(argc); ++arg_i) {
      if (strcmp(argv[arg_i],"-v")==0) {
         gVerbose=true;
      }
      else {
         std::cerr << "ERROR unhandled argument " << argv[arg_i] << "\n"
                   << "USAGE " << argv[0] << " [-v]" << std::endl;
         return 0;
      }
   }
   auto moduleLayout = InDetDD::PixelModuleLayout::kITkQuad;
   // create something does not have to be correct but the number of circuits and cells per column/row matters
   InDetDD::PixelModuleDesign pixel_design(.2,
                                           2 /* circuitsPerColumn*/,
                                           2 /* circuitsPerRow*/,
                                           400 /*cellColumnsPerCircuit*/,
                                           384 /*cellRowsPerCircuit*/,
                                           400 /*diodeColumnsPerCircuit*/,
                                           384 /*diodeRowsPerCircuit*/,
                                           InDetDD::PixelDiodeTree(InDetDD::PixelDiodeTree::Vector2D(400,384)),
                                           InDetDD::electrons,
                                           -1 /*readoutSide*/,
                                           false /*is3D*/,
                                           InDetDD::Undefined /* DetectorType */,
                                           InDetDD::PixelReadoutTechnology{},
                                           createPixelCircuitToDiodeCoordinateTransform(moduleLayout),
                                           createPixelDiodeToCircuitCoordinateTransform(moduleLayout)
                                           );


   InDet::PixelModuleHelper pixel_key_helper(pixel_design);

   Traits<InDet::PixelModuleHelper>::KeyRanges_t pixel_defects;

   // simple single insertion tests
   for (unsigned int option=0; option<4; ++option) {
      singleInsertTest(pixel_key_helper,
                       extend(true, makeCoordinates(56u,0u),
                              true, makeCoordinates(63u,0u),
                              option,
                              std::vector< std::array<int16_t,2> >{
                                 makeCoordinates(59u,0u),
                                 makeCoordinates(60u,0u),
                                 makeCoordinates(58u,0u)
                              } ),
                       extend(false, pixel_key_helper.makeKey(false,0,0,383-56),
                              false, pixel_key_helper.makeKey(false,0,0,383-63),
                              option,
                              std::vector< InDet::PixelModuleHelper::KEY_TYPE > {
                                 pixel_key_helper.makeKey(false,0,0,383-60),
                                 pixel_key_helper.makeKey(true,0,0,383-58)
                              }
                              ));
      singleInsertTest(pixel_key_helper,
                       extend(true, makeCoordinates(56u,0u),
                              true, makeCoordinates(63u,0u),
                              option,
                              std::vector< std::array<int16_t,2> >{
                                 makeCoordinates(59u,0u),
                                 makeCoordinates(60u,0u),
                                 makeCoordinates(61u,0u)
                              } ),
                       extend(false, pixel_key_helper.makeKey(false,0,0,383-56),
                              false, pixel_key_helper.makeKey(false,0,0,383-63),
                              option,
                              std::vector< InDet::PixelModuleHelper::KEY_TYPE > {
                                 pixel_key_helper.makeKey(false,0,0,383-61),
                                 pixel_key_helper.makeKey(true,0,0,383-59)
                              }
                              ));
   }

   {
      // test single defect insertion
      // start from different base coordinates : inside a cricuit
      // and at the edge of a circuit at the top row (circuit coordinates)
   std::array< std::array<int16_t,2>,2 > bases {
      //      makeCoordinates(pixel_key_helper.rowsPerCircuit()-2,1u),
      ///      makeCoordinates(pixel_key_helper.rowsPerCircuit()-2,pixel_key_helper.columnsPerCircuit()-1),
      makeCoordinates(1u,1u),
      makeCoordinates(1u,pixel_key_helper.columnsPerCircuit()-1),
   };
   for (auto elm : bases) {
      // shift the base by some rows up
      for (int offset_i=0; offset_i<3; ++offset_i) {
         auto base = shiftRow(pixel_key_helper, offset_i, elm);

         // row offset for the inserted defects
         std::vector<std::array<int,3> > shifts{
            std::array<int,3>{0,1,2},
            std::array<int,3>{0,-1,1},
            std::array<int,3>{0,1,-1}
         };
         for (auto shift : shifts ) {
            for (unsigned int option=0; option<4; ++option) {

               std::array< std::array<int16_t,2> ,5 > pos {
                  shiftRow( pixel_key_helper, -3, base),
                  shiftRow( pixel_key_helper, shift[0], base),
                  shiftRow( pixel_key_helper, shift[1], base),
                  shiftRow( pixel_key_helper, shift[2], base),
                  shiftRow( pixel_key_helper, +5, base)
               };

               std::array<InDet::PixelModuleHelper::KEY_TYPE,5> key;
               unsigned int idx=0;
               for (const auto &a_pos : pos) {
                  key[idx++] = pixel_key_helper.makeDefectKey(a_pos[0],a_pos[1]);
               }
               std::array<unsigned int,5> index{0,1,2,3,4};
               assert( key.size() == pos.size() && index.size()==key.size());
               std::sort( index.begin(), index.end(),[&key](unsigned int &a,
                                                            unsigned int &b) {
                  return key.at(a)<key.at(b);
               });
               if (gVerbose) {
                  std::cout << "singleInsertTest keys :" << std::hex;
                  for (auto elm : key) {
                     std::cout << " " << elm;
                  }
                  std::cout << std::dec << std::endl;
               }

               singleInsertTest(pixel_key_helper,
                                extend(true, pos.at(index[0]), true, pos.at(index[4]), option,
                                       std::vector< std::array<int16_t,2> >{pos.at(index.at(1)),pos.at(index.at(2)), pos.at(index.at(3))}),
                                extend(true, key.at(index.at(0)), true, key.at(index.at(4)),
                                       option,
                                       std::vector< InDet::PixelModuleHelper::KEY_TYPE > { key.at(index.at(1)),
                                                                                           InDet::PixelModuleHelper::makeRangeKey(key.at(index.at(3)))}
                                       ));
            }
         }
      }
   }
   }

   {
   // add range after/before ramge
   // add range after/before single
   // add iso range, iso range, single dist.
   // add iso range, iso range, range dist.

   // base defect coordinate at the bottom or top row
   std::vector< std::array<int16_t,2> > bases {
      makeCoordinates(pixel_key_helper.rowsPerCircuit()-3,1u),
      makeCoordinates(0,5u),
      //      makeCoordinates(pixel_key_helper.rowsPerCircuit()-2,pixel_key_helper.columnsPerCircuit()-1),
   };
   for (auto elm : bases) {
      // sfhit base coordinates by some rows up
      for (int offset_i=0; offset_i<3; ++offset_i) {
         auto base = shiftRow(pixel_key_helper, offset_i, elm);

         // defintiions of range insertions
         std::vector< std::vector< std::pair<unsigned int, int> > > tests {
            std::vector<std::pair<unsigned int, int> >{ std::make_pair(3u,0), std::make_pair(3u,3)},     // range after range
            std::vector<std::pair<unsigned int, int> >{ std::make_pair(3u,0), std::make_pair(3u,-3)},    // range before range
            std::vector<std::pair<unsigned int, int> >{ std::make_pair(1u,0), std::make_pair(3u,1)},     // range after single
            std::vector<std::pair<unsigned int, int> >{ std::make_pair(1u,0), std::make_pair(3u,-3)},    // range before single
            std::vector<std::pair<unsigned int, int> >{ std::make_pair(3u,0),
                                                        std::make_pair(3u,6),
                                                        std::make_pair(3u,3)},     // iso range after iso range, fill with range
            std::vector<std::pair<unsigned int, int> >{ std::make_pair(6u,0),
                                                        std::make_pair(3u,1)},
            std::vector<std::pair<unsigned int, int> >{ std::make_pair(3u,6),
                                                        std::make_pair(3u,0),
                                                        std::make_pair(3u,3)},     // iso range before iso range, fill with range
            std::vector<std::pair<unsigned int, int> >{ std::make_pair(3u,0),
                                                        std::make_pair(3u,4),
                                                        std::make_pair(1u,3)}     // iso range after iso range, fill with single

         };

         // create some addition range insertion tests:
         // test range merging
         // iso single + iso ranges, envelop range starting before, at, after single or range
         // iso single + iso ranges, envelop range ending before, at, after single or range
         // full envelop
         std::vector<std::pair<unsigned int, int> > enclosed{
               std::make_pair(3u,2),
               std::make_pair(1u,6),
               std::make_pair(3u,8),
               std::make_pair(1u,12),
               std::make_pair(3u,14),
               std::make_pair(1u,18)};
         std::array<std::pair<unsigned int, unsigned int>,4 > subrange {
            std::make_pair(0,0),   // range single
            std::make_pair(1,0),   // single single
            std::make_pair(0,1),   // range range
            std::make_pair(1,1)    // single range
         };

         std::array<int,4> offset {-2,-1,0,1};
         for (auto an_offset_start : offset) {
            for (auto an_offset_end : offset) {
               for (auto a_sub_range : subrange) {
                  auto tmp = enclosed;
                  for (unsigned int i=0; i<a_sub_range.first; ++i) {
                     tmp.erase(tmp.begin());
                  }
                  for (unsigned int i=0; i<a_sub_range.second; ++i) {
                     if (!tmp.empty()) {
                        tmp.erase(tmp.end()-1);
                     }
                  }
                  unsigned int first_pos = tmp.front().second +an_offset_start;
                  unsigned int last_pos = tmp.back().second + tmp.back().first -1 - an_offset_end;
                  tmp.push_back( std::make_pair( last_pos - first_pos +1, first_pos ) );
                  if (gVerbose) {
                     std::cout << " Test_range offset : " << an_offset_start << " " << (-an_offset_end)
                               << " range[" << a_sub_range.first << ":-" << a_sub_range.second << "] :";
                     for (auto elm : tmp) {
                        std::cout << " [" << elm.second << "," << (elm.second + elm.first-1) << "]";
                     }
                     std::cout << std::endl;
                  }
                  tests.emplace_back(std::move(tmp));
               }
            }
         }

         // run the range insertion tests
         // optionally add defects before and/or after the ranges that are inserted separated by a no-defect area.
         for (const auto &a_test : tests ) {
            for (unsigned int option=0; option<4; ++option) {
               int min_shift=std::numeric_limits<int>::max();
               int max_shift=std::numeric_limits<int>::min();
               for (const auto &elm : a_test ) {
                  min_shift = std::min(min_shift, elm.second);
                  max_shift = std::max(max_shift, static_cast<int>(elm.second + elm.first-1));
               }
               std::vector< std::tuple<std::array<int16_t,2>, std::array<int16_t,2>, unsigned int>  > pos;
               pos.reserve( a_test.size()+2);
               pos.push_back( std::make_tuple(shiftRow( pixel_key_helper, min_shift-2, base),
                                              shiftRow( pixel_key_helper, min_shift-2, base),
                                              1)
                              );
               if (gVerbose) {
                  std::cout << "DEBUG add position " << std::get<0>(pos.back())[0] << " "  << std::get<0>(pos.back())[1]
                            << " .. " << std::get<1>(pos.back())[0] << " "  << std::get<1>(pos.back())[1]
                            << " (" << std::get<2>(pos.back())
                            << std::endl;
               }
               unsigned int max_defect_type =0;
               unsigned int min_defect_type =std::numeric_limits<unsigned int>::max();
               for (const auto &elm : a_test ) {
                  //                  assert( elm.first < 4u); // other wise it cannot be used as a defefect type in this toy data
                  unsigned int defect_type = std::min(3u,elm.first);
                  pos.push_back( std::make_tuple(shiftRow( pixel_key_helper, elm.second, base),
                                                 shiftRow( pixel_key_helper, elm.second + elm.first-1, base),
                                                 defect_type )
                                       );
                  if (gVerbose) {
                     std::cout << "DEBUG add position " << std::get<0>(pos.back())[0] << " "  << std::get<0>(pos.back())[1]
                               << " .. " << std::get<1>(pos.back())[0] << " "  << std::get<1>(pos.back())[1]
                               << " (" << std::get<2>(pos.back()) << ")"
                               << std::endl;
                  }
                  max_defect_type = std::max(max_defect_type, defect_type);
                  min_defect_type = std::min(min_defect_type, defect_type);
               }
               pos.push_back( std::make_tuple(shiftRow( pixel_key_helper, max_shift+2, base),
                                              shiftRow( pixel_key_helper, max_shift+2, base),
                                              1)
                              );
               if (gVerbose) {
                  std::cout << "DEBUG add position " << std::get<0>(pos.back())[0] << " "  << std::get<0>(pos.back())[1]
                            << " .. " << std::get<1>(pos.back())[0] << " "  << std::get<1>(pos.back())[1]
                            << " (" << std::get<2>(pos.back())
                            << std::endl;
               }
               std::sort(pos.begin(),pos.end(),[&pixel_key_helper](const std::tuple<std::array<int16_t,2>, std::array<int16_t,2>, unsigned int>  &a,
                                                  const std::tuple<std::array<int16_t,2>, std::array<int16_t,2>, unsigned int>  &b) {
                  return (makeKey(pixel_key_helper, std::get<0>(a)) < makeKey(pixel_key_helper, std::get<0>(b)));
               });

               std::vector<InDet::PixelModuleHelper::KEY_TYPE> key;
               key.reserve(pos.size()*2);
               for (const auto &elm : pos) {
                  auto [pos_start_ref, pos_end_ref, defect_type ] = elm;
                  std::array<int16_t,2> pos_start = pos_start_ref;
                  std::array<int16_t,2> pos_end = pos_end_ref;
                  key.push_back(pixel_key_helper.makeDefectKey(pos_start[0],pos_start[1]) | InDet::PixelModuleHelper::makeDefectTypeKey(defect_type));
                  if (gVerbose) {
                     std::cout << "DEBUG add key " << pos_start[0] << " " << pos_start[1] << " ->  " << std::hex << key.back() << std::dec << std::endl;
                  }
                  key.push_back(pixel_key_helper.makeDefectKey(pos_end[0],pos_end[1]) | InDet::PixelModuleHelper::makeDefectTypeKey(defect_type));
                  // if (pixel_key_helper.getRow(key.back())==0u && pixel_key_helper.getColumn(key.back())>0) {
                  //    key.back() = pixel_key_helper.makeKey(false, pixel_key_helper.getChip(key.back()),
                  //                                          pixel_key_helper.getColumn(key.back())-1,
                  //                                          pixel_key_helper.rowsPerCircuit());
                  // }
                  if (gVerbose) {
                     std::cout << "DEBUG add key " << pos_end[0] << " " << pos_end[1] << " ->  " << std::hex << key.back() << std::dec << std::endl;
                  }
               }
               std::sort( key.begin(), key.end(),[](InDet::PixelModuleHelper::KEY_TYPE a,
                                                        InDet::PixelModuleHelper::KEY_TYPE b) {
                  return InDet::PixelModuleHelper::makeBaseKey(a)<InDet::PixelModuleHelper::makeBaseKey(b)
                     || (   InDet::PixelModuleHelper::makeBaseKey(a)==InDet::PixelModuleHelper::makeBaseKey(b)
                         && InDet::PixelModuleHelper::getDefectTypeComponent(a) < InDet::PixelModuleHelper::getDefectTypeComponent(b));
               });

               std::array<  std::tuple<std::array<int16_t,2>, std::array<int16_t,2>, unsigned int>,2 > outer_pos;

               outer_pos[0] = pos.at(0);
               outer_pos[1] = pos.at(pos.size()-1);
               assert( pixel_key_helper.makeBaseKey(makeKey(pixel_key_helper, std::get<0>(outer_pos[0])))
                       <= pixel_key_helper.makeBaseKey(makeKey(pixel_key_helper, std::get<1>(outer_pos[0])))
                       && pixel_key_helper.makeBaseKey(makeKey(pixel_key_helper, std::get<0>(outer_pos[1])))
                       <= pixel_key_helper.makeBaseKey(makeKey(pixel_key_helper, std::get<1>(outer_pos[1])))
                       && pixel_key_helper.makeBaseKey(makeKey(pixel_key_helper, std::get<1>(outer_pos[0])))
                       <= pixel_key_helper.makeBaseKey(makeKey(pixel_key_helper, std::get<0>(outer_pos[1]))));
               if (  pixel_key_helper.makeBaseKey(makeKey(pixel_key_helper, std::get<0>(outer_pos[0])))
                   > pixel_key_helper.makeBaseKey(makeKey(pixel_key_helper, std::get<0>(outer_pos[1])))) {
                  std::swap(outer_pos[0],outer_pos[1]);
               }
               pos.erase(pos.begin());
               pos.erase(pos.end()-1);

               //               bool insert_single_start = key[key.size()-3] == key[key.size()-4];
               InDet::PixelModuleHelper::KEY_TYPE end_key   = key[key.size()-3];
               InDet::PixelModuleHelper::KEY_TYPE start_key = key[2];
               for (unsigned int key_i=2;
                       key_i<key.size()
                    && InDet::PixelModuleHelper::makeBaseKey(key[key_i]) == InDet::PixelModuleHelper::makeBaseKey(start_key);
                    ++key_i) {
                  if (InDet::PixelModuleHelper::getDefectTypeComponent(start_key) < InDet::PixelModuleHelper::getDefectTypeComponent(key[key_i])) {
                     start_key = key[key_i];
                  }
               }
               for (unsigned int key_i=key.size()-3;
                       key_i-->0u
                    && InDet::PixelModuleHelper::makeBaseKey(key[key_i]) == InDet::PixelModuleHelper::makeBaseKey(end_key);) {
                  if (InDet::PixelModuleHelper::getDefectTypeComponent(end_key) < InDet::PixelModuleHelper::getDefectTypeComponent(key[key_i])) {
                     end_key = key[key_i];
                  }
               }
               // find largest type among the keys that will be covered by the range from start_key to end_key
               InDet::PixelModuleHelper::KEY_TYPE max_type_in_range{};
               for(auto a_key : key) {
                  if (pixel_key_helper.makeBaseKey(a_key)>=pixel_key_helper.makeBaseKey(start_key)
                      && pixel_key_helper.makeBaseKey(a_key)<=pixel_key_helper.makeBaseKey(end_key)) {
                     max_type_in_range = std::max(max_type_in_range,pixel_key_helper.getDefectTypeComponent(a_key));
                  }
               }

               rangeInsertTest(pixel_key_helper,
                               extend(true, outer_pos[0],
                                      true, outer_pos[1],
                                      option,
                                      std::move(pos)),
                               extend(true, key[0],
                                      true, key[key.size()-1],
                                      option,
                                      std::vector< InDet::PixelModuleHelper::KEY_TYPE > {
                                         pixel_key_helper.makeBaseKey(start_key)|max_type_in_range
                                         ,
                                         (pixel_key_helper.makeBaseKey(start_key) != pixel_key_helper.makeBaseKey(end_key)
                                          ?  InDet::PixelModuleHelper::makeRangeKey(pixel_key_helper.makeBaseKey(end_key)|max_type_in_range)
                                          : pixel_key_helper.makeBaseKey(end_key)|max_type_in_range)
                                      }
                                      ));
            }
         }
      }
   }

   }

   return 0;
}
