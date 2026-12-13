# Which additional fighters can a player use on this build?

Type: prototype
Status: resolved
Blocked by: 05

## Question

Can the remaining general policies in the verified catalog run in these two clients? Check the model identity, speed, fighter mapping, supported matchups, transformation behavior and load path. Keep the verified four available independently. Require the same roster on both sides of an invitation. Expose only fighters with real control and replay evidence. Record concrete limitations for any that cannot be verified.

## Comments

## Answer

Luigi and Sheik have light general policies at 18 frames. Test them as a separate, explicitly selected pack in [08](08-more-fighters.md). A trained Sheik must stay in her trained form or use normal controller inputs to change back. The 21-frame Captain Falcon policy is the only general one for this fighter. On a cold start the engine returns no controller while checking speed. Do not add him to the light pack or force the large-policy switch.

- Verified the three files in a separate private directory against the pinned release catalog, including exact size and SHA-256. No downloads during play. Menu ID, observed kind and policy slot match the installed roster and shim. Luigi 7/17/6, Sheik 19/7/7 and Captain Falcon 0/2/5. All have empty matchup restrictions.
- Linked a local probe to the same built `phillip_ai.cpp` objects, using `c++` and `clang-cl` with the installed runtimes. Ran both with downloads disabled in isolated network namespaces, Windows under Wine. Tested 1,300 synthetic observations per model with changes of opponent and checked the expected delay on each answer. Luigi and Sheik accepted the first observation on both. The number of distinct button and stick combinations was 130 and 96 respectively. A change from Sheik to Zelda failed to find a policy on both. These are inference checks only. The first Linux probe exited immediately with outstanding jobs. The runtime printed errors during shutdown. Check clean shutdown in the integration tests.
- On this machine, the 600-step elapsed averages varied from 3.50 to 5.30 ms for the light models on Linux and Wine. Captain Falcon rejected the first observation on both, then passed its separate 140-step speed test and produced 63 distinct controls at 9.34 and 9.68 ms per step after warmup. The host can later disable this policy under load. It has no light equivalent, so it needs a reliable admission check before a future release. No native Windows or human performance claim.
