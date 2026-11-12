/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
  */
#ifdef NDEBUG
#  undef NDEBUG
#endif
#include "PixelReadoutGeometry/PixelCircuitCoordinateTransforms.h"
#include "ReadoutGeometryBase/PixelReadoutScheme.h"
#include <cassert>

namespace {
   using TransformFn = void(*)(int&, int&);
   static constexpr TransformFn nominalQuadTable[4] = {
      []([[maybe_unused]] int& col, int& row){row = 383 - row;},
      []([[maybe_unused]] int& col, int& row){row = 383 - row; col += 400;},
      []([[maybe_unused]] int& col, int& row){row = 384+row; col=799-col;},
      []([[maybe_unused]] int& col, int& row){row = 384+row; col=399-col;}
    };

   static constexpr TransformFn ibTransformFn =
      [](int& col, int& row){
         row = 767 - (2 * row + (col & 1));
         col >>= 1;
      };

   static constexpr TransformFn iecTransformFn =
      [](int& col, int& row) {
         std::swap(col, row);
      };

    static constexpr TransformFn nominalQuadInverseTable[4] = {
        []([[maybe_unused]] int& col, int& row){row = 383 - row;},
        []([[maybe_unused]] int& col, int& row){row = 383 - row; col -= 400;},
        []([[maybe_unused]] int& col, int& row){row = row-384; col=799-col;},
        []([[maybe_unused]] int& col, int& row){row = row-384; col=399-col;}
    };

    static constexpr TransformFn ibInverseTransformFn =
        [](int& col, int& row) {
            row = 767 - row;
            const int parity = row & 1;
            row = (row >> 1);
            col = (col << 1) | parity;
        };

    static constexpr TransformFn iecInverseTransformFn =
        [](int& col, int& row) {
            std::swap(col, row);
        };


   static inline std::array<InDetDD::PixelDiodeTree::IndexType,2> chipToModuleTransform(InDetDD::PixelModuleLayout module_layout, const std::array<std::int16_t,3> &coords){
      std::array<InDetDD::PixelDiodeTree::IndexType,2> coords_out{coords[1],coords[2]};
      switch (module_layout){
      case InDetDD::PixelModuleLayout::kITkQuad:
         nominalQuadTable[coords[0]](coords_out[1], coords_out[0]);
         break;
      case InDetDD::PixelModuleLayout::kITkSingleChipBarrel:
         ibTransformFn(coords_out[1], coords_out[0]);
         break;
      case InDetDD::PixelModuleLayout::kITkSingleChipRing:
         iecTransformFn(coords_out[1], coords_out[0]);
         break;
      default:
         abort();
         //         throw std::runtime_error("Unhandled pixel module layout.");
      }
      return coords_out;
    }

}

InDetDD::PixelReadoutScheme getITkQuadParams() {
   return InDetDD::PixelReadoutScheme(2,2,
                                      400,384,
                                      400,384);
}

InDetDD::PixelReadoutScheme getITkSingleChipBarrelParams() {
   return InDetDD::PixelReadoutScheme(1,1,
                                      200,768,
                                      200,768);
}

InDetDD::PixelReadoutScheme getITkSingleChipRingParams() {
   // in principle the circuit columns and rows should be 400,384 but
   // the readout geoemtry always uses the coordinate system of the sensor
   return InDetDD::PixelReadoutScheme(1,1,
                                      384,400,
                                      384,400);
}

std::vector< std::array<InDetDD::PixelDiodeTree::IndexType,2> > makeCoords(const InDetDD::PixelReadoutScheme &params) {
   std::vector< std::array<InDetDD::PixelDiodeTree::IndexType,2> > ret;
   for (int circ_row_i=0; circ_row_i<params.numberOfCircuitsPerColumn(); ++circ_row_i) {
      for (int circ_col_i=0; circ_col_i<params.numberOfCircuitsPerRow(); ++circ_col_i) {
         std::array<InDetDD::PixelDiodeTree::IndexType,2> base_coord{circ_row_i * params.rowsPerCircuit(),
                                                                     circ_col_i * params.columnsPerCircuit()};
         std::array< std::array<InDetDD::PixelDiodeTree::IndexType,2> , 8> offset{{
            {{0,0}},
            {{params.rowsPerCircuit()-1,0}},
            {{0,params.columnsPerCircuit()-1}},
            {{params.rowsPerCircuit()-1,params.columnsPerCircuit()-1}},
            {{1,1}},
            {{params.rowsPerCircuit()-2,1}},
            {{1,params.columnsPerCircuit()-2}},
            {{params.rowsPerCircuit()-2,params.columnsPerCircuit()-2}}
         }};
         for (unsigned int corner_i=0; corner_i<offset.size(); ++corner_i) {
            ret.push_back({{ static_cast<InDetDD::PixelDiodeTree::IndexType>(base_coord[0]+offset[corner_i][0]),
                     static_cast<InDetDD::PixelDiodeTree::IndexType>(base_coord[1]+offset[corner_i][1])}} );
            ret.push_back({{ static_cast<InDetDD::PixelDiodeTree::IndexType>(base_coord[0]+offset[corner_i][0]/3),
                     static_cast<InDetDD::PixelDiodeTree::IndexType>(base_coord[1]+offset[corner_i][1]/3)}} );
            ret.push_back({{ static_cast<InDetDD::PixelDiodeTree::IndexType>(base_coord[0]+offset[corner_i][0]/3*2),
                     static_cast<InDetDD::PixelDiodeTree::IndexType>(base_coord[1]+offset[corner_i][1]/3*2)}} );
         }
      }
   }
   return ret;
}

InDetDD::PixelReadoutTechnology readoutTechnology(const InDetDD::PixelReadoutScheme &params) {
   if (params.rows()==768 || params.rows()==384 || params.rows()==400) {
      return InDetDD::PixelReadoutTechnology::RD53;
   }
   else if (params.rows()==336 || params.rows()==80) {
      return InDetDD::PixelReadoutTechnology::FEI4;
   }
   assert((params.rows()==328 || params.rows()==164) && "Failed to guess readout technology.");
   return InDetDD::PixelReadoutTechnology::FEI3;
}

int test_transforms(InDetDD::PixelReadoutScheme params,
                    const std::function<std::array<InDetDD::PixelDiodeTree::IndexType,2>(const InDetDD::PixelReadoutScheme &,
                                                                                         const std::array<std::int16_t,3> &)> &trans_circ_to_diode,
                    const std::function< std::array<std::int16_t,3>(const InDetDD::PixelReadoutScheme &,
                                                                    const std::array<InDetDD::PixelDiodeTree::IndexType,2> &) > &trans_diode_to_circ,
                    const std::vector< std::pair< std::array<InDetDD::PixelDiodeTree::IndexType,2>,
                                                  std::array<std::int16_t,3> > > &coords) {
   InDetDD::PixelModuleLayout module_layout = InDetDD::getPixelModuleLayout(readoutTechnology(params),
                                                                            params.numberOfCircuitsPerColumn(),
                                                                            params.columnsPerCircuit(),
                                                                            false);

   for (const auto &[diode_coord,circuit_coord] : coords) {
      auto test_circuit_coord = trans_diode_to_circ(params,diode_coord);
      assert( test_circuit_coord == circuit_coord);
      auto test_diode_coord = trans_circ_to_diode(params,test_circuit_coord);
      assert( test_diode_coord == diode_coord);
      if (module_layout == InDetDD::PixelModuleLayout::kITkSingleChipRing
          || module_layout == InDetDD::PixelModuleLayout::kITkSingleChipBarrel
          || module_layout == InDetDD::PixelModuleLayout::kITkQuad  // alt trans not correct
          ) {
         auto alt_diode_coord = chipToModuleTransform(module_layout, circuit_coord);
         assert(test_diode_coord == alt_diode_coord);
      }
   }
   return 0;
}

int test_transforms_roundtrip_only(InDetDD::PixelReadoutScheme params,
                              const std::function<std::array<InDetDD::PixelDiodeTree::IndexType,2>(const InDetDD::PixelReadoutScheme &,
                                                                                                   const std::array<std::int16_t,3> &)> &trans_circ_to_diode,
                              const std::function< std::array<std::int16_t,3>(const InDetDD::PixelReadoutScheme &,
                                                                              const std::array<InDetDD::PixelDiodeTree::IndexType,2> &) > &trans_diode_to_circ,
                              std::vector< std::array<InDetDD::PixelDiodeTree::IndexType,2> > &coords) {
   for (const std::array<InDetDD::PixelDiodeTree::IndexType,2> &diode_coord : coords) {
      auto test_circuit_coord = trans_diode_to_circ(params,diode_coord);
      auto test_diode_coord = trans_circ_to_diode(params,test_circuit_coord);
      assert( test_diode_coord == diode_coord);
   }
   return 0;
}

int test_ITkQuadTransforms() {
   int ret=0;
   InDetDD::PixelReadoutScheme params = getITkQuadParams();
   auto trans_circ_to_diode = InDetDD::createPixelCircuitToDiodeCoordinateTransform(InDetDD::PixelModuleLayout::kITkQuad);
   auto trans_diode_to_circ = InDetDD::createPixelDiodeToCircuitCoordinateTransform(InDetDD::PixelModuleLayout::kITkQuad);

   {
      std::vector< std::pair< std::array<InDetDD::PixelDiodeTree::IndexType,2>,
                              std::array<std::int16_t,3> > > coords{
         { {{0,0}},{{0,383,0}} },
         { {{383,0}},{{0,0,0}} },
         { {{0,399}},{{0,383,399}} },
         { {{383,399}},{{0,0,399}} },
         { {{0,400}},{{1,383,0}} },
         { {{383,400}},{{1,0,0}} },
         { {{383,799}},{{1,0,399}} },
         { {{383,799}},{{1,0,399}} },
         { {{384,0}},{{3,0,399}} },
         { {{767,0}},{{3,383,399}} },
         { {{384,399}},{{3,0,0}} },
         { {{767,399}},{{3,383,0}} },
         { {{384,400}},{{2,0,399}} },
         { {{767,400}},{{2,383,399}} },
         { {{384,799}},{{2,0,0}} },
         { {{767,799}},{{2,383,0}} }
         };
      ret |= test_transforms(params, trans_circ_to_diode,trans_diode_to_circ, coords);
   }
   {
   std::vector< std::array<InDetDD::PixelDiodeTree::IndexType,2> > coords = makeCoords(params);
   ret |= test_transforms_roundtrip_only(params, trans_circ_to_diode, trans_diode_to_circ, coords);
   }

   return ret;
}

int test_ITkSingleChipBarrelParamsTransforms() {
   int ret=0;
   InDetDD::PixelReadoutScheme params = getITkSingleChipBarrelParams();
   auto trans_circ_to_diode = InDetDD::createPixelCircuitToDiodeCoordinateTransform(InDetDD::PixelModuleLayout::kITkSingleChipBarrel);
   auto trans_diode_to_circ = InDetDD::createPixelDiodeToCircuitCoordinateTransform(InDetDD::PixelModuleLayout::kITkSingleChipBarrel);

   {
      std::vector< std::pair< std::array<InDetDD::PixelDiodeTree::IndexType,2>,
                              std::array<std::int16_t,3> > > coords{
         { {{0,0}},{{0,383,1}} },
         { {{766,0}},{{0,0,1}} },
         { {{1,0}},{{0,383,0}} },
         { {{767,0}},{{0,0,0}} },
         { {{0,1}},{{0,383,3}} },
         { {{766,1}},{{0,0,3}} },
         { {{1,1}},{{0,383,2}} },
         { {{767,1}},{{0,0,2}} },
         { {{0,199}},{{0,383,399}} },
         { {{766,199}},{{0,0,399}} },
         { {{1,199}},{{0,383,398}} },
         { {{767,199}},{{0,0,398}} },
         { {{0,198}},{{0,383,397}} },
         { {{766,198}},{{0,0,397}} },
         { {{1,198}},{{0,383,396}} },
         { {{767,198}},{{0,0,396}} },
         };
      ret |= test_transforms(params, trans_circ_to_diode,trans_diode_to_circ, coords);
   }
   {
   std::vector< std::array<InDetDD::PixelDiodeTree::IndexType,2> > coords = makeCoords(params);
   ret |= test_transforms_roundtrip_only(params, trans_circ_to_diode, trans_diode_to_circ, coords);
   }

   return ret;
}

int test_ITkSingleChipRingParamsTransforms() {
   int ret=0;
   InDetDD::PixelReadoutScheme params = getITkSingleChipRingParams();
   auto trans_circ_to_diode = InDetDD::createPixelCircuitToDiodeCoordinateTransform(InDetDD::PixelModuleLayout::kITkSingleChipRing);
   auto trans_diode_to_circ = InDetDD::createPixelDiodeToCircuitCoordinateTransform(InDetDD::PixelModuleLayout::kITkSingleChipRing);

   {
      std::vector< std::pair< std::array<InDetDD::PixelDiodeTree::IndexType,2>,
                              std::array<std::int16_t,3> > > coords{
         { {{0,0}},{{0,0,0}} },
         { {{399,0}},{{0,0,399}} },
         { {{0,383}},{{0,383,0}} },
         { {{399,383}},{{0,383,399}} }
         };
      ret |= test_transforms(params, trans_circ_to_diode,trans_diode_to_circ, coords);
   }
   {
   std::vector< std::array<InDetDD::PixelDiodeTree::IndexType,2> > coords = makeCoords(params);
   ret |= test_transforms_roundtrip_only(params, trans_circ_to_diode, trans_diode_to_circ, coords);
   }

   return ret;
}


InDetDD::PixelReadoutScheme getFEI4Params() {
   return InDetDD::PixelReadoutScheme(1,2,
                                      80,336,
                                      80,336);
}

int test_FEI4MultiChipTransforms() {
   int ret=0;
   InDetDD::PixelReadoutScheme params = getFEI4Params();
   auto trans_circ_to_diode = InDetDD::createPixelCircuitToDiodeCoordinateTransform(InDetDD::PixelModuleLayout::kFEI4);
   auto trans_diode_to_circ = InDetDD::createPixelDiodeToCircuitCoordinateTransform(InDetDD::PixelModuleLayout::kFEI4);

   {
      std::vector< std::pair< std::array<InDetDD::PixelDiodeTree::IndexType,2>,
                              std::array<std::int16_t,3> > > coords{
         { {{0,0}},{{0,336,1}} },
         { {{335,0}},{{0,1,1}} },
         { {{0,79}},{{0,336,80}} },
         { {{335,79}},{{0,1,80}} },
         { {{0,80}},{{1,336,1}} },
         { {{335,80}},{{1,1,1}} },
         { {{0,159}},{{1,336,80}} },
         { {{335,159}},{{1,1,80}} }
         };
      ret |= test_transforms(params, trans_circ_to_diode,trans_diode_to_circ, coords);
   }
   {
   std::vector< std::array<InDetDD::PixelDiodeTree::IndexType,2> > coords = makeCoords(params);
   ret |= test_transforms_roundtrip_only(params, trans_circ_to_diode, trans_diode_to_circ, coords);
   }

   return ret;
}

InDetDD::PixelReadoutScheme getFEI4SingleParams() {
   return InDetDD::PixelReadoutScheme(1,1,
                                      80,336,
                                      80,336);
}

int test_FEI4SingleChipTransforms() {
   int ret=0;
   InDetDD::PixelReadoutScheme params = getFEI4SingleParams();
   auto trans_circ_to_diode = InDetDD::createPixelCircuitToDiodeCoordinateTransform(InDetDD::PixelModuleLayout::kFEI4Single);
   auto trans_diode_to_circ = InDetDD::createPixelDiodeToCircuitCoordinateTransform(InDetDD::PixelModuleLayout::kFEI4Single);

   {
      std::vector< std::pair< std::array<InDetDD::PixelDiodeTree::IndexType,2>,
                              std::array<std::int16_t,3> > > coords{
         { {{0,0}},{{0,336,1}} },
         { {{335,0}},{{0,1,1}} },
         { {{0,79}},{{0,336,80}} },
         { {{335,79}},{{0,1,80}} },
         { {{289,0}},{{0,47,1}} },
         };
      ret |= test_transforms(params, trans_circ_to_diode,trans_diode_to_circ, coords);
   }
   {
   std::vector< std::array<InDetDD::PixelDiodeTree::IndexType,2> > coords = makeCoords(params);
   ret |= test_transforms_roundtrip_only(params, trans_circ_to_diode, trans_diode_to_circ, coords);
   }

   return ret;
}

InDetDD::PixelReadoutScheme getFEI3Params() {
   return InDetDD::PixelReadoutScheme(1,8,
                                      18,320,
                                      18,328);
}

int test_FEI3EndCapTransforms() {
   int ret=0;
   InDetDD::PixelReadoutScheme params = getFEI3Params();
   auto trans_circ_to_diode = InDetDD::createPixelCircuitToDiodeCoordinateTransform(InDetDD::PixelModuleLayout::kFEI3Mirrored);
   auto trans_diode_to_circ = InDetDD::createPixelDiodeToCircuitCoordinateTransform(InDetDD::PixelModuleLayout::kFEI3Mirrored);

   {
      std::vector< std::pair< std::array<InDetDD::PixelDiodeTree::IndexType,2>,
                              std::array<std::int16_t,3> > > coords{
         { {{104,6}},{{8,104,6}} },
         { {{213,127}},{{15,114,1}} },
         { {{154,141}},{{0,154,2}} },
         { {{298,17}},{{7,29,0}} },
         { {{0,61}},{{11,0,7}} },
         { {{159,4}},{{8,159,4}} },
         { {{159,81}},{{3,159,8}} },
         { {{327,143}},{{0,0,0}} },
         { {{42,17}},{{7,42,0}} },
         { {{260,18}},{{6,67,17}} },
         { {{326,125}},{{14,1,17}} },
         { {{318,126}},{{15,9,0}} },
         };
      ret |= test_transforms(params, trans_circ_to_diode,trans_diode_to_circ, coords);
   }
   {
   std::vector< std::array<InDetDD::PixelDiodeTree::IndexType,2> > coords = makeCoords(params);
   ret |= test_transforms_roundtrip_only(params, trans_circ_to_diode, trans_diode_to_circ, coords);
   }

   return ret;
}

int test_FEI3Transforms() {
   int ret=0;
   InDetDD::PixelReadoutScheme params = getFEI3Params();
   auto trans_circ_to_diode = InDetDD::createPixelCircuitToDiodeCoordinateTransform(InDetDD::PixelModuleLayout::kFEI3);
   auto trans_diode_to_circ = InDetDD::createPixelDiodeToCircuitCoordinateTransform(InDetDD::PixelModuleLayout::kFEI3);

   {
      std::vector< std::pair< std::array<InDetDD::PixelDiodeTree::IndexType,2>,
                              std::array<std::int16_t,3> > > coords{
         { {{48,126}},{{15,48,0}} },
         { {{27,17}},{{8,27,17}} },
         { {{0,39}},{{10,0,3}} },
         { {{159,46}},{{10,159,10}} },
         { {{168,24}},{{6,159,11}} },
         { {{327,35}},{{6,0,0}} },
         { {{246,35}},{{6,81,0}} },
         { {{300,108}},{{1,27,17}} },
         { {{316,137}},{{0,11,6}} },
         { {{247,3}},{{7,80,14}} },
         { {{20,17}},{{8,20,17}} },
         { {{80,131}},{{15,80,5}} },
         { {{314,140}},{{0,13,3}} }
      };
      ret |= test_transforms(params, trans_circ_to_diode,trans_diode_to_circ, coords);
   }
   {
   std::vector< std::array<InDetDD::PixelDiodeTree::IndexType,2> > coords = makeCoords(params);
   ret |= test_transforms_roundtrip_only(params, trans_circ_to_diode, trans_diode_to_circ, coords);
   }

   return ret;
}

InDetDD::PixelReadoutScheme getDBMParams() {
   return InDetDD::PixelReadoutScheme(1,1,
                                      336,80,
                                      336,80);
}

int test_DBMATransforms() {
   int ret=0;
   InDetDD::PixelReadoutScheme params = getDBMParams();
   auto trans_circ_to_diode = InDetDD::createPixelCircuitToDiodeCoordinateTransform(InDetDD::PixelModuleLayout::kDBM);
   auto trans_diode_to_circ = InDetDD::createPixelDiodeToCircuitCoordinateTransform(InDetDD::PixelModuleLayout::kDBM);

   {
      std::vector< std::pair< std::array<InDetDD::PixelDiodeTree::IndexType,2>,
                              std::array<std::int16_t,3> > > coords{
         { {{44,67}},{{0,268+1, 44+1}} },
         { {{64,289}},{{0,46+1, 64+1}} }
      };
      ret |= test_transforms(params, trans_circ_to_diode,trans_diode_to_circ, coords);
   }
   {
   std::vector< std::array<InDetDD::PixelDiodeTree::IndexType,2> > coords = makeCoords(params);
   ret |= test_transforms_roundtrip_only(params, trans_circ_to_diode, trans_diode_to_circ, coords);
   }

   return ret;
}

int test_DBMCTransforms() {
   int ret=0;
   InDetDD::PixelReadoutScheme params = getDBMParams();
   auto trans_circ_to_diode = InDetDD::createPixelCircuitToDiodeCoordinateTransform(InDetDD::PixelModuleLayout::kDBMRotated);
   auto trans_diode_to_circ = InDetDD::createPixelDiodeToCircuitCoordinateTransform(InDetDD::PixelModuleLayout::kDBMRotated);

   {
      std::vector< std::pair< std::array<InDetDD::PixelDiodeTree::IndexType,2>,
                              std::array<std::int16_t,3> > > coords{
         {{{75,172}},{{0,163+1, 4+1}} },
         {{{53,228}},{{0,107+1, 26+1}} }
      };

      ret |= test_transforms(params, trans_circ_to_diode,trans_diode_to_circ, coords);
   }
   {
   std::vector< std::array<InDetDD::PixelDiodeTree::IndexType,2> > coords = makeCoords(params);
   ret |= test_transforms_roundtrip_only(params, trans_circ_to_diode, trans_diode_to_circ, coords);
   }

   return ret;
}

int test_getPixelModuleLayout() {
   assert( getPixelModuleLayout(InDetDD::PixelReadoutTechnology::FEI3,8,18,false) ==InDetDD::PixelModuleLayout::kFEI3);
   assert( getPixelModuleLayout(InDetDD::PixelReadoutTechnology::FEI3,8,18,true)  ==InDetDD::PixelModuleLayout::kFEI3Mirrored);
   assert( getPixelModuleLayout(InDetDD::PixelReadoutTechnology::FEI4,2,80,false) ==InDetDD::PixelModuleLayout::kFEI4);
   assert( getPixelModuleLayout(InDetDD::PixelReadoutTechnology::FEI4,1,80,false) ==InDetDD::PixelModuleLayout::kFEI4Single);
   assert( getPixelModuleLayout(InDetDD::PixelReadoutTechnology::FEI4,1,336,false)==InDetDD::PixelModuleLayout::kDBM);
   assert( getPixelModuleLayout(InDetDD::PixelReadoutTechnology::FEI4,1,336,true) ==InDetDD::PixelModuleLayout::kDBMRotated);
   assert( getPixelModuleLayout(InDetDD::PixelReadoutTechnology::RD53,2,800,false)==InDetDD::PixelModuleLayout::kITkQuad);
   assert( getPixelModuleLayout(InDetDD::PixelReadoutTechnology::RD53,1,200,false)==InDetDD::PixelModuleLayout::kITkSingleChipBarrel);
   assert( getPixelModuleLayout(InDetDD::PixelReadoutTechnology::RD53,1,384,false)==InDetDD::PixelModuleLayout::kITkSingleChipRing);
   return 0;
}

int main() {
   assert( test_getPixelModuleLayout() ==0 );
   auto ret_ITkQuadTransforms = test_ITkQuadTransforms();
   assert ( ret_ITkQuadTransforms == 0 );
   auto ret_ITkSingleChipBarrelParamsTransforms = test_ITkSingleChipBarrelParamsTransforms();
   assert( ret_ITkSingleChipBarrelParamsTransforms == 0);
   auto ret_ITkSingleChipRingParamsTransforms = test_ITkSingleChipRingParamsTransforms();
   assert( ret_ITkSingleChipRingParamsTransforms == 0);
   auto ret_FEI4MultiChipTransforms = test_FEI4MultiChipTransforms();
   assert( ret_FEI4MultiChipTransforms == 0);
   auto ret_FEI4SingleChipTransforms = test_FEI4SingleChipTransforms();
   assert( ret_FEI4SingleChipTransforms == 0);
   auto ret_FEI3Transforms = test_FEI3Transforms();
   assert( ret_FEI3Transforms == 0);
   auto ret_DBMATransforms = test_DBMATransforms();
   assert( ret_DBMATransforms == 0);
   auto ret_DBMCTransforms = test_DBMCTransforms();
   assert( ret_DBMCTransforms == 0);
   return 0;
}
