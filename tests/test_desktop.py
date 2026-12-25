"""Exercise the desktop entry without opening a display or touching controller devices."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class Shortcut(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.launch = self.root / 'tools/desktop/launch'
        self.launch.parent.mkdir(parents=True)
        shutil.copy(ROOT/'tools/desktop/launch', self.launch)
        shutil.copy(ROOT/'Makefile', self.root)
        (self.root/'.local').mkdir()
        self.env = dict(PATH=f"{self.root}/bin:{os.environ['PATH']}", HOME=str(self.root),
                        COOP_VIRTUAL='1', DISPLAY=':780')
        self.script('bin/pgrep', 'exit 1')
        self.script('bin/zenity', 'exit 1')
        self.script('build/last-heart-menu', 'echo "$PICK"')
        self.script('tools/arena/play.sh', 'echo "${2:-local}|${3:-demo}|${SELECT:-none}|${SANCTUARY:-none}"')

    def script(self, name, body):
        path = self.root/name
        path.parent.mkdir(exist_ok=True, parents=True)
        path.write_text('#!/bin/sh\n'+body+'\n')
        path.chmod(0o755)

    def run_entry(self, choice, *args):
        return subprocess.check_output([self.launch, *args], cwd=self.root, text=True,
                                       env=dict(self.env, PICK=choice), timeout=5).strip()

    def test_gui_default_lock_and_explicit_sdl(self):
        del self.env['COOP_VIRTUAL']
        self.script('.local/remote-env/bin/python', """
            flock -n .local/desktop.lock true && exit 1
            echo "$PYTHONPATH|$*"
        """)
        self.assertEqual(self.run_entry(''), 'tools|-m launcher')
        self.assertEqual(self.run_entry('solo first doubles', '--sdl'), '--solo|7-easy-33811|doubles|walk')
        self.assertEqual(self.run_entry('', '--practice'), '--practice|demo|none|none')
        self.script('bin/pgrep', 'exit 0')
        blocked = subprocess.run([self.launch], env=self.env, capture_output=True, timeout=3)
        self.assertNotEqual(blocked.returncode, 0)
        self.assertFalse(blocked.stdout)

    def test_native_home_default_and_full_launcher_fallback(self):
        del self.env['COOP_VIRTUAL']
        self.script('build/last-heart-home', 'exit 1')
        self.script('.local/remote-env/bin/python', """
            echo "$*"
            if [ "$2" = launcher.home ]; then exit "${PICK:-0}"; fi
        """)
        self.assertEqual(self.run_entry(''), '-m launcher')
        for name in ['home', 'native']:
            self.script('.local/host/'+name+'.version', 'current')
        self.assertEqual(self.run_entry(''), '-m launcher.home')
        self.assertEqual(self.run_entry('10'), '-m launcher.home\n-m launcher')
        self.assertEqual(self.run_entry('','--launcher'), '-m launcher')

    def test_routes(self):
        self.assertEqual(self.run_entry('solo first doubles'), '--solo|7-easy-33811|doubles|walk')
        self.assertEqual(self.run_entry('classic classic grid'), 'local|13-normal-random|grid|walk')
        self.assertIn('teamwork-boss|doubles|walk', self.run_entry('classic boss doubles'))
        self.assertEqual(self.run_entry('play'), 'local|demo|none|none')
        self.assertEqual(self.run_entry('', '--practice'), '--practice|demo|none|none')
        self.assertEqual(self.run_entry(''), '')

    def test_fullscreen_follows_the_menu_only(self):
        self.script('tools/arena/play.sh', 'echo "${COOP_FULLSCREEN:-0}|${SELECT:-none}|${3:-demo}"')
        self.assertEqual(self.run_entry('fullscreen solo first doubles'), '1|doubles|7-easy-33811')
        self.assertEqual(self.run_entry('fullscreen classic classic grid'), '1|grid|13-normal-random')
        self.assertEqual(self.run_entry('fullscreen play'), '1|none|demo')
        self.assertEqual(self.run_entry('solo first grid'), '0|grid|7-easy-33811')

    def test_campaign_dispatch_and_inherited_mode(self):
        self.script('bin/make', 'printf "%s\\n" "${MODE-unset}|$*"')
        self.env['MODE'] = 'stray'
        self.assertEqual(self.run_entry('solo classic grid'), 'unset|-s --no-print-directory solo SELECT=grid')
        self.assertEqual(self.run_entry('solo first doubles adventure'), 'unset|-s --no-print-directory solo SELECT=doubles ROUTE=first MODE=adventure')
        self.assertEqual(self.run_entry('classic boss grid roguelike'), 'unset|-s --no-print-directory classic SELECT=grid ROUTE=boss MODE=roguelike')
        self.assertEqual(self.run_entry('play'), 'unset|-s --no-print-directory play')
        self.assertEqual(self.run_entry('', '--practice'), 'unset|-s --no-print-directory practice')
        rejected = subprocess.run([self.launch], cwd=self.root, env=dict(self.env, PICK='solo first grid unexpected'), capture_output=True)
        self.assertEqual(rejected.returncode, 2)

    def test_menu_return_keeps_the_choice_and_lock_for_one_visit(self):
        self.script('build/last-heart-menu', """
            case $COOP_MENU_LAST in
                '') echo "$PICK" ;;
                "$PICK") echo "classic first grid adventure" ;;
                "classic first grid adventure") exit 0 ;;
                *) exit 1 ;;
            esac
        """)
        self.script('tools/arena/play.sh', """
            echo "${COOP_FULLSCREEN:-0}|${SELECT:-none}|${3:-demo}"
            if [ "$COOP_APP_MENU" = 1 ]; then
                flock -n .local/desktop-test-780.lock true && exit 1
                echo menu >&8
            fi
        """)
        self.env['COOP_MENU_LAST']='stray'
        output=self.run_entry('fullscreen solo boss doubles roguelike').splitlines()
        self.assertEqual(len(output),2)
        self.assertTrue(output[0].startswith('1|doubles|7-') and output[0].endswith('-roguelike'))
        self.assertTrue(output[1].startswith('0|grid|7-easy-33811-') and output[1].endswith('-adventure'))
        # Rehearsal and assisted practice always return to the desktop.
        self.env['COOP_APP_MENU']='1'
        self.assertEqual(self.run_entry('play'), '0|none|demo')
        self.assertEqual(self.run_entry('', '--practice'), '0|none|demo')

    def test_rehearsal_probe_requires_virtual_inputs(self):
        env = dict(self.env, COOP_TEST_DESKTOP='1', PICK='solo first doubles')
        del env['COOP_VIRTUAL']
        probe = subprocess.run([self.launch], env=env, capture_output=True, timeout=3)
        self.assertEqual(probe.returncode, 2)
        self.assertFalse(probe.stdout)

    def test_single_room_and_relaunch(self):
        self.script('tools/arena/play.sh', 'echo open; read -r close')
        with subprocess.Popen([self.launch], cwd=self.root, env=dict(self.env,PICK='solo first grid'),
                              text=True, stdin=subprocess.PIPE, stdout=subprocess.PIPE) as game:
            try:
                self.assertEqual(game.stdout.readline(), 'open\n')
                self.assertEqual(self.run_entry('classic first grid'), '')
            finally:
                game.communicate('close\n', timeout=3)
        self.script('tools/arena/play.sh', 'echo reopened')
        self.assertEqual(self.run_entry('solo classic grid'), 'reopened')
