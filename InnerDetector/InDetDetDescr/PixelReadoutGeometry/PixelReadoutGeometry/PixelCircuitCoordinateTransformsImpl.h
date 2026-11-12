/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
  */
#ifndef PIXELCIRCUITCOORDINATETRANSFORMSIMPL_H
#define PIXELCIRCUITCOORDINATETRANSFORMSIMPL_H

#include "PixelReadoutGeometry/PixelCircuitCoordinateTransforms.h"

#include <array>
#include <utility>

namespace InDetDD {

template <typename T, typename T2>
T check_cast(T2 a) {
   assert( std::in_range<T>(a));
   return static_cast<T>(a);
}

namespace quirks {
// Get number of rows per circuit
// FEI3 needs special handling for ganged pixels
// for DBM columns and rows are swapped
template <PixelModuleLayout type>
int rowsPerCircuit(const PixelReadoutScheme &params) {
   if constexpr(type==InDetDD::PixelModuleLayout::kFEI3 || type==InDetDD::PixelModuleLayout::kFEI3Mirrored) {
      /// The FEI3 PixelReadoutScheme contains the total number of rows of both circuits in one column;
      return params.rowsPerCircuit()/2 /*normal*/  + 4 /*ganged*/;
   }
   else if constexpr(type==InDetDD::PixelModuleLayout::kDBM || type==InDetDD::PixelModuleLayout::kDBMRotated) {
      return params.columnsPerCircuit(); // number of rows and columns per circuit are swapped in PixelReadoutScheme ??
      // or rather swap eta and phi diode coordinates ?
   }
   else {
      return params.rowsPerCircuit();
   }
}

// Get number of columns per circuit
// for DBM columns and rows are swapped
template <PixelModuleLayout type>
int columnsPerCircuit(const PixelReadoutScheme &params) {
   if constexpr(type==InDetDD::PixelModuleLayout::kDBM || type==InDetDD::PixelModuleLayout::kDBMRotated) {
      return params.rowsPerCircuit();
   }
   else {
      return params.columnsPerCircuit();
   }
}

template <PixelModuleLayout type>
constexpr InDetDD::PixelDiodeTree::IndexType rowColumnOffset() {
   if constexpr( type==PixelModuleLayout::kFEI4 || type==PixelModuleLayout::kFEI4Single || type==PixelModuleLayout::kDBM || type==InDetDD::PixelModuleLayout::kDBMRotated) {
      // FEI4 starts to number columns and rows at 1 rather than at zero.
      return 1;
   }
   else {
      return 0;
   }
}
template <PixelModuleLayout type>
constexpr InDetDD::PixelDiodeTree::IndexType numberOfCircuits(const PixelReadoutScheme &params) {
   if constexpr(type==InDetDD::PixelModuleLayout::kFEI3 || type==InDetDD::PixelModuleLayout::kFEI3Mirrored) {
      // for some reason top and bottom circuits of FEI3 modules arre treated as one combined circuit in the readout scheme
      return params.numberOfCircuits()*2;
   }
   else {
      return params.numberOfCircuits();
   }
}

// Circuits number rows top to bottom, diodes bottom to top
template <PixelModuleLayout type, typename T>
constexpr auto adjustRow(const PixelReadoutScheme &params, T row) {
   return rowsPerCircuit<type>(params)-1-row;
}

template <PixelModuleLayout type, typename T>
constexpr bool rotatedCircuit(T chip_row) {
   if constexpr(type==InDetDD::PixelModuleLayout::kFEI3Mirrored) {
      // Phase I end cap Pixel modules have the meaning of top and bottom circuit rows swapped.
      return chip_row==0;
   }
   else {
      return chip_row!=0;
   }
}
template <PixelModuleLayout type>
constexpr std::array<InDetDD::PixelDiodeTree::IndexType,2> swap(const std::array<InDetDD::PixelDiodeTree::IndexType,2> &diode_coordinates) {
   if constexpr(type==InDetDD::PixelModuleLayout::kDBM || type==InDetDD::PixelModuleLayout::kDBMRotated) {
      // for DBM circuit rows are in eta direction and circuit columns in phi direction
      return {diode_coordinates[1],diode_coordinates[0]};
   }
   else {
      return diode_coordinates;
   }
}
template <PixelModuleLayout type>
constexpr std::array<unsigned int,2> diodeColumnRowIndex() {
   if constexpr(type==InDetDD::PixelModuleLayout::kDBM || type==InDetDD::PixelModuleLayout::kDBMRotated) {
      return std::array<unsigned int,2>{1u,0u};
   }
   else {
      return std::array<unsigned int,2>{0u,1u};
   }
}


inline constexpr bool inRange(const std::array<InDetDD::PixelDiodeTree::IndexType,2> &diode_coordinates,
                       const PixelReadoutScheme &params) {
   return diode_coordinates[0] < params.rows() && diode_coordinates[1] < params.columns();
}
}

/// Returns a transforms for multi chip modules from diode coordines to circuit coordinates for the given circuit type
template <PixelModuleLayout type=PixelModuleLayout::kITkQuad>
std::array<InDetDD::PixelDiodeTree::IndexType,2>
transformCircuitToDiodeMultiCircuit(const PixelReadoutScheme &params,
                                    const std::array<std::int16_t,3> &coordinates)
{
   static constexpr bool circularFeNumbering = true;                         // circular number top 0 ... n/2-1, botttom n-1 ... n/2
   // static constexpr bool swapTopBottom = (type == PixelModuleLayout::kFEI3); // top 0-n/2-1, bottom n/2 ... n-1  (or n-1 ... n/2)

   static constexpr unsigned short kChip=0u;
   static constexpr unsigned short kRow=1u;
   static constexpr unsigned short kColumn=2u;

   static constexpr InDetDD::PixelDiodeTree::IndexType offset=quirks::rowColumnOffset<type>();

   assert( coordinates[kColumn]>=offset && coordinates[kRow]>=offset && coordinates[kChip] < quirks::numberOfCircuits<type>(params) );
   // debug:
   auto n_chips=coordinates[kChip];
   auto n_circs_per_row=params.numberOfCircuitsPerRow();
   auto layout=type;
   (void) layout;
   (void) n_circs_per_row;
   (void) n_chips;

   assert( params.numberOfCircuitsPerColumn()<=2);
   std::array<unsigned int,2>   chip {coordinates[kChip]>=params.numberOfCircuitsPerRow(),
                                      coordinates[kChip]>=params.numberOfCircuitsPerRow()
                                      ? static_cast<unsigned int>(coordinates[kChip]-params.numberOfCircuitsPerRow())
                                      : coordinates[kChip]};

   if constexpr(type==InDetDD::PixelModuleLayout::kFEI3) {
      assert( chip[0]<=1 );
      // topc   circuit rows numbered   0 .. n/2-1
      // bottom circuit rows are numbered  n-1 .. n/2
      chip[0]=1-chip[0];
   }
   std::array<int,2> diode_coordinates{coordinates[kRow]-offset,coordinates[kColumn]-offset};

   auto rows_per_circuit = quirks::rowsPerCircuit<type>(params);
   if (quirks::rotatedCircuit<type>(chip[0])) {
      // top circuits are rotated by 180 deg, i.e. top row of top chip is at params.numberOfCircuitsPerRow()-1
      if constexpr(type==PixelModuleLayout::kFEI3 ) {
         diode_coordinates[0]=rows_per_circuit-1   -diode_coordinates[0];
      }
      if constexpr(type!=PixelModuleLayout::kDBMRotated) {
         diode_coordinates[1]=quirks::columnsPerCircuit<type>(params)-1-diode_coordinates[1];
      }

      if constexpr(circularFeNumbering) {
         // start top row from last FE then count downwards
         chip[1]=params.numberOfCircuitsPerRow()-1-chip[1];
      }
   }
   else {
      // top row of bottom circuit is 0.
      if constexpr(type!=PixelModuleLayout::kFEI3) {
         diode_coordinates[0]=rows_per_circuit - 1 - diode_coordinates[0];
      }
      if constexpr(type==PixelModuleLayout::kDBMRotated) {
         diode_coordinates[1]=quirks::columnsPerCircuit<type>(params)-1-diode_coordinates[1];
      }
   }

   assert( quirks::inRange(quirks::swap<type>({check_cast<InDetDD::PixelDiodeTree::IndexType>(diode_coordinates[0]+chip[0]*rows_per_circuit),
                                               check_cast<InDetDD::PixelDiodeTree::IndexType>(diode_coordinates[1]
                                                                                              +chip[1]*quirks::columnsPerCircuit<type>(params))}),
                           params));
   return quirks::swap<type>({check_cast<InDetDD::PixelDiodeTree::IndexType>(diode_coordinates[0]+chip[0]*rows_per_circuit),
                              check_cast<InDetDD::PixelDiodeTree::IndexType>(diode_coordinates[1]+chip[1]*quirks::columnsPerCircuit<type>(params))});
}

template <PixelModuleLayout type=PixelModuleLayout::kITkQuad>
auto createMultiCircuitTransformCircuitToDiode() {
   return std::function< std::array<InDetDD::PixelDiodeTree::IndexType,2>
                         (const PixelReadoutScheme &,const std::array<std::int16_t,3> &) >(&transformCircuitToDiodeMultiCircuit<type>);
}


template <PixelModuleLayout type=PixelModuleLayout::kITkSingleChipBarrel>
std::array<InDetDD::PixelDiodeTree::IndexType,2>
transformCircuitToDiodeSingleCircuit(const PixelReadoutScheme &params,
                                  const std::array<std::int16_t,3> &coordinates)
{
   static constexpr unsigned short kRow=1u;
   static constexpr unsigned short kColumn=2u;
   if constexpr(type==PixelModuleLayout::kITkSingleChipBarrel) {
      // Sensor Type 1: 0,0 -> 767,0
      assert(coordinates[kRow]<params.rows()/2);
      assert(coordinates[kColumn]<params.columns()*2);
      // pixel of one row are alternatingly connected to two columns
      return {check_cast<InDetDD::PixelDiodeTree::IndexType>(params.rows()-1-(coordinates[kRow]*2+(coordinates[kColumn]&1))),
              check_cast<InDetDD::PixelDiodeTree::IndexType>(coordinates[kColumn]/2)};
   }
   else if constexpr(type==PixelModuleLayout::kITkSingleChipRing) {
      assert(coordinates[kRow]<params.columns());
      assert(coordinates[kColumn]<params.rows());
      // in geometry <=ATLAS-P2-RUN4-05-00-01 columns and rows are swapped for single chip ring modules
      return {check_cast<InDetDD::PixelDiodeTree::IndexType>(coordinates[kColumn]),
              check_cast<InDetDD::PixelDiodeTree::IndexType>(coordinates[kRow])};
   }
   else {
      // FEI4 starts at 1 rather than at zero.
      static constexpr InDetDD::PixelDiodeTree::IndexType offset=quirks::rowColumnOffset<type>();;
      return {check_cast<InDetDD::PixelDiodeTree::IndexType>(quirks::adjustRow<type>(params,coordinates[kRow]-offset)),
              check_cast<InDetDD::PixelDiodeTree::IndexType>(coordinates[kColumn]-offset)};
   }
}

template <PixelModuleLayout type=PixelModuleLayout::kITkSingleChipBarrel>
auto createSingleCircuitTransformCircuitToDiode() {
   return std::function< std::array<InDetDD::PixelDiodeTree::IndexType,2>
                         (const PixelReadoutScheme &,const std::array<std::int16_t,3> &) >(&transformCircuitToDiodeSingleCircuit<type>);
}

/// Returns a transforms for multi chip modules from diode coordines to circuit coordinates for the given circuit type
template <PixelModuleLayout type=PixelModuleLayout::kITkQuad>
std::array<std::int16_t,3> transformDiodeToCircuitMultiCircuit(const PixelReadoutScheme &params,
                                                               const std::array<InDetDD::PixelDiodeTree::IndexType,2> &coordinates)
{
   static constexpr bool circularFeNumbering = true;                                   // circular number top 0 ... n/2-1, botttom n-1 ... n/2
   ///   static constexpr bool swapTopBottom = (type == PixelModuleLayout::kFEI3);           // top 0-n/2-1, bottom n/2 ... n-1  (or n-1 ... n/2)

   static constexpr unsigned int kRow=quirks::diodeColumnRowIndex<type>()[0];
   static constexpr unsigned int kColumn=quirks::diodeColumnRowIndex<type>()[1];

   // really compare row and column indices with matrix dimension so never swap here
   assert(   coordinates[0] < params.rows()
             && coordinates[1] < params.columns());

   static constexpr InDetDD::PixelDiodeTree::IndexType offset=quirks::rowColumnOffset<type>();

   auto rows_per_circuit = quirks::rowsPerCircuit<type>(params);

   std::array<unsigned int,2>   chip {static_cast<unsigned int>(coordinates[kRow]   /rows_per_circuit  ),
                                      static_cast<unsigned int>(coordinates[kColumn]/quirks::columnsPerCircuit<type>(params))};

   std::array<unsigned int,2> on_chip_coords{static_cast<unsigned int>(coordinates[kRow]    %rows_per_circuit),
                                             static_cast<unsigned int>(coordinates[kColumn] %quirks::columnsPerCircuit<type>(params))};

   assert(chip[1] < static_cast<unsigned int>(params.numberOfCircuitsPerRow())
          && (chip[0]*params.numberOfCircuitsPerRow()+chip[1]) < static_cast<unsigned int>(quirks::numberOfCircuits<type>(params)));

   if (quirks::rotatedCircuit<type>(chip[0])) {
      // top chips are rotated
      if constexpr(type==PixelModuleLayout::kFEI3) {
         on_chip_coords[0]=rows_per_circuit-1 - on_chip_coords[0];
      }
      if constexpr(type!=PixelModuleLayout::kDBMRotated) {
         on_chip_coords[1]=quirks::columnsPerCircuit<type>(params)-1-on_chip_coords[1];
      }

      if constexpr(circularFeNumbering) {
         // start top row from last FE then count downwards
         chip[1]=params.numberOfCircuitsPerRow()-1-chip[1];
      }
   }
   else {
      if constexpr(type!=PixelModuleLayout::kFEI3) {
         on_chip_coords[0]=rows_per_circuit-1 - on_chip_coords[0];
      }
      if constexpr(type==PixelModuleLayout::kDBMRotated) {
         on_chip_coords[1]=quirks::columnsPerCircuit<type>(params)-1-on_chip_coords[1];
      }
   }

   if constexpr(type==InDetDD::PixelModuleLayout::kFEI3) {
      assert( chip[0]<=1 );
      // top circuit rows numbered 0 .. n/2-1
      // bottom circuit row n-1 .. n/2
      // for kFEI3Mirrored the circuits are numbered "normally".
      chip[0]=1-chip[0];
   }

   auto computeFENumber=[&params](const std::array<unsigned int,2> &chip) {
      if constexpr(type==PixelModuleLayout::kITkQuad) {
         assert(params.numberOfCircuitsPerRow()==2);
         return chip[0]*2+chip[1];
      }
      else {
         return chip[0]*params.numberOfCircuitsPerRow()+chip[1];
      }
   };

   return {check_cast<std::int16_t>(computeFENumber(chip)),
           check_cast<std::int16_t>(on_chip_coords[0] +offset),
           check_cast<std::int16_t>(on_chip_coords[1] +offset)};
}

template <PixelModuleLayout type=PixelModuleLayout::kITkQuad>
auto createMultiCircuitTransformDiodeToCircuit() {
   return std::function<std::array<std::int16_t,3>
                        (const PixelReadoutScheme &, const std::array<InDetDD::PixelDiodeTree::IndexType,2> &)>(&transformDiodeToCircuitMultiCircuit<type>);
}


template <PixelModuleLayout type=PixelModuleLayout::kITkSingleChipBarrel>
std::array<std::int16_t,3>
transformDiodeToCircuitSingleCircuit(const PixelReadoutScheme &params,
                                  const std::array<InDetDD::PixelDiodeTree::IndexType,2> &coordinates)
{
   static constexpr unsigned short kRow=0u;
   static constexpr unsigned short kColumn=1u;

   if constexpr(type==PixelModuleLayout::kITkSingleChipBarrel) {
      assert(coordinates[kRow]<params.rows());
      assert(coordinates[kColumn]<params.columns());
      // pixel of one row are alternatingly connected to two columns
      // Sensor Type 1: 767,0 -> 0, 0
      const auto row = params.rows()-1-coordinates[kRow];
      return {check_cast<std::int16_t>(0),
              check_cast<std::int16_t>(row/2),
              check_cast<std::int16_t>(coordinates[kColumn]*2+(row&1))};
   }
   else if constexpr(type==PixelModuleLayout::kITkSingleChipRing) {
      assert(coordinates[kColumn]<=params.columns());
      assert(coordinates[kRow]<=params.rows());
      // in geometry <=ATLAS-P2-RUN4-05-00-01 columns and rows are swapped for single chip ring modules
      return {check_cast<std::int16_t>(0),
              check_cast<std::int16_t>(coordinates[kColumn]),
              check_cast<std::int16_t>(coordinates[kRow])};
   }
   else {
      // FEI4 starts at 1 rather than at zero.
      static constexpr InDetDD::PixelDiodeTree::IndexType offset=(type==PixelModuleLayout::kFEI4 || type==PixelModuleLayout::kFEI4Single) ? 1 : 0;
      return {check_cast<std::int16_t>(0),
              check_cast<std::int16_t>(quirks::adjustRow<type>(params,coordinates[kRow])+offset),
              check_cast<std::int16_t>(coordinates[kColumn]+offset)};
   }
}

template <PixelModuleLayout type=PixelModuleLayout::kITkSingleChipBarrel>
auto createSingleChipTransformDiodeToCircuit() {
   return std::function< std::array<std::int16_t,3>
                         (const PixelReadoutScheme &, const std::array<InDetDD::PixelDiodeTree::IndexType,2> &)>(&transformDiodeToCircuitSingleCircuit<type>);
}

}
#endif
