#pragma once
#include <cstddef>
#include <cstdint>

namespace gateway {

// CRC-16/CCITT-FALSE: poly 0x1021, init 0xFFFF, no bit reflection, no final XOR.
std::uint16_t crc16(const std::uint8_t* data, std::size_t len);

} // namespace gateway
