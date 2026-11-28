// Direct-call runner for the original OS 3.53 HALL DECAY/LFD routines.
// The hash-verified private ROM path is supplied by hall_joint_direct_probe.py.
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
extern "C" {
#include "m68k.h"
int asr_instr_hook_on = 1;
int asr_int_ack(int) { return 0; }
void asr_reset_instr(void) {}
void asr_instr_hook(unsigned int pc);
}

static std::vector<uint8_t> mem(1u << 24);
struct Write { uint8_t gpr; uint32_t value; };
static std::vector<Write> writes;
static bool done = false;
static constexpr uint32_t HOST_PC = 0xFFFF8030;
static constexpr uint32_t STOP_PC = 0x00005000;
static uint32_t bus(unsigned int a) { return a & 0xFFFFFFu; }

extern "C" unsigned int m68k_read_memory_8(unsigned int a) { return mem[bus(a)]; }
extern "C" unsigned int m68k_read_memory_16(unsigned int a) {
    a=bus(a); return (mem[a]<<8)|mem[(a+1)&0xffffff];
}
extern "C" unsigned int m68k_read_memory_32(unsigned int a) {
    return (m68k_read_memory_16(a)<<16)|m68k_read_memory_16(a+2);
}
extern "C" unsigned int m68k_read_immediate_16(unsigned int a) { return m68k_read_memory_16(a); }
extern "C" unsigned int m68k_read_immediate_32(unsigned int a) { return m68k_read_memory_32(a); }
extern "C" unsigned int m68k_read_pcrelative_8(unsigned int a) { return m68k_read_memory_8(a); }
extern "C" unsigned int m68k_read_pcrelative_16(unsigned int a) { return m68k_read_memory_16(a); }
extern "C" unsigned int m68k_read_pcrelative_32(unsigned int a) { return m68k_read_memory_32(a); }
extern "C" unsigned int m68k_read_disassembler_8(unsigned int a) { return m68k_read_memory_8(a); }
extern "C" unsigned int m68k_read_disassembler_16(unsigned int a) { return m68k_read_memory_16(a); }
extern "C" unsigned int m68k_read_disassembler_32(unsigned int a) { return m68k_read_memory_32(a); }
extern "C" void m68k_write_memory_8(unsigned int a,unsigned int v) { mem[bus(a)]=v; }
extern "C" void m68k_write_memory_16(unsigned int a,unsigned int v) {
    a=bus(a); mem[a]=v>>8; mem[(a+1)&0xffffff]=v;
}
extern "C" void m68k_write_memory_32(unsigned int a,unsigned int v) {
    m68k_write_memory_16(a,v>>16); m68k_write_memory_16(a+2,v);
}
extern "C" void m68k_write_memory_32_pd(unsigned int a,unsigned int v) { m68k_write_memory_32(a,v); }

static void hook(unsigned int pc) {
    if (bus(pc)==bus(HOST_PC))
        writes.push_back({static_cast<uint8_t>(m68k_get_reg(nullptr,M68K_REG_D1)),
                          m68k_get_reg(nullptr,M68K_REG_D2)&0xFFFFFFu});
    if (bus(pc)==STOP_PC) { done=true; m68k_end_timeslice(); }
}
extern "C" void asr_instr_hook(unsigned int pc) { hook(pc); }
static void put32(uint32_t a,uint32_t v) { m68k_write_memory_32(a,v); }

static std::vector<Write> execute(uint32_t entry,uint32_t a6,uint32_t a2,uint32_t stack) {
    writes.clear(); done=false;
    for (int i=0;i<8;i++) m68k_set_reg(static_cast<m68k_register_t>(M68K_REG_D0+i),0);
    m68k_set_reg(M68K_REG_SR,0x2700);
    m68k_set_reg(M68K_REG_A7,stack); put32(stack,STOP_PC);
    m68k_set_reg(M68K_REG_A6,a6); m68k_set_reg(M68K_REG_A2,a2);
    m68k_set_reg(M68K_REG_PC,entry);
    m68k_execute(200000);
    if (!done) {
        std::cerr << "timeout at PC 0x" << std::hex << m68k_get_reg(nullptr,M68K_REG_PC) << "\n";
        std::exit(3);
    }
    return writes;
}
static void emit(const char *label,const std::vector<Write>& result) {
    std::cout << label;
    for (const auto& w:result)
        std::cout << " " << std::hex << std::setw(2) << std::setfill('0') << unsigned(w.gpr)
                  << "=" << std::setw(6) << w.value;
    std::cout << "\n";
}
static void emit_csv(unsigned d,unsigned r,const std::vector<Write>& direct,const std::vector<Write>& wrapper) {
    if (direct.size()!=5 || wrapper.size()!=5) {
        std::cerr << "unexpected full-grid output width at " << std::hex << d << "/" << r << "\n";
        std::exit(4);
    }
    for (unsigned i=0;i<5;i++) {
        if (direct[i].gpr!=wrapper[i].gpr || direct[i].value!=wrapper[i].value) {
            std::cerr << "entry paths diverged at " << std::hex << d << "/" << r << "\n";
            std::exit(5);
        }
    }
    std::cout << std::hex << std::setw(2) << std::setfill('0') << d << ','
              << std::setw(2) << r;
    for (const auto& w:direct) std::cout << ',' << std::setw(6) << w.value;
    for (const auto& w:wrapper) std::cout << ',' << std::setw(6) << w.value;
    std::cout << '\n';
}

int main(int argc,char**argv) {
    const bool full_grid=argc==3 && std::string(argv[2])=="--full-grid";
    if(!full_grid && argc!=5){std::cerr<<"usage: probe ROM decay_byte lfd_byte coefficient_enable_byte | probe ROM --full-grid\n";return 2;}
    std::ifstream f(argv[1],std::ios::binary); if(!f){std::cerr<<"cannot open ROM\n";return 2;}
    f.seekg(0,std::ios::end); auto n=f.tellg(); f.seekg(0);
    if(n!=0x40000){std::cerr<<"unexpected interleaved ROM size\n";return 2;}
    f.read(reinterpret_cast<char*>(mem.data()+0xF80000),n);
    constexpr uint32_t state=0x1000, stream03=0x2000, stream05=0x2100, stack=0x1F000;
    auto set_state_stream=[&](unsigned d,unsigned r,unsigned flag) {
        m68k_write_memory_8(state,d); m68k_write_memory_8(state+1,r);
        uint8_t stream[]={0x6e,0x5b,static_cast<uint8_t>(flag),0x13,0x0c,0x4c,0x03,0x04,0x05};
        for(unsigned i=0;i<sizeof(stream);i++) {
            m68k_write_memory_8(stream03+i,stream[i]);
            m68k_write_memory_8(stream05+i,stream[i]);
        }
    };
    m68k_write_memory_16(HOST_PC,0x4e75); // host stub returns without changing registers
    m68k_write_memory_16(STOP_PC,0x4e71);

    m68k_init(); m68k_set_cpu_type(M68K_CPU_TYPE_68000); m68k_set_instr_hook_callback(hook);
    if(full_grid) {
        for(unsigned d=0;d<128;d++) for(unsigned r=0;r<256;r++) {
            set_state_stream(d,r,0x7f);
            auto direct=execute(0xFFF9792C,state,stream03,stack);
            auto wrapper=execute(0xFFF97922,state+1,stream05,stack);
            emit_csv(d,r,direct,wrapper);
        }
        return 0;
    }
    unsigned d=std::strtoul(argv[2],nullptr,0), r=std::strtoul(argv[3],nullptr,0), flag=std::strtoul(argv[4],nullptr,0);
    if(d>255||r>255||flag>255){std::cerr<<"arguments must be bytes\n";return 2;}
    set_state_stream(d,r,flag);
    emit("selector03",execute(0xFFF9792C,state,stream03,stack));
    emit("selector05",execute(0xFFF97922,state+1,stream05,stack));
    return 0;
}
