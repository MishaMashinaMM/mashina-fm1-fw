# MASHINA performance v2 — experimental
Base: c3c31aec99da9eb2edd9c1bbfed41b7bfa7eabf1. No storage format or public release changes.
 
Phase 1 removes the fixed 16-primary-voice dual-core ceiling. The actual limit is the existing allocated generic slots (six tracks by eight voices); the weighted deadline governor retains the 12-reference startup allowance and qualifies additional capacity only under sustained measured headroom and real demand. Single-core and ECO fallback limits remain unchanged for safety. The 48 slots are not a claim of hardware polyphony.
 
FM6 POLY now accesses eight generic slots per track, drawing from the same 24 preallocated FM6 engine states via ownership maps (72 bytes additional metadata). No live/fading state can be reassigned. UNISON and LITE/ECO behavior remain unchanged. No engines removed. No sample rate, preset or project format changes.
 
Regression: weighted admission beyond 16, physical ceiling, FM6 state sharing/exhaustion/reclamation; existing PCM/state equivalence, host and WASM checks, target compile and 16 KiB flash headroom gate. The previous equivalence fixture has three melodic notes; expanded polyphony intentionally differs above previous ceilings.
 
Next gates: inspect target memory map, profile render cost by patch on hardware, split track prepare/render/post for safe voice-level dual-core scheduling (FM6's shared trim and modulation state require explicit handling), move other engine side arrays into shared state storage, and qualify increased per-track slots without changing unison. Verify hardware at two cores/320 MHz with BLE, sustain, FX, dense attacks and repeated notes. Do not release or flash until the build and relevant tests pass.
