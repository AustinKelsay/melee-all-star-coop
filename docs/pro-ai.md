# Trained opponents

Choose **Rules → CPU style → Pro** in a local lobby with the models installed. You can also use `AI=pro` on the launch command. The default campaigns keep their existing AI.

```sh
make pro-ai-check
make route-preview ROUTE=first AI=pro
make solo ROUTE=first AI=pro FIGHT=1
make classic ROUTE=first AI=pro
```

The first fight on this route has two trained opponents. For a single mixed finale with two stocks per rival, try `make solo ROUTE=boss AI=pro FIGHT=final`. **A** retries a single fight from 0%. Both players must agree in couch play. A single fight never counts toward the career.

**Pro** by a name means that fighter uses a trained policy. The base models cover Fox, Falco, Marth and Yoshi. An unmarked rival uses 20XX at the displayed level. **18f** means an 18-frame model reaction delay. A model trained for singles focuses on one opponent at a time. Expect imperfect teamwork. The seed preserves who appears and where. The model can play differently on a retry.

## Offline preparation

From a prepared Linux checkout, use the original tested Melee Unlocked 1.0.70 Windows archive in `.local/arena/windows.zip` and a local Linux x86-64 ONNX Runtime 1.32.0 library.

```sh
make pro-ai-setup ONNX=/path/to/libonnxruntime.so.1.32.0
make pro-ai-check
```

This creates a private, replaceable `.local/pro-ai` cache. The installer checks the archive and runtime, then verifies the catalog and each policy against pinned hashes. An ordinary launch remains available without them. The Windows guest uses the matching policies and runtime from its own original release. Both sides check their files before a Pro invitation can proceed. The model downloader stays off during play. Keep all models, game files and recordings local.

See [how controller inputs are shared](adr/0005-trained-fighters.md).
