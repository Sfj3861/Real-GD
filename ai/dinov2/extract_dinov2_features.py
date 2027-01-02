#!/usr/bin/env python3
"""Extract text-free DINOv2 ViT-S/14 visual features from image files."""
from __future__ import annotations
import argparse, csv, json
from pathlib import Path
import numpy as np
import torch
import torch.nn.functional as F
from PIL import Image

EXTS = {".png", ".jpg", ".jpeg", ".webp", ".bmp"}

def args_parse():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--input", type=Path, required=True)
    p.add_argument("--output", type=Path, default=Path("artifacts/dinov2-vits14"))
    p.add_argument("--image-size", type=int, default=518)
    p.add_argument("--batch-size", type=int, default=2)
    p.add_argument("--device", choices=("auto", "cpu", "cuda"), default="auto")
    return p.parse_args()

def load_rgb(path, size):
    with Image.open(path) as im:
        im = im.convert("RGB").resize((size, size), Image.Resampling.BICUBIC)
        arr = np.asarray(im, dtype=np.float32) / 255.0
    x = torch.from_numpy(arr).permute(2, 0, 1)
    mean = torch.tensor((0.485, 0.456, 0.406))[:, None, None]
    std = torch.tensor((0.229, 0.224, 0.225))[:, None, None]
    return (x - mean) / std

def main():
    a = args_parse()
    if a.image_size <= 0 or a.image_size % 14:
        raise SystemExit("--image-size must be a positive multiple of 14")
    if a.batch_size <= 0 or not a.input.is_dir():
        raise SystemExit("Invalid batch size or input directory")
    paths = sorted(p for p in a.input.rglob("*") if p.is_file() and p.suffix.lower() in EXTS)
    if not paths:
        raise SystemExit("No supported images found")
    if a.device == "auto":
        device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    else:
        if a.device == "cuda" and not torch.cuda.is_available():
            raise SystemExit("CUDA requested but unavailable")
        device = torch.device(a.device)

    print(f"Loading official DINOv2 ViT-S/14 on {device}")
    model = torch.hub.load("facebookresearch/dinov2", "dinov2_vits14", pretrained=True)
    model.eval().to(device)

    cls_all, mean_all, std_all, grid_all, valid, failures = [], [], [], [], [], []
    for start in range(0, len(paths), a.batch_size):
        batch_paths, tensors = [], []
        for path in paths[start:start + a.batch_size]:
            try:
                tensors.append(load_rgb(path, a.image_size))
                batch_paths.append(path)
            except Exception as exc:
                failures.append({"path": str(path), "error": str(exc)})
        if not tensors:
            continue
        batch = torch.stack(tensors).to(device)
        with torch.inference_mode():
            out = model.forward_features(batch)
            cls = out["x_norm_clstoken"]
            patches = out["x_norm_patchtokens"]
            n, tokens, channels = patches.shape
            side = a.image_size // 14
            if tokens != side * side:
                raise RuntimeError(f"Unexpected patch count: {tokens}")
            grid = patches.transpose(1, 2).reshape(n, channels, side, side)
            grid8 = F.adaptive_avg_pool2d(grid, (8, 8))
            pmean = patches.mean(dim=1)
            pstd = patches.std(dim=1, unbiased=False)
        cls_all.extend(cls.cpu().numpy().astype(np.float32))
        mean_all.extend(pmean.cpu().numpy().astype(np.float32))
        std_all.extend(pstd.cpu().numpy().astype(np.float32))
        grid_all.extend(grid8.permute(0, 2, 3, 1).cpu().numpy().astype(np.float32))
        valid.extend(str(p) for p in batch_paths)
        print(f"Extracted {len(valid)}/{len(paths)}")

    if not valid:
        raise SystemExit("No images could be processed")
    a.output.mkdir(parents=True, exist_ok=True)
    np.savez_compressed(a.output / "dinov2_features.npz",
        paths=np.asarray(valid), cls=np.stack(cls_all),
        patch_mean=np.stack(mean_all), patch_std=np.stack(std_all),
        patch_grid_8x8=np.stack(grid_all))
    metadata = {
        "model": "facebookresearch/dinov2:dinov2_vits14",
        "architecture": "ViT-S/14", "embedding_dimension": 384,
        "input_size": [a.image_size, a.image_size], "patch_size": 14,
        "spatial_grid": [8, 8], "processed_images": len(valid),
        "failed_images": failures, "text_metadata_used": False,
        "fine_tuned_on_geometry_dash": False,
        "outputs": {
            "cls": "[N,384] global image representation",
            "patch_mean": "[N,384] mean patch representation",
            "patch_std": "[N,384] patch variation",
            "patch_grid_8x8": "[N,8,8,384] spatial features"
        }
    }
    (a.output / "metadata.json").write_text(json.dumps(metadata, indent=2), encoding="utf-8")
    with (a.output / "images.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.writer(f); w.writerow(("index", "image_path")); w.writerows(enumerate(valid))
    print(f"Saved {len(valid)} image embeddings to {a.output}")

if __name__ == "__main__":
    main()
