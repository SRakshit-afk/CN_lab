#ifndef ERROR_INJECT_HPP
#define ERROR_INJECT_HPP
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

enum class ErrMode{NONE,SINGLE,DOUBLE,ODD,BURST};
struct RNG{
    std::mt19937_64 gen;
    explicit RNG(uint64_t s):gen(s){}
    double p01(){return std::uniform_real_distribution<double>(0,1)(gen);}
    size_t randint(size_t l,size_t h){return std::uniform_int_distribution<size_t>(l,h)(gen);}
};
void inject_error(std::vector<uint8_t>& f,ErrMode m,double prob,RNG& rng);
ErrMode parseErrMode(const std::string&s);
#endif