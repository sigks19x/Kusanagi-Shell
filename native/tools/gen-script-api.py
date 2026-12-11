#!/usr/bin/env python3
"""Writes assets/scripts/API.md from assets/scripts/kusanagi.d.luau, so the reference never drifts from
the types editors use. Run after changing the definitions:  python3 tools/gen-script-api.py"""
import pathlib, re, sys

root = pathlib.Path(__file__).resolve().parent.parent
src = (root / "assets/scripts/kusanagi.d.luau").read_text()
out = ["# Kusanagi scripting API reference", "",
       "Generated from `kusanagi.d.luau` (the file your editor's autocomplete reads). "
       "For a walk-through, read GUIDE.md.", ""]

lines = src.splitlines()
i = 0
doc = []
section = None
toc = []

def anchor(t):
    return re.sub(r"[^a-z0-9 -]", "", t.lower()).strip().replace(" ", "-")

def emit_member(prefix, name, sig, doc):
    sig = sig.strip().rstrip(",")
    out.append(f"#### `{prefix}{name}`")
    out.append("")
    out.append("```lua")
    out.append(f"{prefix}{name}: {sig}")
    out.append("```")
    if doc:
        out.append("")
        out.append(" ".join(doc))
    out.append("")

while i < len(lines):
    line = lines[i]
    m = re.match(r"^-- ─+ (.+)$", line)
    if m:
        section = m.group(1).strip()
        out += [f"## {section}", ""]
        toc.append(section)
        i += 1
        if "callbacks" not in section:
            prose = []
            while i < len(lines) and lines[i].startswith("-- ") and not re.match(r"^-- ─", lines[i]):
                prose.append(lines[i][3:].strip())
                i += 1
            if prose:
                out += [" ".join(prose), ""]
        continue
    if line.startswith("export type "):
        # gather until balanced braces
        block = [line]
        depth = line.count("{") - line.count("}")
        while depth > 0 and i + 1 < len(lines):
            i += 1
            block.append(lines[i])
            depth += lines[i].count("{") - lines[i].count("}")
        name = re.match(r"export type (\w+)", line).group(1)
        out += [f"### type `{name}`", "", "```lua", *block, "```", ""]
        i += 1
        continue
    m = re.match(r"^declare (\w+): \{$", line)
    if m:
        table = m.group(1)
        out += [f"### `{table}`", ""]
        depth = 1
        stack = [table + "."]
        doc = []
        i += 1
        while i < len(lines) and depth > 0:
            l = lines[i].strip()
            if l.startswith("---"):
                doc.append(l[3:].strip())
            elif l.startswith("--") or not l:
                pass
            elif re.match(r"^(\w+): \{$", l):
                stack.append(stack[-1] + re.match(r"^(\w+)", l).group(1) + ".")
                depth += 1
                if doc:
                    out += [" ".join(doc), ""]
                doc = []
            elif l.startswith("}"):
                depth -= 1
                if len(stack) > 1:
                    stack.pop()
            else:
                mm = re.match(r"^(\w+): (.+)$", l)
                if mm:
                    emit_member(stack[-1], mm.group(1), mm.group(2), doc)
                doc = []
            i += 1
        continue
    if line.startswith("-- ") and section and "callbacks" in section:
        body = []
        while i < len(lines) and lines[i].startswith("-- "):
            body.append(lines[i][3:])
            i += 1
        out += ["```", *body, "```", ""]
        continue
    i += 1

text = "\n".join(out[:4] + ["## Contents", ""] + [f"- [{t}](#{anchor(t)})" for t in toc] + [""] + out[4:]) + "\n"
dest = root / "assets/scripts/API.md"
dest.write_text(text)
print(f"wrote {dest} ({len(text.splitlines())} lines)")
