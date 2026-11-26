"""Check that EA role flags classify vehicles independently of table order."""

import unittest

from pursuit_roles import role_of, verify_roles


class PursuitRolesTest(unittest.TestCase):
    def test_mixed_roles_with_traffic_before_ai_police(self):
        vehicles = {
            **{row: (1, 0x1, 0x05) for row in range(12)},
            **{row: (12, 0x9, 0x24) for row in range(12, 16)},
            **{row: (59, 0x4, 0x12) for row in range(16, 56)},
            **{row: (500, 0x8, 0x22) for row in range(56, 58)},
        }
        roles = verify_roles(vehicles, (12, 4, 0, 2), {13, 14, 15, 16})
        self.assertEqual(roles[18], "traffic")
        self.assertEqual(roles[57], "ai-police")

    def test_contradictory_role_flags_are_rejected(self):
        with self.assertRaises(AssertionError):
            role_of(0x4, 0x22)

    def test_ai_runner_is_not_police(self):
        self.assertEqual(role_of(0x2, 0x0b), "ai-runner")


if __name__ == "__main__":
    unittest.main()
