#ifndef CHECKSUM_HPP
#define CHECKSUM_HPP
#include <cstddef>
#include <cstdint>
uint16_t checksum16_ones_complement(const uint8_t* data, size_t len);
#endif