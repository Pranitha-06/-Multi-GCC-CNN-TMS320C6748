"""Compare the saved CNN to peak-picking on each GCC channel, same test examples.

Run from repository root:
    python python/evaluate_baselines.py
"""
import argparse
import json
from pathlib import Path
import torch

from train_export import METHODS, SmallCNN, dataset


def metrics(pred, true):
    return {
        'accuracy': float((pred == true).float().mean()),
        'mae_samples': float((pred - true).abs().float().mean()),
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--model', default='model/cnn_model.pth')
    ap.add_argument('--test', type=int, default=2000)
    args = ap.parse_args()
    torch.set_num_threads(2)
    X, y = dataset(args.test, 300)
    model = SmallCNN()
    model.load_state_dict(torch.load(args.model, map_location='cpu', weights_only=True))
    model.eval()
    with torch.no_grad():
        predictions = model(X).argmax(dim=1)
    result = {'cnn': metrics(predictions, y), 'individual_gcc': {}}
    for index, method in enumerate(METHODS):
        result['individual_gcc'][method] = metrics(X[:, index, :].argmax(dim=1), y)
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
