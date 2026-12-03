# ROM37 slider downstream slew and observed response

The original ROM37 Phase Center handler at `0xF8ADC6` clamps candidate D3 to signed bounds from its descriptor, then moves the retained parameter toward that target from `0xCCE`. Direction is retained in `0xCD7`. Helper `0xF8AE7E` multiplies the remaining delta by `CC8`, divides by `CC6`, and rounds upward when the fractional remainder is at least one half. A captured configuration had `CC6=CC8=0x00AD`.

Twelve-second dwell observations for ADC channel 5 are path-dependent: ADC 512 produced +39 while ascending and +48 while descending; ADC 640 produced +84 ascending and +87 descending. These are observed slew outputs, not settled absolute mappings. The full listed sample sequence and handler evidence are in [`rom37-slider-slew-observations.json`](../research/evidence/ar-dsp-lab-v01/rom37-slider-slew-observations.json).

The upstream instructions that derive candidate D3 from ADC channel 5 and configure the slew rates remain unidentified. Therefore this trace does not claim a complete slider conversion formula.
