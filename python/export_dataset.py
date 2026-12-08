"""Regenerate the deterministic synthetic Multi-GCC dataset as compressed NumPy arrays.

Run from repository root:
    python python/export_dataset.py --out data/multigcc_dataset.npz

The original CNN training script generates the same splits in RAM. This export
avoids needing to commit the large generated dataset to GitHub.
"""
import argparse
from pathlib import Path
import numpy as np
from train_export import dataset


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--train', type=int, default=12000)
    ap.add_argument('--val', type=int, default=2000)
    ap.add_argument('--test', type=int, default=2000)
    ap.add_argument('--out', default='data/multigcc_dataset.npz')
    args = ap.parse_args()
    destination = Path(args.out)
    destination.parent.mkdir(parents=True, exist_ok=True)

    x_train, y_train = dataset(args.train, 100)
    x_val, y_val = dataset(args.val, 200)
    x_test, y_test = dataset(args.test, 300)
    np.savez_compressed(
        destination,
        X_train=x_train.numpy(), y_train=y_train.numpy(),
        X_val=x_val.numpy(), y_val=y_val.numpy(),
        X_test=x_test.numpy(), y_test=y_test.numpy(),
    )
    print('Dataset saved:', destination)
    print('Train/validation/test sizes:', len(y_train), len(y_val), len(y_test))
    print('X_train shape:', x_train.shape, 'example label:', int(y_train[0]))
    print('Actual delay for that label:', int(y_train[0]) - 23, 'samples')


if __name__ == '__main__':
    main()
