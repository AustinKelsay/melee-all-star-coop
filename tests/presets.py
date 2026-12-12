"""Cross-check all Classic rule combinations in invitations and the C++ route preview."""
from itertools import product
from subprocess import check_output

from native.invite import classic_settings, invite, parse


def check(spec, length, lineup, goals, finale):
    sdp = 'v=0\r\nm=application 9 UDP/DTLS/SCTP webrtc-datachannel\r\n'
    for reply in (False, True):
        token = invite(sdp, 'build', False, False, reply, spec)
        assert parse(token, 'build', reply)[3] == spec, spec
    rows = check_output(['build/rehearse', '--route', spec], text=True).splitlines()[2:]
    assert len(rows) == length and 'Final Destination' in rows[-1], spec
    assert sum('Themed duo' in row for row in rows) == (length//3 if lineup == 'themed' else 0), spec
    assert sum('has 2 stocks' in row for row in rows) == int(finale == 'encore'), spec
    assert sum('Both rivals have 2 stocks' in row for row in rows) == int(finale == 'boss'), spec
    if finale == 'boss':
        assert 'Boss Duo | Both rivals have 2 stocks' in rows[-1], spec
    if finale == 'encore':
        assert 'has 2 stocks' in rows[-1], spec
    challenges = ('Stand Together', 'Guard P1', 'Guard P2', 'Light Feet', 'Quick Clear',
                  'Fast Friends', 'Cover Me', 'Double Guard', 'One-Two', 'Split KOs', 'Tag Team', 'Full Credit')
    offers = [i for i, row in enumerate(rows) if any(goal in row for goal in challenges)]
    assert len(offers) == (0 if goals == 'off' else length//3), spec
    assert all(i < length-1 for i in offers), spec
    assert all(b-a >= 2 for a, b in zip(offers, offers[1:])), spec


def main():
    options = product(('7', '13', '25'), ('easy', 'normal', 'hard', 'veryhard'),
                      ('curated', 'home', 'competitive'), ('competitive', 'progressive', 'vanilla'),
                      ('off', 'curated', 'classic'), ('shuffle', 'themed'),
                      ('classic', 'teamwork', 'off', 'doubles'), ('elite', 'encore', 'boss'))
    count = 0
    for length, difficulty, stages, ai, items, lineup, goals, finale in options:
        seed = ('33811', '0', '4294967295')[count % 3]
        spec = classic_settings('-'.join((length, difficulty, seed, stages, ai, items, lineup, goals, finale)))
        check(spec, int(length), lineup, goals, finale)
        count += 1
    print(f'PASS {count} Classic presets through both invite directions and the route preview')


if __name__ == '__main__':
    main()
