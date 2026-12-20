import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
BASE = '7-easy-33811-curated-competitive-off-shuffle-classic-elite'


class JourneyCommands(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        compiler = shutil.which('g++')
        if not compiler:
            raise unittest.SkipTest('g++ is required for the offline CLI check')
        cls.temp = tempfile.TemporaryDirectory(prefix='journey-cli-')
        cls.binary = Path(cls.temp.name) / 'rehearse'
        subprocess.run(
            [compiler, '-std=c++17', '-O0', '-Isrc', 'tools/rehearse.cpp', 'src/run.cpp',
             '-o', str(cls.binary)],
            cwd=ROOT, check=True, capture_output=True, text=True, timeout=45)

    @classmethod
    def tearDownClass(cls):
        if hasattr(cls, 'temp'):
            cls.temp.cleanup()

    def make(self, *args):
        env = os.environ.copy()
        for key in ('MODE', 'FIGHT', 'PRACTICE', 'ROUTE', 'SEED', 'LENGTH',
                    'DIFFICULTY', 'STAGES', 'AI', 'ITEMS', 'LINEUP', 'GOALS', 'FINALE',
                    'MAKEFLAGS', 'MAKELEVEL', 'MAKEOVERRIDES'):
            env.pop(key, None)
        return subprocess.run(
            ['make', '-n', '--no-print-directory', *args], cwd=ROOT, env=env,
            text=True, capture_output=True, timeout=10)

    def test_adaptive_rivals_get_faster_as_the_run_advances(self):
        base = BASE.replace("competitive", "adaptive")
        for difficulty, start, end in (("easy",22,20), ("normal",21,18), ("hard",20,18), ("veryhard",19,18)):
            spec=base.replace("easy",difficulty)
            for suffix in ("","-adventure","-roguelike"):
                data=self.preview("--route",spec+suffix)
                self.assertIn("AI Adaptive",data)
                self.assertIn(f"Dream Land | Pro {start}f | Pro Fox + Pro Falco",data)
                self.assertIn(f"+ Pro {end}f | Peach + Pro Marth",data)
                fixed=self.preview("--route",spec.replace("adaptive","pro")+suffix)
                self.assertEqual(re.sub(r"Pro [0-9]+f","Pro 18f",data.replace("AI Adaptive","AI Pro")),fixed)
        self.assertIn("CPU level 1 | Link + Donkey Kong",self.preview("--route",base))

    def test_pro_rivals_use_the_same_deal_and_show_actual_controllers(self):
        original = self.preview("--route", BASE)
        trained = self.preview("--route", BASE.replace("competitive", "pro"))
        self.assertIn("AI Pro", trained)
        self.assertIn("Dream Land | Pro 18f | Pro Fox + Pro Falco", trained)
        self.assertIn("CPU level 1 | Link + Donkey Kong", trained)
        self.assertIn("CPU level 5 + Pro 18f | Pro Yoshi + Mewtwo", trained)
        self.assertIn("CPU level 6 + Pro 18f | Peach + Pro Marth", trained)
        plain = (trained.replace("AI Pro", "AI Competitive")
                 .replace(" + Pro 18f |", " |").replace("| Pro 18f |", "| CPU level 1 |")
                 .replace("Pro ", ""))
        self.assertEqual(original, plain)

    def preview(self, kind, spec):
        return subprocess.run([self.binary, kind, spec], cwd=ROOT, text=True,
                              capture_output=True, timeout=4, check=True).stdout

    def test_make_mode_selector_preserves_classic_and_appends_complete_mode(self):
        classic = self.make('solo')
        self.assertEqual(classic.returncode, 0, classic.stderr)
        self.assertIn('"13-normal-random"', classic.stdout)
        self.assertNotIn('"13-normal-random-classic"', classic.stdout)

        for mode in ('adventure', 'roguelike'):
            result = self.make('solo', f'MODE={mode}')
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn(f'"13-normal-random-curated-competitive-off-shuffle-classic-elite-{mode}"',
                          result.stdout)
            for target in ('route-preview', 'challenge-preview', 'classic', 'native-classic'):
                with self.subTest(mode=mode, target=target):
                    launch = self.make(target, f'MODE={mode}')
                    self.assertEqual(launch.returncode, 0, launch.stderr)
                    self.assertIn(f'-{mode}', launch.stdout)

        invalid = self.make('solo', 'MODE=%')
        self.assertNotEqual(invalid.returncode, 0)
        self.assertIn('MODE must be classic, adventure, roguelike or bossrush',
                      invalid.stdout + invalid.stderr)

    def test_boss_rush_defaults_and_route(self):
        spec = "7-normal-42-competitive-competitive-off-captains-classic-boss-bossrush-off-std-all-standard"
        launch = self.make("solo", "MODE=bossrush", "SEED=42")
        self.assertIn(spec, launch.stdout)
        route = self.preview("--route", spec)
        self.assertIn("Boss Rush", route)
        self.assertEqual(route.count("Both rivals have 2 stocks"), 3)
        self.assertNotIn("branch", route)

    def test_nonclassic_single_fight_is_rejected_before_launch(self):
        for mode in ('adventure', 'roguelike'):
            result = self.make('solo', f'MODE={mode}', 'FIGHT=3')
            self.assertNotEqual(result.returncode, 0)
            self.assertIn('FIGHT', result.stdout + result.stderr)

    def test_play_launcher_syntax(self):
        syntax = subprocess.run(['bash', '-n', 'tools/arena/play.sh'], cwd=ROOT,
                                text=True, capture_output=True, timeout=5)
        self.assertEqual(syntax.returncode, 0, syntax.stderr)

    def test_adventure_and_roguelike_previews_settle_each_shared_decision(self):
        for mode in ('adventure', 'roguelike'):
            spec = BASE + '-' + mode
            for command in ('--route', '--challenges'):
                with self.subTest(mode=mode, command=command):
                    output = self.preview(command, spec)
                    self.assertIn(mode.title(), output)
                    rows = [line for line in output.splitlines() if line.startswith('Fight ')]
                    self.assertTrue(rows)
                    detail_rows = [line for line in output.splitlines()
                                   if line.startswith(('Fight ', 'Left option ', 'Right option '))]
                    for line in detail_rows:
                        self.assertRegex(line, r'\| Stage [0-9]+ ')
                        self.assertRegex(line, r'\| CPU level [0-9]+')
                        self.assertRegex(line, r'\| .+ \+ .+')
                        self.assertIn('| Goal ', line)
                        if command == '--challenges' and line.startswith('Fight '):
                            self.assertNotIn('| Goal None', line)
            route = self.preview('--route', spec)
            self.assertEqual(len(re.findall(r'^Fight ', route, re.M)), 7)

    def test_captain_command_stocks_and_finales(self):
        for suffix in ("","-adventure","-roguelike"):
            spec="7-hard-1-curated-competitive-off-captains-doubles-encore"+suffix
            route=self.preview("--route",spec)
            self.assertIn("Lineup Captains",route)
            self.assertIn("Captain Link x2",route)
            self.assertIn("Themed duo Across Time",route)
            self.assertIn("for both final KOs",route)
            self.assertEqual(route.count("| Encore |"),1)
            self.assertNotIn(" x2",route.split("Fight 7 |")[-1])
            self.assertIn("Captain Link x2",self.preview("--challenges",spec))
        result=self.make("solo","ROUTE=first","LINEUP=captains","FIGHT=3")
        self.assertEqual(result.returncode,0,result.stderr)
        self.assertIn("-captains",result.stdout)

    def test_previews_keep_themed_team_names_and_configured_finale(self):
        for mode in ('adventure', 'roguelike'):
            for length in (7, 13, 25):
                spec=f'{length}-easy-33811-curated-vanilla-curated-themed-teamwork-boss-{mode}'
                out = self.preview('--route', spec)
                self.assertEqual(len(re.findall(r'^Fight ',out,re.M)), length)
                self.assertEqual(len(re.findall(r'^Right option ',out,re.M)), length//2)
                self.assertIn('Themed duo',out)
                self.assertIn('Boss Duo | Both rivals have 2 stocks',out)

    def test_preview_reports_real_spring_and_trial_reward_conditions(self):
        spec = '7-easy-33811-curated-competitive-off-shuffle-off-elite-adventure'
        output = self.preview('--route', spec)
        self.assertIn('Path SPRING | Heal both by up to 20% at the fork', output)
        self.assertIn('Path TRIAL | +1 Heart for a win', output)
        self.assertIn('Goals off | Wins earn the full path reward', output)
        self.assertNotIn('No bonus Hearts', output)

        goals_on = self.preview('--route', BASE + '-adventure')
        self.assertIn('Path TRIAL | +1 Heart for meeting its goal', goals_on)
        self.assertNotIn('+1 shared Heart per goal', goals_on)
        roguelike = self.preview('--route', BASE + '-roguelike')
        self.assertNotIn('Trial pays', roguelike)

    def test_adventure_route_previews_explain_each_path_and_confirmed_prize(self):
        for length, forks in ((7, (2, 4, 6)), (25, tuple(range(2, 25, 2)))):
            for goals in ('off', 'classic'):
                spec = (f'{length}-hard-33811-curated-competitive-off-shuffle-{goals}-elite-adventure')
                for command in ('--route', '--challenges'):
                    with self.subTest(length=length, goals=goals, command=command):
                        output = self.preview(command, spec)
                        self.assertNotIn('+1 shared Heart per goal', output)
                        path_pairs = {2: ('SPRING', 'TRIAL'), 4: ('CACHE', 'CAPTAIN'),
                                      6: ('SHRINE', 'GAUNTLET'), 8: ('REFUGE', 'SUMMIT')}
                        for fight_number in forks:
                            left, right = path_pairs[(fight_number-2)%8+2]
                            left_row = next(line for line in output.splitlines()
                                            if line.startswith(f'Left option {fight_number} |'))
                            right_row = next(line for line in output.splitlines()
                                             if line.startswith(f'Right option {fight_number} |'))
                            self.assertIn(f' | {left} |', left_row)
                            self.assertIn(f' | {right} |', right_row)
                        fight_four = next(line for line in output.splitlines()
                                          if line.startswith('Right option 4 |'))
                        self.assertRegex(fight_four, r'Captain .+ x2')
                        gauntlet = next(line for line in output.splitlines()
                                      if line.startswith('Right option 6 |'))
                        self.assertRegex(gauntlet, r'Captain .+ x2')
                        self.assertIn('Path SHRINE | Both players at 0% now', output)
                        self.assertIn('Preview choice | SPRING | Hearts ', output)
                        self.assertRegex(output, r'Preview choice \| CACHE \| Hearts (\d+) to (\d+)')
                        stocks = re.findall(r'Preview choice \| CACHE \| Hearts (\d+) to (\d+)', output)
                        self.assertEqual(len(stocks), len([n for n in forks if n%8==4]))
                        self.assertTrue(all(int(b)==int(a)+1 for a,b in stocks))
                        if goals == 'off':
                            self.assertIn('Goals off | Wins earn the full path reward', output)
                            self.assertIn('Path CAPTAIN | +2 Hearts for a win', output)
                            self.assertIn('Path GAUNTLET | +3 Hearts for a win', output)
                            if length>7:
                                self.assertIn('Path SUMMIT | Both players return to 0% damage for a win | No Hearts', output)
                        else:
                            self.assertIn('Path TRIAL | +1 Heart for meeting its goal', output)
                            self.assertIn('Path CAPTAIN | +1 Heart for a win | +1 more for the goal', output)
                            self.assertIn('Path GAUNTLET | +2 Hearts for a win | +1 more for the goal', output)
                            if length>7:
                                self.assertIn('Path SUMMIT | Both players return to 0% damage for meeting its goal | No Hearts', output)

    def test_off_removes_goal_income_but_keeps_market_hearts(self):
        spec = '7-easy-33811-curated-vanilla-curated-themed-off-boss-roguelike'
        route = self.preview('--route', spec)
        self.assertIn('Goals off', route)
        self.assertNotIn('No bonus Hearts', route)
        self.assertNotIn('per earned goal', route)
        self.assertIn('After fight 1 | Coins 3', route)
        self.assertIn('After fight 3 | Coins 5', route)
        self.assertIn('Spare Heart | 0 coins', route)

    def test_roguelike_preview_shows_both_markets_and_its_simulated_choice(self):
        spec = BASE + '-roguelike'
        route = self.preview('--route', spec)
        self.assertIn('Income | +3 coins for the opener | +1 per later Rest | +2 per earned goal', route)
        self.assertIn('After fight 1 | Coins 5', route)
        self.assertEqual(route.count('Shop offer 1 | '), 3)
        self.assertEqual(route.count('Shop offer 2 | '), 3)
        self.assertEqual(route.count('Shop offer 3 | '), 3)
        self.assertEqual(route.count('Event option 1 | '), 3)
        self.assertEqual(route.count('Event option 2 | '), 3)
        self.assertEqual(route.count('Preview choice | Left branch (Shop)'), 3)
        self.assertEqual(route.count('Preview choice | Shop option 4: Save coins'), 3)
        self.assertRegex(route, r'Shop offer 1 \| .+ \| [0-9]+ coins \| .+')
        self.assertRegex(route, r'Event option 1 \| .+ \| [0-9]+ coins \| .+')
        self.assertEqual(route.count('Left branch | Shop'), 3)
        self.assertEqual(route.count('Right branch | Event | '), 3)
        # Check concrete campaign choices independently of the CLI renderer.
        self.assertIn('Shop offer 1 | Herbal Tea | 3 coins | Survivors heal 10%', route)
        self.assertIn('Shop offer 2 | Shared Heart | 5 coins | Using a Heart also heals', route)
        self.assertIn('Right branch | Event | Cursed Altar', route)
        self.assertIn('Event option 1 | Soul Tax | 0 coins | +2 Hearts', route)
        self.assertIn('After fight 3 | Coins 7', route)
        for length, seed in ((7, 1), (13, 23), (25, 42)):
            other = f'{length}-easy-{seed}-home-vanilla-curated-themed-teamwork-elite-roguelike'

            def offers(command):
                return [line for line in self.preview(command, other).splitlines()
                        if line.startswith(('Shop offer ', 'Right branch | Event | ', 'Event option '))]

            detail = offers('--route')
            self.assertEqual(len(detail), 6 * (length//2))
            self.assertEqual(offers('--challenges'), detail)
            self.assertNotIn('Take coins', detail[-1])

    def test_roguelike_forge_and_captain_bounty_are_public_without_phantom_income(self):
        for goals in ('off', 'classic'):
            spec = f'7-hard-33811-curated-competitive-off-shuffle-{goals}-elite-roguelike'
            for command in ('--route', '--challenges'):
                with self.subTest(goals=goals, command=command):
                    output = self.preview(command, spec)
                    self.assertEqual(output.count('Right branch | Event | Star Forge'), 1)
                    self.assertIn('Event option 1 | Coin Charm |', output)
                    self.assertIn('Event option 2 | Rescue Bell |', output)
                    right_four = next(line for line in output.splitlines()
                                      if line.startswith('Right option 4 |'))
                    self.assertRegex(right_four, r'Captain .+ x2')
                    self.assertIn('Bounty +2 coins on a confirmed win', right_four)
                    self.assertNotIn('Bounty', '\n'.join(line for line in output.splitlines()
                                                         if line.startswith('Fight ')))
                    if goals == 'off':
                        balances = {}
                        for line in output.splitlines():
                            match = re.match(r'After fight (\d+) \| Coins (\d+)', line)
                            if match:
                                balances[int(match.group(1))] = int(match.group(2))
                        self.assertEqual(balances[4], balances[3] + 1)

    def test_seeded_forge_appears_once_before_the_final_fork(self):
        cases = ((7, 33811, (4,)), (13, 33811, (4,)), (25, 33811, (16,)),
                 (7, 1, (2,)), (7, 0, ()), (7, 3, ()))
        for length, seed, expected in cases:
            spec = (f'{length}-easy-{seed}-curated-competitive-off-shuffle-off-elite-roguelike')
            with self.subTest(length=length, seed=seed):
                lines = self.preview('--route', spec).splitlines()
                actual = []
                for index, line in enumerate(lines):
                    if line == 'Right branch | Event | Star Forge':
                        right = next(row for row in reversed(lines[:index])
                                     if row.startswith('Right option '))
                        actual.append(int(right.split()[2]))
                self.assertEqual(tuple(actual), expected)
                self.assertLessEqual(len(actual), 1)
                self.assertTrue(all(fight < length-2 for fight in actual))


    def test_classic_challenge_preview_output_stays_unchanged(self):
        expected = (
            'Classic Easy | 7 fights | Seed 33811 | +1 shared Heart per goal\n'
            'Stages Curated | AI Competitive | Items Off | Lineup Shuffle | Goals Classic | Finale Elite\n'
            'Fight 1 | Dream Land | Stand Together | Both players must survive\n'
            'Fight 5 | Battlefield | Guard P2 | P2 survives with +25% max\n'
        )
        self.assertEqual(self.preview('--challenges', '7-easy-33811'), expected)


if __name__ == '__main__':
    unittest.main()
