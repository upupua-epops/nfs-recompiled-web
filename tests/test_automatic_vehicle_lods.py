"""Exercise LOD analysis and cache transactions without EA assets or Blender."""
from hashlib import sha256
import json
from pathlib import Path
import struct
import sys
from tempfile import TemporaryDirectory
from subprocess import CompletedProcess
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from car_addons import FCE_HEADER, FCE_TABLES, write_viv
import automatic_vehicle_lods as lod


CANONICAL = (":HB", ":HLFW", ":HRFW", ":HLRW", ":HRRW", ":MB", ":MLFW", ":MRFW", ":MLRW", ":MRRW", ":LB", ":TB")


def shape(triangles, names=CANONICAL):
    header = bytearray(FCE_HEADER)
    tables = [bytearray() for _ in FCE_TABLES]
    vertices = faces = 0
    for slot, count in enumerate(triangles):
        name = names[slot].encode("ascii")
        header[0xe04+64*slot:0xe04+64*slot+len(name)] = name
        for key, value in zip(lod.PART_RANGES, (vertices, 3, faces, count)):
            struct.pack_into("<I", header, key+slot*4, value)
        vertex = struct.pack("<9f", 0., 0., 0., 1., 0., 0., 0., 1., 0.)
        triangle = struct.pack("<14I", 0, 0, 1, 2, *([0]*10))
        for index, contents in enumerate((vertex, bytes(36), triangle*count, bytes(96), bytes(36), bytes(36))):
            tables[index].extend(contents)
        vertices += 3
        faces += count
    struct.pack_into("<3I", header, 4, faces, vertices, 1)
    struct.pack_into("<I", header, 0xf8, len(triangles))
    position = 0
    for index, table in enumerate(tables):
        struct.pack_into("<I", header, 0x10+index*4, position)
        position += len(table)
    return bytes(header)+b"".join(tables)


HIGH = [200]*5
REDUCED = [120]*5+[240, 24]


def viv(slots, texture=b"synthetic-atlas"):
    return write_viv({"car.fce":("car.fce", shape(slots)), "car00.tga":("car00.tga", texture),
                      "carp.txt":("carp.txt", b"preserved")})


class AutomaticLodTest(unittest.TestCase):
    def test_planning(self):
        for layout in (HIGH, HIGH+[200]*5+[240, 24], HIGH+[240]*5+[700, 24]):
            self.assertTrue(lod.needs_lod(shape(layout), lod.DEFAULT_BUDGETS))
        self.assertFalse(lod.needs_lod(shape(HIGH+REDUCED), lod.DEFAULT_BUDGETS))

    def test_candidate_identity(self):
        original = viv(HIGH)
        lod.verify_archive(original, viv(HIGH+REDUCED), ["car.fce"], lod.DEFAULT_BUDGETS, "sample")
        with self.assertRaisesRegex(ValueError, "original slot"):
            lod.verify_archive(original, viv([201,*HIGH[1:]]+REDUCED),
                               ["car.fce"], lod.DEFAULT_BUDGETS, "sample")

    def test_auxiliary_geometry_does_not_count_as_lods(self):
        names = CANONICAL[:5] + (":OC", ":ORM", ":OLM", ":ORB", ":OLB", ":OH", ":OD")
        auxiliary = [10, 11, 12, 13, 14, 15, 16]
        original = shape(HIGH+auxiliary, names)
        self.assertEqual(lod.counts(original), [1000,0,0,0])
        staged = shape(HIGH+REDUCED+auxiliary, CANONICAL+names[5:])
        lod.verify_geometry(original, staged, lod.DEFAULT_BUDGETS)
        with self.assertRaisesRegex(ValueError, "original slot"):
            lod.verify_geometry(original, shape(HIGH+REDUCED+auxiliary[::-1], CANONICAL+names[5:]),
                                lod.DEFAULT_BUDGETS)

    def test_empty_wheel_is_not_functional(self):
        broken = shape(HIGH + [120, 120, 120, 120, 0, 240, 24])
        self.assertFalse(lod.functional_levels(broken))
        self.assertTrue(lod.needs_lod(broken, lod.DEFAULT_BUDGETS))

    def test_legacy_native_labels(self):
        names = CANONICAL[:5] + (":MB", ":MFLW", ":MFRW", ";MRLW", ":MRRW", ":LB", "tiny body")
        self.assertTrue(lod.functional_levels(shape(HIGH+REDUCED, names)))

    def test_legacy_tiny_survives_five_part_sources(self):
        legacy_tiny = shape(HIGH+[22], CANONICAL[:5]+("TINY BODY",))
        self.assertEqual(lod.counts(legacy_tiny), [sum(HIGH), 0, 0, 22])
        self.assertEqual(lod.extra_slots(legacy_tiny), [])

    def test_legacy_labelled_high_copies_are_detected_as_ineffective(self):
        legacy_high = [":OD", ":HLFW", ":HRFW", ":HLRW", ":HRRW"]
        original = shape(HIGH+HIGH+[sum(HIGH), 18, 22],
                         legacy_high+legacy_high+["SMALL BODY", "TINY BODY", ":OL"])
        self.assertEqual(lod.extra_slots(original), [12])
        self.assertEqual(lod.counts(original)[:3], [sum(HIGH)] * 3)
        self.assertFalse(lod.functional_levels(original))
        legacy_medium = shape(HIGH+REDUCED, CANONICAL[:5]+(
            "MEDIUM ESPRIT V8", *CANONICAL[6:10], ":SB", ":TB"))
        self.assertTrue(lod.functional_levels(legacy_medium))

    def test_missing_levels_cannot_be_waived_by_keep(self):
        with TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root/"exceptions.json").write_text(json.dumps(
                {"a999":{"keep":True,"reason":"old exception"}}))
            with patch.object(lod, "blender_path", return_value=None):
                _, decisions = lod.prepare_lods({"a999":(viv(HIGH),False)}, root)
                self.assertEqual(decisions["a999"]["status"], "pending")
                self.assertEqual(decisions["a999"]["membersPending"], ["car.fce"])
                self.assertEqual(decisions, json.loads((root/"last-import.json").read_text()))

    def test_empty_cache_modes_without_blender(self):
        missing, valid = viv(HIGH), viv(HIGH+REDUCED)
        items = {"a999":(missing, False), "a998":(valid, False)}
        with TemporaryDirectory() as temporary, patch.object(lod, "blender_path", return_value=None), \
             patch.object(lod.subprocess, "run") as launch:
            root = Path(temporary)
            for mode in ("auto", "off"):
                results, decisions = lod.prepare_lods(items, root, mode)
                self.assertEqual(results, {"a999":missing, "a998":valid})
                self.assertEqual(decisions["a998"]["status"], "kept")
                self.assertEqual(decisions["a999"]["status"], "pending")
                reason = "Blender is required" if mode == "auto" else "--lod=off"
                self.assertIn(reason, decisions["a999"]["reason"])
            with self.assertRaisesRegex(ValueError, "--lod=on.*a999.*Blender is required"):
                lod.prepare_lods(items, root, "on")
            results, _ = lod.prepare_lods({"a998":(valid, False)}, root, "on")
            self.assertEqual(results["a998"], valid)
            launch.assert_not_called()

    def test_off_does_not_start_available_blender_and_on_rejects_failure(self):
        missing = viv(HIGH)
        with TemporaryDirectory() as temporary:
            root = Path(temporary)
            executable = root/"blender"
            executable.write_bytes(b"worker version fixture")
            items = {"a999":(missing, False)}
            with patch.object(lod, "blender_path", return_value=str(executable)), \
                 patch.object(lod.subprocess, "run", return_value=CompletedProcess([], 8)) as launch:
                results, _ = lod.prepare_lods(items, root, "off")
                self.assertEqual(results["a999"], missing)
                launch.assert_not_called()
                with self.assertRaisesRegex(ValueError, "--lod=on.*a999.*exit 8"):
                    lod.prepare_lods(items, root, "on")
                report = json.loads((root/"last-import.json").read_text())
                self.assertEqual(report["a999"]["status"], "pending")
                results, decisions = lod.prepare_lods(items, root, "auto")
                self.assertEqual(results["a999"], missing)
                self.assertEqual(decisions["a999"]["status"], "pending")

    def test_first_run_warm_cache_and_texture_change(self):
        with TemporaryDirectory() as temporary:
            root = Path(temporary)
            executable = root/"blender"
            executable.write_bytes(b"worker version fixture")
            calls = []

            def worker(argv, check):
                request = json.loads(Path(argv[-1]).read_text())
                calls.append(request)
                for task in request:
                    temp = Path(task["work"])
                    from car_addons import parse_viv
                    original = parse_viv((temp/"source.viv").read_bytes(), "sample")
                    asset = viv(HIGH+REDUCED, original["car00.tga"][1])
                    (temp/"candidate.viv").write_bytes(asset)
                    (temp/"result.json").write_text(json.dumps({"members":{"car.fce":{}}}))
                return CompletedProcess(argv, 0)

            assets = {"a999":(viv(HIGH),False),"a998":(viv(HIGH+REDUCED),False)}
            with patch.object(lod, "blender_path", return_value=str(executable)), \
                 patch.object(lod.subprocess, "run", side_effect=worker):
                first, status = lod.prepare_lods(assets, root)
                self.assertEqual(status["a999"]["status"],"generated")
                self.assertEqual(status["a998"]["status"],"kept")
                second, status = lod.prepare_lods(assets, root)
                self.assertEqual(status["a999"]["status"],"cached")
                self.assertEqual(first, second)
                self.assertEqual(len(calls),1)
                self.assertEqual(sha256(second["a999"]).hexdigest(),status["a999"]["sha256"])
                with patch.object(lod, "blender_path", return_value=None):
                    for mode in ("auto", "on", "off"):
                        reused, decisions = lod.prepare_lods(assets, root, mode)
                        self.assertEqual(reused, first)
                        self.assertEqual(decisions["a999"]["status"], "cached")
                _, decisions = lod.prepare_lods(assets, root, "off")
                self.assertEqual(decisions["a999"]["status"], "cached")
                self.assertEqual(len(calls), 1)
                assets["a999"] = (viv(HIGH,b"changed texture"),False)
                _, status = lod.prepare_lods(assets, root)
                self.assertEqual(status["a999"]["status"],"generated")
                self.assertEqual(len(calls),2)
                record = {"a999":{"keep":True,"reason":"approved hand-authored asset"}}
                (root/"exceptions.json").write_text(json.dumps(record))
                assets["a999"] = (viv(HIGH+REDUCED), False)
                retained, status = lod.prepare_lods(assets, root)
                self.assertEqual(retained["a999"],assets["a999"][0])
                self.assertEqual(status["a999"]["status"],"exception")
                self.assertEqual(len(calls),2)


if __name__ == "__main__":
    unittest.main()
