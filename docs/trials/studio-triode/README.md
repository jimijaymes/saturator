# Generic studio triode — trial, 2026-12-26

This is a new physical-circuit prototype for the existing Triode Tube
selection only, shared byte-for-byte by Saturator and Ultimate. Main
production is unchanged. Pentode, discrete Class A/AB, op amp, tape and
transformer selections are untouched. It is not a model of specific
LA-2A, REDD or Fairchild hardware.

The previous stage was a biased tanh. Reuse UHG 0.4.94's nominal 12AX7
Koren current equation and high-precision (0.4.93) power/softplus lookups.
The circuit uses assumed 250 V B+, 100k plate resistor, 1.5k/22uF cathode
network, 68k source/stopper, provisional positive-grid conduction model
(.5 V junction knee, 1k dynamic resistance), 0.47uF output coupling and 1M
load. Backward Euler eliminates the cathode and loaded plate companion
equations; one bracketed current Newton solve advances the physical state
and includes grid current in cathode KCL. A fixed nominal 10:1 input
divider is calibrated at +4dBu / -18dBFS peak sine, with 30 V grid-source
bound under extreme drive. Output inversion and small-signal line
calibration preserve legacy polarity and level (not automatic makeup).
Bias varies grid DC by ±0.35 V. Saturator Broken uses physical rail
reduction and retains the existing creative external starvation blend.
Existing surrounding input/high-frequency filters, output trim, stage
order and oversampling selection remain. Ultimate retains its existing
constant supply with no added Broken feature.

## Measurements
- 108 isolated cases, internal 48/192/384 kHz, three input levels, two
  supplies, three biases, sine/filtered noise, overload and recovery.
  Match analytical pow/exp/log and 80-step safeguarded bisection.
  Worst RMS null -130.78 dB relative, max exact current equation residual
  1.001e-12 A, max cathode KCL residual 3.78e-15 A, max plate KCL
  residual 6.95e-19 A, max plate/cathode delta 0.091 microvolt.
  Zero current-solver exhaustions; no nonfinite output. Nominal idle
  plate 170.10 V, cathode 1.1985 V, plate current 0.7990 mA.
- 1 kHz spectrum at 192 kHz, 0.01–8 normalized driven peak. At .01,
  gain shift -0.001 dB from legacy biased tanh. The candidate has lower
  low-level THD, more THD at high drive, a different H2/H3 balance,
  increasing cathode voltage and real positive-grid current above the
  conduction region. This is NOT a tone-equivalent optimization and
  not proof of hardware accuracy. See the spectrum CSV.
- Isolated CPU time on Linux: old tanh 5.8–9.8 ns per internal sample,
  new loaded stage 150–266 ns, depending on rate and drive. At 4x
  stereo this is roughly 1.2–2.1 microseconds per host frame of stage
  cost, before other plugin processing, not a DAW measurement.
- A GCC C++17 syntax-only compile of each modified PluginProcessor.cpp
  against local JUCE headers passed. Standalone circuit tests passed.
  Full JUCE linking/host render, complete stage-order and automation
  tests, swept frequency/phase response, aliasing, Windows, and
  comparison with measured tube circuits still needed before release.

To reproduce from repository root:
```sh
D=$(mktemp -d)
g++ -O3 -std=c++17 -DSTUDIO_TRIODE_AUDIT -ISource docs/trials/studio-triode/triode_test.cpp -o "$D/test"
"$D/test"
g++ -O3 -std=c++17 -DNDEBUG -ISource docs/trials/studio-triode/triode_cpu.cpp -o "$D/cpu"
"$D/cpu"
```

Do not promote until listening/integration validation and user approval.

## Approved promotion — 0.4.0, 2026-12-26

User approved the trial's implementation. The DSP changes are promoted unchanged to main, preserving previous VST3 identities via a new version, bundle ID and plugin code. Circuit/reference tests and JUCE-header syntax checks passed in the trial; full linked Windows build, host and listening validation remain pending. Nominal engineering assumptions and added processing cost remain as documented.
