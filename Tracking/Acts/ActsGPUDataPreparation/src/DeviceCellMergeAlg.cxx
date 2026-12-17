/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "DeviceCellMergeAlg.h"

#include "StoreGate/ReadHandle.h"
#include "StoreGate/WriteHandle.h"

#include <vecmem/utils/copy.hpp>
#include <vecmem/utils/tuple.hpp>

#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace ActsTrk {

namespace {

/// The number of columns of a vecmem SoA view (vecmem has its own tuple).
template <typename T>
struct ColumnCount;
template <typename... Ts>
struct ColumnCount<vecmem::tuple<Ts...>>
    : std::integral_constant<std::size_t, sizeof...( Ts )> {};

/// Copies every column of @c from into @c to, starting at element @c offset.
/// Both are flat collections, so every column is a plain vector.
template <typename FROM, typename TO, std::size_t... I>
void copyColumns( const vecmem::copy& copy, const FROM& from, TO& to,
                  std::size_t offset, vecmem::copy::type::copy_type type,
                  std::vector<vecmem::copy::event_type>& events,
                  std::index_sequence<I...> )
{
  ( [&] {
      const auto& src = from.template get<I>();
      auto& dst = to.template get<I>();
      using value_type = std::remove_pointer_t<
          typename std::remove_reference_t<decltype( dst )>::pointer>;
      vecmem::data::vector_view<value_type> slice(
          src.capacity(), dst.ptr() + offset );
      events.push_back( copy( src, slice, type ) );
    }(),
    ... );
}

}  // namespace

StatusCode DeviceCellMergeAlg::initialize()
{
  ATH_CHECK( m_deviceInputs.initialize() );
  ATH_CHECK( m_hostInputs.initialize() );
  ATH_CHECK( m_output.initialize() );
  ATH_CHECK( m_deviceMR.retrieve() );
  ATH_CHECK( m_copies.retrieve() );
  if ( m_deviceInputs.empty() && m_hostInputs.empty() ) {
    ATH_MSG_ERROR( "No input cell collections configured" );
    return StatusCode::FAILURE;
  }
  return StatusCode::SUCCESS;
}

StatusCode DeviceCellMergeAlg::execute( const EventContext& ctx ) const
{
  // The inputs, in output order: the device ones first, then the host ones.
  // They are all fixed-size buffers, so capacity is the element count.
  std::vector<std::pair<Cells::const_view, vecmem::copy::type::copy_type>> inputs;
  std::size_t nDevice = 0;
  for ( auto handle : m_deviceInputs.makeHandles( ctx ) ) {
    ATH_CHECK( handle.isValid() );
    inputs.emplace_back( *handle, vecmem::copy::type::device_to_device );
    nDevice += handle->capacity();
  }
  std::size_t n = nDevice;
  for ( auto handle : m_hostInputs.makeHandles( ctx ) ) {
    ATH_CHECK( handle.isValid() );
    inputs.emplace_back( *handle, vecmem::copy::type::host_to_device );
    n += handle->capacity();
  }
  const auto size = static_cast<Cells::buffer::size_type>( n );

  // All of them, one after the other, in the output
  auto copy = m_copies->deviceCopy( ctx );
  auto output = std::make_unique<Cells::buffer>( size, m_deviceMR->mr() );
  copy->setup( *output )->ignore();
  {
    Cells::view out = *output;
    constexpr auto columns = std::make_index_sequence<
        ColumnCount<Cells::view::tuple_type>::value>{};
    std::vector<vecmem::copy::event_type> events;
    std::size_t offset = 0;
    for ( const auto& [view, type] : inputs ) {
      const std::size_t count = view.capacity();
      if ( count > 0 ) {
        copyColumns( *copy, view, out, offset, type, events, columns );
      }
      offset += count;
    }
    for ( auto& event : events ) {
      event->wait();
    }
  }

  ATH_MSG_DEBUG( "Merged " << nDevice << " device and " << n - nDevice
                 << " host cells" );

  SG::WriteHandle<Cells::buffer> handle( m_output, ctx );
  ATH_CHECK( handle.record( std::move( output ) ) );
  return StatusCode::SUCCESS;
}

}  // namespace ActsTrk
