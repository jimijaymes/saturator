# Other guitar and studio plugin modelling audit — 2026-12-26
Current main sources reviewed, excluding the recently upgraded UHG and
TRIDENT. These are modelling priorities, not a performance ranking or
claim of any hardware match.

| Repository | Version | Current implementation and next work |
|---|---|---|
| saturator | 0.3 | Triode and pentode were biased tanh; transformers combine leaky flux and additive nonlinear branch, tape models knee and memory. Trial generic loaded triode first. Next: real pentode with screen current and common-emitter/discrete AB stages, transformer magnetising-current/load solve and saturation flux calibration. |
| ultimate | 0.1 | Channel-strip circuit code duplicates Saturator's waveshapers; same shared triode trial. Then reuse validated discrete/transformer/cell changes instead of building different nonlinear solvers. |
| compander | 0.1 | Partial-strength encode/decode slope and gain breakpoint mismatch found in broadband and DMM weighted bands. Inverse fixed in trial; actual dynamics and crossover analysis pending. |
| fet | 0.1 | Nominal detector and compressor curve multiply audio by ideal dB gain; no solved FET variable-resistance attenuator. Transformer and output amplifier are proxies; run at host rate. Next: actual JFET conductance plus RC gain-control loop, then oversampled nonlinear audio. |
| optofet | 0.3 | Classic optical release memory and frequency weighting are approximations; ideal dB gain cells and host-rate audio colour. Next: shared FET gain-cell/feedback and opto photocell model, then oversample audio colour and preserve gain-control timing. |
| optovalve | 1.5 | Classic T4 uses two dB release states, plus exposure; enhanced detector separate. Tube output proxy already 4x oversampled, input transformer host-rate. Next: physical photocell resistance vs illumination, actual sidechain topology and identified valve line-amplifier circuit; do not blindly substitute a guitar triode for the output topology. |
| guitar-polisher | 0.3 | API-like input/output are low-pass flux proxies and biased tanh blend at host rate. Next: reuse validated transformer + transistor line-stage with oversampling only for nonlinear colour. |
| guitaroverdrive | 0.2.5 | More mature feedback/junction solver and circuit-network primitives. Existing README describes remaining model-specific tone/feedback work; independently audit component topology before changing it. |
| chorus | 0.4 | Rate-limited BBD/clock, converter paths and stereo transport already developed, prior performance fixes bit-identical. Next: BBD compander, reconstruction filters and clock-dependent bandwidth/calibration, not indiscriminate solver replacement. |

Keep each experiment separate, compare before promotion, and prioritize
model improvements over CPU changes in the studio plugins.
