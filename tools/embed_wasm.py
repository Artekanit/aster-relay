#!/usr/bin/env python3
"""Package WebAssembly as a classic script so file:// works offline."""

from base64 import b64encode
from pathlib import Path
import sys

wasm, output = map(Path, sys.argv[1:])
data = b64encode(wasm.read_bytes()).decode("ascii")
output.write_text(f'window.ASTER_WASM = "{data}";\n', encoding="ascii")
