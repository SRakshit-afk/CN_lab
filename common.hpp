#ifndef COMMON_HPP
#define COMMON_HPP

#include <array>
#include <cstdint>
#include <string>
#include <stdexcept>
#include <arpa/inet.h>

static constexpr size_t FRAME_SIZE = 64;
static constexpr size_t HEADER_SIZE = 17;
static constexpr size_t TRAILER_SIZE = 6;
static constexpr size_t PAYLOAD_CAP = FRAME_SIZE - HEADER_SIZE - TRAILER_SIZE; // 41

#pragma pack(push,1)
struct Header {
    uint8_t dst[6];
    uint8_t src[6];
    uint16_t seq; // network byte order
    uint16_t payload_len; // network byte order
    uint8_t crc_bits; // 8|10|16|32
};
#pragma pack(pop)

inline uint16_t to_be16(uint16_t x){ return htons(x); }
inline uint16_t from_be16(uint16_t x){ return ntohs(x); }

inline uint8_t hexNibble(char c){
    if ('0'<=c && c<='9') return c-'0';
    if ('a'<=c && c<='f') return 10+(c-'a');
    if ('A'<=c && c<='F') return 10+(c-'A');
    throw std::runtime_error("Bad hex char");
}

inline std::array<uint8_t,6> parseMAC(const std::string& s){
    std::array<uint8_t,6> mac{};
    int i=0,n=s.size();
    for (int b=0;b<6;b++){
        if (i+1>=n) throw std::runtime_error("Bad MAC");
        mac[b] = (hexNibble(s[i])<<4)|hexNibble(s[i+1]);
        i+=2;
        if (b<5){ if (s[i]!=':') throw std::runtime_error("Bad MAC"); i++; }
    }
    return mac;
}

#endif