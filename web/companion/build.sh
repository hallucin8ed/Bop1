#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build the companion page, web/companion/index.html: BOP-1's own app as WebAssembly, inside one HTML file.
# Needs Python and its ziglang package (pip install ziglang==0.13.0).
set -e
cd "$(dirname "$0")/../.."
mkdir -p build/gen build/companion
python3 tools/gen_font.py build/gen/felucca_font.h >/dev/null
python3 -m ziglang cc -target wasm32-wasi -mexec-model=reactor -O2 -ffp-contract=off -std=gnu99 -w \
    -fno-sanitize=undefined -DEN_HOST -DEN_WEB '-DEN_VERSION="1.0"' -Ifirmware/src -Ifirmware/src/dsp -Ibuild/gen \
    -Wl,--export-dynamic -Wl,-z,stack-size=1048576 -o build/companion/course.wasm \
    web/companion/course_web.c firmware/src/dsp/bop.c -s
python3 - <<'PY'
import base64
D = "web/companion/"
c = open(D + "course_web.c").read()
c = open("firmware/src/app/companion.c").read() + c[c.index("/* ---- added for"):]
s = open(D + "src.html").read().replace("/*C_SOURCE*/", c.strip())
s = s.replace("/*WASM*/", base64.b64encode(open("build/companion/course.wasm", "rb").read()).decode())
s = s.replace("/*STILLS*/", open(D + "stills.json").read())
open(D + "index.html", "w").write(s)
print("companion page:", len(s), "bytes")
PY
