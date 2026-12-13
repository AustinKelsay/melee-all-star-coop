import json
from pathlib import Path
import tempfile
import unittest

from native.diagnostics import details, export
from native.invite import campaign_name, classic_settings, invite, parse, matching_reply


class CampaignModes(unittest.TestCase):
    SDP = 'v=0\r\nm=application 9 UDP/DTLS/SCTP webrtc-datachannel\r\n'
    SETTINGS = '7-easy-33811-curated-competitive-off-shuffle-classic-elite'

    def test_adventure_and_roguelike_are_full_settings_only_tenth_field_modes(self):
        for mode in ('adventure', 'roguelike'):
            spec = f'{self.SETTINGS}-{mode}'
            self.assertEqual(classic_settings(spec), spec)
            self.assertEqual(campaign_name(spec), mode.title())

        # Existing compact forms retain their exact spelling and default to Classic.
        for spec in ('7-easy-42', self.SETTINGS):
            self.assertEqual(classic_settings(spec), spec)
            self.assertEqual(campaign_name(spec), 'Classic')

        for invalid in (
            '7-easy-42-adventure',
            f'{self.SETTINGS}-classic',
            f'{self.SETTINGS}-Adventure',
            f'{self.SETTINGS}-roguelike-extra',
            f'{self.SETTINGS}-adventure-extra',
        ):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                classic_settings(invalid)

    def test_captains_lineup_round_trips_for_each_campaign_and_peer_direction(self):
        for campaign in ('classic', 'adventure', 'roguelike'):
            spec = self.SETTINGS.replace('-shuffle-', '-captains-')
            if campaign != 'classic':
                spec += f'-{campaign}'
            with self.subTest(campaign=campaign):
                self.assertEqual(classic_settings(spec), spec)
                self.assertEqual(campaign_name(spec), campaign.title())
                for reply in (False, True):
                    code = invite(self.SDP, 'stamp', True, False, reply, spec)
                    self.assertEqual(parse(code, 'stamp', reply)[3], spec)
                self.assertEqual(matching_reply(code, 'stamp',
                                                (True, False, spec, False, False)), self.SDP)

        for lineup in ('Captains', 'captain', 'themed-captains'):
            invalid = self.SETTINGS.replace('-shuffle-', f'-{lineup}-')
            with self.subTest(lineup=lineup), self.assertRaises(ValueError):
                classic_settings(invalid)

    def test_private_invites_round_trip_mode_and_existing_peer_parity(self):
        for campaign in ('adventure', 'roguelike'):
            spec = f'{self.SETTINGS}-{campaign}'
            for reply in (False, True):
                code = invite(self.SDP, 'stamp', True, False, reply, spec,
                              walk=True, team=True)
                self.assertEqual(parse(code, 'stamp', reply, with_team=True),
                                 (self.SDP, True, False, spec, True, True))

            current = (True, False, spec, True, True)
            self.assertEqual(matching_reply(code, 'stamp', current), self.SDP)
            other = 'roguelike' if campaign=='adventure' else 'adventure'
            for changed in (
                (True, False, self.SETTINGS, True, True),
                (True, False, f'{self.SETTINGS}-{other}', True, True),
                (True, False, spec.replace('33811','33812'), True, True),
                (True, False, spec, False, True),
                (True, False, spec, True, False),
                (False, False, spec, True, True),
                (True, True, spec, True, False),
            ):
                with self.subTest(changed=changed), self.assertRaisesRegex(ValueError, 'another mode'):
                    matching_reply(code, 'stamp', changed)

    def test_diagnostic_labels_show_campaign_and_route_decision_screen(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            state = {
                'stage': 'connecting',
                'classic': f'{self.SETTINGS}-adventure',
            }
            (root / '.local').mkdir()
            (root / '.local' / 'last-host.json').write_text(json.dumps(state))
            report = export(root, 'host', root / 'report.txt').read_text()
            self.assertIn('Adventure  ' + state['classic'], report)

            logs = root / 'logs'
            logs.mkdir()
            (logs / 'port.log').write_text('')
            (logs / 'output').write_text('play: screen 7 ballot 4\n')
            self.assertIn('Last screen  Route decision', details(logs))


if __name__ == '__main__':
    unittest.main()
