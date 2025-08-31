#include <bits/stdc++.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "common.hpp"
#include "CheckSum.hpp"
#include "CRC.hpp"
#include "error_inject.hpp"
using namespace std;

int main(int argc,char**argv){
    if(argc<6){
        cerr<<"Usage: sender_server <input.txt> <port> <crc_bits> <error_mode> <error_prob>\n";
        return 1;
    }
    string inFile=argv[1]; int port=stoi(argv[2]);
    int crc_bits=stoi(argv[3]); ErrMode mode=parseErrMode(argv[4]); double ep=stod(argv[5]);

    // defaults
    array<uint8_t,6> src={0xAA,0xBB,0xCC,0xDD,0xEE,0x01};
    array<uint8_t,6> dst={0x11,0x22,0x33,0x44,0x55,0x99};

    ifstream fin(inFile); // TEXT mode
    vector<uint8_t> data((istreambuf_iterator<char>(fin)), {});
    fin.close();

    int sfd=socket(AF_INET,SOCK_STREAM,0);
    int opt=1; setsockopt(sfd,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(opt));
    sockaddr_in addr{}; addr.sin_family=AF_INET; addr.sin_port=htons(port); addr.sin_addr.s_addr=INADDR_ANY;
    bind(sfd,(sockaddr*)&addr,sizeof(addr)); listen(sfd,1);
    cout<<"Sender listening on port "<<port<<"...\n";

    sockaddr_in cli{}; socklen_t clen=sizeof(cli);
    int cfd=accept(sfd,(sockaddr*)&cli,&clen); cout<<"Receiver connected\n";

    RNG rng(42); uint32_t poly=crc_poly_for_bits(crc_bits);
    size_t off=0; uint16_t seq=0;
    while(off<data.size()||(off==data.size()&&seq==0)){
        array<uint8_t,FRAME_SIZE>fr{}; Header h{};
        memcpy(h.dst,dst.data(),6); memcpy(h.src,src.data(),6);
        size_t plen=min(PAYLOAD_CAP,data.size()-off);
        h.seq=to_be16(seq); h.payload_len=to_be16(plen); h.crc_bits=crc_bits;
        memcpy(fr.data(),&h,HEADER_SIZE);
        if(plen>0) memcpy(fr.data()+HEADER_SIZE,data.data()+off,plen);

        size_t covered=HEADER_SIZE+PAYLOAD_CAP;
        uint16_t cs=checksum16_ones_complement(fr.data(),covered);
        fr[HEADER_SIZE+PAYLOAD_CAP]=cs>>8; fr[HEADER_SIZE+PAYLOAD_CAP+1]=cs&0xFF;
        uint32_t crc=crc_compute(fr.data(),covered,crc_bits,poly);
        uint32_t aligned=(crc_bits==32)?crc:(crc<<(32-crc_bits));
        uint32_t be=htonl(aligned); memcpy(fr.data()+HEADER_SIZE+PAYLOAD_CAP+2,&be,4);

        vector<uint8_t>tx(fr.begin(),fr.end()); inject_error(tx,mode,ep,rng);
        send(cfd,tx.data(),tx.size(),0);

        cout<<"Sent frame "<<seq<<" payload="<<plen<<"\n";
        off+=plen; seq++; if(plen==0) break;
    }
    close(cfd); close(sfd);
    return 0;
}