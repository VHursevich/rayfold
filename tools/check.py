"""Exercise the same executable as the example commands."""

import subprocess
import zlib
from pathlib import Path
from tempfile import TemporaryDirectory

from knot import mesh
from to_png import encode


def frame(*args, error=None):
    run = subprocess.run(["./rayfold", "48", *args], check=False, capture_output=True)
    if error:
        assert run.returncode == 2 and error in run.stderr.decode(), run
        assert run.stdout == b""
        return
    run.check_returncode()
    header = b"P6\n48 24\n255\n"
    assert run.stdout.startswith(header)
    assert len(run.stdout) == len(header) + 48 * 24 * 3
    return run.stdout


def scene_tests(root):
    scene = root / "f.rf"
    obj = root / "square.obj"
    obj.write_text("v -2 0 0\nv 2 0 0\nv 2 3 0\nv -2 3 0\nf -4/1 -3/2 -2/3 -1/4")
    scene.write_text("paint red 1 0 0 0 # reused\nmesh red square.obj")
    red = frame("--scene", scene, "--pass", "albedo")
    assert b"\xff\0\0" in red
    obj.write_text("v 1 2 3\nf 1 2 3")
    frame("--scene", scene, error="square.obj:2:")
    obj.write_text("v 1 2 3\nf 1 1 1")
    frame("--scene", scene, error="degenerate")
    for line in [
        "camera 0 0 0 0 0 0 90 0",
        "paint red .7 .8 .9 .2",
        "lamp 0 0 0 1 1 1 -2",
        "sphere blue 0 1 0 1",
        "sphere red 0 1 0 1 extra",
        "sphere red 0 1 0 0",
        "floor red red nan",
    ]:
        scene.write_text("paint red 1 0 0 0\n" + line)
        frame("--scene", scene, error="f.rf:2:")
    scene.write_text(Path("scenes/bronze.rf").read_text())
    (root / "knot.obj").write_text("\n".join(mesh(24, 6)))
    frame("--scene", scene)


if __name__ == "__main__":
    with TemporaryDirectory() as d:
        scene_tests(Path(d))
    frame("--samples", "0", error="integer")
    frame("--depth", error="missing value")
    frame("--pass", "gloss", error="unknown pass")
    classic = frame()
    assert classic == frame("--jobs", "4")
    assert classic != frame("--depth", "0")
    normal = frame("--pass", "normal").split(b"\n", 3)[3]
    split = frame("--left", "normal", "17").split(b"\n", 3)[3]
    beauty = classic.split(b"\n", 3)[3]
    for i in range(0, len(split), 48 * 3):
        assert split[i : i + 144] == normal[i : i + 51] + beauty[i + 51 : i + 144]
    frame("--left", "normal", "49", error="integer")
    passes = {
        frame("--scene", "scenes/stack.rf", "--pass", name)
        for name in ("beauty", "normal", "distance", "albedo")
    }
    assert len(passes) == 4
    png = encode(classic)
    data = zlib.decompress(png[41:-16])
    assert (
        b"".join(data[i + 1 : i + 145] for i in range(0, len(data), 145))
        == classic.split(b"\n", 3)[3]
    )
    print("Scene, OBJ, render pass, scheduling and PNG checks passed")
