# Multi-GCC CNN Time Delay Estimation on TMS320C6748

This project estimates the time delay between two noisy signals using six generalized cross-correlation (GCC) methods and a small CNN. The model is trained in Python and runs in C on the **TI TMS320C6748 DSP** using Code Composer Studio (CCS). We tested the implementation on the DSP board.

## How it works

Two simulated signals → six GCC correlation curves → CNN → estimated delay.

The CNN takes a **6 × 47** feature matrix and predicts a delay between **−23 and +23 samples**. Training is done offline in Python; the learned parameters are exported to `ccs/cnn_weights.h` for inference on the DSP.

## Dataset and results

We generated **16,000 synthetic examples**: 12,000 for training, 2,000 for validation, and 2,000 for testing. No microphone or external dataset was required.

- **Test accuracy:** 78.95% (exact delay)
- **Test MAE:** 2.956 samples

These are synthetic test-set results. The CNN did not outperform the best individual GCC baseline in this run; see `results/baseline_comparison.json`.

## Run

Install the Python dependencies and train:

```bash
pip install -r requirements.txt
python python/train_export.py --train 12000 --val 2000 --test 2000 --epochs 25 --out output
```

For CCS, use `ccs/main_ccs_end_to_end.c`, `ccs/cnn_inference.c`, `ccs/cnn_weights.h`, and `ccs/dsp_signal_fixture.h` in a TMS320C6748 project. Build with only one `main()` file. A separate inference check is available in `ccs/verify_cnn_main.c`.

## Reference

Based on ideas from [*Research on the Influence of Multi-GCC Function Feature Fusion on the Accuracy of Time Delay Estimation* (ICICSP 2023)](https://ieeexplore.ieee.org/document/10390626). This is a lightweight embedded adaptation, not an exact reproduction of the paper.
