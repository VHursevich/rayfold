"""Render a continuous camera orbit and a set of registered comparison frames."""

import subprocess
from argparse import ArgumentParser
from math import cos, pi, sin
from pathlib import Path
from tempfile import TemporaryDirectory

from knot import mesh
from to_png import encode

FPS = 24
DURATION = 16
# Captions occupy a separate strip below the native 2:1 raster.
CAPTIONS = [
    ("Bronze trefoil", "16 000 triangles"),
    ("Surface normals", "World axes in RGB"),
    ("Shadow edges", "Point to area light"),
    ("Reflections", "Mirror weight 0.18 to 0.86 and back"),
]


def smooth(t):
    x = max(0, min(1, t))
    return x * x * (3 - 2 * x)


def scene(t=0.0, *, point=False):
    """Four stations on the same closed orbit, with no camera cuts."""
    yaw = 2 * pi * t / DURATION - 0.49
    x, z = 10.6 * sin(yaw), 10.6 * cos(yaw)
    height = 5.1 - 1.6 * cos(2 * pi * t / DURATION)
    width = 4.1
    if 7.5 <= t <= 8:
        width *= 1 - smooth((t - 7.5) * 2)
    if 8 < t < 12:
        width *= smooth((t - 8) / 4)
    if point:
        width = 0
    metal = 0.18
    if 12 < t < 16:
        metal += 0.68 * sin(pi * (t - 12) / 4) ** 2
    # Position lights in the world. The key follows a slower swinging arc.
    key = -3 + 2.7 * sin(2 * pi * t / DURATION)
    return f"""camera {x} {height} {z} 0 2.92 0 72 0
paint bronze 0.62 0.23 0.064 {metal}
paint stone 0.75 0.68 0.62 0.04
floor stone stone 1
sky 0.4 0.54 0.77 0.97 0.90 0.83 0.17
lamp {key} 8 5 1.08 0.91 0.72 {width}
lamp 4 5 -4 0.25 0.39 0.68 {width * 0.85}
mesh bronze knot.obj
"""


def raster(
    root,
    width,
    workers,
    samples,
    t=0.0,
    *,
    layer="beauty",
    left=0,
    point=False,
    depth=3,
):
    source = root / "frame.rf"
    source.write_text(scene(t, point=point), encoding="ascii")
    cmd = [
        "./rayfold",
        width,
        "--scene",
        source,
        "--jobs",
        workers,
        "--samples",
        samples,
        "--pass",
        layer,
        "--left",
        "normal",
        left,
        "--depth",
        depth,
    ]
    return subprocess.check_output(list(map(str, cmd)))


def comparisons(root, dest, workers, preview):
    for name, samples, settings in [
        ("studio", 48, {}),
        ("one", 1, {}),
        ("point", 16, {"point": True}),
        ("normal", 8, {"layer": "normal"}),
        ("distance", 8, {"layer": "distance"}),
        ("albedo", 8, {"layer": "albedo"}),
        ("local", 48, {"depth": 0}),
    ]:
        width = 360 if preview else 800
        frame = raster(
            root, width, workers, min(2, samples) if preview else samples, **settings
        )
        (dest / (name + ".png")).write_bytes(encode(frame))
        print(name, flush=True)


def filters(width):
    pad = width * 9 // 16
    height = width // 2
    size = width // 40
    result = [f"pad=iw:{pad}:0:0:color=0x171816"]
    for i, (title, detail) in enumerate(CAPTIONS):
        enabled = f"gte(t,{4 * i})*lt(t,{4 * i + 4})"
        for text, position, fontsize, color in [
            (title, str(size), size, "white"),
            (detail, f"w-tw-{size}", int(size * 0.82), "0xe8c39c"),
        ]:
            result.append(
                f"drawtext=font='DejaVu Sans':text='{text}':x={position}:"
                f"y={height}+({pad - height}-th)/2:fontsize={fontsize}:fontcolor={color}:enable='{enabled}'"
            )
    return ",".join(result)


def movie(root, dest, workers, preview):
    width = 480 if preview else 960
    rate = 4 if preview else FPS
    cmd = [
        "ffmpeg",
        "-v",
        "error",
        "-nostdin",
        "-y",
        "-f",
        "image2pipe",
        "-framerate",
        str(rate),
        "-c:v",
        "ppm",
        "-i",
        "pipe:0",
        "-vf",
        filters(width),
        "-an",
        "-c:v",
        "libx264",
        "-pix_fmt",
        "yuv420p",
        "-threads",
        "2",
        "-preset",
        "medium",
        "-crf",
        "20",
        "-movflags",
        "+faststart",
        "-map_metadata",
        "-1",
        str(root / "study.mp4"),
    ]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for i in range(rate * DURATION):
            t = i / rate
            # A native split pass wipes in and out, preserving the same
            # rays, camera and geometry even at intermediate positions.
            reveal = min(smooth(t - 4), smooth(8 - t))
            samples = 2 if preview else 6 if reveal == 1 else 16
            frame = raster(root, width, workers, samples, t, left=round(width * reveal))
            encoder.stdin.write(frame)
            if i % rate == 0:
                print(f"second {int(t) + 1}/{DURATION}", flush=True)
        encoder.stdin.close()
        if encoder.wait():
            raise RuntimeError("video encoding failed")
    (dest / "study.mp4").write_bytes((root / "study.mp4").read_bytes())


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=Path("build"))
    parser.add_argument("--jobs", type=int, default=2)
    parser.add_argument(
        "--preview", action="store_true", help="quick low-resolution timing check"
    )
    parser.add_argument("--only", choices=["stills", "movie"])
    args = parser.parse_args()
    args.out.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory() as folder:
        root = Path(folder)
        (root / "knot.obj").write_text(
            "\n".join(mesh(200, 40)) + "\n", encoding="ascii"
        )
        if args.only != "movie":
            comparisons(root, args.out, args.jobs, args.preview)
        if args.only != "stills":
            movie(root, args.out, args.jobs, args.preview)


if __name__ == "__main__":
    main()
