# Rayfold

[Watch the 16-second camera study and compare passes](https://vhursevich.github.io/rayfold/) · [Download the silent film](docs/media/study.mp4)

![Faceted bronze trefoil casting overlapping shadows on stone](docs/trefoil.png)

This knot is one closed tube. [A Python generator](tools/knot.py) sweeps a ring of 40 vertices around a parametric curve. Rayfold splits the resulting 8,000 quads into triangles and renders them on the CPU. The warm and cool shadows come from two square lights in [bronze.rf](scenes/bronze.rf).

## Make a print

With a C++17 compiler, Make and Python 3 installed, run `make demo`. The output is `bronze.png` at 960 × 480 with 48 samples per pixel. The PNG encoder uses the Python standard library. The renderer itself only needs C++.

For a faster first frame, use the three spheres in [stack.rf](scenes/stack.rf).

```sh
make
./rayfold 640 --scene scenes/stack.rf --samples 8 --jobs 2 > stack.ppm
python3 tools/to_png.py stack.ppm stack.png
```

Omit `--scene` to render the built-in checkerboard. [Write a scene](docs/scene-format.md) or experiment with the knot after running `make demo`.

* Count the facets. Run `./rayfold 640 --scene scenes/bronze.rf --pass normal > normals.ppm`. Rebuild the mesh with `python3 tools/knot.py --sides 8 > scenes/knot.obj` and compare.
* Turn the last value of the first lamp from 4.1 to 0. Only its shadow should sharpen.
* Set the last camera field to 0.6. The front and rear loops fall out of focus at different distances. Increase `--samples` to reduce noise.

## What one ray costs

[The hierarchy](bvh.hpp) partitions object centers at the median of their widest axis and stops at four primitives per leaf. A ray visits the closer child first. Finding a surface can then rule out the farther box. Shadow rays can stop at the first blocker before the sampled light point. The infinite floor stays outside the tree.

[The shader](render.hpp) combines a diffuse term, glossy highlights and recursive mirror rays. Lights have fixed strength with distance. Colored fog and ambient fill are artistic choices. The model omits indirect diffuse illumination. Each pixel has its own sample stream so changing worker count leaves the frame intact on the same build.

`make test` compares the hierarchy to exhaustive intersections for 8,000 rays, including finite shadow segments. It also checks camera focus, malformed scenes, relative OBJ indices, output passes, PNG pixels and single versus multi-worker renders.

## Camera study

Build the renderer, then run `python3 tools/movie.py --preview` for a low-resolution motion check. Remove `--preview` to generate the full 16-second film at 960 × 540 and seven comparison stills. Use `--jobs 4` to change worker count or `--only stills` to skip video encoding. Output goes to `build/`.

[The script](tools/movie.py) moves the eye around a fixed three-dimensional mesh. Four seconds in, a changing split column reveals world-space normals. The square emitters then grow from points while the viewing angle changes. In the last four seconds the mirror weight rises and falls. Every frame is traced from geometry. FFmpeg adds the caption strip and writes a silent H.264 stream. Use a build with the drawtext filter and libx264 and install DejaVu Sans for matching typography.

To reproduce the web gallery locally, run `python3 tools/movie.py --out docs/media`, then open `docs/index.html`. The output replaces the seven stills and the film. The slider switches between independently traced frames at the same camera pose. It can compare a one-sample render to 48 samples, point emitters to area lights, or direct shading to recursive mirrors. The normal, distance and albedo views use the same [diagnostic passes](docs/scene-format.md) as the command line.

Run `python3 tools/check_study.py` with FFmpeg and ffprobe to inspect image dimensions, chapter positions and stream properties and decode the full film. The gallery requires no JavaScript dependencies or build step.
