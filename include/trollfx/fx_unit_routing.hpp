// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace trollfx::es5510::fx_unit {
enum class InsertRoute { PackageSingle, LegacySplit, Bus1Verified, ThreeBus, DualDelay };
constexpr std::uint8_t kBus1Serial = 0, kBus2Serial = 2, kBus3Serial = 3, kMainOutputSerial = 1;
constexpr std::array<std::uint8_t,3> kThreeBusPorts{{0,2,3}};
// User-directed insert adaptation; not an original hardware voice assignment.
// Preserve Hall; candidate dual delay routing uses verified SER0/SER2 paths. Keyed expander/ducker retain
// capture input provisionally until their key-lane topology is established.
constexpr InsertRoute insert_route(unsigned slot) noexcept {
    if(slot==4 || slot==5) return InsertRoute::DualDelay;
    if(slot==1 || slot==44 || slot==47 || slot<1 || slot>50) return InsertRoute::PackageSingle;
    return InsertRoute::ThreeBus;
}
struct ProductionInputPorts {
    std::array<std::uint8_t,3> ports{};
    std::size_t count=0;
};
constexpr ProductionInputPorts production_input_ports(unsigned slot, std::uint8_t package_input,
        std::uint8_t output, unsigned serial_mode) noexcept {
    ProductionInputPorts r{};
    if(slot<1 || slot>50 || output!=kMainOutputSerial || package_input>3) return r;
    const auto route=insert_route(slot);
    if(route==InsertRoute::ThreeBus){r.ports=kThreeBusPorts;r.count=3;}
    else if(route==InsertRoute::DualDelay){r.ports[0]=kBus1Serial;r.ports[1]=kBus2Serial;r.count=2;}
    else {r.ports[0]=route==InsertRoute::Bus1Verified?kBus1Serial:package_input;r.count=1;}
    for(std::size_t i=0;i<r.count;++i)
        if(r.ports[i]==output || (serial_mode & (1u<<(r.ports[i]+2)))) return {};
    return r;
}
constexpr bool verify_production_routes() noexcept {
    unsigned three=0, single=0, dual=0;
    for(unsigned slot=1;slot<=50;++slot){
        const auto r=production_input_ports(slot,2,1,0x48);
        if(r.count==3){++three;if(r.ports[0]!=0||r.ports[1]!=2||r.ports[2]!=3)return false;}
        else if(r.count==2){++dual;if((slot!=4&&slot!=5)||r.ports[0]!=0||r.ports[1]!=2)return false;}
        else if(r.count==1){++single;if(r.ports[0]!=2)return false;}
        else return false;
    }
    return three==45 && single==3 && dual==2 && production_input_ports(7,2,1,0x4c).count==0
        && production_input_ports(0,2,1,0x48).count==0
        && production_input_ports(4,2,1,0x4c).count==0
        && production_input_ports(5,2,1,0x58).count==0;
}
static_assert(verify_production_routes(),"All 50 insert routes and protected output rejection");
static_assert(insert_route(7)==InsertRoute::ThreeBus && insert_route(8)==InsertRoute::ThreeBus);
}
