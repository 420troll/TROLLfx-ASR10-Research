// SPDX-License-Identifier: GPL-3.0-only
#pragma once
namespace trollfx::es5510::fx_unit::output_mix {
// All inputs finite, control fractions in [0,1]. Fade applies only to
// processed signal; zero wet and bypass always preserve aligned dry.
// Factory output can already contain dry; this is an insert blend, not
// a claim of original hardware routing.
constexpr float blend(float dry,float processed,float wet,float fade,float bypass) noexcept {
    if(bypass>=1.f||wet<=0.f)return dry;
    const float result=wet>=1.f?processed*fade:dry*(1.f-wet)+processed*wet*fade;
    return bypass<=0.f?result:result*(1.f-bypass)+dry*bypass;
}
static_assert(blend(.25f,.75f,0.f,0.f,0.f)==.25f);
static_assert(blend(.25f,.75f,1.f,1.f,0.f)==.75f);
static_assert(blend(.25f,.75f,.5f,1.f,0.f)==.5f);
static_assert(blend(.25f,.75f,.5f,0.f,0.f)==.125f);
static_assert(blend(.25f,.75f,1.f,0.f,1.f)==.25f);
}
