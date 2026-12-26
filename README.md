# Saturator 0.4

Modular transformer, tape and circuit saturation VST3 built using JUCE 8. Includes stage reordering, oversampling, filters, gain compensation, and metering. Hardware-inspired behavioural models, not calibrated hardware clones.

## 0.4 — modelling update

The approved generic loaded 12AX7 triode prototype replaces the former biased tanh in Triode Tube selection only. Reuses the UHG high-precision current law, solves plate/cathode and grid conduction, and retains the previous line-level calibration. All 108 circuit-level reference cases passed; this changes harmonics and CPU, and is not a measured hardware model. See [measurements](docs/trials/studio-triode/README.md). Previous VST3 identity retained for A/B comparison.
