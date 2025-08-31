#include "error_inject.hpp"
#include <unordered_set>
#include <algorithm>
#include <iostream>

static void flip(std::vector<uint8_t>&b,size_t idx){
    size_t byte=idx/8; int bit=7-(idx%8); 
    b[byte]^=(1u<<bit);
    std::cerr << "[Error Injected byte" << byte << " , bit" << bit << "]\n";
}

void inject_error(std::vector<uint8_t>&f,ErrMode m,double p,RNG&rng){
    if(m==ErrMode::NONE||rng.p01()>p) return;
    size_t bits=f.size()*8;
    auto flipn=[&](size_t k){std::unordered_set<size_t>s;while(s.size()<k)s.insert(rng.randint(0,bits-1));for(auto i:s)flip(f,i);};
    switch(m){
        case ErrMode::SINGLE: flipn(1);break;
        case ErrMode::DOUBLE: flipn(2);break;
        case ErrMode::ODD: flipn((rng.p01()<0.5)?3:5);break;
        case ErrMode::BURST:{size_t L=std::min(rng.randint(2,16),bits);size_t st=rng.randint(0,bits-L);for(size_t i=0;i<L;i++)flip(f,st+i);}break;
        default:break;
    }
}

ErrMode parseErrMode(const std::string&s){
    std::string t=s;std::transform(t.begin(),t.end(),t.begin(),::tolower);
    if(t=="none")return ErrMode::NONE; if(t=="single")return ErrMode::SINGLE;
    if(t=="double")return ErrMode::DOUBLE;if(t=="odd")return ErrMode::ODD;
    if(t=="burst")return ErrMode::BURST; throw std::runtime_error("Bad error mode");
}