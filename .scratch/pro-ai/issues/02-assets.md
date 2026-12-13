# Prepare and check the local AI without changing ordinary play

Status: resolved
Blocked by: 01

## Acceptance checks

Provide an offline install and check from the verified runtime and model archive. Reject missing, corrupt or wrong files and suppress downloads. Leave ordinary launches independent. Record the release roster and optional expansion path.

## Comments

- `make pro-ai-setup ONNX=/path/to/libonnxruntime.so.1.32.0 pro-ai-check` passed offline using the cached upstream archive. The pinned Windows runtime and its four bundled policies passed the Windows checker after temporary extraction. Runtime and policy bytes remain ignored. Both campaign launchers disable the model downloader.
- `PYTHONPATH=tools python3 -m unittest discover -s tests -p 'test_pro_ai.py'` passed both cases including missing, changed and extra assets. `test_windows.py` passed all seven tests including source-kit compatibility. No game launched in this ticket.
- A roster expansion must verify additional hashes, target times and both clients before it is selectable. Menu and preflight integration follow in 03.
