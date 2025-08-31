#include "CRC.hpp"
#include <stdexcept>

uint32_t crc_compute(const uint8_t* data, size_t len, int width, uint32_t poly){
    uint32_t rem=0;
    uint32_t mask=(width==32)?0xFFFFFFFFu:((1u<<width)-1u);
    uint32_t top=1u<<(width-1);
    for(size_t i=0;i<len;i++){
        uint8_t b=data[i];
        for(int j=0;j<8;j++){
            int in=(b&0x80)?1:0; b<<=1;
            int msb=(rem&top)?1:0;
            rem=((rem<<1)|in)&mask;
            if(msb) rem^=poly;
        }
    }
    return rem&mask;
}

uint32_t crc_poly_for_bits(int w){
    switch(w){
        case 8: return 0xE5u; // x^8+x^7+x^6+x^4+x^2+1
        case 10: return 0x233u; // x^10+x^9+x^5+x^4+x+1
        case 16: return 0x8005u; // x^16+x^15+x^2+1
        case 32: return 0x04C11DB7u; // Ethernet
        default: throw std::runtime_error("Bad CRC width");
    }
}