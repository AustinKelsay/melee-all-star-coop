"""Cross-check campaign settings in both invitations and the C++ route preview."""
import sys
from itertools import product
from subprocess import check_output

from native.invite import classic_settings, invite, parse


def check(spec, length, lineup, goals, finale, mode):
    sdp = 'v=0\r\nm=application 9 UDP/DTLS/SCTP webrtc-datachannel\r\n'
    for reply in (False, True):
        token = invite(sdp, 'build', False, False, reply, spec)
        assert parse(token, 'build', reply)[3] == spec, spec
    preview = check_output(['build/rehearse', '--route', spec], text=True, timeout=5).splitlines()
    assert preview[0].startswith(mode.title()+' '), spec
    rows = preview[2:]
    if mode!='classic':
        for side in ('Left', 'Right'):
            branches = [line for line in rows if line.startswith(side+' option ')]
            assert [int(line.split()[2]) for line in branches]==list(range(2,length,2)), spec
            for n,branch in zip(range(2,length,2),branches):
                bounty = mode=='roguelike' and side=='Right' and n in (4,10,16,22)
                leader = ((lineup=='captains' and n%3==0) or
                          (mode=='adventure' and side=='Right' and n%8 in (4,6)) or bounty)
                assert (' | Captain ' in branch and ' x2' in branch)==leader, spec
                assert ('Bounty +2 coins on a confirmed win' in branch)==bounty, spec
                if mode=='adventure':
                    pair={2:('SPRING','TRIAL'),4:('CACHE','CAPTAIN'),6:('SHRINE','GAUNTLET'),0:('SPRING','SUMMIT')}[n%8]
                    assert ' | '+pair[side=='Right']+' | ' in branch, spec
            if side=='Right':
                assert all(('Goal None' in line)==(goals=='off') for line in branches), spec
                if goals!='off':
                    options=[line.split(' | Goal ')[1].split(' / ')[0] for line in branches]
                    assert len(set(options[:3]))==3 and all(a!=b for a,b in zip(options,options[1:])), spec
        forge_positions=[i for i,line in enumerate(rows)
                         if line=='Right branch | Event | Star Forge']
        if mode=='roguelike':
            assert len(forge_positions)<=1, spec
            for pos in forge_positions:
                right=next(line for line in reversed(rows[:pos]) if line.startswith('Right option '))
                fight=int(right.split()[2])
                assert fight < length-2, spec
                offers=rows[pos+1:pos+3]
                assert any('Coin Charm' in line for line in offers), spec
                assert any('Rescue Bell' in line for line in offers), spec
        else:
            assert not forge_positions, spec
        rows = [line for line in rows if line.startswith('Fight ')]
    assert len(rows) == length and 'Final Destination' in rows[-1], spec
    assert sum('Themed duo' in row for row in rows) == (length//3 if lineup != 'shuffle' else 0), spec
    for n,row in enumerate(rows,1):
        assert (' | Captain ' in row and ' x2' in row)==(lineup=='captains' and not n%3), spec
    assert sum('has 2 stocks' in row for row in rows) == int(finale == 'encore'), spec
    assert sum('Both rivals have 2 stocks' in row for row in rows) == int(finale == 'boss'), spec
    if finale == 'boss':
        assert 'Boss Duo | Both rivals have 2 stocks' in rows[-1], spec
    if finale == 'encore':
        assert 'has 2 stocks' in rows[-1], spec
    challenges = ('Stand Together', 'Guard P1', 'Guard P2', 'Light Feet', 'Quick Clear',
                  'Fast Friends', 'Cover Me', 'Double Guard', 'One-Two', 'Split KOs', 'Tag Team', 'Full Credit')
    offers = [i for i, row in enumerate(rows) if any(goal in row for goal in challenges)]
    if mode=='adventure':
        assert all(i%2==0 for i in offers), spec
        assert len(offers)<=length//3 and (not offers or goals!='off'), spec
    else:
        assert len(offers) == (0 if goals == 'off' else length//3), spec
    assert all(i < length-1 for i in offers), spec
    assert all(b-a >= 2 for a, b in zip(offers, offers[1:])), spec


def main(mode):
    options = product(('7', '13', '25'), ('easy', 'normal', 'hard', 'veryhard'),
                      ('curated', 'home', 'competitive'), ('competitive', 'progressive', 'vanilla', 'pro', 'adaptive', 'pro+', 'adaptive+'),
                      ('off', 'curated', 'classic'), ('shuffle', 'themed', 'captains'),
                      ('classic', 'teamwork', 'off', 'doubles'), ('elite', 'encore', 'boss'))
    count = 0
    for length, difficulty, stages, ai, items, lineup, goals, finale in options:
        seed = ('33811', '0', '4294967295')[count % 3]
        spec = classic_settings('-'.join((length, difficulty, seed, stages, ai, items, lineup, goals, finale)))
        if mode!='classic':
            spec=classic_settings(spec+'-'+mode)
        check(spec, int(length), lineup, goals, finale, mode)
        count += 1
    print(f'PASS {count} {mode.title()} presets through both invite directions and the route preview')


if __name__ == '__main__':
    for campaign in sys.argv[1:] or ["classic"]:
        main(campaign)
