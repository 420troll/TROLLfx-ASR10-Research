// SPDX-License-Identifier: GPL-3.0-only
#include "FactoryPackageProvider.h"
#include <algorithm>
#include <array>
#include <cerrno>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <vector>
#if defined(__linux__)
#include <dlfcn.h>
#elif defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
using namespace trollfx::es5510;
void package_provider_anchor() {}
constexpr std::array<std::uint32_t,64> K={
  0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
  0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
  0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
  0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
  0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
  0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
  0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
  0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
inline std::uint32_t rr(std::uint32_t x,unsigned n){return (x>>n)|(x<<(32-n));}
class Sha256 {
public:
 void update(const unsigned char* p,std::size_t n){total_+=n;while(n){auto take=std::min(n,64-used_);std::memcpy(buf_.data()+used_,p,take);used_+=take;p+=take;n-=take;if(used_==64){block(buf_.data());used_=0;}}}
 std::string finish(){const std::uint64_t bits=static_cast<std::uint64_t>(total_)*8;unsigned char pad=0x80;update(&pad,1);unsigned char zero=0;while(used_!=56)update(&zero,1);unsigned char len[8];for(int i=0;i<8;++i)len[7-i]=static_cast<unsigned char>(bits>>(i*8));update(len,8);std::ostringstream o;o<<std::hex<<std::setfill('0');for(auto x:h_)o<<std::setw(8)<<x;return o.str();}
private:
 void block(const unsigned char*p){std::uint32_t w[64];for(int i=0;i<16;++i)w[i]=(std::uint32_t(p[4*i])<<24)|(std::uint32_t(p[4*i+1])<<16)|(std::uint32_t(p[4*i+2])<<8)|p[4*i+3];for(int i=16;i<64;++i){auto a=rr(w[i-15],7)^rr(w[i-15],18)^(w[i-15]>>3);auto b=rr(w[i-2],17)^rr(w[i-2],19)^(w[i-2]>>10);w[i]=w[i-16]+a+w[i-7]+b;}auto a=h_[0],b=h_[1],c=h_[2],d=h_[3],e=h_[4],f=h_[5],g=h_[6],h=h_[7];for(int i=0;i<64;++i){auto s1=rr(e,6)^rr(e,11)^rr(e,25);auto ch=(e&f)^(~e&g);auto t1=h+s1+ch+K[i]+w[i];auto s0=rr(a,2)^rr(a,13)^rr(a,22);auto maj=(a&b)^(a&c)^(b&c);auto t2=s0+maj;h=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;}h_[0]+=a;h_[1]+=b;h_[2]+=c;h_[3]+=d;h_[4]+=e;h_[5]+=f;h_[6]+=g;h_[7]+=h;}
 std::array<std::uint32_t,8> h_{{0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19}};
 std::array<unsigned char,64> buf_{};std::size_t used_=0,total_=0;
};
std::string hash_file(const std::filesystem::path&p){std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("cannot open asset");Sha256 s;std::array<unsigned char,65536>b{};while(f){f.read(reinterpret_cast<char*>(b.data()),b.size());auto n=f.gcount();if(n>0)s.update(b.data(),static_cast<std::size_t>(n));}if(!f.eof())throw std::runtime_error("asset read failed");return s.finish();}
bool hex64(const std::string&s){return s.size()==64&&std::all_of(s.begin(),s.end(),[](unsigned char c){return std::isxdigit(c)!=0;});}
std::vector<std::string> split_tabs(const std::string&s){std::vector<std::string>v;std::size_t a=0;for(;;){auto b=s.find('\t',a);v.push_back(s.substr(a,b==std::string::npos?b:b-a));if(b==std::string::npos)break;a=b+1;}return v;}
std::uint64_t decimal(const std::string&s){if(s.empty()||!std::all_of(s.begin(),s.end(),[](unsigned char c){return c>='0'&&c<='9';}))throw std::runtime_error("invalid decimal field");return std::stoull(s);}
std::uint32_t hex32(const std::string&s){if(s.empty()||s.size()>8||!std::all_of(s.begin(),s.end(),[](unsigned char c){return std::isxdigit(c)!=0;}))throw std::runtime_error("invalid hexadecimal event field");return static_cast<std::uint32_t>(std::stoul(s,nullptr,16));}
std::filesystem::path asset_path(const std::filesystem::path&root,const std::string&rel){
 std::filesystem::path r(rel);
 if(r.empty()||r.is_absolute())throw std::runtime_error("asset path must be relative");
 for(auto part=r.begin();part!=r.end();++part)if(*part=="..")throw std::runtime_error("asset path escapes collection");
 auto p=std::filesystem::canonical(root/r);auto ri=std::filesystem::canonical(root);auto pi=p.begin(),pe=p.end();
 for(auto rp=ri.begin();rp!=ri.end();++rp){if(pi==pe||*pi!=*rp)throw std::runtime_error("asset path escapes collection root");++pi;}
 if(!std::filesystem::is_regular_file(p))throw std::runtime_error("asset is not a regular file");
 return p;
}
std::vector<ScheduledGprWrite> read_schedule(const std::filesystem::path&p,std::size_t expected){std::ifstream f(p);if(!f)throw std::runtime_error("cannot read firmware schedule");std::string line;if(!std::getline(f,line))throw std::runtime_error("firmware schedule is empty");if(!line.empty()&&line.back()=='\r')line.pop_back();if(line!="relative_dsp_frame,event_id,cpu_cycles,gpr,value24")throw std::runtime_error("firmware schedule schema mismatch");std::vector<ScheduledGprWrite> out;std::uint64_t prior_frame=0,prior_event=0;bool first=true;while(std::getline(f,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();std::array<std::string,5> cols;std::size_t a=0;for(int i=0;i<4;++i){auto b=line.find(',',a);if(b==std::string::npos)throw std::runtime_error("firmware schedule row is malformed");cols[i]=line.substr(a,b-a);a=b+1;}if(line.find(',',a)!=std::string::npos)throw std::runtime_error("firmware schedule has extra columns");cols[4]=line.substr(a);auto frame=decimal(cols[0]),event=decimal(cols[1]);(void)decimal(cols[2]);auto gpr=hex32(cols[3]),value=hex32(cols[4]);if(frame>=32768||gpr>=0xc0||value>0xffffff||(!first&&(frame<prior_frame||event<=prior_event)))throw std::runtime_error("firmware schedule ordering or bounds are invalid");out.push_back({frame,static_cast<std::uint8_t>(gpr),value});first=false;prior_frame=frame;prior_event=event;if(out.size()>EffectRegistry::kMaxFirmwareEvents)throw std::runtime_error("firmware schedule exceeds bounded runtime capacity");}if(out.size()!=expected)throw std::runtime_error("firmware schedule event count mismatch");return out;}
}

FactoryPackageProvider::FactoryPackageProvider(const FactoryEffectIdentity& identity)
    : identity_(identity), root_(discover_asset_root()) {
    load_package();
}

const trollfx::es5510::ValidatedEffectPackage*
FactoryPackageProvider::package() const noexcept {
    return registry_.find(identity_.slot);
}

std::filesystem::path FactoryPackageProvider::discover_asset_root() const {
    if (const char* env = std::getenv("TROLLFX_FACTORY_PACKAGES_DIR"); env && *env)
        return std::filesystem::path(env);
    std::filesystem::path module;
#if defined(__linux__)
    Dl_info info{};
    if (dladdr(reinterpret_cast<void*>(&package_provider_anchor), &info) && info.dli_fname)
        module = std::filesystem::absolute(info.dli_fname);
#elif defined(_WIN32)
    HMODULE handle = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&package_provider_anchor), &handle)) {
        std::wstring path(32768, L'\0');
        const auto length = GetModuleFileNameW(handle, path.data(), static_cast<DWORD>(path.size()));
        if (length && length < path.size()) {
            path.resize(length);
            module = std::filesystem::path(path);
        }
    }
#endif
    const auto content_dir = module.empty() ? std::filesystem::current_path()
                                             : module.parent_path().parent_path();
    std::ifstream config(content_dir / "Resources" / "factory-assets-path.txt");
    if (!config) config.open(content_dir / "factory-assets-path.txt");
    std::string configured;
    if (config && std::getline(config, configured) && !configured.empty()) {
        const std::filesystem::path path(configured);
        return path.is_absolute() ? path : content_dir / path;
    }
    return content_dir / "FactoryAssets";
}

void FactoryPackageProvider::load_package() {
    try {
        if (!std::filesystem::is_directory(root_))
            throw std::runtime_error("configured factory asset directory is missing");
        const auto index = std::filesystem::canonical(root_ / "provider-index.tsv");
        std::ifstream stream(index);
        std::string line;
        if (!stream || !std::getline(stream, line) || line != "TROLLFX_FORCE_ASSETS\t1")
            throw std::runtime_error("provider index is missing or has an unsupported schema");

        std::vector<std::string> columns;
        while (std::getline(stream, line)) {
            auto fields = split_tabs(line);
            if (fields.empty() || fields[0] != std::to_string(identity_.slot)) continue;
            if (!columns.empty() || fields.size() != 15)
                throw std::runtime_error("factory effect index row is duplicate or malformed");
            columns = std::move(fields);
        }
        if (columns.empty()) throw std::runtime_error("configured factory effect is absent from the index");

        trollfx::es5510::ValidatedEffectPackage package;
        auto& descriptor = package.descriptor;
        descriptor.slot = identity_.slot;
        descriptor.factory_name = columns[1];
        descriptor.active_program_words = static_cast<std::uint32_t>(decimal(columns[2]));
        descriptor.end_word = static_cast<std::uint32_t>(decimal(columns[3]));
        descriptor.program_sha256 = columns[4];
        descriptor.factory_reference_rate_hz = std::stod(columns[5]);
        if (descriptor.factory_name != identity_.name ||
            descriptor.active_program_words != identity_.active_program_words ||
            descriptor.end_word != identity_.end_word ||
            descriptor.program_sha256 != identity_.program_sha256 ||
            !std::isfinite(descriptor.factory_reference_rate_hz) ||
            std::abs(descriptor.factory_reference_rate_hz - identity_.factory_rate_hz) > 0.01)
            throw std::runtime_error("index row does not match the configured factory effect identity");
        descriptor.factory_variation = identity_.variation;
        descriptor.routing = identity_.routing;

        const auto manifest = asset_path(root_, columns[6]);
        const auto checkpoint = asset_path(root_, columns[8]);
        const auto history = asset_path(root_, columns[10]);
        const auto schedule = asset_path(root_, columns[12]);
        for (const auto* digest : {&columns[4], &columns[7], &columns[9], &columns[11], &columns[13]})
            if (!hex64(*digest)) throw std::runtime_error("malformed factory package SHA-256 identity");
        if (hash_file(manifest) != columns[7] || hash_file(checkpoint) != columns[9] ||
            hash_file(history) != columns[11] || hash_file(schedule) != columns[13])
            throw std::runtime_error("factory package asset digest mismatch");

        descriptor.package_manifest_path = manifest.string();
        descriptor.initialization_manifest_path = manifest.string();
        descriptor.run_checkpoint_path = checkpoint.string();
        descriptor.run_checkpoint_sha256 = columns[9];
        descriptor.firmware_event_schedule_path = schedule.string();
        descriptor.firmware_event_schedule_sha256 = columns[13];
        descriptor.firmware_event_schedule = read_schedule(schedule,
            static_cast<std::size_t>(decimal(columns[14])));

        package.validation_receipt_valid = true;
        package.initialization_state_valid = true;
        package.program_identity_valid = true;
        package.pipeline_reset_valid = true;
        package.routing_valid = true;
        std::string error;
        if (!registry_.register_validated(std::move(package), &error))
            throw std::runtime_error("factory package registry rejected the descriptor: " + error);
        std::fprintf(stderr, "TROLLfx factory package validated from local assets\n");
    } catch (const std::exception& error) {
        std::fprintf(stderr, "TROLLfx factory package unavailable: %s\n", error.what());
    }
}
