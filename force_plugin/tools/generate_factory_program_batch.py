#!/usr/bin/env python3
"""Generate local program-only plugin definitions and C++ wrappers for slots 1..50.

Input is the sanitized provider-index.tsv produced by prepare_force_assets.py
from the trusted private-package importer. Output contains private program
identities and therefore belongs in a local build directory, never Git.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import re
from pathlib import Path


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def under(root: Path, relative: str) -> Path:
    p = Path(relative)
    if p.is_absolute() or ".." in p.parts:
        raise ValueError("provider index contains an unsafe asset path")
    unresolved = root
    for part in p.parts:
        unresolved = unresolved / part
        if unresolved.is_symlink():
            raise ValueError("provider asset path must not traverse symlinks")
    resolved = unresolved.resolve(strict=True)
    resolved.relative_to(root.resolve(strict=True))
    if not resolved.is_file() or resolved.is_symlink():
        raise ValueError("provider asset is not a regular file")
    return resolved


def cpp_string(value: str) -> str:
    return json.dumps(value)


def rom10_arithmetic_default_writes(encoder: str, value: int) -> list[tuple[int, int]]:
    """Build-time default check for compact firmware-derived ROM-10 handlers."""
    header = Path(__file__).resolve().parents[2] / "include/trollfx/rom10_mix_coefficients.hpp"
    source = header.read_text(encoding="utf-8")
    tables = {}
    for match in re.finditer(r"kMixTable([AB])\{\{(.*?)\}\};", source, re.S):
        tables[match.group(1)] = [int(x, 16) for x in re.findall(r"0x([0-9a-fA-F]{4})", match.group(2))]
    mix = {
        "encode_bus1_reverb_after_chorus": ((0x7c, 0x7d), "B"),
        "encode_bus2_reverb_mix": ((0x7a, 0x7b), "B"),
        "encode_bus3_ddl_mix": ((0x00, 0x05), "A"),
        "encode_chorus_mix": ((0x76, 0x77), "A"),
    }
    if encoder in mix:
        (first_gpr, second_gpr), table = mix[encoder]
        index = value * 127 // 99
        return [(first_gpr, tables[table][index] << 8),
                (second_gpr, tables[table][127 - index] << 8)]
    if encoder in ("encode_ddl_time_l", "encode_ddl_time_r"):
        gpr = 0x1a if encoder.endswith("_l") else 0x1b
        return [(gpr, ((value * 30 + 0x4edc + 1) << 8) & 0xffffff)]
    if encoder == "encode_hi_freq_damping":
        first = value << 16
        return [(0x01, first), (0x02, 0x7fffff - first)]
    if encoder == "encode_chorus_rate":
        return [(0x90, ((value + 8) * 0x07f7) >> 5)]
    if encoder == "encode_reverb_detune_amount":
        return [(0x6d, (value + 4) * 0x80)]
    if encoder == "encode_chorus_amount":
        return [(0x8d, (value + 8) * 0x80)]
    if encoder == "encode_reverb_detune_rate":
        rate_source = Path(__file__).resolve().parents[2] / "include/trollfx/es5510_hall_v02_maps.hpp"
        rate_text = rate_source.read_text(encoding="utf-8")
        match = re.search(r"kDetuneRateUp\s*=\s*\{\{(.*?)\}\};", rate_text, re.S)
        if not match:
            raise ValueError("cannot locate shared OS 3.53 detune-rate table")
        values = [int(x, 16) for x in re.findall(r"0x([0-9a-fA-F]+)u", match.group(1))]
        if len(values) != 100:
            raise ValueError("shared OS 3.53 detune-rate table must contain 100 values")
        return [(0x6a, values[value])]
    raise ValueError(f"unknown ROM-10 arithmetic encoder {encoder}")


def parse_index(index: Path) -> list[dict]:
    root = index.resolve(strict=True).parent
    rows: dict[int, dict] = {}
    lines = index.read_text(encoding="utf-8").splitlines()
    if not lines or lines[0] != "TROLLFX_FORCE_ASSETS\t1":
        raise ValueError("unsupported provider index header")
    for line in lines[1:]:
        cols = line.split("\t")
        if len(cols) != 15:
            raise ValueError("provider index row must have 15 tab-separated fields")
        slot = int(cols[0])
        if slot in rows or slot not in range(1, 51):
            raise ValueError(f"duplicate or invalid slot {slot}")
        manifest, checkpoint = under(root, cols[6]), under(root, cols[8])
        history, schedule = under(root, cols[10]), under(root, cols[12])
        for artifact, expected in ((manifest, cols[7]), (checkpoint, cols[9]),
                                   (history, cols[11]), (schedule, cols[13])):
            if sha(artifact) != expected:
                raise ValueError(f"provider index digest mismatch for slot {slot}")
        metadata = json.loads(manifest.read_text(encoding="utf-8"))
        schedule_rows = list(csv.DictReader(schedule.open(encoding="utf-8", newline="")))
        final_register_values: dict[str, int] = {}
        for event in schedule_rows:
            final_register_values[event["gpr"].lower().removeprefix("0x")] = int(event["value24"], 16)
        routing = metadata.get("serial_route", {})
        package_files = metadata.get("files", {})
        schedule_meta = metadata.get("firmware_schedule", {})
        if (metadata.get("effect_id") != slot or metadata.get("display_name") != cols[1]
                or metadata.get("active_program_words") != int(cols[2])
                or metadata.get("active_program_sha256") != cols[4]
                or float(metadata.get("sample_rate_hz", 0)) != float(cols[5])
                or metadata.get("status") not in (None, "validated")
                or not metadata.get("pipeline_reset_acknowledged", False)
                or not metadata.get("host_commit_match", {}).get("verified", False)
                or metadata.get("host_commit_match", {}).get("active_words") != int(cols[2])
                or package_files.get(Path(cols[8]).name) != cols[9]
                or package_files.get(Path(cols[10]).name) != cols[11]
                or package_files.get(Path(cols[12]).name) != cols[13]
                or schedule_meta.get("count") != int(cols[14])
                or schedule_meta.get("sha256") != cols[13]):
            raise ValueError(f"trusted package manifest disagrees with index for slot {slot}")
        inputs, outputs = routing.get("configured_input_ports"), routing.get("configured_output_ports")
        if (routing.get("host_serial") is None or len(inputs or []) != 1
                or len(outputs or []) != 1 or not 0 <= int(inputs[0]) <= 3
                or not 0 <= int(outputs[0]) <= 3):
            raise ValueError(f"slot {slot} lacks a supported stereo route")
        rows[slot] = {
            "slot": slot, "name": cols[1], "active_words": int(cols[2]),
            "end_word": int(cols[3]), "program_sha256": cols[4],
            "rate_hz": float(cols[5]), "variation": 1,
            "host_serial": int(routing["host_serial"]),
            "input_port": int(inputs[0]), "output_port": int(outputs[0]),
            "event_count": int(cols[14]),
            "package_manifest_sha256": cols[7],
            "factory_register_defaults": final_register_values,
        }
    if sorted(rows) != list(range(1, 51)):
        raise ValueError(f"provider index must contain slots 1..50 exactly once; got {sorted(rows)}")
    return [rows[n] for n in range(1, 51)]


def make_target(effect: dict, mapped: dict | None = None) -> dict:
    slot = effect["slot"]
    uid = f"F{slot:03d}"
    safe = re.sub(r"[^a-z0-9]+", "-", effect["name"].lower()).strip("-")
    product = f"ASR10 {slot:02d} {effect['name']}"
    if len(product.encode("ascii")) > 31:
        raise ValueError(f"VST name exceeds 31 bytes: {product}")
    folder = f"TROLLfx - VST - {product}"
    result = {**effect, "uid": uid, "product": product, "folder": folder,
            "slug": f"rom-{slot:02d}-{safe}", "mix_default_percent": 35.0,
            "controls": [{"id": "mix", "label": "Mix", "minimum": 0,
                          "maximum": 100, "default": 35, "units": "%",
                          "evidence": "host-mix"}],
            "touchscreen": {"pages": [{"name": "EFFECT", "controls": ["Mix"]}]},
            "dsp_parameters_exposed": 0,
            "controller": "trollfx::es5510::FactoryProgramController"}
    if mapped:
        controls = mapped["controls"]
        if mapped["factory_name"] != effect["name"]:
            raise ValueError(f"slot {slot} mapped definition effect name does not match validated package identity")
        if mapped["factory_variation"] != effect["variation"]:
            raise ValueError(f"slot {slot} mapped controls target a different factory variation")
        for control in controls:
            mapping = control.get("mapping", {})
            source = Path(__file__).resolve().parents[2] / mapping.get("source_artifact", "")
            if not source.is_file() or sha(source) != mapping.get("source_sha256"):
                raise ValueError(f"slot {slot} mapping provenance hash mismatch for {control.get('id')}")
            if not control["minimum"] <= control["default"] <= control["maximum"]:
                raise ValueError(f"slot {slot} mapped default is outside the supported range")
            factory_defaults = effect.get("factory_register_defaults", {})
            if mapping.get("type") == "exact-lookup":
                points = mapping.get("points", [])
                if len(points) != control["maximum"] - control["minimum"] + 1:
                    raise ValueError(f"slot {slot} mapping domain is incomplete")
                if [p.get("value") for p in points] != list(range(control["minimum"], control["maximum"] + 1)):
                    raise ValueError(f"slot {slot} mapping points are not a contiguous ordered domain")
                for point in points:
                    writes = point.get("writes", [])
                    if not writes or len(writes) > 1024 or any(not 0 <= int(w["gpr"]) < 0xc0
                            or not 0 <= int(w["value24"]) <= 0xffffff for w in writes):
                        raise ValueError(f"slot {slot} has an invalid ordered register group")
                default_writes = [(int(w["gpr"]), int(w["value24"]))
                    for w in points[control["default"] - control["minimum"]]["writes"]]
            elif mapping.get("type") == "rom10-arithmetic":
                if slot != 10 or not mapping.get("encoder"):
                    raise ValueError("ROM-10 arithmetic mappings are only valid for slot 10")
                default_writes = rom10_arithmetic_default_writes(mapping["encoder"], control["default"])
            else:
                raise ValueError(f"slot {slot} uses an unsupported build-time mapping type")
            for register_index, value24 in default_writes:
                register = f"{register_index:02x}"
                if factory_defaults.get(register) != value24:
                    raise ValueError(f"slot {slot} default for {control['id']} disagrees with validated factory schedule GPR {register}")
        result.update({"uid": mapped["uid"], "product": mapped["product"],
            "folder": f"TROLLfx - VST - {mapped['product']}",
            "slug": f"rom-{slot:02d}-{safe}", "version": mapped["version"],
            "controls": controls + [{"id":"mix","label":"Mix","minimum":0,
                "maximum":100,"default":35,"units":"%","kind":"float",
                "widget":"knob","evidence":"host-mix"}],
            "touchscreen":{"pages":[{"name":"EFFECT","controls":[c["label"] for c in controls]+["Mix"]}]},
            "dsp_parameters_exposed":len(controls),
            "controller":"trollfx::es5510::FactoryProgramController",
            "mapping_evidence":"original-os-complete-lookup-domain",
            "mapping_provenance":mapped})
        if len(result["product"].encode("ascii")) > 31:
            raise ValueError(f"VST name exceeds 31 bytes: {result['product']}")
    return result


def attach_inventory(target: dict, catalog_effect: dict, shared_controls: list) -> None:
    """Keep the manual inventory independent of the currently executable mappings."""
    inventory = []
    mapped = [c for c in target["controls"] if c["id"] != "mix"]
    used = set()
    for entry in catalog_effect["parameters"]:
        row = dict(entry)
        # Catalog IDs may have occurrence suffixes; labels must also agree.
        matches = [c for c in mapped
                   if c["label"].strip().casefold() == entry["display_name"].strip().casefold()
                   and (entry["id"] == c["id"] or
                        re.fullmatch(re.escape(c["id"]) + r"_\d+", entry["id"]))]
        if len(matches) > 1:
            raise ValueError(f"ambiguous mapping for slot {target['slot']}: {entry['id']}")
        if matches:
            control = matches[0]
            if control["id"] in used:
                raise ValueError(f"mapping matches multiple manual entries: {control['id']}")
            used.add(control["id"])
            row.update(mapping_status="implemented", runtime_id=control["id"],
                       runtime_minimum=control["minimum"], runtime_maximum=control["maximum"],
                       runtime_default=control["default"], mapping_evidence=control.get("evidence"),
                       hardware_status="not_established_by_generator")
        else:
            row.update(mapping_status="unmapped", runtime_id=None,
                       hardware_status="not_tested")
        inventory.append(row)
    extra = sorted({c["id"] for c in mapped} - used)
    missing = [p["id"] for p in inventory if p["mapping_status"] == "unmapped"]
    target["parameter_inventory"] = inventory
    target["parameter_coverage"] = {
        "documented": len(inventory), "implemented": len(used),
        "unmapped_ids": missing, "unreconciled_mapping_ids": extra,
        "catalog_entries_implemented": not missing and not extra,
        "complete_effect_claim": False,
        "scope": "effect-specific catalog entries only; shared and cross-referenced controls require reconciliation",
    }
    target["shared_documented_controls"] = shared_controls
    target["manual_cross_references"] = catalog_effect.get("manual_cross_references", [])
    target["shared_control_applicability"] = "not established per effect"


def write_target(target: dict, out: Path) -> None:
    out.mkdir(parents=True, exist_ok=True)
    slot = target["slot"]
    uid = target["uid"]
    (out / "definition.json").write_text(json.dumps(target, indent=2) + "\n", encoding="utf-8")
    plugin = {"name": target["product"], "manufacturer": "TROLLfx", "version": target.get("version", "0.1.0"),
              "format": "vst2", "kind": "effect", "uid": target["uid"],
              "numInputs": 2, "numOutputs": 2, "category": "Effect",
              "file32": f"VST/{target['slug']}-arm32.so",
              "file64": f"VST/{target['slug']}-arm64.so",
              "description": "Experimental original factory-program playback with host stereo Mix. No unverified DSP parameters are exposed.",
              "license": "GPL-3.0-only", "releaseChannel": "experimental"}
    (out / "plugin.json").write_text(json.dumps(plugin, indent=2) + "\n", encoding="utf-8")
    ui_controls = [{"param": c["label"], "widget": c.get("widget", "knob"), "overlay": "knob"}
                   for c in target["controls"]]
    (out / "ui.json").write_text(json.dumps({"kit": {"theme": "amber", "accent": "ffcf8b32"},
        "pages": [{"name": "EFFECT", "controls": ui_controls}]},
        indent=2) + "\n", encoding="utf-8")
    identity = (f"    {target['slot']}, {cpp_string(target['name'])}, "
                f"{cpp_string(target['program_sha256'])}, {target['active_words']}, "
                f"{target['end_word']}, {target['rate_hz']:.12g}, {target['variation']}, "
                f"{{{target['host_serial']}, {target['input_port']}, {target['output_port']}, true}}")
    (out / "FactoryProgramIdentity.cpp").write_text(
        '#include "FactoryPackageProvider.h"\n'
        'const FactoryEffectIdentity kFactoryIdentity{\n' + identity +
        '\n};\nFactoryPackageProvider make_factory_provider() { return FactoryPackageProvider(kFactoryIdentity); }\n',
        encoding="utf-8")
    mapped_controls = target["controls"][:-1] if target.get("mapping_provenance") else []
    generated_mapping_header = '#pragma once\n#include "trollfx/factory_program_controller.hpp"\n#include <array>\n#include <string_view>\nnamespace generated_factory_mapping {\n'
    mapping_arrays = []
    mapping_specs = []
    for ci, control in enumerate(mapped_controls):
        mapping = control["mapping"]
        if mapping.get("type") == "rom10-arithmetic":
            mapping_specs.append(
                f'    {{{cpp_string(control["id"])}, {cpp_string(control["label"])}, '
                f'{cpp_string(control.get("units", ""))}, {control["minimum"]}, {control["maximum"]}, '
                f'{control["default"]}, nullptr, 0, &trollfx::es5510::rom10::{mapping["encoder"]}}}')
            continue
        points = control["mapping"]["points"]
        rows = []
        write_rows = []
        for point in points:
            writes = point["writes"]
            offset = len(write_rows)
            write_rows.extend(f"    {{{int(w['gpr'])}, 0x{int(w['value24']):06x}u}}" for w in writes)
            rows.append(f'    {{{point["value"]}, {cpp_string(str(point.get("label", point["value"])))}, kWrites{ci}.data() + {offset}, {len(writes)}}}')
        mapping_arrays.append(f'inline constexpr std::array<trollfx::es5510::ParameterPoint::RegisterWrite, {len(write_rows)}> kWrites{ci}{{{{\n' + ",\n".join(write_rows) + "\n}};\n")
        mapping_arrays.append(f'inline constexpr std::array<trollfx::es5510::FactoryMappedPoint, {len(rows)}> kPoints{ci}{{{{\n' + ",\n".join(rows) + "\n}};\n")
        mapping_specs.append(f'    {{{cpp_string(control["id"])}, {cpp_string(control["label"])}, {cpp_string(control.get("units", ""))}, {control["minimum"]}, {control["maximum"]}, {control["default"]}, kPoints{ci}.data(), kPoints{ci}.size()}}')
    if mapping_specs:
        if any(c["mapping"].get("type") == "rom10-arithmetic" for c in mapped_controls):
            generated_mapping_header = generated_mapping_header.replace(
                '#include "trollfx/factory_program_controller.hpp"',
                '#include "trollfx/factory_program_controller.hpp"\n#include "trollfx/rom10_factory_mapped_handlers.hpp"')
        generated_mapping_header += "\n".join(mapping_arrays)
        generated_mapping_header += 'inline constexpr std::array<trollfx::es5510::FactoryMappedParameter, ' + str(len(mapping_specs)) + '> kMappings{{\n' + ",\n".join(mapping_specs) + "\n}};\n"
    else:
        generated_mapping_header += 'inline constexpr std::array<trollfx::es5510::FactoryMappedParameter, 0> kMappings{};\n'
    generated_mapping_header += '} // namespace generated_factory_mapping\n'
    (out / "FactoryMappedParameters.hpp").write_text(generated_mapping_header, encoding="utf-8")
    registration_lines = []
    for c in mapped_controls:
        if c.get("kind") == "enumeration":
            choices = ", ".join(cpp_string(str(p.get("label", p["value"])))
                                  for p in c["mapping"]["points"])
            registration_lines.append(
                f'addParam(mpc::choiceParam({cpp_string(c["id"])}, {cpp_string(c["label"])}, '
                f'std::vector<std::string>{{{choices}}}, {c["default"]}));')
        else:
            registration_lines.append(
                f'addParam(mpc::intParam({cpp_string(c["id"])}, {cpp_string(c["label"])}, '
                f'{c["minimum"]}, {c["maximum"]}, {c["default"]}, {cpp_string(c.get("units", ""))}));')
    process_parameter_lines = [
        f'controller_.setParameter({cpp_string(c["id"])}, getInt({i}));'
        for i, c in enumerate(mapped_controls)]
    source = f'''#include "mpc_plugin.h"
#include "trollfx/factory_program_controller.hpp"
#include "FactoryPackageProvider.h"
#include "FactoryMappedParameters.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
FactoryPackageProvider make_factory_provider();
class FactoryProgramPlugin final : public mpc::Plugin {{
    static constexpr int kMappedCount = {len(mapped_controls)};
    static constexpr int kMixIndex = kMappedCount;
    static mpc::PluginInfo info() {{ mpc::PluginInfo p; p.name={cpp_string(target['product'])};
        p.vendor="TROLLfx"; p.uniqueId=MPC_FOURCC('{uid[0]}','{uid[1]}','{uid[2]}','{uid[3]}');
        p.version=100; p.isInstrument=false; p.numInputs=2; p.numOutputs=2; return p; }}
public:
    FactoryProgramPlugin() : mpc::Plugin(info()), provider_(make_factory_provider()),
        controller_(generated_factory_mapping::kMappings.data(), generated_factory_mapping::kMappings.size()) {{
        {' '.join(registration_lines)}
        addParam(mpc::floatParam("mix", "Mix", 0.0f, 100.0f, 35.0f, "%", 0));
    }}
    void prepare(double rate, int) override {{ ready_=provider_.package() && controller_.prepare(*provider_.package(), rate); }}
    // The SDK calls reset() on resume and after state restore. Reinitialize the
    // cached factory checkpoint and clear stream history without file access.
    void reset() override {{ ready_=ready_ && controller_.reset(); }}
    bool formatValue(int i, float plain, std::string& out) override {{
        if (i == kMixIndex) {{ out=std::to_string(static_cast<int>(std::lround(plain)))+"%"; return true; }}
        const int value=static_cast<int>(std::lround(plain));
        for(std::size_t p=0;p<generated_factory_mapping::kMappings.size();++p) {{
            if(i!=static_cast<int>(p)) continue;
            const auto& m=generated_factory_mapping::kMappings[p];
            if(value<m.minimum||value>m.maximum) return false;
            if(m.encoder) {{ out=std::to_string(value)+(m.units.empty()?std::string():" "+std::string(m.units)); return true; }}
            const auto& point=m.points[value-m.minimum];
            if(!point.label.empty()) out=std::string(point.label);
            else out=std::to_string(value)+(m.units.empty()?std::string():" "+std::string(m.units));
            return true;
        }}
        return false;
    }}
    void process(mpc::ProcessContext& c) override {{
        if(!ready_) {{
            if(c.outputs) {{
                for(int ch=0;ch<2;++ch) {{
                    if(c.outputs[ch]) std::fill_n(c.outputs[ch],std::max(0,c.numFrames),0.0f);
                }}
            }}
            return;
        }}
        {' '.join(process_parameter_lines)} controller_.setMix(get(kMixIndex));
        const float* in[2]={{c.inputs?c.inputs[0]:nullptr,c.inputs?c.inputs[1]:nullptr}};
        float* out[2]={{c.outputs?c.outputs[0]:nullptr,c.outputs?c.outputs[1]:nullptr}};
        controller_.process(in,out,static_cast<std::size_t>(std::max(0,c.numFrames)));
    }}
private:
    FactoryPackageProvider provider_;
    trollfx::es5510::FactoryProgramController controller_;
    bool ready_=false;
}};
#ifndef TROLLFX_FORCE_PLUGIN_TEST
namespace {{ void set_parameter(AEffect* e,VstInt32 i,float v) {{ if(e&&e->object&&i>=0&&i<static_cast<FactoryProgramPlugin*>(e->object)->numParams()&&std::isfinite(v))
    static_cast<FactoryProgramPlugin*>(e->object)->setNormalised(i,v); }} }}
extern "C" MPC_EXPORT AEffect* VSTPluginMain(audioMasterCallback host) {{
    if(host!=nullptr&&host(nullptr,audioMasterVersion,0,0,nullptr,0.0f)==0) return nullptr;
    auto* e=mpc::detail::createEffect(new FactoryProgramPlugin(),host); if(e)e->setParameter=&set_parameter; return e; }}
#if defined(__APPLE__)
extern "C" MPC_EXPORT AEffect* main_macho(audioMasterCallback host) {{ return VSTPluginMain(host); }}
#endif
#endif
'''
    (out / "FactoryProgramPlugin.cpp").write_text(source, encoding="utf-8")


def write_identity_table(effects: list[dict], out: Path) -> None:
    lines = ["#pragma once", '#include "FactoryPackageProvider.h"',
             "#include <array>", "#include <string>",
             "inline std::array<FactoryEffectIdentity, 50> factory_program_identities() {",
             "    return {{"]
    for e in effects:
        lines.append(
            f"        {{{e['slot']}, {cpp_string(e['name'])}, {cpp_string(e['program_sha256'])}, "
            f"{e['active_words']}, {e['end_word']}, {e['rate_hz']:.12g}, {e['variation']}, "
            f"{{{e['host_serial']}, {e['input_port']}, {e['output_port']}, true}}}},")
    lines.extend(["    }};", "}"])
    (out / "factory_program_identities.hpp").write_text("\n".join(lines) + "\n", encoding="utf-8")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--provider-index", type=Path, required=True)
    ap.add_argument("--output", type=Path, required=True)
    ap.add_argument("--registry", type=Path,
                    default=Path(__file__).resolve().parents[1] / "VST_ID_REGISTRY.json")
    ap.add_argument("--mapped-controls", type=Path,
                    default=Path(__file__).resolve().parents[1] / "effect-definitions/mapped-factory-controls-v1.json")
    args = ap.parse_args()
    mapped_data = json.loads(args.mapped_controls.read_text(encoding="utf-8")) if args.mapped_controls.is_file() else {"effects": []}
    if mapped_data.get("schema") != "trollfx-mapped-factory-controls-v1":
        raise ValueError("unsupported mapped controls definition schema")
    mapped_by_slot = {int(x["slot"]): x for x in mapped_data.get("effects", [])}
    if len(mapped_by_slot) != len(mapped_data.get("effects", [])):
        raise ValueError("duplicate mapped factory slot definitions")
    effects = [make_target(row, mapped_by_slot.get(row["slot"])) for row in parse_index(args.provider_index)]
    catalog_path = Path(__file__).resolve().parents[2] / "docs/ASR10_FACTORY_PARAMETER_CATALOG_V1.json"
    catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
    catalog_by_slot = {int(e["slot"]): e for e in catalog["effects"]}
    if len(catalog["effects"]) != 50 or sorted(catalog_by_slot) != list(range(1, 51)):
        raise ValueError("manual catalog must contain exactly 50 unique slots")
    for effect in effects:
        attach_inventory(effect, catalog_by_slot[effect["slot"]], catalog["shared_documented_controls"])
    print("PARAMETER_COVERAGE documented=" + str(sum(e["parameter_coverage"]["documented"] for e in effects))
          + " implemented=" + str(sum(e["parameter_coverage"]["implemented"] for e in effects)))
    registry = json.loads(args.registry.read_text(encoding="utf-8"))
    entries = registry.get("entries", [])
    existing_uids = [entry.get("uid") for entry in entries]
    if len(existing_uids) != len(set(existing_uids)):
        raise ValueError("VST ID registry contains duplicate entries")
    for effect in effects:
        matches = [entry for entry in entries if entry.get("uid") == effect["uid"]]
        expected_product = effect["product"] if effect.get("mapping_provenance") else f"ASR-10 ROM-{effect['slot']:02d} {effect['name']} Program"
        if len(matches) != 1 or not str(matches[0].get("product", "")).startswith(expected_product):
            raise ValueError(f"generated VST ID {effect['uid']} is not uniquely reserved for this factory slot")
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    for effect in effects:
        write_target(effect, out / f"slot-{effect['slot']:02d}")
    write_identity_table(effects, out)
    plan = {"schema": "trollfx-program-only-batch-v1", "targets": effects,
            "count": len(effects), "installation_performed": False,
            "provider_index_sha256": sha(args.provider_index.resolve(strict=True)),
            "privacy": "Generated identities include private local package hashes; keep this output outside Git."}
    (out / "batch-plan.json").write_text(json.dumps(plan, indent=2) + "\n", encoding="utf-8")
    mapped_count = sum(int(x.get("dsp_parameters_exposed", 0)) for x in effects)
    mix_only_count = len(effects) - sum(bool(x.get("mapping_provenance")) for x in effects)
    print(f"FACTORY_BATCH_GENERATION_PASS slots={len(effects)} mapped_controls={mapped_count} mix_only_targets={mix_only_count}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, KeyError, TypeError, json.JSONDecodeError) as exc:
        raise SystemExit(f"PROGRAM_ONLY_BATCH_GENERATION_FAIL: {exc}")
