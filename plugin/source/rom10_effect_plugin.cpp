// Windows/desktop VST3 effect for the recovered ROM-10 factory program.
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "public.sdk/source/vst/vstparameters.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/base/ustring.h"
#include "base/source/fstreamer.h"
#include "trollfx/factory_program_controller.hpp"
#include "trollfx/rom10_factory_mapped_handlers.hpp"
#include "trollfx/rom10_decay_feedback_preview.hpp"
#include "trollfx/rom10_variation_modulation.hpp"
#include "FactoryPackageProvider.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>

namespace {
using namespace Steinberg;
using namespace Steinberg::Vst;
using trollfx::es5510::FactoryMappedParameter;

enum : ParamID { kHostMix = 0, kBypass = 1, kMappedBase = 2 };
constexpr int32 kParameterCount = 24;
constexpr ParamID kVariation = 23;
constexpr int32 kStateMagic = 0x52313035; // R105
constexpr int32 kLegacyMagic = 0x52313031; // V0.4
constexpr ParamID kInputSendBase = kMappedBase + 12;
constexpr ParamID kInputSoloBase = kInputSendBase + 3;
constexpr ParamID kNewMappedBase = 20;
constexpr std::size_t kExistingMappedCount = 12;
constexpr ParamID mapped_id(std::size_t i) noexcept {
    return i < kExistingMappedCount ? kMappedBase + static_cast<ParamID>(i)
        : kNewMappedBase + static_cast<ParamID>(i-kExistingMappedCount);
}
constexpr std::array<std::uint8_t, 3> kInputBusSerialPorts{{0, 2, 3}};

const FactoryMappedParameter kMappings[] = {
    {"hi_freq_damping", "R HF Damp", "", 0, 99, 1, nullptr, 0,
        &trollfx::es5510::rom10::encode_hi_freq_damping},
    {"reverb_detune_rate", "R Det Rate", "", 0, 99, 36, nullptr, 0,
        &trollfx::es5510::rom10::encode_reverb_detune_rate},
    {"reverb_detune_amount", "R Det Amt", "", 0, 99, 12, nullptr, 0,
        &trollfx::es5510::rom10::encode_reverb_detune_amount},
    {"chorus_rate", "C Rate", "", 0, 99, 10, nullptr, 0,
        &trollfx::es5510::rom10::encode_chorus_rate},
    {"chorus_amount", "C Amt", "", 0, 99, 28, nullptr, 0,
        &trollfx::es5510::rom10::encode_chorus_amount},
    {"bus1_rev_after_chor", "B1 R Mix", "", 0, 99, 25, nullptr, 0,
        &trollfx::es5510::rom10::encode_bus1_reverb_after_chorus},
    {"bus2_reverb_mix", "B2 R Mix", "", 0, 99, 25, nullptr, 0,
        &trollfx::es5510::rom10::encode_bus2_reverb_mix},
    {"bus3_ddl_mix", "B3 D Mix", "", 0, 99, 25, nullptr, 0,
        &trollfx::es5510::rom10::encode_bus3_ddl_mix},
    {"chorus_mix", "C Mix", "", 0, 99, 50, nullptr, 0,
        &trollfx::es5510::rom10::encode_chorus_mix},
    {"ddl_time_l_ms", "D Time L", "ms", 0, 1500, 100, nullptr, 0,
        &trollfx::es5510::rom10::encode_ddl_time_l},
    {"ddl_time_r_ms", "D Time R", "ms", 0, 1500, 200, nullptr, 0,
        &trollfx::es5510::rom10::encode_ddl_time_r},
    {"chorus_feedback", "C FB", "", -99, 99, 0, nullptr, 0,
        nullptr, &trollfx::es5510::rom10::encode_chorus_feedback_transition},
    {"reverb_decay_time", "R Decay", "", 0, 99, 24, nullptr, 0,
        nullptr, nullptr, &trollfx::es5510::rom10::encode_decay_pair, "low_freq_decay"},
    {"low_freq_decay", "R LF Decay", "", -99, 99, 5, nullptr, 0,
        nullptr, nullptr, &trollfx::es5510::rom10::encode_lf_pair, "reverb_decay_time"},
    {"ddl_feedback", "D FB", "", 0, 99, 25, nullptr, 0,
        &trollfx::es5510::rom10::encode_ddl_feedback_target},
};
static_assert(std::size(kMappings) == 15);

const FactoryEffectIdentity kIdentity{
    10, "CHOR+REV+DDL", "20e6fe0f4df56c54b9dfdea4d5b0bd02d1d67558525e89078dcafa15372afd29",
    89, 88, 29761.895, 1, {72, 2, 1, true}
};

const FUID kPluginUID(0x8D21B964, 0x7C054F62, 0xA91E2710, 0x10C4D736);

class Rom10Effect final : public SingleComponentEffect {
public:
    Rom10Effect() : controller_(kMappings, std::size(kMappings),
                                kInputBusSerialPorts.data(), kInputBusSerialPorts.size()) {}
    static FUnknown* createInstance(void*) { return static_cast<IAudioProcessor*>(new Rom10Effect); }

    tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE {
        controller_.enableProductionRouting();
        const auto result = SingleComponentEffect::initialize(context);
        if (result != kResultOk) return result;
        addAudioInput(STR16("Host Stereo -> ROM-10 BUS1/2/3"), SpeakerArr::kStereo, kMain, BusInfo::kDefaultActive);
        addAudioOutput(STR16("ES5510 SER1 -> Host Stereo"), SpeakerArr::kStereo, kMain, BusInfo::kDefaultActive);

        auto* mixParameter = new RangeParameter(STR16("Mix"), kHostMix, STR16("%"),
            0.0, 100.0, 35.0, 100, ParameterInfo::kCanAutomate);
        mixParameter->setPrecision(0);
        parameters.addParameter(mixParameter);
        parameters.addParameter(STR16("Bypass"), nullptr, 1, 0.0,
            ParameterInfo::kCanAutomate | ParameterInfo::kIsBypass, kBypass);
        for (std::size_t i = 0; i < std::size(kMappings); ++i) {
            const auto& mapping = kMappings[i];
            String128 name;
            UString(name, 128).fromAscii(mapping.label.data());
            String128 units;
            UString(units, 128).fromAscii(mapping.units.data());
            auto* parameter = new RangeParameter(name, mapped_id(i),
                mapping.units.empty() ? nullptr : units, mapping.minimum, mapping.maximum,
                mapping.default_value, mapping.maximum - mapping.minimum,
                ParameterInfo::kCanAutomate);
            parameter->setPrecision(0);
            parameters.addParameter(parameter);
        }
        static constexpr const char* kSendNames[] = {
            "B1 In", "B2 In", "B3 In"};
        static constexpr const char* kSoloNames[] = {"B1 Solo", "B2 Solo", "B3 Solo"};
        for (int32 bus = 0; bus < 3; ++bus) {
            String128 name;
            UString(name, 128).fromAscii(kSendNames[bus]);
            auto* send = new RangeParameter(name, kInputSendBase + bus, STR16("%"),
                0.0, 100.0, 100.0, 100, ParameterInfo::kIsHidden);
            send->setPrecision(0);
            parameters.addParameter(send);
        }
        for (int32 bus = 0; bus < 3; ++bus) {
            String128 name;
            UString(name, 128).fromAscii(kSoloNames[bus]);
            parameters.addParameter(new RangeParameter(name, kInputSoloBase + bus,
                nullptr, 0.0, 1.0, 0.0, 1, ParameterInfo::kIsHidden));
        }

        auto* variation = new StringListParameter(STR16("Var"), kVariation, nullptr, ParameterInfo::kCanAutomate | ParameterInfo::kIsList);
        for (const auto* title : trollfx::es5510::rom10::kVariationNames) {
            String128 name;
            UString(name, 128).fromAscii(title);
            variation->appendString(name);
        }
        parameters.addParameter(variation);
        provider_ = std::make_unique<FactoryPackageProvider>(kIdentity);
        if (!provider_->package() || !controller_.prepare(*provider_->package(), sampleRate_))
            return kResultFalse;
        controller_.setMix(35.0f);
        return kResultOk;
    }

    tresult PLUGIN_API setupProcessing(ProcessSetup& setup) SMTG_OVERRIDE {
        sampleRate_ = setup.sampleRate;
        if (!provider_ || !provider_->package() ||
            !controller_.prepare(*provider_->package(), setup.sampleRate)) return kResultFalse;
        latencySamples_ = static_cast<uint32>(std::ceil(setup.sampleRate / kIdentity.factory_rate_hz) + 1.0);
        // Reapply the saved/current host values after preparation, not factory Mix.
        for (int32 id = 0; id < static_cast<int32>(kVariation); ++id)
            if (id==kHostMix || id==kBypass ||
                (id>=static_cast<int32>(kInputSendBase) && id<static_cast<int32>(kNewMappedBase)))
                applyParameter(static_cast<ParamID>(id), getParamNormalized(static_cast<ParamID>(id)));
        recallVariation();
        return SingleComponentEffect::setupProcessing(setup);
    }

    uint32 PLUGIN_API getLatencySamples() SMTG_OVERRIDE { return latencySamples_; }

    tresult PLUGIN_API canProcessSampleSize(int32 size) SMTG_OVERRIDE {
        return size == kSample32 ? kResultTrue : kResultFalse;
    }

    tresult PLUGIN_API setBusArrangements(SpeakerArrangement* inputs, int32 numIns,
                                          SpeakerArrangement* outputs, int32 numOuts) SMTG_OVERRIDE {
        if (numIns != 1 || numOuts != 1 || inputs[0] != SpeakerArr::kStereo ||
            outputs[0] != SpeakerArr::kStereo) return kResultFalse;
        return SingleComponentEffect::setBusArrangements(inputs, numIns, outputs, numOuts);
    }

    tresult PLUGIN_API process(ProcessData& data) SMTG_OVERRIDE {
        applyParameterChanges(data.inputParameterChanges);
        publishVariationValues(data.outputParameterChanges);
        if (data.numSamples <= 0 || data.numOutputs < 1 || !data.outputs[0].channelBuffers32)
            return kResultOk;
        if (data.outputs[0].numChannels < 2) return kResultOk;
        auto* outputLeft = data.outputs[0].channelBuffers32[0];
        auto* outputRight = data.outputs[0].channelBuffers32[1];
        if (!outputLeft || !outputRight) return kResultOk;
        data.outputs[0].silenceFlags = 0;

        const float* inputLeft = nullptr;
        const float* inputRight = nullptr;
        if (data.numInputs > 0 && data.inputs[0].numChannels >= 2 &&
            data.inputs[0].channelBuffers32) {
            inputLeft = data.inputs[0].channelBuffers32[0];
            inputRight = data.inputs[0].channelBuffers32[1];
        }
        const float* inputs[2]{inputLeft, inputRight};
        float* outputs[2]{outputLeft, outputRight};
        if (bypass_.load(std::memory_order_relaxed)) {
            for (int32 i = 0; i < data.numSamples; ++i) {
                outputLeft[i] = inputLeft ? inputLeft[i] : 0.0f;
                outputRight[i] = inputRight ? inputRight[i] : 0.0f;
            }
        } else {
            controller_.process(inputs, outputs, static_cast<std::size_t>(data.numSamples));
        }
        return kResultOk;
    }

    tresult PLUGIN_API getState(IBStream* state) SMTG_OVERRIDE {
        IBStreamer stream(state, kLittleEndian);
        if (!stream.writeInt32(kStateMagic) || !stream.writeInt32(kParameterCount)) return kResultFalse;
        for (int32 id = 0; id < static_cast<int32>(kVariation); ++id)
            if (!stream.writeDouble(getParamNormalized(static_cast<ParamID>(id)))) return kResultFalse;
        if (!stream.writeDouble(static_cast<double>(variations_.active()) / 3.0)) return kResultFalse;
        for (std::size_t v=0; v<4; ++v)
            for (const int value : variations_.row(v))
                if (!stream.writeInt32(value)) return kResultFalse;
        return kResultOk;
    }

    tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE {
        IBStreamer stream(state, kLittleEndian);
        int32 magic = 0, count = 0;
        if (!stream.readInt32(magic) || !stream.readInt32(count)) return kResultFalse;
        const bool legacy = magic == kLegacyMagic && count == 23;
        if (!legacy && (magic != kStateMagic || count != kParameterCount)) return kResultFalse;
        std::array<double,kParameterCount> values{};
        for (int32 id=0; id<count; ++id) {
            if (!stream.readDouble(values[id]) || !std::isfinite(values[id])) return kResultFalse;
            values[id]=std::clamp(values[id],0.0,1.0);
        }
        auto rows=trollfx::es5510::rom10::kVariationDefaults;
        const auto active=legacy ? std::size_t{0} :
            static_cast<std::size_t>(std::llround(values[kVariation]*3.0));
        if (!legacy) {
            for (auto& row:rows) for (std::size_t i=0;i<row.size();++i) {
                int32 value=0;
                if (!stream.readInt32(value) || value<kMappings[i].minimum ||
                    value>kMappings[i].maximum) return kResultFalse;
                row[i]=value;
            }
        } else {
            for (std::size_t i=0;i<std::size(kMappings);++i) {
                const auto* p=parameters.getParameter(mapped_id(i));
                if (!p) return kResultFalse;
                rows[0][i]=static_cast<int>(std::llround(p->toPlain(values[mapped_id(i)])));
            }
        }
        if (!variations_.restore(rows,active)) return kResultFalse;
        for (int32 id=0;id<static_cast<int32>(kVariation);++id) {
            // Restore host controls separately; effect edit buffers are authoritative.
            if (id==kHostMix || id==kBypass ||
                (id>=static_cast<int32>(kInputSendBase) && id<static_cast<int32>(kNewMappedBase))) {
                setParamNormalized(static_cast<ParamID>(id),values[id]);
                applyParameter(static_cast<ParamID>(id),values[id]);
            }
        }
        setParamNormalized(kVariation,static_cast<double>(active)/3.0);
        recallVariation();
        return kResultOk;
    }

    IPlugView* PLUGIN_API createView(FIDString) SMTG_OVERRIDE { return nullptr; }

    OBJ_METHODS(Rom10Effect, SingleComponentEffect)
    tresult PLUGIN_API queryInterface(const TUID iid, void** obj) SMTG_OVERRIDE {
        return SingleComponentEffect::queryInterface(iid, obj);
    }
    REFCOUNT_METHODS(SingleComponentEffect)

private:
    // A preset recall changes multiple parameters without a host input edit.
    // Return the final normalized values through the host-owned output queues.
    // Never call UI-thread restartComponent/performEdit from process().
    void publishVariationValues(IParameterChanges* changes) noexcept {
        if (!variation_publish_pending_ || !changes) return;
        bool complete=true;
        for (std::size_t i=0;i<std::size(kMappings);++i) {
            const auto id=mapped_id(i);
            const auto* p=parameters.getParameter(id);
            if (!p) { complete=false; continue; }
            int32 queueIndex=0, pointIndex=0;
            auto* queue=changes->addParameterData(id,queueIndex);
            if (!queue || queue->addPoint(0,p->toNormalized(variations_.current()[i]),pointIndex)!=kResultOk)
                complete=false;
        }
        variation_publish_pending_=!complete;
    }

    void recallVariation() noexcept {
        variation_publish_pending_=true;
        for (std::size_t i=0;i<std::size(kMappings);++i) {
            const auto id=mapped_id(i);
            const auto value=variations_.current()[i];
            const auto* p=parameters.getParameter(id);
            if (p) setParamNormalized(id,p->toNormalized(value));
            controller_.setParameter(kMappings[i].id,value);
        }
    }

    void applyParameter(ParamID id, ParamValue normalized) noexcept {
        if (id == kVariation) {
            const auto next=static_cast<std::size_t>(std::llround(normalized*3.0));
            if (next!=variations_.active() && variations_.select(next)) recallVariation();
        } else if (id == kHostMix) {
            const auto* parameter = parameters.getParameter(kHostMix);
            if (parameter) controller_.setMix(static_cast<float>(parameter->toPlain(normalized)));
        } else if (id == kBypass) {
            bypass_.store(normalized >= 0.5, std::memory_order_relaxed);
        } else if (id >= kInputSendBase && id < kInputSendBase + 3) {
            const auto bus = static_cast<std::size_t>(id - kInputSendBase);
            const auto* parameter = parameters.getParameter(id);
            if (parameter) controller_.setInputBusLevel(bus,
                static_cast<std::int32_t>(std::llround(parameter->toPlain(normalized))));
        } else if (id >= kInputSoloBase && id < kInputSoloBase + 3) {
            const auto bus = static_cast<std::size_t>(id - kInputSoloBase);
            controller_.setInputBusSolo(bus, normalized >= 0.5);
        } else if ((id >= kMappedBase && id < kInputSendBase) ||
                   (id >= kNewMappedBase && id < static_cast<ParamID>(kParameterCount))) {
            const auto index = id < kInputSendBase
                ? static_cast<std::size_t>(id - kMappedBase)
                : kExistingMappedCount + static_cast<std::size_t>(id - kNewMappedBase);
            const auto* parameter = parameters.getParameter(id);
            if (!parameter) return;
            const auto value = static_cast<std::int32_t>(std::llround(parameter->toPlain(normalized)));
            variations_.edit(index,value);
            controller_.setParameter(kMappings[index].id, value);
        }
    }

    void applyParameterChanges(IParameterChanges* changes) noexcept {
        if (!changes) return;
        // Recall variation first, then apply explicit same-block host edits.
        for (int pass=0;pass<2;++pass)
        for (int32 i = 0; i < changes->getParameterCount(); ++i) {
            auto* queue = changes->getParameterData(i);
            if (!queue || queue->getPointCount() <= 0) continue;
            int32 offset = 0;
            ParamValue value = 0.0;
            if (queue->getPoint(queue->getPointCount() - 1, offset, value) == kResultOk &&
                std::isfinite(value)) {
                const auto id = queue->getParameterId();
                if (id >= static_cast<ParamID>(kParameterCount) ||
                    ((id==kVariation)!=(pass==0))) continue;
                value = std::clamp(value, 0.0, 1.0);
                setParamNormalized(id, value);
                applyParameter(id, value);
            }
        }
    }

    trollfx::es5510::rom10::Rom10VariationBuffers variations_{trollfx::es5510::rom10::kVariationDefaults};
    bool variation_publish_pending_=false;
    double sampleRate_ = 48000.0;
    uint32 latencySamples_ = 2;
    std::atomic<bool> bypass_{false};
    std::unique_ptr<FactoryPackageProvider> provider_;
    trollfx::es5510::FactoryProgramController controller_;
};
} // namespace

BEGIN_FACTORY_DEF("TROLLfx", "https://trollfx.audio", "support@trollfx.audio")
    DEF_CLASS2(INLINE_UID_FROM_FUID(kPluginUID), PClassInfo::kManyInstances,
        kVstAudioEffectClass, "TROLLfx ASR-10 CHOR+REV+DDL V0.5", 0,
        Steinberg::Vst::PlugType::kFx, "0.5.1", kVstVersionString,
        Rom10Effect::createInstance)
END_FACTORY
