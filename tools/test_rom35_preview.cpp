// SPDX-License-Identifier: GPL-3.0-only
// Standalone arithmetic regression, no private assets needed.
// c++ -std=c++17 -Iinclude -Isrc tools/test_rom35_preview.cpp -o /tmp/test_rom35 && /tmp/test_rom35
#include "trollfx/rom35_factory_mapped_handlers.hpp"
#include <cstdio>
using namespace trollfx::es5510::rom35;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); return 1; } } while (0)
int main() {
    Write w[5]{};
    std::size_t n=0;
    for(const auto& m:kMappings) {
        CHECK(m.encoder || m.coupled_encoder);
        const auto encode=[&](int v){
            if(m.encoder) return m.encoder(v,w,5,n);
            for(const auto& peer:kMappings) if(peer.id==m.coupled_peer_id)
                return m.coupled_encoder(v,peer.default_value,w,5,n);
            return false;
        };
        for(int v=m.minimum;v<=m.maximum;++v) {
            CHECK(encode(v));
            CHECK(n>0 && n<=5);
            for(std::size_t i=0;i<n;++i) CHECK(w[i].gpr<0xc0 && w[i].value24<=0xffffff);
        }
        CHECK(!encode(m.minimum-1));
        CHECK(!encode(m.maximum+1));
    }
    const int times[]={0,1,2,300,586,1113,1500};
    const unsigned values[]={0x900,0x2700,0x4500,0x233100,0x44b500,0x827700,0xafd100};
    for(int i=0;i<7;++i) {
        CHECK(encode_time<0x34>(times[i],w,5,n) && w[0].gpr==0x34 && w[0].value24==values[i]);
    }
    CHECK(encode_feedback<0x96>(-35,w,5,n) && w[0].value24==0xd30000);
    CHECK(encode_feedback<0x96>(-34,w,5,n) && w[0].value24==0xd40000);
    CHECK(encode_feedback<0x89>(0,w,5,n) && w[0].value24==0);
    CHECK(encode_feedback<0x89>(1,w,5,n) && w[0].value24==0x010000);
    CHECK(encode_rate(31,w,5,n) && w[0].value24==0x145);
    CHECK(encode_rate(32,w,5,n) && w[0].value24==0x15d);
    for(std::size_t i=1;i<kPreviewRate.size();++i) CHECK(kPreviewRate[i]>kPreviewRate[i-1]);
    CHECK(encode_bus2_mix(90,w,5,n) && n==2 && w[0].value24==0x7fff00 && w[1].value24==0x120000);
    CHECK(encode_bus2_mix(91,w,5,n) && n==2 && w[0].value24==0x7fff00 && w[1].value24==0x100000);
    CHECK(encode_phase(0,w,5,n) && w[0].value24==0);
    CHECK(encode_phase(1,w,5,n) && w[0].value24==0x010101);
    CHECK(encode_echo_level(0,w,5,n) && w[0].value24==0);
    CHECK(encode_echo_level(1,w,5,n) && w[0].value24==0x000b00);
    CHECK(encode_echo_level(70,w,5,n) && w[0].value24==0x2c2100);
    CHECK(encode_echo_level(71,w,5,n) && w[0].value24==0x2d6b00);
    std::puts("ROM35 preview encoder bounds and observed anchors PASS");
    return 0;
}
