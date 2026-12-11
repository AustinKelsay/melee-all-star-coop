---
status: accepted
---

# Keep native combat on the two players' computers

For the [native playtest](../native.md), extend the [private Arena probe](0002-local-arena-probe.md) to one game per computer. Both use the pinned release game library for their platform. The player owns input, rendering and sound locally. The stock Slippi service has no role in pairing these games.

Use one unordered WebRTC data channel with retransmissions disabled. Keep the existing ENet reliability and ordering for Arena messages. Exchange a fixed route index and one datagram per message. The index selects the room or one of ten rotating match sockets on loopback. The receiver controls all addresses and ports. On Linux a private network namespace gives each game its own loopback. On Windows the game and relay use the system loopback and need the ports free.

Combat predicts missing inputs up to the engine limit. The single-window modes keep waiting because the hidden game can run ahead of the visible one. For two native games, pair the engine's final reports by monotonically increasing game number, even across retries. Require matching frame count, stocks and Carryover before committing to the Run. Stop on conflict or timeout. The replay signatures are an independent playtest aid after leaving.

This costs a separate launcher and manual exchange of two one-time codes. The build stamp detects accidental version differences. It cannot identify a person or authenticate their installation. Use a trusted private channel with a known friend. A direct ICE route is necessary. There is no relay or mid-Run reconnect. Whether Linux and Windows stay synchronized in play remains an open test.
