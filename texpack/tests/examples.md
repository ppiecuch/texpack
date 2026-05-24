# texpack — usage examples

## Basic usage

Pack all images in a directory into one or more atlases:

```sh
texpack --source-dir=sprites/ --output=atlas
```

Pack from an explicit file list:

```sh
texpack --list=filelist.txt --output=atlas
```

Both produce `atlas_0.png` (and `atlas_1.png`, … if overflow) plus `atlas_0.cat` catalog files.

---

## Packing modes

### Default — single page, auto bin size

No `-W`/`-H` given. texpack finds the smallest bin that holds everything.

```sh
texpack -s sprites/ -o atlas
```

### Width-constrained single page

Only `-W` given: width is fixed, height grows to fit.

```sh
texpack -s sprites/ -o atlas -W 2048
```

### Height-constrained single page

Only `-H` given: height is fixed, width grows to fit.

```sh
texpack -s sprites/ -o atlas -H 1024
```

### Multi-page (both `-W` and `-H`)

Sprites that don't fit in the first atlas overflow to the next one.

```sh
texpack -s sprites/ -o atlas -W 1024 -H 1024
```

Produces `atlas_0.png`, `atlas_1.png`, … until all sprites are placed.

### Scale-to-fit (both `-W` and `-H` + `--scale-to-fit` / `-X`)

All sprites are scaled down uniformly so they fit in a single `W × H` atlas.

```sh
texpack -s sprites/ -o atlas -W 512 -H 512 --scale-to-fit
```

---

## Power-of-two dimensions

By default texpack rounds atlas dimensions to the next power of two (2, 4, 8, …, 4096).
Use `-n` / `--native-size` to keep exact (non-power-of-two) dimensions:

```sh
texpack -s sprites/ -o atlas -n
```

---

## Packing algorithms

```sh
# auto — tries all algorithms, picks smallest result (default)
texpack -s sprites/ -o atlas -A 0

# matrix (default explicit)
texpack -s sprites/ -o atlas -A 1

# binary partition (BSP)
texpack -s sprites/ -o atlas -A 2

# guillotine
texpack -s sprites/ -o atlas -A 3

# MaxRects
texpack -s sprites/ -o atlas -A 4
```

---

## Borders and padding

Add 1-pixel border around each sprite (prevents texture bleeding):

```sh
texpack -s sprites/ -o atlas -b 1
```

Mirror the border (copies edge pixels outward instead of leaving transparent):

```sh
texpack -s sprites/ -o atlas -b 2 --texture-border=mirror
```

Blur the border (smoother transitions, better for mipmapping):

```sh
texpack -s sprites/ -o atlas -b 2 --texture-border=blur
```

---

## Cropping

Remove transparent borders from sprites before packing:

```sh
texpack -s sprites/ -o atlas -c         # trim alpha borders
texpack -s sprites/ -o atlas -c 5       # trim with 5% threshold
texpack -s sprites/ -o atlas -C 10      # trim uniform-color borders at 10%
```

---

## Debug visualization

Draw a dotted border around each packed sprite (useful for checking placement):

```sh
texpack -s sprites/ -o atlas -D
texpack -s sprites/ -o atlas -D 0xFF0000FF   # custom RGBA color
```

---

## Output format

Default output is a tab-separated atlas header on stdout plus a `.cat` binary catalog.

Write the header to a file instead of stdout:

```sh
texpack -s sprites/ -o atlas -f atlas.txt
```

Use relative (UV) coordinates instead of pixel coordinates:

```sh
texpack -s sprites/ -o atlas -r
```

JSON output:

```sh
texpack -s sprites/ -o atlas --output-format=json -f atlas.json
```

XML output:

```sh
texpack -s sprites/ -o atlas --output-format=xml -f atlas.xml
```

CSV output:

```sh
texpack -s sprites/ -o atlas --output-format=csv -f atlas.csv
```

Custom template (e.g. Lua table):

```sh
texpack -s sprites/ -o atlas -f atlas.lua \
  --info-header='sprites = {\n' \
  --info-body='  {name="%2$s", x=%11$u, y=%12$u, w=%7$u, h=%8$u},\n' \
  --info-footer='}\n'
```

Legacy format string (see `--help` for field list):

```sh
texpack -s sprites/ -o atlas -F '%2$s %11$u %12$u %7$u %8$u'
```

Output `#define` constants for each sprite:

```sh
texpack -s sprites/ -o atlas -E
```

---

## Font atlases (AngelCode BMFont compatible)

```sh
texpack -l glyphs.lst -o font -B
```

Produces `font.fnt` (AngelCode format) alongside the atlas PNG.

Scale `.fnt` font definition files to match atlas coordinates:

```sh
texpack -l glyphs.lst -o font -S
```

---

## Rotations

Allow 90° rotation of sprites to improve packing density:

```sh
texpack -s sprites/ -o atlas -R
```

---

## Square atlases

Force the output atlas to be square:

```sh
texpack -s sprites/ -o atlas -e
```

---

## Photoshop halo fix

Remove the premultiplied-alpha "halo" produced by Photoshop exports:

```sh
texpack -s sprites/ -o atlas -p
```

---

## Texture generation tools

### Generate Perlin noise

```sh
texpack --tool gen-perlin -W 512 -H 512 noise.png
```

High-frequency ridged noise:

```sh
texpack --tool gen-perlin -W 256 -H 256 -f 6 -o 8 -a -s 42 ridged.png
```

Value noise (smoother):

```sh
texpack --tool gen-perlin -W 256 -H 256 -m value smooth.png
```

### Generate Voronoi cells

```sh
texpack --tool gen-voronoi -W 512 -H 512 -n 64 cells.png
```

Voronoi edges (outer mode, inverted):

```sh
texpack --tool gen-voronoi -W 256 -H 256 -n 32 -m outer -i edges.png
```

Dense cells with minimum spacing:

```sh
texpack --tool gen-voronoi -W 512 -H 512 -n 200 -d 0.03 dense.png
```

---

## Full example

Pack sprites with cropping, blurred border, rotations, and JSON output:

```sh
texpack \
  --source-dir=sprites/ \
  --output=atlas \
  -W 2048 \
  -c \
  -b 2 --texture-border=blur \
  -R \
  --output-format=json \
  -f atlas.json
```

Generate procedural textures, then pack everything:

```sh
texpack --tool gen-perlin -W 256 -H 256 sprites/background.png
texpack --tool gen-voronoi -W 128 -H 128 -n 16 sprites/pattern.png
texpack -s sprites/ -o game_atlas --output-format=json -f game.json
```
