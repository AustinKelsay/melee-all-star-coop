# Choose both teammates on the game's character select

Status: ready-for-agent
Blocked by: 75

## Acceptance checks

Test the installed two-seat Doubles screen in a private room with search disabled. Route its CPU, local partner and remote pick events to Classic. Keep the host in charge of rules. Confirm both costumes and fighters in both recordings. Exercise cancellation, disconnect, retry and reselect on Linux and with the matching Windows guest. Keep the existing selector available until these paths pass.

## Comments

The two-seat screen normally starts matchmaking. Classic must take ownership of Start before this screen is used.
