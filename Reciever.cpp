#include <bits/stdc++.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "common.hpp"
#include "CheckSum.hpp"
#include "CRC.hpp"
using namespace std;

static bool recv_full(int fd,uint8_t*b,size_t l){
    size_t g=0;
    while(g<l){
        ssize_t n=recv(fd,b+g,l-g,0);
        if(n<=0) return 0;
        g+=n;
    }
    return 1;
}

// helper: print hex
static void print_bytes(const std::string& label, const uint8_t* data, size_t len) {
    std::cout << label << " (" << len << " bytes):\n";
    for (size_t i = 0; i < len; i++) {
        printf("%02X ", data[i]);
        if ((i+1) % 16 == 0) printf("\n");
    }
    if (len % 16 != 0) printf("\n");
}

int main(int argc,char**argv){
    if(argc<4){
        cerr<<"Usage: receiver_client <server_ip> <port> <output.txt>\n";
        return 1;
    }
    string ip=argv[1]; int port=stoi(argv[2]); string outFile=argv[3];

    int fd=socket(AF_INET,SOCK_STREAM,0);
    sockaddr_in srv{};
    srv.sin_family=AF_INET;
    srv.sin_port=htons(port);
    inet_pton(AF_INET,ip.c_str(),&srv.sin_addr);

    connect(fd,(sockaddr*)&srv,sizeof(srv));
    cout<<"Connected to sender\n";

    vector<uint8_t> outd; size_t frames=0;
    while(true){
        array<uint8_t,FRAME_SIZE>rx{};
        if(!recv_full(fd,rx.data(),rx.size())) break;

        Header h{}; memcpy(&h,rx.data(),HEADER_SIZE);
        uint16_t seq=from_be16(h.seq);
        uint16_t plen=from_be16(h.payload_len);
        int cb=h.crc_bits;

        // extract checksum + CRC from trailer
        uint16_t rxcs=(rx[HEADER_SIZE+PAYLOAD_CAP]<<8)|rx[HEADER_SIZE+PAYLOAD_CAP+1];
        uint32_t be; memcpy(&be,rx.data()+HEADER_SIZE+PAYLOAD_CAP+2,4);
        uint32_t rxcrc_al=ntohl(be);
        uint32_t rxcrc=(cb==32)?rxcrc_al:(rxcrc_al>>(32-cb));

        // now checksum+CRC cover header+PAYLOAD_CAP (payload + padding)
        size_t covered=HEADER_SIZE+PAYLOAD_CAP;
        uint16_t calc_cs=checksum16_ones_complement(rx.data(),covered);
        uint32_t calc_crc=crc_compute(rx.data(),covered,cb,crc_poly_for_bits(cb));

        bool badcs=(rxcs!=calc_cs), badcrc=(rxcrc!=calc_crc);

        cout<<"Frame "<<seq<<" | payload="<<plen
            <<" | checksum="<<(badcs?"FAIL":"OK")
            <<" | CRC"<<cb<<"="<<(badcrc?"FAIL":"OK")<<"\n";

        if(!badcs && !badcrc){
            outd.insert(outd.end(),rx.begin()+HEADER_SIZE,rx.begin()+HEADER_SIZE+plen);
        }

        // if last frame (payload < capacity)
        if(plen < PAYLOAD_CAP){
            cout << "=== Last Frame ===\n";
            print_bytes("Header", rx.data(), HEADER_SIZE);
            print_bytes("Payload", rx.data()+HEADER_SIZE, plen);
            if(plen < PAYLOAD_CAP){
                print_bytes("Padding", rx.data()+HEADER_SIZE+plen, PAYLOAD_CAP - plen);
            }
            print_bytes("Trailer", rx.data()+HEADER_SIZE+PAYLOAD_CAP, TRAILER_SIZE);
            cout << "==================================\n";
        }

        frames++;
    }
    close(fd);

    ofstream fout(outFile); // TEXT mode
    fout.write((char*)outd.data(),outd.size());
    fout.close();
    cout<<"Reconstructed "<<outd.size()<<" chars into "<<outFile<<"\n";
    return 0;
}