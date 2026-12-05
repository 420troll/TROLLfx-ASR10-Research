// SPDX-License-Identifier: GPL-3.0-only
#include "trollfx/fx_unit_editor_model.hpp"
#include "trollfx/fx_unit_raw_bank.hpp"
#include "trollfx/original_pitch.hpp"
#include <iostream>
#include <set>
using namespace trollfx::es5510::fx_unit;
using namespace trollfx::es5510::fx_unit::editor;
int main(){
    std::set<unsigned> ids{kSelect,kMix,kBypass,kActive,kLoad};
    for(unsigned slot:{4u,5u})if(!bus_enabled(slot,0)||!bus_enabled(slot,1)||bus_enabled(slot,2))return 19;
    unsigned controls=0,pages=0;
    for(const auto& d:kDefinitions){
        if(!ids.insert(variation_id(d.slot)).second)return 1;
        for(unsigned page=0;page<page_count(d);++page){
            Page p{&d,page};++pages;
            if(!p.count()||p.count()>kPageSize||p.control(p.count()))return 2;
            for(unsigned i=0;i<p.count();++i){
                const auto* m=p.control(i);
                if(m!=d.mappings+display_index(d,page*kPageSize+i)||p.id(i)!=control_id(d.slot,unsigned(m-d.mappings))||!ids.insert(p.id(i)).second)return 3;
                for(int v:{m->minimum,m->default_value,m->maximum})
                    if(native_value(*m,normalized(*m,v))!=v)return 4;
                ++controls;
            }
        }
    }
    if(controls!=mapping_count())return 5;
    unsigned selectedControls=0,selectedPages=0;
    std::set<unsigned> selectedSlots;
    for(unsigned i=0;i<kSlots.size();++i){
        const auto slot=kSlots[i];const auto* d=find(slot);
        if(!d||!selectedSlots.insert(slot).second||discrete(double(i)/double(kSlots.size()-1),kSlots.size())!=int(i))return 6;
        selectedControls+=unsigned(d->mapping_count);selectedPages+=page_count(*d);
        for(unsigned j=0;j<d->mapping_count;++j){
            const auto& m=d->mappings[j];
            if(m.id=="decay"&&trollfx::es5510::original_decay::table(slot)){
                const auto& t=*trollfx::es5510::original_decay::table(slot);
                for(unsigned k=0;k<128;++k){
                    const auto n=double(k)/127.0;
                    if(native_value(slot,m,n)!=t[k]||normalized(slot,m,t[k])!=n)return 10;
                    if(native_value(slot,m,step_normalized(slot,m,n,1))!=t[std::min(k+1,127u)])return 11;
                    if(native_value(slot,m,step_normalized(slot,m,n,-1))!=t[k?k-1:0])return 12;
                }
            }else if(guitar_cutoff(slot,m)){
                for(int hz:trollfx::es5510::filter_revision::kGuitarCutoffHz)
                    if(native_value(slot,m,normalized(slot,m,hz))!=hz)return 7;
            }else for(int v:{m.minimum,m.default_value,m.maximum})
                if(native_value(slot,m,normalized(slot,m,v))!=v)return 8;
        }
    }
    if(selectedSlots.size()!=kDefinitions.size()||selectedControls!=mapping_count()||selectedPages!=pages)return 9;
    unsigned raw_cases=0,alias_matches=0,alias_mismatches=0;
    for(const auto& d:kDefinitions)for(unsigned v=0;v<d.variation_count;++v)
        for(unsigned j=0;j<d.mapping_count;++j){
            const auto& m=d.mappings[j];int value=0;
            if(!d.default_value(v,j,value))return 13;
            const int raw=presetRaw(d.slot,v,m,value);
            if(!valid_bank_raw(m,value,raw))return 14;
            if(!m.original_raw_domain)continue;
            ++raw_cases;
            int alias=0;
            if(trollfx::es5510::factory_raw_variations::lookup(d.slot,v,m.id,alias)){
                if(trollfx::es5510::original_parameter::display(alias)==value){
                    ++alias_matches;if(raw!=alias)return 15;
                }else ++alias_mismatches; // report conflicting evidence, never silently force an alias
            }
            if(trollfx::es5510::original_parameter::assign_display(raw,value,m.minimum<0)!=raw)return 16;
        }
    std::cout<<"Raw bank cases "<<raw_cases<<", confirmed aliases "<<alias_matches<<", conflicting aliases "<<alias_mismatches<<"\\n";
    unsigned pitch_cases=0;
    for(int rom:{39,40,41})for(int semi=-12;semi<=12;++semi){
        if(rom==41&&semi!=0)continue;
        for(int raw=-127;raw<=127;++raw){
            std::uint32_t word=0;
            if(!trollfx::es5510::original_pitch::encode(rom,semi,raw,word)||word>0xffffffu)return 17;
            ++pitch_cases;
        }
    }
    if(pitch_cases!=13005)return 18;
    std::cout<<"PASS "<<pitch_cases<<" legal pitch-domain encodings\\n";
    std::cout<<"PASS selected "<<selectedSlots.size()<<" algorithms, "<<selectedControls<<" controls, "<<selectedPages<<" pages; legal guitar cutoff roundtrips\n";
    std::cout<<"PASS "<<kDefinitions.size()<<" algorithms, "<<controls<<" controls, "<<pages<<" pages; stable IDs and endpoint/default roundtrips\n";
}
