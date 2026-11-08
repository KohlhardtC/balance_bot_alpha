#!/usr/bin/env python3
"""Checks that the code hasn't grown past what Chris approved. Runs before
every commit (tools/hooks/pre-commit) and at each slice review.

1. Code matches the design. Every module in src/ and lib/logic/ must appear
   in a class diagram in docs/design.md, every public function in its header
   must be listed there, and everything it includes must be an arrow there.
2. Knobs are on the list. Every named constant, enum value, #if and -D build
   flag must be in docs/knobs.md, and everything in docs/knobs.md must still
   exist, so knobs can't be added, or left behind, unnoticed.

Plain Python 3.9+, no packages: it has to run wherever a commit is made,
including shells without network access, so a C++ parser such as libclang
or ctags isn't an option. It reads our own simple header style, not all C++.
Usage: python3 tools/check.py
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CODE_DIRS = [ROOT / "src", ROOT / "lib" / "logic", ROOT / "include"]
NOT_MODULES = {"main", "config", "secrets", "secrets.example"}  # wiring and settings

# Library headers, and the diagram class each belongs to. Using a library
# that isn't here fails the check: add it to the diagram and to this map.
LIBRARY_HEADERS = {
    "ESPAsyncWebServer.h": "ESPAsyncWebServer",
    "FastAccelStepper.h": "FastAccelStepper", "TMCStepper.h": "TMCStepper",
    "ArduinoOTA.h": "ArduinoCore", "ESPmDNS.h": "ArduinoCore",
    "WiFi.h": "ArduinoCore", "WiFiMulti.h": "ArduinoCore",
    "esp_timer.h": "esp_timer",
    "Fusion.h": "Fusion",
    "Adafruit_LSM6DSOX.h": "Adafruit_LSM6DS",
    "ArduinoJson.h": "ArduinoJson",
    "Adafruit_SSD1351.h": "Adafruit_SSD1351",
    "Adafruit_GFX.h": "Adafruit_SSD1351",
}
IGNORED_HEADERS = {"Arduino.h", "IPAddress.h", "config.h", "secrets.h", "unity.h",
                   "Wire.h", "RobotTypes.h", "FreeRTOS.h", "queue.h", "event_groups.h",
                   "WString.h", "esp_heap_caps.h", "IrisPolarTexture.h", "StatusIcons.h",
                   "math.h", "miniz.h", "EyeAssets.h"}

errors, notes = [], []


def source_files(dirs, suffixes=(".h", ".hpp", ".c", ".cpp")):
    """C++ files under dirs, skipping hidden files such as editor swap files."""
    return sorted(p for d in dirs for p in d.rglob("*")
                  if p.suffix in suffixes and not p.name.startswith("."))


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def strip_preprocessor(text):
    return re.sub(r"^\s*#\s*(?:if|ifdef|ifndef|else|elif|endif)\b[^\n]*", "", text, flags=re.M)


# ---- 1. The design's class diagrams -------------------------------------

def read_diagrams():
    """Returns {class: {"library": bool, "functions": set}} and a set of
    (from, to) dependency arrows, from every classDiagram in the design."""
    design = (ROOT / "docs" / "design.md").read_text(encoding="utf-8")
    classes, arrows = {}, set()
    for block in re.findall(r"```mermaid\n(classDiagram.*?)```", design, re.S):
        for name, body in re.findall(r"class (\w+) \{(.*?)\}", block, re.S):
            c = classes.setdefault(name, {"library": False, "functions": set()})
            c["library"] |= bool(re.search(r"<<(library|built in)>>", body))
            c["functions"] |= set(re.findall(r"^\s*\+(\w+)\(", body, re.M))
        for a, arrow, b in re.findall(r"^\s*(\w+) (-->|\.\.>|<\.\.|<--) (\w+)", block, re.M):
            arrows.add((b, a) if arrow.startswith("<") else (a, b))
    return classes, arrows


def public_functions(header_text):
    """Function names a header makes public: at namespace level, or after
    public: in a class or struct. Reads statement by statement (split at
    { } ;), skipping function bodies; constructors have no return type, so
    they don't match."""
    names, stack = set(), []  # stack of [kind, access]: kind ns, class or body
    code = strip_preprocessor(strip_comments(header_text))
    for piece, delim in re.findall(r"([^{};]*)([{};]|$)", code):
        m = re.match(r"\s*(public|private|protected)\s*:", piece)
        if m and stack and stack[-1][0] == "class":
            stack[-1][1] = m.group(1)
            piece = piece[m.end():]
        visible = not stack or stack[-1][0] == "ns" or stack[-1] == ["class", "public"]
        fn = re.match(r"\s*(?:(?:static|inline|constexpr|virtual|explicit)\s+)*"
                      r"(?:[\w:<>,]+[\s*&]+)+(\w+)\s*\(", piece)
        if visible and fn and fn.group(1) not in ("return", "operator"):
            names.add(fn.group(1))
        if delim == "{":
            kind = re.search(r"\b(namespace|enum|class|struct)\b(?![^(]*\()", piece)
            if not kind or (stack and stack[-1][0] == "body"):
                stack.append(["body", ""])
            elif kind.group(1) == "namespace":
                stack.append(["ns", ""])
            elif kind.group(1) == "enum":
                stack.append(["body", ""])
            else:
                stack.append(["class", "public" if kind.group(1) == "struct" else "private"])
        elif delim == "}" and stack:
            stack.pop()
    return names


def module_name(header_text, stem):
    """The header's namespace, class or struct, preferring one named like the file."""
    names = re.findall(r"(?<!enum )\b(?:namespace|class|struct)\s+(\w+)", strip_comments(header_text))
    for name in names:
        if name.lower() == stem.lower():
            return name
    return names[0] if names else None


def check_design():
    classes, arrows = read_diagrams()
    by_lower = {name.lower(): name for name in classes}
    modules = {}  # header stem -> design class name
    for header in source_files(CODE_DIRS[:2], (".h", ".hpp")):
        if header.stem in NOT_MODULES:
            continue
        rel = header.relative_to(ROOT)
        text = header.read_text(encoding="utf-8")
        code_name = module_name(text, header.stem)
        design_name = by_lower.get((code_name or "").lower())
        if not design_name or classes[design_name]["library"]:
            errors.append(f"{rel}: module '{code_name}' isn't in a class diagram in docs/design.md")
            continue
        modules[header.stem] = design_name
        listed = classes[design_name]["functions"]
        for fn in sorted(public_functions(text) - listed):
            errors.append(f"{rel}: public function {fn}() isn't in {design_name}'s class diagram")
        for fn in sorted(listed - public_functions(text)):
            notes.append(f"{design_name}.{fn}() is in the design, not built yet")
    unbuilt = sorted(n for n in set(classes) - set(modules.values()) if not classes[n]["library"])
    if unbuilt:
        notes.append("in the design, not built yet: " + ", ".join(unbuilt))
    stems = {stem + ".h": name for stem, name in modules.items()}
    for path in source_files(CODE_DIRS[:2]):
        user = modules.get(path.stem)
        if not user:
            continue
        for inc in re.findall(r'#include\s*[<"]([^>"]+)[>"]', path.read_text(encoding="utf-8")):
            inc = Path(inc).name
            used = stems.get(inc) or LIBRARY_HEADERS.get(inc)
            if used == user or inc in IGNORED_HEADERS or "." not in inc:
                continue
            if not used:
                errors.append(f"{path.relative_to(ROOT)}: includes {inc}, which isn't a known "
                              "module or library (add it to the diagram and to tools/check.py)")
            elif (user, used) not in arrows:
                errors.append(f"{path.relative_to(ROOT)}: {user} uses {used}, "
                              "but no arrow in docs/design.md shows it")


# ---- 2. Knobs ------------------------------------------------------------

def knobs_in_code():
    """Named constants (kName), enum values, #if lines, #defines and -D flags."""
    found = {}
    for path in source_files(CODE_DIRS):
        if path.stem.startswith("secrets") or path.name == "EyeAssets.h":
            continue
        rel, text = path.relative_to(ROOT), path.read_text(encoding="utf-8")
        code = strip_comments(text)
        for name in re.findall(r"\bconstexpr\b[^=(;]*?\b(k[A-Z]\w*)\s*(?:=|\[|\{)", code):
            found.setdefault(name, rel)
        for enum, body in re.findall(r"\benum\s+(?:class\s+)?(\w+)[^{;]*\{([^}]*)\}", code):
            for value in re.findall(r"(\w+)\s*(?:=[^,]*)?(?:,|$)", body.strip()):
                found.setdefault(f"{enum}::{value}", rel)
        for line in re.findall(r"^\s*#\s*(?:if|ifdef|ifndef|elif|define)\b.*$", code, re.M):
            found.setdefault(re.sub(r"\s+", " ", line.strip()), rel)
    ini = (ROOT / "platformio.ini").read_text(encoding="utf-8")
    for flag in re.findall(r"-D\s*(\w+)", ini):
        found.setdefault(flag, Path("platformio.ini"))
    return found


def check_knobs():
    ledger_path = ROOT / "docs" / "knobs.md"
    ledger = set(re.findall(r"^\|\s*`([^`]+)`", ledger_path.read_text(encoding="utf-8"), re.M))
    found = knobs_in_code()
    for name in sorted(set(found) - ledger):
        errors.append(f"{found[name]}: new knob `{name}` isn't in docs/knobs.md "
                      "(adding one needs Chris's OK, kit rule 7)")
    for name in sorted(ledger - set(found)):
        errors.append(f"docs/knobs.md: `{name}` is no longer in the code; remove it from the list")


def main():
    check_design()
    check_knobs()
    for note in notes:
        print(f"  note: {note}")
    for error in errors:
        print(f"FAIL: {error}")
    print(f"tools/check.py: {'FAILED, ' + str(len(errors)) + ' problem(s)' if errors else 'passed'}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
