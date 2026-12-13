# Trained opponents and Solo partners

On a prepared Linux checkout, try `make solo ROUTE=first AI=adaptive PARTNER=pro FIGHT=1`. You play P1. A trained Falco joins you against two trained rivals on Dream Land. Drop `FIGHT=1` for a full Run. Neither option is on by default.

## Trained opponents

Choose **Rules → CPU style → Adaptive** or **Pro** in a local lobby. **Pro** keeps an 18-frame reaction delay. **Adaptive** gives you more time to start and speeds the rivals up as the encounter level increases. The provisional range is 22 to 18 frames. Only the view of the other fighter is delayed. The model keeps its usual movement timing. It follows difficulty, the lineup and the chosen path. Taking damage or retrying never changes it.

| Encounter level | 1–2 | 3–4 | 5–6 | 7–8 | 9 |
| --- | --- | --- | --- | --- | --- |
| Adaptive reaction time | 22f | 21f | 20f | 19f | 18f |

The Rules summary counts fights with at least one trained rival. A range means you can change the count by choosing a different branch. Open the route map to see **PRO** on individual fights and paths. Highlight a fight to see each rival and the reaction delay.

```sh
make pro-ai-check
make route-preview ROUTE=first AI=adaptive
make solo MODE=adventure ROUTE=first AI=adaptive
make classic ROUTE=first AI=pro
```

On Classic's First route, Adaptive starts with Fox and Falco at 22f. You meet Yoshi in fight six and Marth in the finale, both at 20f. For a single mixed finale with two stocks per rival, try `make solo ROUTE=boss AI=pro FIGHT=final`. **A** retries a single fight from 0%. Both players must agree in couch play. A single fight never counts toward the career.

**Pro** by a name means that fighter uses a trained policy. The base models cover Fox, Falco, Marth and Yoshi. An unmarked rival uses 20XX at the displayed level. **18f** means an 18-frame model reaction delay. A model trained for singles focuses on one opponent at a time. Expect imperfect teamwork. The seed preserves who appears and where. The model can play differently on a retry.

## Solo partner

Use **Y → Partner level** and go one step past 9. **Pro** is available for Fox, Falco, Marth and Yoshi. With Pro selected, **Partner** cycles between those four. **A** applies the choice, **B** cancels. Switch back to a numbered level to pick any fighter again.

```sh
make solo ROUTE=first PARTNER=pro
make solo ROUTE=first AI=pro PARTNER=pro FIGHT=1
```

The first command teams you with a trained Falco against ordinary rivals. The second puts three trained fighters in one practice match. You control P1. The partner plays P2 during combat. You still choose the path, Hearts and portal in Solo. The setting survives retries and a return to character select. A fresh launch defaults to the usual level 7 partner.

The two options are independent. You can use either in Classic, Adventure or Roguelike. The partner choice is local to Solo. It does not occupy a friend's seat.

## Offline preparation

From a prepared Linux checkout, use the original tested Melee Unlocked 1.0.70 Windows archive in `.local/arena/windows.zip` and a local Linux x86-64 ONNX Runtime 1.32.0 library.

```sh
make pro-ai-setup ONNX=/path/to/libonnxruntime.so.1.32.0
make pro-ai-check
```

This creates a private, replaceable `.local/pro-ai` cache. The installer checks the archive and runtime, then verifies the catalog and each policy against pinned hashes. An ordinary launch remains available without them. The Windows guest uses the matching policies and runtime from its own original release. Both sides check their files before a Pro invitation can proceed. The model downloader stays off during play. Keep all models, game files and recordings local.

See [how controller inputs are shared](adr/0005-trained-fighters.md).
