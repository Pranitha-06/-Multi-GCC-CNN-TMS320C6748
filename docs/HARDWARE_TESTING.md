# TMS320C6748 hardware-testing notes

**Current status:** The project team reports that its Multi-GCC CNN implementation has run successfully on the physical TMS320C6748 DSP board using CCS. The repository does **not** yet contain the actual Console log or measurements from that run.

To make the hardware result verifiable, collect and commit the following **real** evidence from your test:

1. Board/kit model and Code Composer Studio version.
2. Which files were compiled (e.g. `main_ccs_end_to_end.c`, `cnn_inference.c`, `cnn_weights.h`, `dsp_signal_fixture.h`).
3. Screenshot or text copy of the CCS Console showing the observed predicted delay and feature-parity outcome.
4. True injected delay and SNR / fixture description.
5. Optional: device execution cycles, runtime, compiler options and memory report, if actually measured.

Save logs/screenshots under `results/hardware/` and update this page with the measured values. Do not use the desktop **expected** output as if it were a board measurement. Avoid including private paths or identifiers in screenshots.

### Test programs

- **Test A:** `verify_cnn_main.c` with `cnn_inference.c` checks forward-pass scores against a saved Python reference.
- **Test B:** `main_ccs_end_to_end.c` with `cnn_inference.c` runs the six-GCC feature extraction on a fixed synthetic-signal fixture and predicts a delay.

Compile **only one** file containing `main()` at a time.

These tests demonstrate functional inference with simulated signals. They do not establish real-time acoustic capture, deployment latency, or superiority over conventional GCC baselines.
