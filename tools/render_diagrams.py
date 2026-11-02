#!/usr/bin/env python3
"""Render the Mermaid diagrams in docs/design.md to SVG images.

Each diagram's source sits in docs/design.md under a line
`<!-- diagram: NAME -->`, and is rendered to docs/diagrams/NAME.svg. The
design shows that image as a link to itself, so a click opens it full size
(kit rule 16). Run this after changing any diagram, and commit the images
with the change.

Needs Node: npx fetches mermaid-cli, and the headless Chrome it uses, on
first run.
Usage: python3 tools/render_diagrams.py
"""
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DESIGN = ROOT / "docs" / "design.md"
OUT = ROOT / "docs" / "diagrams"
MERMAID_CLI = "@mermaid-js/mermaid-cli@11"
BLOCK = re.compile(r"<!-- diagram: ([a-z0-9-]+) -->\s*```mermaid\n(.*?)```", re.S)


def main():
    diagrams = BLOCK.findall(DESIGN.read_text(encoding="utf-8"))
    if not diagrams:
        sys.exit(f"No '<!-- diagram: name -->' blocks found in {DESIGN}")
    OUT.mkdir(exist_ok=True)
    extra = []
    if os.environ.get("PUPPETEER_CONFIG"):   # only needed where Chrome is sandboxed
        extra = ["-p", os.environ["PUPPETEER_CONFIG"]]
    with tempfile.TemporaryDirectory() as tmp:
        for name, source in diagrams:
            src = Path(tmp) / f"{name}.mmd"
            src.write_text(source, encoding="utf-8")
            target = OUT / f"{name}.svg"
            subprocess.run(["npx", "--yes", MERMAID_CLI, "-q", "-b", "white",
                            "-i", str(src), "-o", str(target), *extra], check=True)
            print(f"rendered {target.relative_to(ROOT)}")
    for old in sorted({p.stem for p in OUT.glob("*.svg")} - {n for n, _ in diagrams}):
        print(f"note: docs/diagrams/{old}.svg has no diagram in the design any more")


if __name__ == "__main__":
    main()
