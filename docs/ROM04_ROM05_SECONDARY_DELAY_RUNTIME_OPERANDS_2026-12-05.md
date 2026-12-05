# ROM04/ROM05 secondary delay-time runtime operands — 2026-12-05

This independently verifies the derived constants from [ChatGPT commit 8b91637](https://github.com/420troll/TROLLfx-ASR10-Research/commit/8b91637b5f2098936522a1a528c947b89d054bea) in original OS execution. It captures only the BS2 TIME L adjacent edit in variation 1 for each effect. Full numerical vectors, private log hashes and endpoint word-width analysis are in [`rom04-05-secondary-delay-runtime-operands-2026-12-05.json`](../research/evidence/shared-calculations/rom04-05-secondary-delay-runtime-operands-2026-12-05.json).

At ROM04 selector `07`, dispatch at `0071C2` enters `FFF979CC`, whose `MULS.W #$001E` confirms multiplier 30. The live `ADD.W (A2)+,D2` descriptor operand is `EA61`. Display 51 gives `51×30=05FA`, plus `EA61`, plus one, then `<<8` → `GPR 0F = F05C00`; revert to 50 writes `F03E00`.

At ROM05 selector `18`, dispatch enters `FFF979E0`; `MULS.W #$002C` confirms multiplier 44 and the live descriptor word is `DF71`. Display 51 gives `51×44=08C4`, plus `DF71`, plus one, then `<<8` → `GPR 0F = E83600`; revert writes `E80A00`.

The existing parameter metadata declares 0–2000 ms. Applying the captured instruction widths gives lower endpoint writes ROM04 `EA6200`, ROM05 `DF7200`; upper endpoint predictions ROM04 `D4C200`, ROM05 `376200`. ROM05's `ADD.W` discards carry from the low word, so a full-precision mathematical sum is wrong at the upper endpoint. These endpoints are calculated from the confirmed instruction sequence and documented range; direct endpoint edits were not captured.
