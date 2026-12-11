import unittest
from spechthub.model import demo_profile


class DemoProfileTests(unittest.TestCase):
    def test_consumers_cannot_mutate_future_snapshots(self):
        snapshot = demo_profile()
        snapshot["trophies"][0]["count"] = 999
        self.assertEqual(demo_profile()["trophies"][0]["count"], 48)

    def test_games_have_valid_completion_percentages(self):
        for game in demo_profile()["games"]:
            self.assertTrue(0 <= game["progress"] <= 100)
