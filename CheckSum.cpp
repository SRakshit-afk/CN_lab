#include "CheckSum.hpp"

uint16_t checksum16_ones_complement(const uint8_t* data, size_t len){
    uint32_t sum=0;
    size_t i=0;
    while (i+1<len){
        uint16_t w=(data[i]<<8)|data[i+1];
        sum+=w; if(sum&0x10000) sum=(sum&0xFFFF)+1;
        i+=2;
    }
    if(i<len){ uint16_t w=(data[i]<<8); sum+=w; if(sum&0x10000) sum=(sum&0xFFFF)+1; }
    return (uint16_t)~(sum&0xFFFF);
}