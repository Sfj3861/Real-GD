#!/usr/bin/env python3
"""Build a multi-axis visual concept profile from RealDash DINOv2 features and source images."""
from __future__ import annotations
import argparse, csv, json
from pathlib import Path
import numpy as np
from PIL import Image

EXTS = {".png", ".jpg", ".jpeg", ".webp", ".bmp"}

def entropy(values, bins=16):
    hist, _ = np.histogram(values, bins=bins, range=(0, 1))
    p = hist.astype(np.float64)
    p = p[p > 0] / max(1, hist.sum())
    return float(-(p * np.log2(p)).sum() / np.log2(bins))

def image_axes(path: Path):
    im = Image.open(path).convert("RGB").resize((256, 256), Image.Resampling.BICUBIC)
    rgb = np.asarray(im, dtype=np.float32) / 255.0
    # HSV-like saturation and perceptual luminance, computed directly from pixels.
    mx, mn = rgb.max(axis=2), rgb.min(axis=2)
    sat = np.divide(mx - mn, mx, out=np.zeros_like(mx), where=mx > 1e-6)
    lum = 0.2126 * rgb[:,:,0] + 0.7152 * rgb[:,:,1] + 0.0722 * rgb[:,:,2]
    gx = np.diff(lum, axis=1, prepend=lum[:, :1])
    gy = np.diff(lum, axis=0, prepend=lum[:1, :])
    mag = np.sqrt(gx*gx + gy*gy)
    ang = np.mod(np.arctan2(gy, gx), np.pi)
    # Composition: where visual energy is distributed, not what objects are present.
    energy = mag + 0.15 * np.abs(lum - lum.mean())
    cells = energy.reshape(16, 16, 16, 16).mean(axis=(1,3))
    weights = cells / (cells.sum() + 1e-8)
    yy, xx = np.mgrid[0:16, 0:16]
    cx = float((weights * xx).sum() / 15)
    cy = float((weights * yy).sum() / 15)
    comp = {
        "composition_energy_entropy": entropy(cells / (cells.max() + 1e-8)),
        "composition_energy_center_x": cx,
        "composition_energy_center_y": cy,
        "composition_center_bias": float(np.hypot(cx-.5, cy-.5)),
        "composition_horizontal_balance": float(abs(weights[:,:8].sum()-weights[:,8:].sum())),
        "composition_vertical_balance": float(abs(weights[:8,:].sum()-weights[8:,:].sum())),
    }
    # Lighting: measured luminance, independently of DINO semantics.
    lighting = {
        "lighting_mean_luminance": float(lum.mean()),
        "lighting_luminance_std": float(lum.std()),
        "lighting_dark_fraction": float((lum < .20).mean()),
        "lighting_bright_fraction": float((lum > .80).mean()),
        "lighting_highlight_fraction": float((lum > .95).mean()),
        "lighting_saturation_mean": float(sat.mean()),
    }
    # Texture: fine-scale changes and local variation.
    local = np.abs(lum - (np.roll(lum,1,0)+np.roll(lum,-1,0)+np.roll(lum,1,1)+np.roll(lum,-1,1))/4)
    texture = {
        "texture_gradient_mean": float(mag.mean()),
        "texture_gradient_std": float(mag.std()),
        "texture_local_variation": float(local.mean()),
        "texture_high_frequency_fraction": float((mag > .12).mean()),
    }
    # Geometry: edge prevalence and directional regularity. These are proxies, not object detections.
    hist, _ = np.histogram(ang[mag > .025], bins=12, range=(0, np.pi), weights=mag[mag > .025])
    hist = hist / (hist.sum() + 1e-8)
    orient_entropy = float(-(hist[hist > 0] * np.log2(hist[hist > 0])).sum() / np.log2(12))
    geometry = {
        "geometry_edge_density": float((mag > .025).mean()),
        "geometry_orientation_entropy": orient_entropy,
        "geometry_dominant_orientation_strength": float(hist.max()),
        "geometry_horizontal_vertical_bias": float(abs(hist[0]+hist[6]-hist[3]-hist[9])),
    }
    return {**comp, **lighting, **texture, **geometry}

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--images", type=Path, required=True)
    ap.add_argument("--features", type=Path, required=True, help="dinov2_features.npz")
    ap.add_argument("--output", type=Path, default=Path("realdash_concept_analysis"))
    a = ap.parse_args()
    files = sorted(p for p in a.images.rglob("*") if p.is_file() and p.suffix.lower() in EXTS)
    data = np.load(a.features)
    n = len(data["cls"])
    if len(files) != n:
        raise SystemExit(f"Image count ({len(files)}) does not match embedding count ({n}). Keep the same sorted image set/order used for extraction.")
    rows = []
    for i, p in enumerate(files):
        axes = image_axes(p)
        patches = data["patch_grid_8x8"][i]
        # DINO spatial variation describes visual structure; not semantic labels.
        axes["environment_dino_patch_variation"] = float(np.linalg.norm(patches.std(axis=(0,1))))
        axes["environment_dino_global_norm"] = float(np.linalg.norm(data["cls"][i]))
        axes["environment_dino_spatial_change"] = float(np.linalg.norm(np.diff(patches, axis=0).mean(axis=0)) + np.linalg.norm(np.diff(patches, axis=1).mean(axis=0)))
        rows.append({"index": i, "image": p.name, **axes})
    a.output.mkdir(parents=True, exist_ok=True)
    keys = list(rows[0])
    with (a.output/"visual_axes.csv").open("w", newline="", encoding="utf-8") as f:
        w=csv.DictWriter(f, fieldnames=keys); w.writeheader(); w.writerows(rows)
    # Axis-wise standardized values; no automatic semantic naming or forced class labels.
    groups = {
        "composition": [k for k in keys if k.startswith("composition_")],
        "lighting": [k for k in keys if k.startswith("lighting_")],
        "texture": [k for k in keys if k.startswith("texture_")],
        "geometry": [k for k in keys if k.startswith("geometry_")],
        "environment": [k for k in keys if k.startswith("environment_")],
    }
    matrix = np.array([[float(r[k]) for k in keys[2:]] for r in rows], dtype=np.float32)
    summary = {
        "images": n,
        "axes": groups,
        "method": "pixel-derived composition/lighting/texture/geometry descriptors plus DINOv2 spatial/global descriptors for environment",
        "caution": "These are measurable visual descriptors and similarity signals, not validated semantic labels such as infernal or futuristic. Human review is required to name concepts.",
        "per_feature_mean": {k: float(np.mean([r[k] for r in rows])) for k in keys[2:]},
        "per_feature_std": {k: float(np.std([r[k] for r in rows])) for k in keys[2:]},
    }
    (a.output/"analysis_summary.json").write_text(json.dumps(summary, indent=2), encoding="utf-8")
    print(f"Analysed {n} images. Wrote {a.output/'visual_axes.csv'} and analysis_summary.json")

if __name__ == "__main__":
    main()
