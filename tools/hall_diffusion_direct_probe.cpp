// Directly execute the original OS 3.53 selector-06 HALL wrapper in Musashi.
// The caller supplies the verified Variation-1 destination stream and raw byte.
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
static constexpr uint32_t STATE = 0x1000;
static constexpr uint32_t STREAM = 0x2000;
static constexpr uint32_t STACK = 0x1F000;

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
    if (bus(pc)==bus(HOST_PC)) {
        writes.push_back({static_cast<uint8_t>(m68k_get_reg(nullptr,M68K_REG_D1)),
                          m68k_get_reg(nullptr,M68K_REG_D2)&0xFFFFFFu});
    }
    if (bus(pc)==STOP_PC) { done=true; m68k_end_timeslice(); }
}
extern "C" void asr_instr_hook(unsigned int pc) { hook(pc); }

static std::vector<Write> execute(uint8_t raw) {
    writes.clear(); done=false;
    for (int i=0;i<8;i++) m68k_set_reg(static_cast<m68k_register_t>(M68K_REG_D0+i),0);
    for (int i=0;i<7;i++) m68k_set_reg(static_cast<m68k_register_t>(M68K_REG_A0+i),0);
    m68k_set_reg(M68K_REG_SR,0x2700);
    m68k_set_reg(M68K_REG_A7,STACK); m68k_write_memory_32(STACK,STOP_PC);
    m68k_set_reg(M68K_REG_A6,STATE); m68k_set_reg(M68K_REG_A2,STREAM);
    m68k_write_memory_8(STATE,raw);
    // FxESP contributes selector 06 and first destinations 07/09/0A.
    // The existing OS capture establishes second destinations 0B/0C/14.
    // The wrapper tests the next destination byte as its nonzero gate, so
    // 0B is both that gate and the first destination of the second group.
    const uint8_t stream[] = {0x07,0x09,0x0A,0x0B,0x0C,0x14};
    for (unsigned i=0;i<sizeof(stream);i++) m68k_write_memory_8(STREAM+i,stream[i]);
    m68k_set_reg(M68K_REG_PC,0xFFF97982);
    m68k_execute(200000);
    if (!done) {
        std::cerr << "timeout at PC 0x" << std::hex << m68k_get_reg(nullptr,M68K_REG_PC) << "\n";
        std::exit(3);
    }
    return writes;
}

int main(int argc,char**argv) {
    if (argc!=2) { std::cerr << "usage: probe INTERLEAVED_BOOT_ROM\n"; return 2; }
    std::ifstream f(argv[1],std::ios::binary);
    if (!f) { std::cerr << "cannot open ROM\n"; return 2; }
    f.seekg(0,std::ios::end); auto n=f.tellg(); f.seekg(0);
    if (n!=0x40000) { std::cerr << "expected 256 KiB interleaved boot ROM\n"; return 2; }
    f.read(reinterpret_cast<char*>(mem.data()+0xF80000),n);
    m68k_write_memory_16(HOST_PC,0x4E75); // bounded host-write stub: RTS
    m68k_write_memory_16(STOP_PC,0x4E71);
    m68k_init(); m68k_set_cpu_type(M68K_CPU_TYPE_68000); m68k_set_instr_hook_callback(hook);
    for (unsigned raw=0;raw<128;raw++) {
        const auto out=execute(static_cast<uint8_t>(raw));
        if (out.size()!=6) { std::cerr << "expected 6 writes for raw " << raw << ", got " << out.size() << "\n"; return 4; }
        const uint8_t order[]={0x07,0x09,0x0A,0x0B,0x0C,0x14};
        std::cout << std::hex << std::setw(2) << std::setfill('0') << raw;
        for (unsigned i=0;i<6;i++) {
            if (out[i].gpr!=order[i]) { std::cerr << "unexpected GPR order at raw " << raw << " index " << i << "\n"; return 5; }
            std::cout << ',' << std::setw(2) << unsigned(out[i].gpr) << '=' << std::setw(6) << out[i].value;
        }
        std::cout << '\n';
    }
}
