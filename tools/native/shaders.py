#!/usr/bin/env python3
"""Reuse the four unchanged compiled shaders of the pinned Windows release."""
from pathlib import Path
import sys
from zipfile import ZipFile

output = Path(sys.argv[sys.argv.index('-Fo')+1])
if output.name not in ('rtx_direct.dxil','rtx_trace.dxil','rtx_transform.dxil','dxr_pathtrace.dxil'):
    sys.exit('Unexpected shader target')
with ZipFile(Path(__file__).resolve().parents[2]/'.local/arena/windows.zip') as archive:
    output.write_bytes(archive.read('MeleeUnlocked-1.0.70/' + output.name))
