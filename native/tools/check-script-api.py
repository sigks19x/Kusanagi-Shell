#!/usr/bin/env python3
"""Fails if a function the scripting API promises (assets/scripts/kusanagi.d.luau) is missing from the
bindings: the 1.x stability check. Also fails if a binding exists that the definitions don't mention, so
new API gets documented. Run by `meson test` (script-api)."""
import pathlib, re, sys

root = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else pathlib.Path(__file__).resolve().parent.parent
defs = (root / "assets/scripts/kusanagi.d.luau").read_text()
src = "".join((root / f).read_text() for f in ["src/scripting/luau_host.cpp", "src/scripting/plugin_bindings.cpp", "src/scripting/ui_prelude.h"])

# declared: table -> members (functions only), nested one level (kusanagi.state.get)
declared = {}
for m in re.finditer(r"^declare (\w+): \{\n(.*?)^\}", defs, re.S | re.M):
    table, body = m.group(1), m.group(2)
    stack = [table]
    for line in body.splitlines():
        l = line.strip()
        if re.match(r"^\w+: \{$", l):
            stack.append(stack[-1] + "." + l.split(":")[0])
        elif l.startswith("}"):
            if len(stack) > 1:
                stack.pop()
        else:
            inline = re.match(r"^(\w+): \{(.*)\},?$", l)
            if inline:  # json: { decode: (...) -> any, encode: (...) -> string }
                depth, part, parts = 0, "", []
                for ch in inline.group(2):
                    depth += ch in "({" ; depth -= ch in ")}"
                    if ch == "," and depth == 0:
                        parts.append(part); part = ""
                    else:
                        part += ch
                parts.append(part)
                for piece in parts:
                    fm = re.match(r"\s*(\w+): \(", piece)
                    if fm:
                        declared.setdefault(stack[-1] + "." + inline.group(1), set()).add(fm.group(1))
                continue
            mm = re.match(r"^(\w+): \(", l)
            if mm:
                declared.setdefault(stack[-1], set()).add(mm.group(1))

# bound: luaL_Reg tables {"name", fn}, prelude ui.X =
bound = set(re.findall(r'\{"(\w+)",\s*[\w:]+\}', src)) | set(re.findall(r"^ui\.(\w+) = ", src, re.M))

missing = sorted(f"{t}.{n}" for t, ns in declared.items() for n in ns if n not in bound)
if missing:
    print("promised by kusanagi.d.luau but not bound (1.x API broken):\n  " + "\n  ".join(missing))
    sys.exit(1)

kusanagi_bound = set(re.findall(r'\{"(\w+)",\s*(?:scripting::)?luau_\w+\}', (root / "src/scripting/luau_host.cpp").read_text()))
all_declared = set().union(*declared.values())
undocumented = sorted(n for n in kusanagi_bound if n not in all_declared)
if undocumented:
    print("bound but missing from kusanagi.d.luau (add them so editors and API.md know):\n  " + "\n  ".join(undocumented))
    sys.exit(1)
print(f"script API ok: {sum(len(v) for v in declared.values())} functions")
