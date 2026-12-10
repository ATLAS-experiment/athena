/*
 Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef MUONCABLINGDATA_TGCCABLINGDATA_H
#define MUONCABLINGDATA_TGCCABLINGDATA_H

/** @file TgcCablingData.h
 *  @brief Unpacked TGC offline/readout identifiers and their translation cache.
 */

#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <iosfwd>

namespace MuonR4 {

/// Number of channels, and hence hit-bitmap bits, in one TGC ASD.
inline constexpr int TgcChannelsPerASD{16};
/// ASD channel numbers in the cabling JSON start at one.
inline constexpr int TgcFirstASDChannel{1};

/** @brief Unpacked offline identifier of one TGC wire or strip channel.
 *
 * Fields are stored in dictionary order. Array comparison provides the same
 * lexicographical ordering for map keys. The all-zero value is the empty ID.
 */
struct TgcCablingOfflineID {
    /// Indices into the offline identifier array.
    enum class Field : std::size_t {
        StationName,  ///< Station-name index from TgcIdHelper.
        StationEta,   ///< Signed station eta; its sign identifies the side.
        StationPhi,   ///< Station phi index.
        GasGap,       ///< Gas-gap index.
        IsStrip,      ///< Zero for a wire, one for a strip.
        Channel,      ///< Offline channel number.
        Count
    };

    /// Access a field; Field::Count is a size sentinel, not a valid index.
    constexpr int8_t& operator[](Field field) { return m_fields[static_cast<std::size_t>(field)]; }
    constexpr std::int8_t operator[](Field field) const { return m_fields[static_cast<std::size_t>(field)]; }

    /// Compare all stored fields; ordering follows the Field enumeration.
    bool operator==(const TgcCablingOfflineID&) const = default;
    auto operator<=>(const TgcCablingOfflineID&) const = default;

    /// Whether every identifier field is zero.
    constexpr bool operator!() const { return m_fields == decltype(m_fields){}; }

private:
    std::array<int8_t, static_cast<std::size_t>(Field::Count)> m_fields{};
};

/** @brief Readout address and one-channel hit bitmaps for a TGC channel.
 *
 * A channel can have one or two cell addresses. A missing second address is
 * encoded as -1 with a zero second bitmap. The signed bitmap representation
 * preserves all 16 bits, including bit 15. The all-zero value is the empty ID.
 */
struct TgcCablingReadoutID {
    /// Indices into the readout identifier array, also defining map-key order.
    enum class Field : std::size_t {
        SLID,          ///< Sector-logic identifier.
        CellAddress1,  ///< First cell address.
        CellAddress2,  ///< Optional second cell address, or -1.
        HitBitmap1,    ///< One-channel bitmap for the first cell address.
        HitBitmap2,    ///< Bitmap for the second address, or zero.
        Count
    };

    /// Access a field; Field::Count is a size sentinel, not a valid index.
    constexpr int16_t& operator[](Field field) { return m_fields[static_cast<std::size_t>(field)]; }
    constexpr std::int16_t operator[](Field field) const { return m_fields[static_cast<std::size_t>(field)]; }

    /// Compare all stored fields; ordering follows the Field enumeration.
    bool operator==(const TgcCablingReadoutID&) const = default;
    auto operator<=>(const TgcCablingReadoutID&) const = default;

    /// Whether every readout field is zero.
    constexpr bool operator!() const { return m_fields == decltype(m_fields){}; }

private:
    std::array<int16_t, static_cast<std::size_t>(Field::Count)> m_fields{};
};

using OfflineField = TgcCablingOfflineID::Field;
using ReadoutField = TgcCablingReadoutID::Field;

/** @brief Translation cache containing both offline and readout identifiers.
 *
 * Conversion updates one identifier while preserving the other. Ordering the
 * combined object is disabled; each map uses the appropriate identifier base.
 */
struct TgcCablingData : public TgcCablingOfflineID,
                        public TgcCablingReadoutID {
    TgcCablingData() = default;
    using TgcCablingOfflineID::operator[];
    using TgcCablingReadoutID::operator[];

    bool operator<(const TgcCablingData&) const = delete;

    bool operator==(const TgcCablingData& other) const {
        return static_cast<const TgcCablingOfflineID&>(*this) == other &&
               static_cast<const TgcCablingReadoutID&>(*this) == other;
    }

    bool operator!=(const TgcCablingData& other) const {
        return !(*this == other);
    }
};

std::ostream& operator<<(std::ostream& ostr,
                         const TgcCablingOfflineID& obj);
std::ostream& operator<<(std::ostream& ostr,
                         const TgcCablingReadoutID& obj);
std::ostream& operator<<(std::ostream& ostr,
                         const TgcCablingData& obj);

}  // namespace MuonR4

#endif
