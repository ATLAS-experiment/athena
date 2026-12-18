/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

///////////////////////////////////////////////////////////////////
// SiDetectorElementStatus.h
///////////////////////////////////////////////////////////////////
// (c) ATLAS Detector software
///////////////////////////////////////////////////////////////////


#ifndef INDETREADOUTGEOMETRY_SIDETECTORELEMENTINFO_H
#define INDETREADOUTGEOMETRY_SIDETECTORELEMENTINFO_H

#include <vector>
#include <utility>
#include <variant>
#include <type_traits>
#include <cstdint>
#include "Identifier/IdentifierHash.h"
#include "InDetReadoutGeometry/SiDetectorElement.h"
#include "InDetReadoutGeometry/SiDetectorElementCollection.h"
#include "InDetReadoutGeometry/KeyRanges.h"
#include "InDetReadoutGeometry/CellStatusContainerProxy.h"


// @TODO remove in the future once new Pixel and SCT conditions summary information is fully validated
//#ifndef DO_VALIDATE_STATUS_ARRAY
//#  define DO_VALIDATE_STATUS_ARRAY
//#endif

#ifdef DO_VALIDATE_STATUS_ARRAY
#define  VALIDATE_STATUS_ARRAY_ACTIVATED true
#include <stdexcept>
namespace dbg {
   void break_point( bool input1, bool input2, const char *label);
   void break_point( double input1, double input2, const char *label);
   void break_point( uint64_t input1, uint64_t input2, const char *label);


}

#define  VALIDATE_STATUS_ARRAY( use_info, info_val, summary_val)     \
   {  \
   auto is_good = summary_val; \
   auto is_good_precomp =  (use_info) ? info_val : is_good; \
   if (is_good != is_good_precomp) { \
        dbg::break_point(is_good, is_good_precomp,#info_val);          \
        [[maybe_unused]] auto is_good_precomp2 = info_val;  \
        [[maybe_unused]] auto is_good2 = summary_val;       \
        throw std::logic_error("Inconsistent conditions summary information." ); \
   } } \
   do { } while (0)
#else
#define  VALIDATE_STATUS_ARRAY_ACTIVATED false
#define  VALIDATE_STATUS_ARRAY( use_info, info_val, summary_val)       do { } while (0)
#endif


// @TODO move to namespace InDetDD ?
namespace InDet {
    class SiDetectorDesign;

   //  @TODO or use bitset ?
    using ChipFlags_t = unsigned short;

    class SiDetectorElementStatus  {
    public:
       using ModuleBadCellContainer_t = std::variant<KeyRanges<std::uint16_t>,
                                                     KeyRanges<std::uint32_t> >;

       SiDetectorElementStatus(const InDetDD::SiDetectorElementCollection &detector_elements);

       SiDetectorElementStatus(const SiDetectorElementStatus &si_detector_element_status)
          : m_detectorElements(si_detector_element_status.m_detectorElements),
            m_elementStatus( si_detector_element_status.m_elementStatus ),
            m_elementChipStatus( si_detector_element_status.m_elementChipStatus ),
            // cppcheck-suppress copyCtorPointerCopying
            m_badCells( si_detector_element_status.m_badCells ),
            m_owner( false ),
            m_makeBadCellKey(si_detector_element_status.m_makeBadCellKey)
       {
       }

       SiDetectorElementStatus(const InDetDD::SiDetectorElementCollection &detector_elements,
                               const std::vector< ModuleBadCellContainer_t > &bad_cells)
          : m_detectorElements(&detector_elements),
            m_badCells(const_cast<std::vector< ModuleBadCellContainer_t > *>(&bad_cells)), // const_cast but not owned object treated as const.
            m_owner(false)
       {}

       virtual ~SiDetectorElementStatus() { if (m_owner) delete m_badCells; }

       SiDetectorElementStatus& operator= (const SiDetectorElementStatus &) = delete;

       unsigned int numberOfChips(const IdentifierHash& hash) const {
          return numberOfChips(getDetectorElement(hash)->design());
       }
       const InDetDD::SiDetectorElement* getDetectorElement(const IdentifierHash& hash) const {
          return m_detectorElements->at(hash.value());
       }
       const InDetDD::SiDetectorElementCollection& getDetectorElements() const {
          return *m_detectorElements;
       }
       bool isGood(IdentifierHash hash)                             const {
          return m_elementStatus.at(hash.value());
       }
       bool isChipGood(IdentifierHash hash, unsigned int chip)      const {
#ifndef NDEBUG
          assert( m_elementStatus.empty() || (chip < numberOfChips(hash) && ((1<<(numberOfChips(hash)-1) ) <= std::numeric_limits<ChipFlags_t>::max())));
#endif
          return m_elementChipStatus.empty() || m_elementChipStatus.at(hash.value()) & (1<<chip);
       }

       bool isCellGood(IdentifierHash hash, const InDetDD::DetectorDesign &design, const Amg::Vector2D &localPos) const {
          if (m_badCells->empty()) return true;
          return std::visit([&design,&localPos,this](const auto &badCells) -> bool {
             if (!badCells.empty()) {
                using BadCellContainer_t = std::decay_t<decltype(badCells)>;
                InDetDD::SiCellId cellId=design.cellIdOfPosition(InDetDD::SiLocalPosition(localPos));
                if (cellId.isValid()) {
                   // The cellId can be invalid if localPos is outside the sensitive area of the module.
                   auto key = m_makeBadCellKey(design,cellId);
                   CellStatusContainerProxy<typename BadCellContainer_t::value_type>  cellStatus(badCells);
                   assert( std::in_range<typename BadCellContainer_t::value_type>(key));
                   return cellStatus.isGood(static_cast<typename BadCellContainer_t::value_type>(key));
                }
             }
             return true;
          }, std::as_const(m_badCells)->at(hash));
       }
       bool isCellGood(IdentifierHash hash, unsigned int cell_key) const {
          assert(m_badCells);
          if (m_badCells->empty()) return true;
          return std::visit([cell_key](const auto &badCells) -> bool {
             using BadCellContainer_t = std::decay_t<decltype(badCells)>;
             assert( BadCellContainer_t::baseKey(cell_key) == cell_key);
             return !badCells.isInList(static_cast<typename BadCellContainer_t::value_type>(cell_key));
          },std::as_const(m_badCells)->at(hash));
       }

       /** bitwise AND of module and chip status bits.
        */
       SiDetectorElementStatus  &merge(const SiDetectorElementStatus  &a);

       const std::vector<bool>         &getElementStatus()             const { return m_elementStatus; }
       std::vector<bool>               &getElementStatus()                   { return m_elementStatus; }
       const std::vector<ChipFlags_t>  &getElementChipStatus()         const { return m_elementChipStatus; }
       std::vector<ChipFlags_t>        &getElementChipStatus()               { return m_elementChipStatus; }

       template <typename Key_t>
       CellStatusContainerProxy<Key_t> getBadCells(IdentifierHash id_hash) const {
          assert(m_badCells);
          if (!m_badCells->empty()) {
             const ModuleBadCellContainer_t &module_bad_cells = m_badCells->at(id_hash);
             // @TODO should not check but just throw if called with wrong type.
             if (std::holds_alternative<KeyRanges<Key_t > >(module_bad_cells)) {
                return CellStatusContainerProxy<Key_t>( std::get<KeyRanges<Key_t > >(module_bad_cells));
             }
          }
          return CellStatusContainerProxy<Key_t>();
       }

       // Populate the bad cell container with one empty container per module
       virtual std::vector<ModuleBadCellContainer_t>  &createBadCells() = 0;

       const std::vector<ModuleBadCellContainer_t >  &getBadCells() const { return *m_badCells; }

       /** Get a non-const bad cells container owned by this instance.
        * Will create a copy of the bad cells container if it is not owned by this instance.
        */
       std::vector<ModuleBadCellContainer_t >        &getBadCells()       { if (!m_owner) { copyBadCells(); } return *m_badCells; }

    protected:
       virtual unsigned int numberOfChips(const InDetDD::SiDetectorDesign& design) const = 0;
       void setMakeBadCellKey(std::function< unsigned int(const InDetDD::DetectorDesign &, const InDetDD::SiCellId &)> &&makeKey) {
          m_makeBadCellKey=makeKey;
       }

       // resize bad cell container to the maximum number of modules (i.e. id hashes), for the given key type
       // An existing container must either be empty or already of the
       // correct size.
       template <std::unsigned_integral T_Key>
       std::vector<ModuleBadCellContainer_t >  &resizeBadCellContainer() {
          assert(!m_elementStatus.empty() && (!m_detectorElements || m_elementStatus.size() == m_detectorElements->size()));
          std::vector<SiDetectorElementStatus::ModuleBadCellContainer_t > &bad_cells=getBadCells();
          if (bad_cells.size() != m_elementStatus.size()) {
            assert(bad_cells.empty());
            using BadCellContainer_t = KeyRanges<T_Key>;
            bad_cells.resize(m_elementStatus.size(),
                             SiDetectorElementStatus::ModuleBadCellContainer_t(BadCellContainer_t()));
          }
          return bad_cells;
       }

       /// create a bad cell key for the given cell of a certain module design.
       /// @param design the module design of the module the cell is in.
       /// @param id the cell id.
       /// @return the cell key
       template <std::unsigned_integral T_Key>
       T_Key makeBadCellKey(const InDetDD::DetectorDesign &design, const InDetDD::SiCellId &id) const {
          auto ret = m_makeBadCellKey(design,id);
          assert( std::in_range<T_Key>(ret) );
          return static_cast<T_Key>(ret);
       }

    private:
       static void notOwningBadCells() ;
       void copyBadCells() {
          m_badCells = new std::vector<ModuleBadCellContainer_t > (*m_badCells);
          m_owner=true;
       }

       const InDetDD::SiDetectorElementCollection *m_detectorElements = nullptr;
       std::vector<bool>                           m_elementStatus;
       std::vector<ChipFlags_t>                    m_elementChipStatus;
       std::vector<ModuleBadCellContainer_t >   *m_badCells = nullptr;
       bool                                         m_owner = false;
       // @TODO replace by virtual function ?
       std::function< unsigned int(const InDetDD::DetectorDesign &, const InDetDD::SiCellId &)> m_makeBadCellKey;
    };

    inline SiDetectorElementStatus::SiDetectorElementStatus(const InDetDD::SiDetectorElementCollection &detector_elements)
            : m_detectorElements(&detector_elements),
              m_badCells(new std::vector< SiDetectorElementStatus::ModuleBadCellContainer_t >()),
              m_owner(true)
           {}

} // namespace InDetDD

#include "AthenaKernel/CLASS_DEF.h"
CLASS_DEF( InDet::SiDetectorElementStatus , 154354418 , 1 )

CONDCONT_MIXED_DEF( InDet::SiDetectorElementStatus, 207353830 );

#endif // INDETREADOUTGEOMETRY_SIDETECTORELEMENTINFO_
