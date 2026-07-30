#!/usr/bin/env python3
"""Grid-slice PNG sprite sheets into Atlas JSON manifests.

For every "<sheet>.png" under the given root, writes a sibling "<sheet>.json"
mapping a generated name to its {x, y, w, h} cell rect, matching the manifest
shape engine/atlas.h expects (docs/TECHNICAL_MASTER_PLAN.md Stage 0.5):

    {"Player0_0_0": {"x": 0, "y": 0, "w": 16, "h": 16}, ...}

Names are positional ("<stem>_<row>_<col>"), not semantic — this is a bulk
import step, not curation. Rename entries (or generate a second, hand-authored
manifest) as content gets bound to specific meanings.

Sheets whose dimensions are not an exact multiple of the tile size are still
sliced (full rows/columns only); the leftover strip is reported, not silently
dropped, since it may hide real content (see assets/sprites/dawnlike/SOURCE.md
re: Characters/Reptile0.png and Reptile1.png).

Usage:
    python3 tools/assets/generate_atlas_manifests.py assets/sprites/dawnlike --tile-size 16
"""

import argparse
import json
import pathlib
import struct
import sys


def png_dimensions(path: pathlib.Path) -> tuple[int, int]:
    """Read width/height straight from the PNG IHDR chunk — no Pillow dependency."""
    with path.open("rb") as f:
        header = f.read(24)
    if header[:8] != b"\x89PNG\r\n\x1a\n" or header[12:16] != b"IHDR":
        raise ValueError(f"{path}: not a PNG or missing IHDR")
    width, height = struct.unpack(">II", header[16:24])
    return width, height


def build_manifest(width: int, height: int, tile: int, stem: str) -> tuple[dict, int, int]:
    cols, rows = width // tile, height // tile
    manifest = {}
    for row in range(rows):
        for col in range(cols):
            manifest[f"{stem}_{row}_{col}"] = {
                "x": col * tile,
                "y": row * tile,
                "w": tile,
                "h": tile,
            }
    return manifest, width - cols * tile, height - rows * tile


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("root", type=pathlib.Path, help="Directory to walk for *.png sheets")
    parser.add_argument("--tile-size", type=int, default=16, help="Grid cell size in px (default: 16)")
    args = parser.parse_args()

    sheets = sorted(args.root.rglob("*.png"))
    if not sheets:
        print(f"No .png files found under {args.root}", file=sys.stderr)
        return 1

    written, skipped_remainder = 0, []
    for png_path in sheets:
        width, height = png_dimensions(png_path)
        stem = png_path.stem
        manifest, leftover_x, leftover_y = build_manifest(width, height, args.tile_size, stem)
        if not manifest:
            print(f"SKIP  {png_path.relative_to(args.root)}: {width}x{height} smaller than one tile", file=sys.stderr)
            continue
        if leftover_x or leftover_y:
            skipped_remainder.append((png_path.relative_to(args.root), width, height, leftover_x, leftover_y))

        json_path = png_path.with_suffix(".json")
        json_path.write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n")
        written += 1

    print(f"Wrote {written} manifest(s) alongside their .png sheets under {args.root}")
    if skipped_remainder:
        print("\nSheets with a leftover partial row/column (sliced, remainder unindexed):")
        for rel, w, h, lx, ly in skipped_remainder:
            print(f"  {rel}: {w}x{h}, {lx}px unindexed on x / {ly}px unindexed on y")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
