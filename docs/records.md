# Career records

Run `make records` from the project folder to see your career totals, best Runs and milestones. The next eligible lobby can show your updated win, clear and bonus Heart totals.

**Wins** count individual fights. A **win together** means both teammates finished alive. A **clear** means you won the finale. Every confirmed fight counts as an attempt, including losses before a continue. If you leave a Run early, you keep credit for fights already confirmed.

Personal bests are grouped by campaign, play mode, length, difficulty, stage pool, AI style, items, Team Attack, Launch Ratio, special fight frequency and types, lineup, goal set, finale and Solo format. Pure 1v1, Classic Outnumbered, CPU doubles and Pro doubles have separate bests. Older records use Shuffle, Classic goals and Elite wherever those settings are missing. Reach more wins to beat your record. Ties favor fewer attempts, then more wins together, then more Hearts left. To face the same opponents again, copy the `make` command beneath a personal best into a terminal in the project folder. It uses the seed and rules you actually played, including changes made in the lobby. Use the same game build. Replace the first target with `route-preview` to inspect the lineup first.

This starts a fresh Run. In Adventure and Roguelike, repeat your path choices to face the same fights. The report lists upgrades and synergies from the ten most recent Roguelike clears. You start each new Run with an empty bag. Pick your fighter, optional CPU level and Clean Sweep again. Plus opponents have their own bests, and their replay commands require the [Plus pack](pro-ai.md#optional-pack-setup). A Pro partner best restores the Pro setting with the default Falco. Use Y to choose a different partner. Omit `PARTNER=pro` for a route preview. For online co-op, the replay command hosts a new room. Exchange a fresh invitation. The printed command contains only the mode, rules and seed.

| Milestone | How to earn it |
| --- | --- |
| Teamwork | Meet a fight goal. |
| First clear | Win the finale. |
| Comeback | Clear a Run after using a continue. |
| Last Heart | Finish a Run victorious with zero Hearts left. |
| Clean Sweep | Opt in before fight one and finish every fight with both teammates alive. |
| Double Act | Meet two Doubles goals in the same Run. |
| Trailblazer | Clear an Adventure Run. |
| Buildcraft | Clear a Roguelike Run. |
| Boss Slayer | Clear a Boss Rush Run. |

The **Double Act** counter tracks what you earned in this Run. Spending a Heart, splitting a vote or using a continue leaves the counter alone. Reaching **2/2** unlocks the trophy immediately in an eligible Run. A Summit goal counts toward medals and grants full recovery with zero bonus Hearts. Adventure path rewards alone do not count toward Teamwork or Double Act.

Milestones are keepsakes. They have no effect on combat.

## Team Stats and Run Cards

In v4.1.0, **Career → Overview** groups five lobby modes into four campaigns and tracks nine medals. Choose **View Run Card** for your latest Run. In **Skies & History → Recent Runs**, use **Run Card** to preview another result. **Copy Run Card** copies plain text with the team, result, highlights, seed and Run Code. If the browser blocks copying, press **Ctrl+C** on the selected text. Guests can copy cards too. Only the host can load a seed online.

The in-game Results card shows each fighter’s KOs, damage dealt and taken, and deaths. Career adds **saved**, the number of scored attempts that fighter survived. Career counts confirmed attempts, including losses and retries. Career sums rounded damage per attempt, so totals can differ slightly from Results. Partial stats show how many attempts counted. Older records without scores keep their credit.

**True Solo** cards show **Solo (1v1)** or **Solo (Outnumbered)** and a single P1 row, including in copied text. Load Seed or paste the `LHRUN.4` code in **Solo Run → Extras** to restore the format. The CLI prints `PARTNER=none` and `SOLO_SCALING=1v1` or `SOLO_SCALING=outnumbered`. Older Solo runs replay with an explicit CPU or Pro partner.

New `record: v13` events append `solo_format` to the 39 v12 fields. Values are 0 for doubles, 1 for Pure 1v1 and 2 for Classic Outnumbered. Earlier events retain doubles credit. In True Solo the unused P2 fighter IDs are −1 and the P2 counters are zero.

A Roguelike card shows the last confirmed build, including Cursed Relics and active synergies. **Cursed Clear** means you finished with a curse. A Run Code restores the settings and seed. You earn the upgrades again.

## Where progress lives

Linux and Windows track Classic (All-Star and Doubles), Adventure, Roguelike and Boss Rush in Solo, couch co-op and private online co-op. Host and guest each save confirmed results locally. The game never sends your career to your partner. Practice, scripted tests, streaming, the two-fight rehearsal, no-contests and unconfirmed results do not count.

Opening Career, starting another eligible session or running `make records` saves new results to `.local/records/classic.sqlite`. Run `make records` before cleaning session folders. You can then back up that file privately. It contains local IDs, read positions and numeric game results. Reopening or copying a session with its original marker cannot award credit twice.

For a controller playtest from the first Solo build, run `python3 tools/records.py --import-solo PATH` with the private session folder printed at launch. This only imports the first Run if it ended in victory and the two client logs agree. Repeating the import is safe.

## Trophy room

Hold **Z** at fighter select for a full Run. On a keyboard hold **Q**, or **O** for P2 on the same computer. Release and center the stick to return to your picks. Gold medals are earned. Each locked medal shows its goal.

While holding the guide, tap **Left/Right** on the stick or D-pad or press either shield trigger to switch between **Medals & Finales** and the **Fighter Clear Wall**. Keyboard P1 uses **A/D** or **R** and couch P2 uses **Left/Right** or **U**. Only the player who opened the gallery can turn the page.

Clear a full Run in any campaign to light up a fighter. Solo counts P1 only, even with a Pro partner. Couch and rollback co-op count both human picks on each participating computer's wall, even if one partner falls in the finale. A mirror team lights one tile. The wall uses the fighters locked at character select, so transformations never change your credit. Older wins still count toward your totals and medals but lack fighter IDs.

The top row tracks **Elite**, **Encore** and **Boss Duo**. The numbers show each rival’s starting stocks. Finish a Run to light that finale’s star. Winning the same finale again still adds to your clear total. Older wins count toward Elite if the record predates finale selection.

The gallery reads your record when you launch. Each online player sees their own milestones and sky. Practice shows a preview. Opening the gallery never readies either fighter.

Meeting your first fight goal lights up **Teamwork** in the Sanctuary. New clear medals appear above the final result. These are local celebrations on the computer keeping the record. They cost no Hearts and never block either player. Reopening Rest after a split vote cannot earn a second medal. You can leave after a confirmed win and see it in the trophy room on your next launch.

### Menu skies

**Teamwork** unlocks Aurora. **First clear** unlocks Sunrise, even with goals off. Clear **Boss Duo** to unlock Eclipse. Earn **Clean Sweep** or fill five different slots on the Fighter Clear Wall to unlock Golden Zenith. Clear all three finales to unlock **Meteor Shower**. Return to fighter select or launch a campaign again to use a new sky.

On **Medals & Finales**, hold **Z** and tap **X** to cycle through unlocked skies. On keyboard, hold **Q** and tap **H**. Shared-screen P2 can hold **O** and tap **L**. Release to keep the choice. Cycle back to Starlight to restore the original sky.

The sky changes only the menu and Sanctuary scenery on this computer. The preference is saved in `.local/records/sky`. It stays out of invites, replays and combat.

## Run awards

With complete stats, victories and defeats after fight one show awards for the current Run. **KO Leader** goes to the higher KO count. A positive tie earns **Co-MVPs**. **Damage Engine** requires a lead and at least 100% dealt. **Untouchable** goes to the team for earning Clean Sweep, or to the player who took at least 50 percentage points less damage.

A win with zero or one Heart left or after using a continue earns **Clutch Survivor**. Winning with three or more Hearts earns **Heart Saver**. A comeback can earn both. Run Cards include these teamwork highlights. They grant no extra career credit.
