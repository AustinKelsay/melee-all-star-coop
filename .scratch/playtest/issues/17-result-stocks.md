# Label CPU stocks and credited player KOs correctly

Status: ready-for-agent
Blocked by: 15

## Acceptance checks

Use the existing confirmed totals. The banner should describe the number of enemy stocks lost, not suggest that every stock was a credited KO. Keep the player columns, multi-stock and retry accounting, and the victory, failure and practice flows. Use the correct singular and plural. Check that the text fits on actual results at both window sizes.

## Comments

The winning screen from play.d5DWzv showed 5 and 9 KOs but the lower line said 16 team KOs. The recorded line reports 16 CPU outs. A credited KO and an enemy stock lost can differ, including when a rival falls without either player getting credit. The existing guide describes this difference. The score calculation is correct.
