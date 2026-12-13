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
        self.assertIn('MODE must be classic, adventure or roguelike',
                      invalid.stdout + invalid.stderr)

    def test_nonclassic_single_fight_is_rejected_before_launch(self):
        for mode in ('adventure', 'roguelike'):
            result = self.make('solo', f'MODE={mode}', 'FIGHT=3')
            self.assertNotEqual(result.returncode, 0)
            self.assertIn('FIGHT', result.stdout + result.stderr)

    def test_play_launcher_bypasses_classic_records_for_nonclassic_specs(self):
        source = (ROOT / 'tools/arena/play.sh').read_text()
        self.assertIn('campaign_mode=classic', source)
        self.assertIn('if [[ $campaign_mode == classic &&', source)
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
        self.assertIn('Spring heals up to 20% each now', output)
        self.assertIn('Trial pays +1 Heart on a win', output)
        self.assertIn('Goals off | Trial wins earn +1 Heart', output)
        self.assertNotIn('No bonus Hearts', output)

        goals_on = self.preview('--route', BASE + '-adventure')
        self.assertIn('Trial pays +1 Heart for its goal', goals_on)
        roguelike = self.preview('--route', BASE + '-roguelike')
        self.assertNotIn('Trial pays', roguelike)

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
