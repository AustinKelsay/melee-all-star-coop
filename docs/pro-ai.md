# Trained opponents and Solo partners

On a prepared Linux checkout, start with one fight on Dream Land.

```sh
make solo ROUTE=first AI=adaptive PARTNER=pro FIGHT=1
```

Pick P1 and press **A** twice. On keyboard, use **WASD** and **F** twice. A trained Falco joins you against trained Fox and Falco. At results, **A** retries and **B** returns to character select. For a seven-fight Run, press **Y** there, change **Play mode** to **Full Run** and press **A**. You can also drop `FIGHT=1` when launching. Both trained options are off by default.

For a quick comparison, pick the same fighter on Dream Land each time. Leave out `PARTNER=pro` to switch Falco back to level 7. Leave out `AI=adaptive` to face the ordinary level 1 rivals. Remove both for the standard opener. Watch how Falco gets back onstage and whether he leaves you room to attack.

## Trained opponents

Choose **Rules → CPU style → Adaptive** or **Pro** in a local lobby. **Pro** keeps an 18-frame reaction delay. **Adaptive** gives you more time to start and speeds the rivals up as the encounter level increases. The provisional range is 22 to 18 frames. Only the view of the other fighter is delayed. The model keeps its usual movement timing. It follows difficulty, the lineup and the chosen path. Taking damage or retrying never changes it.

| Encounter level | 1–2 | 3–4 | 5–6 | 7–8 | 9 |
| --- | --- | --- | --- | --- | --- |
| Standard | 22f | 21f | 20f | 19f | 18f |
| Chill | 26f | 25f | 24f | 23f | 22f |
| Fast | 20f | 20f | 19f | 19f | 18f |

**Pro Speed** applies to rivals. Full-Speed uses the last column at every level. Enrage starts at the first column and moves to the last on a confirmed stock loss. Add three frames for Falcon or a 21-frame Fox or Marth policy.

The Rules summary counts fights with at least one trained rival. A range means you can change the count by choosing a different branch. Open the route map to see **PRO** on individual fights and paths. Highlight a fight to see each rival and the reaction delay.

```sh
make pro-ai-check
make route-preview ROUTE=first AI=adaptive
make solo MODE=adventure ROUTE=first AI=adaptive
make classic ROUTE=first AI=pro
```

On Classic's First route, Adaptive starts with Fox and Falco at 22f. You meet Yoshi in fight six and Marth in the finale, both at 20f. For a single mixed finale with two stocks per rival, try `make solo ROUTE=boss AI=pro FIGHT=final`. **A** retries a single fight from 0%. Both players must agree in couch play. A single fight never counts toward the career.

**Pro** by a name means that fighter uses a trained policy. The base models cover Fox, Falco, Marth and Yoshi. An unmarked rival uses 20XX at the displayed level. **18f** means an 18-frame model reaction delay. The models learned singles play. Each trained rival follows one player at a time. When both would chase the same player, a grounded rival can cover the open player within 25% extra travel. A nearby attack facing the Pro seat takes priority, even during ordinary jumps over the stage. Otherwise a grounded fighter can hold a vulnerable target for an edgeguard. An airborne rival keeps its target through recovery unless that player is KO’d. Switching changes the next observation. Inputs already queued for the model’s reaction delay still play out. The seed preserves who appears and where. The model can play differently on a retry.

With **Team Attack on**, a Pro seat holds back A, Z, offensive B inputs and C-stick attacks when a living teammate is close in front. The protected area extends toward a recovering teammate at the ledge. The filter leaves movement, jumps, shields and recovery alone. Friendly fire can still happen during moves already in progress, with projectiles in flight or when a teammate steps in from behind.

## Optional RL Boss pack

In **Setup**, choose **Install RL Bosses** after installing the four base fighters. The download is 285,599,523 bytes (about 286 MB). The launcher enables the pack for supported Pro, Adaptive and Dynamic fights, including their Plus variants. **Rival AI** in Rules indicates when the pack is enabled. Online, both launchers must advertise the verified pack. If either player lacks it, both use their normal shared roster. The decision stays fixed through the Run. Older command-line invitations keep bosses off.

On Linux, choose either the first command for a download or the second for an offline folder. The third command tries the finale with the pack enabled.

```sh
make pro-ai-bosses
make pro-ai-bosses MODELS=/path/to/model-folder
MELEE_PRO_AI_BOSS=1 make solo ROUTE=boss AI=pro FIGHT=final
```

On Windows choose **B** in **Models.cmd**, or use `Models.cmd bosses "C:\path to models"` offline. All seven files are checked against the pinned release catalog before publication in `.local/pro-ai-bosses/ProAI`. Base and Plus stay separate. Launch with `MELEE_PRO_AI_BOSS=0` to disable the pack, or move its directory aside with the game closed.

A trained Captain, either trained finalist and any trained survivor after confirmed Enrage can use a reinforcement learning (RL) policy. Named specialists take precedence over broad policies. The ordinary imitation policy stays available for every uncovered matchup and for your Solo partner. No model downloads run during play.

| Rival | Opponent coverage | Catalog files |
| --- | --- | --- |
| Fox and Marth | Fox, Captain Falcon, Sheik, Peach, Jigglypuff, Luigi, Marth and Falco | `fox_d21_v6.2.onnx`, `marth_d21_v6.2.onnx` |
| Mang0 Falco | Fox and Marth | `falco_d18_mang0_vsfox_b70.onnx`, `falco_d18_mang0_vsmarth_b70.onnx` |
| Cody Fox | Fox | `fox_d18_cody_vsfox_rl3b70.onnx` |
| Zain Marth | Fox | `marth_d18_zain_vsfox_b70.onnx` |
| aMSa Yoshi | Marth | `yoshi_d18_amsa_vsmarth_mtb50.onnx` |

Two broad policies cover 16 matchups. The five smaller specialists bring the total to 19 distinct matchups and give the Fox mirror and Marth versus Fox higher-priority options. The two broad models use 21 frames. The Core specialists use 18 frames. Route previews show the ordinary policy timing because the targeted opponent can change mid-fight.

### RL Bosses+ and the speed test

Install Core first, then run `make pro-ai-bosses-plus` or choose **F** in **Models.cmd**. For offline files use `make pro-ai-bosses-plus MODELS=/path/to/model-folder` or `Models.cmd bosses-plus "C:\path to models"`. The expansion adds 36 verified policies (827,436,219 bytes) in `.local/pro-ai-bosses-plus/ProAI`. Run `make pro-ai-check` to verify installed packs without downloading. Removing the expansion folder with the game closed leaves Core intact.

| Rival | Additional specialist opponents |
| --- | --- |
| Fox | Marth (Cody), Falco, Falcon, Sheik, Peach, Puff, Samus, Pikachu, Ice Climbers, DK, Yoshi |
| Marth | Falco (Zain), Marth, Falcon, Sheik, Peach, Puff, Samus, Pikachu, Ice Climbers, Yoshi |
| Mang0 Falco | Falco, Falcon, Sheik |
| Yoshi | Fox, Falco, Falcon, Peach, Puff, Sheik, Yoshi |
| Jmook Sheik | Fox, Falco, Marth |
| RapMonster Luigi | Fox |
| Wizzrobe Falcon | Fox |

Together the packs cover 43 distinct matchups. The Plus roster is still required to play against trained Sheik, Luigi and Falcon. **RL Bosses** defaults to Captains, finales and enraged rivals. **All Pro fights** allows every eligible rival to use a matching policy. **Off** keeps imitation only.

The launcher runs a local ONNX speed test with Core installed. Auto allows heavy RL policies only below 10 ms average and 14 ms p95. The 16.67 ms frame budget also has to cover gameplay. The test measures one policy, so simultaneous fighters and rollback can still cost more. Both peers use the lower verified tier, and both must allow heavy RL. The launcher freezes these choices when the Run starts.

Named specialists come first, followed by the broad v6.2 models and then the other 18-frame specialists. Without heavy RL, 40 matchups retain RL coverage. Fox and Marth versus Luigi and Falcon versus Fox fall back to imitation. Falcon's ordinary imitation policy still uses 21 frames.

## Dynamic rivals and Enrage

**Dynamic** starts with the original CPUs. Captain encounters, every third fight and the finale use 20XX and any available Pro rivals, subject to the special fight rules. Other fights at level 3 or below use the original CPUs. The chance of 20XX rises by 25 percentage points per level above 3. From level 7 onward it is certain. On those 20XX fights the chance to use eligible Pro fighters is 10% times the level. Each fight and fork is decided before play. Dynamic uses the Adaptive delay table.

Try `make route-preview LENGTH=7 DIFFICULTY=normal SEED=25 STAGES=variety AI=dynamic+ LINEUP=captains ITEMS=scrambles SPECIAL=mixed:1f`. In fight three, Captain Marth starts at 22f. Knock out Roy or take Marth's first stock to trigger **Enrage**. On either player's machine the replay buffer holds eight frames before the stock loss can count. The model then sees its opponent at the normal 18f delay. Inputs already chosen keep their original deadlines. The partner, controls and six-frame prediction limit stay the same.

**Classic Variety** uses two additional explicit Arena picks. The port accepts both in a four-port team setup. Its policy adapter supplies an unknown stage code for Yoshi's Island 64 and Kongo Jungle 64. Recovery behavior and live rollback on those maps still need playtesting. Fountain of Dreams is excluded by the port for teams.

## Add Luigi, Sheik and Captain Falcon

**Dynamic+**, **Pro+** and **Adaptive+** add trained Luigi, Sheik and Captain Falcon to the four base fighters. The two original styles keep their original roster. Turn on a Plus style in **Rules → CPU style** when the optional files are installed. Both clients need the pack for a Plus invitation.

```sh
make solo ROUTE=first SEED=112 AI=adaptive+ PARTNER=pro FIGHT=1
make classic ROUTE=first SEED=1055 AI=pro+ FIGHT=1
```

The first command puts you and Falco against Luigi and Sheik on Battlefield. The second puts two human teammates against Sheik and Luigi on Yoshi's Story. Omit `FIGHT=1` to continue the route after the opener.

To choose the matchup as you go, try this Adventure route.

```sh
make solo MODE=adventure ROUTE=first SEED=1092 AI=adaptive+ PARTNER=pro
```

After Pikachu and Zelda, **Spring** heals up to 20% per player and sends you to Battlefield against trained Yoshi and regular Ness. **Trial** sends you to Yoshi's Story against trained Luigi and Sheik. Keep both teammates alive with at most 60% combined new damage to earn a Heart.

Sheik's model plays one form. If she transforms into Zelda, the trained seat taps down-B to return to Sheik. The game controls when the move succeeds. A human player can use either form freely. Captain Falcon uses Wizzrobe’s heavier policy. It reacts in 21 frames at full speed and 25 to 21 frames on Adaptive+. Mixed pairs show both delays in roster order.

## Solo partner

Tap P1’s D-pad after Go to direct a Solo Pro partner. Each fight and retry starts in **Split**. A change appears for about 2½ seconds. A held direction from the previous screen does nothing until released and tapped again. These commands leave P1’s normal controls intact, including taunt. Couch, online and numbered CPU partners ignore them.

| Tap | Tactic | What P2 does |
| --- | --- | --- |
| Left | Split lanes | Covers the rival you leave open when doing so costs up to 25% extra travel. |
| Right | Focus target | Joins you against the rival closest to you. |
| Up | Protect P1 | Targets an immediate attacker facing you, then the closest rival. |
| Down | Play safe | Prefers onstage opponents and brakes ordinary runs toward an offstage target. At 100% or more P2 brakes earlier and favors the nearest threat over lane splitting. |

P2 prioritizes recovery and close defense, then looks for a nearby attacker when you’re grabbed, in hitstun or tumbling. The model still chooses its own moves and can miss a rescue.

In the local terminal roster, use **Y → Team & Options → Partner level** and go one step past 9. **Pro** is available for Fox, Falco, Marth and Yoshi. With Pro selected, **Partner** cycles through the installed fighters. The Plus pack adds Luigi, Sheik and Captain Falcon even against ordinary CPUs. **A** applies the choice, **B** cancels. Switch back to a numbered level to pick any fighter again.

```sh
make solo ROUTE=first PARTNER=pro
make solo ROUTE=first AI=pro PARTNER=pro FIGHT=1
```

The first command teams you with a trained Falco against ordinary rivals. The second puts three trained fighters in one practice match. You control P1. The partner plays P2 during combat. You still choose the path, Hearts and portal in Solo. The setting survives retries and a return to character select. A fresh launch defaults to the usual level 7 partner.

The grid marks your teammate **PRO** and shows **18f reaction** or **21f reaction** for Falcon. On results, the same **PRO** tag stays beside P2. Hold **Z** (keyboard **Q**) after a Run to see which opponents used trained controls in each fight. **CPU style** changes the rivals while your Pro partner keeps its native timing. For native Doubles select, add `SELECT=doubles`. Check the partner name beside **Y** and the team color at the top. Melee keeps its standard CPU coin and door tabs. Sheik shares Zelda’s portrait.

The two options are independent. You can use either in Classic, Adventure or Roguelike. The partner choice is local to Solo. It does not occupy a friend's seat.

## Play with a friend

On one screen, use `make classic ROUTE=first AI=adaptive FIGHT=1`. Both players can pick a fighter and retry the opener together. Remove `FIGHT=1` to play through the Run.

On two computers, use the [private invite guide](native.md#classic-quick-start). The Linux host can start the First route with Melee’s team roster.

```sh
make native-classic ROUTE=first AI=adaptive SELECT=doubles
```

Use the matching Windows ZIP for the guest. Both players control their own fighter, make choices and agree on healing. The host picks the rival style before exchanging codes. On the same LAN or a private VPN, add `LAN=1` on the host. For Luigi and Sheik in the opener, both computers need the Plus pack. Use `AI=adaptive+ SEED=112` on the host.

## Offline preparation

From a prepared Linux checkout, use the original tested Melee Unlocked 1.0.70 Windows archive in `.local/arena/windows.zip` and a local Linux x86-64 ONNX Runtime 1.32.0 library.

```sh
make pro-ai-setup ONNX=/path/to/libonnxruntime.so.1.32.0
make pro-ai-check
```

This creates a private, replaceable `.local/pro-ai` cache. The installer checks the archive and runtime, then verifies the catalog and each policy against pinned hashes. An ordinary launch remains available without them. The Windows guest uses the matching policies and runtime from its own original release. Both sides check their files before a Pro invitation can proceed. The model downloader stays off during play. Keep all models, game files and recordings local.

## Optional pack setup

With the four base fighters installed, open **Setup → Install Pro AI+** in the Linux or Windows launcher. Select it with A or click to download Luigi, Sheik and Captain Falcon (121 MB). Setup shows progress while it downloads and verifies each fighter. The lobby shows **7 Pro AI** once both players have the pack. In Solo and Couch, only your installation matters.

For Linux command-line setup, choose the folder command to use existing files offline or request the download from the pinned catalog.

```sh
make pro-ai-plus MODELS=/path/to/model-folder
make pro-ai-plus DOWNLOAD=1
```

The three files are `luigi_d18_rapmonster_v1_b50.onnx`, `sheik_d18_jmook_v1_b50.onnx` and `cptfalcon_d21_wizzrobe_v1_b50.onnx`. The launcher checks all three against the release catalog before replacing `.local/pro-ai-plus`. Run `make pro-ai-check` to check base and Plus. Move the Plus folder aside while the game is closed to go back to just the four base fighters.

For Windows script setup, extract the matching guest ZIP. Drop the ISO onto **Check.cmd** once. Drop the folder with all three files onto **Models.cmd**, or run **Models.cmd** and choose **Y** to download them. A normal **Join.cmd** launch never downloads the extra models.

See [how controller inputs are shared](adr/0005-trained-fighters.md).
