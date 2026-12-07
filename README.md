# Raster Grid Audit

Check whether georeferenced raster tiles share the same pixel lattice before mosaicking. For each tile, the tool reports the origin in reference pixel coordinates, the distance from a whole-pixel translation, and the basis-vector difference. Differing resolution, shear, rotation, or handedness changes the basis; a half-pixel shift changes the origin.

```sh
c++ -std=c++17 -O2 -Wall -Wextra -Wpedantic audit.cpp -o /tmp/raster-grid-audit
/tmp/raster-grid-audit 0.00001 examples/reference.wld examples/east.wld examples/east-shifted.wld
python3 test.py /tmp/raster-grid-audit
```

The synthetic demo adds two hypothetical 256-pixel-wide, 0.5-unit tiles to a reference grid. The first begins at column 256; the second begins at 256.5, so the demo exits 1.

## Input and math

Use a common, verified coordinate system. Inputs are six-line ASCII world files in the conventional order A, D, B, E, C, F: basis columns (A,D) and (B,E), then the center (C,F) of row 0, column 0. Image dimensions, CRS, image contents, and sidecar precedence are not read. The tool detects neither gaps nor overlaps; a shared grid alone does not guarantee a valid mosaic.

Errors are the maximum absolute component in reference pixel coordinates. The origin error is the distance to the nearest integer along either axis. The basis error is the largest component change across the two vectors, per pixel step; small changes may accumulate over large images. Aligning rotated tiles is supported if the reference uses the same rotated basis. Negative offsets are fine. Files with zero or nearly singular basis matrices are rejected. Choose a tolerance less than 0.5 pixels.

Exit status: 0 all tiles aligned; 1 at least one mismatch; 2 invalid inputs or I/O error (no partial report).
