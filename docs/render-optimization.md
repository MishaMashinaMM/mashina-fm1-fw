# Real-time render specialization — investigation

Base: performance-v2 0cd19d8884876b247870a454e5ecb6d682679a88, CI 48660862246 passed.
Scope: opt-in per-track render optimization, no recorded notes, sample bank, wavetable requirement, or offline baking. Preserve default full render; no changes to main or performance-v2. Research only; no runtime change in this commit.

## Constraints

User needs up to four layered tracks, often only CUT/RES live on background tracks, with optional deeper synthesis CC on one or more foreground tracks. All six tracks remain supported. Keep MIDI note-on/off, poly ADSR, velocity, pitch, project/patch loading, and existing CC maps in FULL. Existing pool spare 8,288 bytes (only 96 above 8 KiB engineering reserve); main data+BSS 96,368/98,304 bytes; app 571,116/584,336 bytes (13,220 free, retain 4,096 reserve). No new large tables or persistent format changes without budget and explicit design review.

## Source audit

* voice.c track_render: common per-block LFO contribution already hoisted, per-voice ADSR, drift, pitch, filter/shape contributions, mod_voice if matrix active. Locks alone do not remove oscillator and filter sample work. mod.c mod_begin already skips empty matrix; not all LFO processing may be skipped because routing and sync can still matter.
* eng_analog.c: normal, extended and morph paths have per-voice SVF, drive/noise/oscillator selection. Internal CUT/RES P_E4/P_E5; keytracking and envelope/accent/DRIFT make coefficients note dependent. track_post currently only handles COMB for ANALOG. Shared mode must explicitly route CUT/RES to new common filter, avoid double filtering, preserve old path and handle comb/HP/BP transitions.
* eng_atmos.c: per-voice SVF plus per-voice phase motion, texture, shimmer, spread. Post filter also available (P_FCUT/P_FRES); internal P_E4/P_E5 are not the same controls. Keep motion phase and amp behavior in full mode.
* eng_industrial.c: per-voice nonlinear feedback, crush, saturation and filter. Already skips discarded input when FEED=0. Shared filtering cannot reproduce per-voice distortion; consider only explicitly approximate mode.
* eng_phase.c: pd_setup calculates breakpoint slopes and reciprocal divisions per voice per block; cache exact pd_t keyed on effective wave + DCW (including envelopes, modulation, morph). No per-voice SVF; post-mix filter already exists. LUT of a mathematical phase curve is possible, but not needed for first experiments; don't allocate waveform/sample memory.
* eng_fm6.c/fm6_core.c: six operator recurrences per voice; independent envelopes and feedback. Operator below threshold at both block ends already skipped. Audit structural pruning of provably inaudible operators only, preserve phases and algorithm dependencies; don't assume disabling external CC saves six-op work. CUT modulation can alter modulator depth, not just post-filter. Shared post filter already exists.
* eng_brass.c: two per-voice resonators, pitch tracking, pressure attack, optional fat/grind/metal/crush. Cache immutable coefficients where keys match. Half rate needs adjusted recurrence constants and breath attack, not just doubled phase.
* eng_formant.c: four resonators, vowel interpolation and tracking, pitch/velocity-dependent values, WORDS and vowel transitions; cache identical coefficients only. Do not change words engine initially.
* eng_lofi.c: BYTE already uses held samples and two smoothing poles; FLOAT has per-sample state/feedback and per-voice SVF. No blanket half-rate path.
* eng_noise.c: coefficient derivation includes integer sqrt, pitch/DRIFT/colour and modulation. Cache exact effective coefficients only; noise is not a deterministic periodic oscillator.
* Existing track_filter in voice.c: shared T-SVF, note envelope maximum for filter modulation, LP/HP/BP/COMB support and crossfades. Currently own-filter engines ANALOG/LOFI route only COMB to it. Global EQ/FX are shared already.
* Dual-core split: cache records must be immutable for the render job, or per-core/per-track isolated. Never write one shared mutable scratch buffer across both cores. Do not disable safeguards to demonstrate speed.

## Proposed experiments (not new user-facing mode names yet)

A. EXACT: automatically cache repeated coefficients and immutable patch calculations, rather than requiring users to lock knobs. Cache key includes actual effective modulation (including CC, preset recall, randomization, macro, LFO/ENV, project load and pitch), and use the original path on miss. Prove sample/state equivalence using tests/engine_render_equivalence.c. Start PHASER (small pd_t, reciprocal divisions) and ANALOG coefficient preparation; measure target before expanding. No savings promise.

B. SHARED: optional track render style for ANALOG and ATMOS. Full-rate oscillator and independent ADSR remain. Bypass per-voice internal LP, use one after summation. For a first proof use simple LP, no COMB, internal keytracking/ENV->CUT/velocity accent no longer independent; preserve global cutoff/res controls and route engine CUT/RES consistently. Apply per-voice amplitude before the common filter, explicit change of envelope/filter order. Track-level cutoff LFO and a shared envelope optional, but explain difference; do not silently discard CC. Dedicated mode not called ECO because existing LOAD ECO actually caps voices globally. Do not overwrite patch params. Transition with fade/reset when voices released or explicit panic; no stale filter state. Existing post filter state and comb scratch must be checked for concurrency and saturation. For 4 tracks x 4 voices, internal LP steps would drop from 705,600 to 176,400/s (75% of this filter stage, NOT 75% total CPU). If the filter stage accounts for 30% of render work, ideal saving is 22.5% before overhead. Measure true target share.

C. HALF: optional 22.05 kHz generation per selected track with full-rate output and track filter. Start an isolated ATMOS or simple ANALOG oscillator path, not generic render(n/2). Recompute pitch increments, anti-alias/bandlimit, interpolation state, envelopes, LFO, feedback, motion and filter constants at appropriate rates. Do not alter note pitch or envelope duration. Keep note-on/off and control blocks at current rate. For 16 voices, 705,600 -> 352,800 raw synthesis samples/s, before upsampling/filters/control/mixing. Bright or feedback-heavy sounds may degrade materially. 11.025 kHz not a first target. FM6 assumes FM6_N==CTL; its phase/envelope/operator pipeline requires separate audit, not simply a smaller n. No RAM-heavy cache. New buffers only after reserve audit.

D. Optionally combine B+C if individually worthwhile. Full and optimized tracks should coexist; keep selected deep live CC active for FULL tracks. LOCKED as a user-facing mode only if actually enables a cheaper path than auto-cache; define explicit allowable destinations and sensible behavior when invalidated. No hard-coded track numbers.

## Small analytical proof (not device profiling)

A deterministic fixed-point low-pass model using the exact coefficient formula from tools/gen_tables.py and recurrence from dsp.c was evaluated on four sine notes (MIDI 48/55/60/64, amplitude 1800, 4410 frames, cutoff 90 resonance 32). Compare summed per-voice filtered signals against single common filter, with no soft knee/clipping or actual engine-specific behavior. Relative RMS difference:
* identical static coefficients, constant amplitudes: 0.889%
* staggered 600-frame attack ramps: 0.917%
* differing note-dependent cutoff: 1.380%
These are illustrative deterministic model outputs, not audio fidelity certification. Fixed point rounding alone means even equal coefficients need not be bit-exact; moving amplitude before the filter and removing note tracking change sound. Actual ANALOG/ATMOS state, filter order, saturation, and transitions need listening tests.

## Validation and order

1. Capture current four-track target diagnostic data with same presets, notes, tempo, BT/FX settings, two active cores at 320 MHz; CPU wall/peak, per-core wait, workload/cap, held voices, kills/sheds/late. Hold and rearticulate 1, 2, 3, 4 notes with 1–4 tracks; test attack and release. Do not infer CPU gain from host timings. Firmware branch preview CI 48660862246 is baseline.
2. Test exact cache in host render/state equivalence then hardware; compare same governor settings and measure matched actual admitted voice counts. Include modulation, preset switching, patch import, voice split, CC and pitchbend.
3. Prototype shared filter opt-in with one simple ANALOG patch and one ATMOS patch. Measure filter CPU savings before generalizing; check clipping/headroom, per-note ADSR, release, filter sweep, mixed modes and dual-core split. Compare fixed-note pitch, spectral character and loudness. Do not advertise sound-identical.
4. Only then try half-rate isolated oscillator path. A/B bright/dark notes across keyboard, duration, aliasing, interpolation quality, CC and CPU. Keep FULL fallback.
5. Add persistent render setting/UI only after evidence and agreement on semantics. Branch-specific CI/preview packaging must be added before flashing experimental changes (existing workflow restricted to performance-v2). Existing CI gates and engineering reserves stay enforced. No main merge, Pages deployment or scheduled polling.
