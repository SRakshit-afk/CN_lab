#ifndef CRC_HPP
#define CRC_HPP
#include <cstddef>
#include <cstdint>
uint32_t crc_compute(const uint8_t* data,size_t len,int width,uint32_t poly);
uint32_t crc_poly_for_bits(int width); // 8,10,16,32
#endif