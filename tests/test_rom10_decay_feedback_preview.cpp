#include "trollfx/rom10_decay_feedback_preview.hpp"
#include <array>
#include <cstdio>
using namespace trollfx::es5510::rom10;
int main() {
    int failures=0;
    #define CHECK(x) do { if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);++failures;} }while(false)
    std::array<Write,5> w{};
    std::size_t n=0;
    const auto check_group=[&](int decay,int lf,std::array<unsigned,5> expected) {
        CHECK(encode_decay_pair(decay,lf,w.data(),w.size(),n));
        CHECK(n==5);
        constexpr std::array<unsigned,5> regs{0x6e,0x6c,0x71,0x72,0x73};
        for(std::size_t i=0;i<w.size();++i) {
            CHECK(w[i].gpr==regs[i]);
            CHECK(w[i].value24==expected[i]);
        }
    };
    check_group(24,5,{0x1f0000,0x07001f,0x1f0000,0xe10000,0x787dff});
    check_group(25,5,{0x200000,0x070020,0x200000,0xe00000,0x77ffff});
    check_group(24,6,{0x1f0000,0x08001f,0x1f0000,0xe10000,0x787dff});
    for(int d=0;d<=99;++d) for(int lf=-99;lf<=99;++lf) {
        CHECK(encode_decay_pair(d,lf,w.data(),w.size(),n));
        const auto expected=w;
        CHECK(encode_lf_pair(lf,d,w.data(),w.size(),n));
        CHECK(n==5);
        for(std::size_t i=0;i<5;++i) {
            CHECK(w[i].value24<=0xffffffu);
            CHECK(w[i].gpr==expected[i].gpr && w[i].value24==expected[i].value24);
        }
    }
    CHECK(!encode_decay_pair(100,0,w.data(),w.size(),n));
    CHECK(!encode_decay_pair(0,-100,w.data(),w.size(),n));
    CHECK(!encode_decay_pair(0,0,w.data(),4,n));
    for(int v=0;v<=99;++v) {
        CHECK(encode_ddl_feedback_target(v,w.data(),w.size(),n));
        CHECK(n==1 && w[0].gpr==0x06);
        CHECK(w[0].value24==0 || (w[0].value24>=0x810000 && w[0].value24<=0xff0000));
    }
    CHECK(encode_ddl_feedback_target(25,w.data(),w.size(),n));
    CHECK(w[0].value24==0xe00000);
    CHECK(encode_ddl_feedback_target(26,w.data(),w.size(),n));
    CHECK(w[0].value24==0xdf0000);
    CHECK(!encode_ddl_feedback_target(-1,w.data(),w.size(),n));
    CHECK(!encode_ddl_feedback_target(100,w.data(),w.size(),n));
    return failures ? 1 : 0;
}
