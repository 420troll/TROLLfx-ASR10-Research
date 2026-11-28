# HALL LOW FREQ DECAY: signed raw stepper and formatter gap

The existing HALL variation 1 captures establish an 8-bit raw state at `A6+1` (`0x02A6EE`). At the captured step routine, the OS has sign-extended descriptor bounds in D1/D2 as `-128` (`0xFFFFFF80`) and `+127` (`0x0000007F`). The captured instruction at `0x0050D8` is `addq.b #1,(A6)`. At that PC, the trace records the raw byte at `0x02A6EE` changing `0x07 -> 0x08`.

This supports a stateful signed-byte stepper. It does **not** establish a direct signed arithmetic conversion from the byte to the displayed value. The accepted directional table has 199 labels, 386 transitions and 498 ordered raw writes. Fifty-three labels have distinct observed raw arrivals depending on direction; for example, display `-97` arrives at `0x83` going up and `0x84` going down. Some byte writes are intermediate states within a single UI action, so the table does not imply all 256 encodings are stable selectable values.

The display conversion remains unresolved. Existing instruction windows capture raw stepping and DSP host writes, while panel PC stamps correspond to display/serial timing and do not identify the numeric formatter. The RAM snapshot includes descriptor/editor byte-copy code, but no verified formatter routine or lookup bytes have been tied to LFD. Therefore this result deliberately provides no executable conversion formula.

The machine-readable record [HALL_LFD_SIGNED_STEPPER_FORMATTER_GAP_V1.json](HALL_LFD_SIGNED_STEPPER_FORMATTER_GAP_V1.json) binds the private snapshot and trace by SHA-256 and gives the smallest next capture: restore a deterministic HALL variation 1 checkpoint, reproduce one directional duplicate in separate runs, and trace from the raw-byte update through LCD ASCII emission including memory reads.

Private captures remain local and are not copied to the repository. No emulator run or range sweep was performed for this analysis.
