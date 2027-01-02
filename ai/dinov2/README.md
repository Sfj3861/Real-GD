# RealDash DINOv2 ViT-S/14 encoder

This adds an offline visual-feature extraction stage using the official pretrained
DINOv2 ViT-S/14 backbone. It processes decoded RGB pixels only: no captions,
OCR, EXIF descriptions, filename labels, or text prompts are used.

## Features saved

- Global CLS token: 384 dimensions per image.
- Mean patch-token feature: 384 dimensions.
- Patch-token standard deviation: 384 dimensions.
- Spatial patch map pooled to 8 x 8, with 384 channels.

At the default 518 x 518 input size, the transformer receives a 37 x 37 grid
of 14-pixel patches before spatial pooling.

## Important: what this is and is not

This is pretrained feature extraction, not fine-tuning on Geometry Dash.
DINOv2 was pretrained by Meta on a large image corpus without labels. Its
embeddings are reusable visual representations, but they do not automatically
mean concepts such as infernal, futuristic, or minimalist. A later concept
classifier must be validated on representative Geometry Dash examples.

The script deliberately does not use text-based supervision. It also does not
run inside the Android mod yet.

## Install and run

Python 3.10+ recommended.

    python -m venv .venv
    # Windows: .venv\\Scripts\\activate
    # Linux/macOS: source .venv/bin/activate
    python -m pip install -r ai/dinov2/requirements.txt

    python ai/dinov2/extract_dinov2_features.py \\
      --input ./dataset/images \\
      --output ./artifacts/dinov2-vits14 \\
      --image-size 518 --batch-size 2 --device auto

The first run downloads the official weights through PyTorch Hub and requires
internet access. CUDA is used automatically when available. CPU is supported
but slower; use batch size 1 on memory-limited systems. Image size must be a
positive multiple of 14. Supported formats: PNG, JPG/JPEG, WEBP, BMP.

## Outputs

- dinov2_features.npz: arrays and image paths.
- metadata.json: model, dimensions, processing count, limitations.
- images.csv: stable index-to-image mapping.

Example:

    import numpy as np
    data = np.load("artifacts/dinov2-vits14/dinov2_features.npz")
    global_features = data["cls"]              # [N, 384]
    spatial_features = data["patch_grid_8x8"]  # [N, 8, 8, 384]

## Android integration boundary

This is an offline research component, not a live Android inference runtime.
Bundling full PyTorch and DINOv2 into a Geode mod would be too heavy. A future
deployment step must export a compact graph (for example ONNX), select an
Android-compatible runtime, and benchmark latency and memory on the target
Adreno device before live frame analysis is enabled.

## Upstream model and terms

Official implementation: https://github.com/facebookresearch/dinov2
Model card: https://github.com/facebookresearch/dinov2/blob/main/MODEL_CARD.md

Check upstream code and model terms before redistributing checkpoints or
bundling weights in an application. This repository does not include weights;
PyTorch Hub downloads them on first execution.
