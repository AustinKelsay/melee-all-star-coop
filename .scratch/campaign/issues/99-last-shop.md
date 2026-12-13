# Show useful choices in the Roguelike shop

Status: ready-for-agent
Blocked by: 98

## Acceptance checks

Only when no Heart is held or can be gained on the last shop path, use the existing Spare Heart fallback in the five-coin slot. Keep the original Shared Heart if a Heart, a remaining shop-side goal or a Heart Seed payout can still make it useful. Preserve the event, price, seed, all prior stops, receipts and replay protection. Test the actual final path, splits, continues, fresh starts and both peers. Keep this change confined to the optional Roguelike.

If neither item can be bought, put the cursors on Save coins and explain the only available action. Allow inspection of both items. Keep the same one or two confirmations. No change to a shop with at least one affordable item except for the last-shop fix above.

## Comments

On `7-easy-3-curated-competitive-off-shuffle-off-elite-roguelike` spend the first two Hearts and pass at the earlier shops. Before fight 6 the team has seven coins but no Hearts. Shared Heart is selectable for five and there is no remaining source of Hearts. The current five-coin fallback for a duplicate upgrade is a Spare Heart. This provisional rule uses the same replacement for a guaranteed dead purchase.

The two-coin couch shop before fight 4 in play.ovGPWu opens with both cursors on a three-coin upgrade and asks players to pick another item or save. The other upgrade costs five. Both attempted purchases were correctly refused in the input test, then the team moved to Save manually.
