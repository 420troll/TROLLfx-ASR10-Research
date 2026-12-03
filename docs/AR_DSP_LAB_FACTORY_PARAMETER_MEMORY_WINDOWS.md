# Factory parameter memory checks: ROM07, ROM08 and ROM37

A targeted second CPU capture checks the retained byte at A6 for every original display-conversion read across all four factory variations of ROM07, ROM08 and ROM37. The evidence file publishes only the retained byte, control pointer, lookup address/index, LCD snapshot and a hash of the local memory neighborhood. The raw neighborhood bytes and firmware remain local.

This confirms the lookup-backed raw values in [`factory-retained-raw-observations.json`](../research/evidence/ar-dsp-lab-v01/factory-retained-raw-observations.json). The neighborhood hashes give a reproducible link to the private capture without disclosing adjacent memory. Fields that bypass the display lookup remain outside this capture; complete semantic attribution of every stored factory parameter is still open.
