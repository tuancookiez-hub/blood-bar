"""Check the album tint along the pulled strand in logical bar coordinates."""
from pathlib import Path
from math import hypot
import unittest


def smooth(a, b, x):
    t = min(1, max(0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


def tint(x, y, foot, tip, height):
    # Music spans [-80, 80], with the bar edge at y=0.
    island = smooth(5, -7, abs(x) - 80)
    rim = smooth(-20, -4, y)
    if height <= -6:
        return island * rim
    tall = 8 + height
    h = min(1, max(0, (8 - y) / tall))
    axis = foot + (tip - foot) * h * h
    far = min(1, height / 66)
    neck = 9 - 6.8 * far + 24 * (1 - h) ** 3
    bead = (3 + 3.5 * far) * smooth(.62, .96, h)
    d = (hypot(x - axis, y - (8 - tall * h)) - neck - bead) * (.75 + .25 * h)
    thread = smooth(5, -7, abs(foot) - 80) * (1 - smooth(1, 12, d))
    return thread * (1 - rim) + island * rim


class AlbumTint(unittest.TestCase):
    def test_shader_uses_continuous_mask(self):
        shader = (Path(__file__).resolve().parents[1] / "win/blood.hlsl").read_text()
        self.assertNotIn("step(T.y - 5, p.y)", shader)
        self.assertIn("lerp(foot * strandMask, island, rim)", shader)

    def test_no_colour_jump_at_old_cutoff(self):
        for height in (10, 24, 40, 65):
            for y in (-5.01, -5, -4.99, -height):
                self.assertAlmostEqual(tint(0, y, 0, 0, height), 1)

    def test_leaning_tip_takes_its_foot_colour(self):
        self.assertEqual(tint(95, -50, 52, 95, 50), 1)
        self.assertEqual(tint(63, -50, 106, 63, 50), 0)

    def test_panel_and_neighbour_keep_their_colour(self):
        self.assertEqual(tint(0, -35, 0, 0, -12), 0)
        self.assertEqual(tint(120, 5, 0, 0, 40), 0)


if __name__ == "__main__":
    unittest.main()
