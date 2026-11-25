"""Check the Hometown forward grid against EA's virtual road and stock Corvette sizes."""

from itertools import combinations
import math
from pathlib import Path
import re
import runpy
import struct


def reference():
    lab = Path(__file__).resolve().parent
    files = runpy.run_path(str(lab / "check-grid-build.py"))
    data = files["DATA"]
    path = data / "gamedata/tracks/trk000/tr00.col"
    col = path.read_bytes()
    assert struct.unpack_from("<4sIII", col) == (b"COLL", 11, len(col), 4)
    # COL table offsets are relative to +16. Chunk type 15 is virtual road.
    start = 16 + struct.unpack_from("<I", col, 28)[0]
    size, kind, rows = struct.unpack_from("<IHH", col, start)
    assert kind == 15 and size == 8 + rows * 36 and start + size <= len(col)
    fedata = files["viv_file"](data / "gamedata/carmodel/corv/car.viv", b"fedata.eng")
    length, width = map(float, re.findall(rb"(\d+\.\d+) in\.", fedata)[:2])
    assert (length, width) == (179.1, 73.6)
    radius = math.hypot(length, width) * 0.0254 / 2
    return col[start + 8:start + size], radius


def observe_slot(road, slot):
    anchor = slot % 8
    segment = 1 + 3 * anchor
    start = segment * 36
    row = road[start:start + 36]
    # 42bb25/42bb40 select the +1b/+17 side. The stock lanes sit halfway
    # between the center line and the relevant road edge.
    right = slot % 2 != 0
    if slot >= 8:
        right = not right
    edge = row[0x1b if right else 0x17] * .5
    lateral = edge * (.5 if right else -.5)
    center = [coord / 65536 for coord in struct.unpack_from("<3i", row)]
    # 4a0aa0 reads and normalizes this local basis before transforming
    # the fixed-point offset into world coordinates.
    axis = struct.unpack_from("<3b", row, 0x18)
    norm = math.hypot(*axis)
    assert norm > 0 and axis[1] == 0
    position = [c + lateral * a / norm for c, a in zip(center, axis)]
    return segment, int(lateral * 65536), edge - abs(lateral), position


def clearance(positions):
    road, radius = reference()
    edge = math.inf
    horizontal = []
    for slot, (segment, lateral, forward, x, _, z) in positions.items():
        expected_segment, expected_lateral, edge_distance, expected_position = observe_slot(road, slot)
        assert (segment, lateral, forward) == (expected_segment, expected_lateral, 0), (slot, positions[slot])
        assert math.dist((x, z), (expected_position[0], expected_position[2])) < .01, (slot, positions[slot])
        edge = min(edge, edge_distance - radius)
        horizontal.append((x, z))
    separation = min(math.dist(a, b) - 2 * radius for a, b in combinations(horizontal, 2))
    assert edge > 0 and separation > 0, (edge, separation)
    return {"minEdgeClearanceM": edge, "minCarSeparationM": separation}


if __name__ == "__main__":
    road, _ = reference()
    for players in (8, 9, 16):
        expected = {}
        for slot in range(players):
            segment, lateral, _, position = observe_slot(road, slot)
            expected[slot] = [segment, lateral, 0, *position]
        print(players, clearance(expected))
