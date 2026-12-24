#!/usr/bin/env python3
"""
Automated Visual Comparison Pipeline for Graintable Synthesizer UI (1400 x 520).
Generates:
  1. 50% opacity overlay image (overlay_50.png)
  2. Amplified pixel difference heatmap (diff_map.png)
  3. Global & regional similarity metrics (NCC, MAE, Pixel Similarity %, Structural Edge Score)
"""

import argparse
import math
import os
import subprocess
import sys
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageStat


def compute_metrics(ref: Image.Image, ren: Image.Image):
    w, h = ref.size
    ref_px = ref.load()
    ren_px = ren.load()

    sum_abs = 0.0
    sum_sq = 0.0
    sum_r1 = sum_g1 = sum_b1 = 0.0
    sum_r2 = sum_g2 = sum_b2 = 0.0
    n = w * h

    for y in range(h):
        for x in range(w):
            r1, g1, b1 = ref_px[x, y]
            r2, g2, b2 = ren_px[x, y]
            dr = abs(r1 - r2)
            dg = abs(g1 - g2)
            db = abs(b1 - b2)
            sum_abs += (dr + dg + db) / 3.0
            sum_sq += (dr * dr + dg * dg + db * db) / 3.0
            sum_r1 += r1; sum_g1 += g1; sum_b1 += b1
            sum_r2 += r2; sum_g2 += g2; sum_b2 += b2

    mae = sum_abs / n
    rmse = math.sqrt(sum_sq / n)
    psnr = 20.0 * math.log10(255.0 / max(rmse, 1e-6))
    pixel_sim = max(0.0, (1.0 - mae / 255.0) * 100.0)

    # Normalized Cross-Correlation on luminance
    mr1 = (0.299 * sum_r1 + 0.587 * sum_g1 + 0.114 * sum_b1) / n
    mr2 = (0.299 * sum_r2 + 0.587 * sum_g2 + 0.114 * sum_b2) / n
    cov = var1 = var2 = 0.0
    for y in range(h):
        for x in range(w):
            r1, g1, b1 = ref_px[x, y]
            r2, g2, b2 = ren_px[x, y]
            l1 = (0.299 * r1 + 0.587 * g1 + 0.114 * b1) - mr1
            l2 = (0.299 * r2 + 0.587 * g2 + 0.114 * b2) - mr2
            cov += l1 * l2
            var1 += l1 * l1
            var2 += l2 * l2
    ncc = cov / max(math.sqrt(var1 * var2), 1e-9)

    # Structural edge alignment using Sobel-like FIND_EDGES
    e1 = ref.convert("L").filter(ImageFilter.FIND_EDGES).load()
    e2 = ren.convert("L").filter(ImageFilter.FIND_EDGES).load()
    ediff = sum(abs(e1[x, y] - e2[x, y]) for y in range(1, h - 1) for x in range(1, w - 1)) / ((w - 2) * (h - 2))
    edge_sim = max(0.0, (1.0 - ediff / 255.0) * 100.0)

    return mae, rmse, psnr, pixel_sim, ncc, edge_sim


def build_diff_heatmap(ref: Image.Image, ren: Image.Image) -> Image.Image:
    w, h = ref.size
    ref_px = ref.load()
    ren_px = ren.load()
    out = Image.new("RGB", (w, h))
    out_px = out.load()

    for y in range(h):
        for x in range(w):
            r1, g1, b1 = ref_px[x, y]
            r2, g2, b2 = ren_px[x, y]
            d = int(min(255, ((abs(r1 - r2) + abs(g1 - g2) + abs(b1 - b2)) / 3.0) * 3.0))
            # Green (match) -> Amber -> Red (high difference)
            if d < 64:
                out_px[x, y] = (0, d * 2, 20)
            elif d < 160:
                t = (d - 64) / 96.0
                out_px[x, y] = (int(255 * t), 160, 0)
            else:
                out_px[x, y] = (255, max(0, 255 - d), 0)
    return out


def analyze_regions(ref: Image.Image, ren: Image.Image):
    regions = [
        ("Header",     (42,   6, 370, 132)),
        ("Play/Vel/MW",(42, 138, 370, 364)),
        ("MOD A",      (412,  6, 324, 146)),
        ("MOD B",      (736,  6, 356, 146)),
        ("FILTER ENV", (1092, 6, 244, 184)),
        ("OSC A",      (412,152, 464, 174)),
        ("OSC B",      (412,326, 464, 176)),
        ("SHAPER",     (924,152, 150, 184)),
        ("FILTER A",   (1092,190,244, 172)),
        ("FILTER B",   (924,336, 264, 166)),
        ("OUTPUT",     (1188,362,148, 140)),
    ]
    results = []
    for name, (x, y, w, h) in regions:
        c_ref = ref.crop((x, y, x + w, y + h))
        c_ren = ren.crop((x, y, x + w, y + h))
        diff = ImageChops.difference(c_ref, c_ren)
        mean_diff = sum(ImageStat.Stat(diff).mean) / 3.0
        sim = max(0.0, (1.0 - mean_diff / 255.0) * 100.0)
        results.append((name, mean_diff, sim))
    return sorted(results, key=lambda t: t[1], reverse=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--binary", default="./Builds/Linux/GraintablePluginTests")
    ap.add_argument("--ref", required=True)
    ap.add_argument("--rendered", required=True)
    ap.add_argument("--overlay", required=True)
    ap.add_argument("--diff", required=True)
    args = ap.parse_args()

    if args.binary and os.path.exists(args.binary):
        rc = subprocess.call([args.binary, "--render-ui", args.rendered])
        if rc != 0:
            print("Render command failed!", file=sys.stderr)
            sys.exit(rc)

    ren = Image.open(args.rendered).convert("RGB")
    ref = Image.open(args.ref).convert("RGB").resize(ren.size, Image.Resampling.BICUBIC)

    # 1. 50% Opacity Overlay
    overlay = Image.blend(ref, ren, 0.5)
    overlay.save(args.overlay)

    # 2. Difference Heatmap
    diff_img = build_diff_heatmap(ref, ren)
    diff_img.save(args.diff)

    # 3. Metrics & Regions
    mae, rmse, psnr, pixel_sim, ncc, edge_sim = compute_metrics(ref, ren)
    regions = analyze_regions(ref, ren)

    print(f"=== VISUAL COMPARISON REPORT ({ren.size[0]}x{ren.size[1]}) ===")
    print(f"Global MAE             : {mae:.2f} / 255")
    print(f"Global RMSE            : {rmse:.2f} / 255")
    print(f"PSNR                   : {psnr:.2f} dB")
    print(f"Pixel Similarity       : {pixel_sim:.2f}%")
    print(f"Luminance Correlation  : {ncc:.4f}")
    print(f"Structural Edge Match  : {edge_sim:.2f}%")
    print("\n--- Regions Ranked by Difference (Worst -> Best) ---")
    for name, mdiff, sim in regions:
        print(f"  {name:12s} : MAE={mdiff:5.2f}  Similarity={sim:6.2f}%")


if __name__ == "__main__":
    main()
