# Scene file guide

Write one directive per line. Whitespace separates fields and `#` starts a comment. Names and paths are single tokens. The camera looks at a target in a right-handed world with Y up.

```
camera 0 2 6   0 1 0   55 0
paint clay 0.76 0.26 0.10 0.18
paint sand 0.90 0.84 0.72 0
sphere clay 0 1 0 1
floor sand sand 1
lamp -3 5 4   1 0.9 0.8   2
```

| Directive and fields | Meaning |
| --- | --- |
| `camera ex ey ez tx ty tz fov aperture` | Eye and focus target. Horizontal field of view in degrees between 0 and 175, then lens radius in scene units. Zero gives a pinhole. |
| `paint name r g b mirror` | Unique name, nonnegative linear RGB, fraction of light taken from a reflected ray in [0,1]. Declare each paint before use. |
| `sphere paint x y z radius` | Center and radius greater than 0.000001. |
| `floor paintA paintB size` | Plane at y = 0, alternating square tiles. Repeat a name for a solid finish. |
| `lamp x y z r g b side` | Center, intensity and side length of a horizontal square. Zero size gives a point. |
| `sky r g b r g b ambient` | Zenith, horizon and strength of ambient fill. |
| `mesh paint file.obj` | Read a local OBJ relative to the scene file. Load only scenes you trust. |

Use XYZ vertices and convex faces. A face can use positive vertex numbers starting at one or negative numbers relative to the current vertex list. The loader fans a polygon around its first vertex. Triangulate concave faces before exporting. Both sides are visible and shading uses separate face normals. Texture, grouping, normal and material records are ignored.

## Output

```
rayfold [width] [--scene file] [--samples N] [--depth N] [--jobs N]
        [--pass beauty|normal|distance|albedo] > frame.ppm
```

The P6 stream has 8-bit RGB pixels and half as many rows as columns, rounded down. Width defaults to 960 (32–3840). Samples default to 4 (1–1024), mirror depth to 3 (0–10), worker count to 1 (1–32).

Beauty and albedo use a square-root display transfer. Normal maps the visible world normal from [−1,1] to [0,1]. Distance outputs `1 / (1 + t / focus)` where `t` is the ray length to the hit. Misses are black outside the beauty pass. For geometric inspection set aperture to zero.

## Split a diagnostic pass

```sh
./rayfold 960 --scene scenes/stack.rf --left normal 480 > compare.ppm
```

`--left PASS N` applies another pass to the first N columns. The right side uses `--pass`, which defaults to beauty. Both halves share the same camera and pixel seeds. The executable renders each pixel once. The movement in [the camera study](../tools/movie.py) uses a changing split column.
