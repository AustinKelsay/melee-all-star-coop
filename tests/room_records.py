"""Check both real probe streams from the paired-room test, without opening a career."""
from pathlib import Path

from records import parse_record


def records(log):
    lines = [line for line in Path(log).read_bytes().splitlines() if line.startswith(b"record:")]
    assert lines
    for line in lines:
        fields = line.split()
        assert fields[:2] == [b"record:", b"v13"] and len(fields) == 42, line
        f = parse_record(line)
        assert f is not None, line
        # The fixture sends 10% and one KO per seat. These are fight deltas,
        # including after a retry, with deaths derived from confirmed survivors.
        assert f.p1_deaths + f.p2_deaths + f.survivors == 2, line
        assert list(map(int, fields[30:])) == [1, 1, 10, 0, f.p1_deaths, 1, 10, 0, f.p2_deaths, 9, 20, 0], line
        assert (f.p1, f.p2) == ((9, 20) if f.victory else (-1, -1))
        yield f


rush = list(records("build/walk-7-normal-42-competitive-dynamic+-off-captains-classic-boss-bossrush-off-std-all-standard.log"))
assert all((f.campaign, f.boss_mode, f.pro_speed, f.upgrades) == (3, 2, 0, 0) for f in rush)
assert {f.guest for f in rush if f.victory} == {0, 1}
assert any(not f.survivors for f in rush)
rogue = list(records("build/room-roguelike-walk.log"))
assert {f.guest for f in rogue if f.campaign == 2 and f.upgrades == 1 and not f.victory} == {0, 1}
print("PASS v13 paired probe records, retries, picks and incomplete builds")
