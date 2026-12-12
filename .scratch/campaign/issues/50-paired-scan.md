# Verify the controller fix with the paired Windows kit

Status: resolved

Blocked by: 49

## Acceptance checks

Open the guest trophy room independently, earn One-Two under simulated loss, split the first vote, heal and take the portal. Check both peers, package identity and any controller abort. Preserve the fallback.

## Comments

- `PYTHONPATH=tools python3 -m native.check_portable` verified afcd056f1b02134299f76deb. Both installed binaries matched the e483d16 fallback byte for byte. `COOP_CAPTURE=1 COOP_TEST_GALLERY=1 COOP_TEST_DOUBLES=1 COOP_TEST_CLASSIC=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native` passed. The guest preview stayed independent. Both clients agreed on four Hearts, the split vote and the 0% / 8% restart with three Hearts. No abort. 225 simulated drops and 329 rollbacks, 63 in Rest, maximum 7 frames. One Linux machine, Windows under Wine, scripted Practice and private displays only. This checks the matching release after the scan change. The paired path uses the adapter input path and does not prove the local SDL race cannot recur.
