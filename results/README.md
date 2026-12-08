# Results

- `baseline_comparison.json` reports the CNN vs six GCC-only methods on the identical synthetic test set.
- The team reports that the project runs successfully on the TMS320C6748 using Code Composer Studio. Actual CCS board logs/screenshots have **not yet** been included.
- Add real board evidence to `results/hardware/` when available; do not copy expected desktop outputs as measured board results.

The saved CNN achieves **78.95% exact-delay accuracy** and **2.956 samples MAE** on 2,000 synthetic test examples. Parameterized PHAT was slightly better in that test, so the repository does not claim CNN superiority.
