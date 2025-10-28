"""Check the gallery, baked captions' chapter boundaries and the film container."""

import json
import struct
import subprocess
import zlib
from html.parser import HTMLParser
from pathlib import Path


class Markup(HTMLParser):
    def __init__(self):
        super().__init__()
        self.options = []
        self.chapters = []
        self.sources = []

    def handle_starttag(self, tag, attrs):
        values = dict(attrs)
        if tag == "option":
            self.options.append(values["value"])
        if tag == "button":
            self.chapters.append(int(values["data-time"]))
        if "src" in values:
            self.sources.append(values["src"])


def check_png(path):
    data = path.read_bytes()
    assert data.startswith(b"\x89PNG\r\n\x1a\n")
    assert struct.unpack_from(">IIBB", data, 16) == (800, 400, 8, 2)
    # The included encoder emits one IDAT section with unfiltered rows.
    assert data[37:41] == b"IDAT"
    decoded = zlib.decompress(data[41:-16])
    assert len(decoded) == 400 * (800 * 3 + 1)
    return zlib.crc32(decoded)


def check():
    root = Path("docs")
    page = Markup()
    page.feed((root / "index.html").read_text(encoding="utf-8"))
    assert page.chapters == [0, 4, 8, 12]
    for name in page.sources:
        assert (root / name).is_file()
    folder = root / "media"
    checks = {check_png(folder / (name + ".png")) for name in ["studio", *page.options]}
    assert len(checks) == 7
    film = folder / "study.mp4"
    raw = subprocess.check_output(
        ["ffprobe", "-v", "error", "-show_streams", "-of", "json", str(film)]
    )
    (stream,) = json.loads(raw)["streams"]
    assert stream["codec_type"] == "video" and stream["codec_name"] == "h264"
    assert (stream["width"], stream["height"]) == (960, 540)
    assert int(stream["nb_frames"]) == 384 and stream["avg_frame_rate"] == "24/1"
    assert float(stream["duration"]) == 16
    subprocess.run(
        ["ffmpeg", "-v", "error", "-xerror", "-i", str(film), "-f", "null", "-"],
        check=True,
    )
    print(
        "Seven distinct 800 × 400 frames, four chapters and a 384-frame silent H.264 stream"
    )


if __name__ == "__main__":
    check()
