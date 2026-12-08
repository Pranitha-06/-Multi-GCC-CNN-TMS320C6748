# Dataset information

The training examples are **synthetically generated**, not downloaded from a third-party dataset.

For the saved model, the script used 12,000 train, 2,000 validation and 2,000 test examples. Each example is a `6 × 47` matrix of normalized generalized cross-correlation values, plus one label from `0` through `46` (delay in samples = label - 23).

Generate the identical deterministic dataset splits using the original `python/train_export.py` and fixed seeds:

```bash
python python/export_dataset.py --out data/multigcc_dataset.npz
```

The full `.npz` dataset is **not committed** to GitHub: it is reproducible and comparatively large. The `.gitignore` intentionally excludes it.

The generator creates 64-sample broadband synthetic signals, applies known delays, independent noise and sometimes a single simulated echo, then computes four-frame averaged spectral estimates and six GCC features. Raw signals and per-sample SNR/echo metadata are not saved in the `.npz` file.
