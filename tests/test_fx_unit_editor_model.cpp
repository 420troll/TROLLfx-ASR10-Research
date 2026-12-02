// SPDX-License-Identifier: GPL-3.0-only
#include "trollfx/fx_unit_editor_model.hpp"
#include <iostream>
#include <set>
using namespace trollfx::es5510::fx_unit;
using namespace trollfx::es5510::fx_unit::editor;
int main(){
    std::set<unsigned> ids{kSelect,kMix,kBypass,kActive,kLoad};
    unsigned controls=0,pages=0;
    for(const auto& d:kDefinitions){
        if(!ids.insert(variation_id(d.slot)).second)return 1;
        for(unsigned page=0;page<page_count(d);++page){
            Page p{&d,page};++pages;
            if(!p.count()||p.count()>kPageSize||p.control(p.count()))return 2;
            for(unsigned i=0;i<p.count();++i){
                const auto* m=p.control(i);
                if(m!=d.mappings+page*kPageSize+i||!ids.insert(p.id(i)).second)return 3;
                for(int v:{m->minimum,m->default_value,m->maximum})
                    if(native_value(*m,normalized(*m,v))!=v)return 4;
                ++controls;
            }
        }
    }
    if(controls!=mapping_count())return 5;
    std::cout<<"PASS "<<kDefinitions.size()<<" algorithms, "<<controls<<" controls, "<<pages<<" pages; stable IDs and endpoint/default roundtrips\n";
}
