# Rayfold

A C++17 ray tracer. The silver sphere near the right edge reflects both the tiled floor and the other spheres. Zoom in on the reflection to see where the recursion limit starts to matter.

![Reference render at 960 by 480 pixels](scene.png)

## Render the scene

```sh
make
./rayfold 960 > scene.ppm
make test
```

Build with Make and C++17. The optional width is 32–3840 pixels. The binary PPM output opens in many image viewers. To reproduce the PNG above with ImageMagick, run `magick scene.ppm scene.png`.

## Follow a pixel

1. **Camera** · Four subpixel rays sample each pixel. The camera basis tilts down toward the floor.
2. **Intersection** · The closest positive sphere root competes with a plane hit. A small normal offset keeps reflected rays clear of their starting surface.
3. **Light** · A 5 × 5 grid of shadow rays samples a square emitter. Occlusion softens the penumbra. A glossy highlight follows the reflected view direction.
4. **Reflection** · Each bounce mixes local shading with the next ray, up to three bounces. The pixel average passes through a square-root transfer before quantization.

Try setting the third sphere’s gloss from `0.91` to `0.05` in [scene.hpp](scene.hpp) and rebuild. The reflected horizon almost disappears while the highlight stays visible.

This is a stylized renderer. It uses an ambient term and distance fog, with no indirect diffuse lighting. The regular sampling grid can leave bands in soft shadows.
