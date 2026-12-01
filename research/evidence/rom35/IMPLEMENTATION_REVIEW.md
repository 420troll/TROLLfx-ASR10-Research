# ROM-35 independent implementation review

Evidence baseline befe4e1. Candidate Windows source uses seven controls in
include/trollfx/rom35_factory_mapped_handlers.hpp. No binaries built here.

## Candidate mappings
- Four time controls share selector 07, FFF979CC with ROM-10. Same original
  handler arithmetic: ((30 * milliseconds + addend + 1) << 8) & 0xffffff.
  ROM-35 observed addend inferred as 8, destinations 34/47/4A/4B.
  All eight 300/301 ms commit observations match. Provisional full 0..1500
  domain; verify operation-stream addends and address ranges/endpoints.
- Signed feedback selector 01 FFF9787C, GPR 89 (delay) and 96 (flange).
  Candidate (signed displayed integer & 0xff) << 16 reproduces both
  forward/reverse pairs; verify raw conversion and endpoints -99,0,+99.
  GPR 89 is an ALU operand, not proven direct audio feedback coefficient.
- Phase GPR 91: OUT=000000, IN=010101, both states directly observed.

No other controls are exposed in this candidate. The original program-only
package identity is generated from local provider-index; verify startup
values agree with VAR1, and that the package's default route is audible.
The shared controller skips writes at factory defaults, so a mismatched
startup cannot be repaired merely by setting a host parameter to its default.

## Targeted Codex probes
1. Confirm the four delay/echo destination and addend records, test 0/750/1500
   ms in each channel, verify delay RAM allocation and combined delay/echo
   constraints. Confirm feedback signed mapping at -99/-50/0/+50/+99.
   Compare startup schedule/defaults and confirm the two phase values.
2. Recall VAR2–4 and export their complete 28-field defaults and program
   identity, routing and initialization differences. Capture isolated
   input-pair routes; BUS1/BUS2 are not inferred from bus numbers.
3. Recover BUS1 mix and EQ trim, and full BUS2 mix coefficient law.
4. WIDTH and FLANGE CENTER both write 8D/6A/6B. Reverse restoration differs
   from pre-edit values; capture coupled state at multiple peer settings
   and decode the operation arithmetic rather than use independent slopes.
5. Recover flange rate, S/H rate, notch depth, echo level and EQ arithmetic.
   S/H zero is a special 7FFFFF value; notch -99 has 808080 before edit but
   818181 after restoration. Bass/treble gains share a handler but treble
   gain writes a second negative coefficient. Correct ambiguous IDs "gain"
   and "lr_lfo" in coefficient-calculations.json by joining display context
   and transaction IDs to the canonical inventory.
6. Omit eight external performance modulation fields from the production UI;
   document their assignments per variation for host automation.

Compile candidate only after a quick local safety/identity check for the
provisional delay and feedback domains. Do not spend time on exhaustive
desktop validation; leave listening acceptance to user. Export new evidence
progressively. No Force or approved ROM-10 changes.
