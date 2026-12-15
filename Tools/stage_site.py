"""Refresh the compact browser release after running Tools/web.py."""
import json
from pathlib import Path
import re
import shutil
import sys

root = Path(__file__).resolve().parent.parent
src, dst = root / "Preview", root / "dist"
index = (src / "index.html").read_text(encoding="utf-8")
assets = json.loads(re.search(r"const srcs=(.+);", index)[1])
files = ["index.html", "game.wasm", "sounds.bin", "Fluent-MIT.txt", "Fredoka-OFL.txt", *assets]
assert len(set(assets)) == 55
assert (src / "sounds.bin").read_bytes() == (root / "Content/Trail/sounds.bin").read_bytes()
dst.mkdir(exist_ok=True)
for name in files:
    assert Path(name).name == name and (src / name).is_file()
    if "--check" not in sys.argv:
        shutil.copyfile(src / name, dst / name)
    assert (src / name).read_bytes() == (dst / name).read_bytes(), name
unexpected = {p.name for p in dst.iterdir()} - set(files)
if unexpected:
    sys.exit(f"Review unexpected files before publishing: {sorted(unexpected)}")
print(f"Checked {len(files)} game files in dist.")
