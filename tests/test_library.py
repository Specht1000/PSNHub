from datetime import datetime, timezone
import io
import json
from types import SimpleNamespace as Obj
import unittest
from unittest.mock import patch

from psnawp_api.models.trophies.trophy_constants import PlatformType, TrophyType
from spechthub import credentials, psn_bridge
from spechthub.tracker import TrophyTracker
from test_tracker import Client


class LibraryTests(unittest.TestCase):
    def test_library_lists_every_title_in_chunks(self):
        client = Client()
        client.titles = client.titles * 20  # 60 titles
        messages = []
        TrophyTracker(client).refresh(messages.append)
        library = [m for m in messages if m["kind"] == "library"]
        self.assertTrue(library[0]["reset"])
        self.assertFalse(any(m["reset"] for m in library[1:]))
        self.assertEqual(sum(len(m["titles"]) for m in library), 60)
        self.assertEqual({t["platform"] for t in library[0]["titles"]}, {"PS3", "PS4", "PS5"})

    def test_title_trophies_include_locked_trophies_and_reject_bad_ids(self):
        earned = Obj(trophy_id=0, trophy_name="Won", trophy_detail="d", trophy_type=TrophyType.GOLD, earned=True,
                     earned_date_time=datetime(2026, 1, 2, tzinfo=timezone.utc), trophy_earn_rate=12.5)
        locked = Obj(trophy_id=1, trophy_name=None, trophy_type=TrophyType.BRONZE, earned=False, earned_date_time=None)
        class C:
            def trophies(self, identifier, target, *, include_progress, trophy_group_id):
                assert target is PlatformType.PS5 and trophy_group_id == "all"
                return [earned, locked]
        tracker = TrophyTracker(C())
        result = tracker.title_trophies("NPWR12345_00", "PS5")
        self.assertEqual([t["earned"] for t in result], [True, False])
        self.assertEqual(result[0]["rate"], 12.5)
        self.assertEqual(result[1]["name"], "Hidden trophy")
        self.assertEqual(result[1]["earnedAt"], "")
        with self.assertRaises(ValueError):
            tracker.title_trophies("NPWR1\nrefresh", "PS5")


class StoredLoginTests(unittest.TestCase):
    def run_watch(self, first_line):
        out = io.StringIO()
        with patch("sys.stdin", io.StringIO(first_line + "\n")), patch("sys.stdout", out), patch("sys.argv", ["x", "--watch"]):
            code = psn_bridge.main()
        return code, [json.loads(line) for line in out.getvalue().splitlines()]

    def test_missing_saved_login_never_contacts_psn(self):
        with patch.object(credentials, "load", return_value=""), patch("psnawp_api.PSNAWP") as api:
            code, messages = self.run_watch(psn_bridge.STORED)
        self.assertEqual(code, 2)
        self.assertEqual(messages, [{"kind": "error", "error": "no_saved_login"}])
        api.assert_not_called()

    def test_rejected_saved_login_is_forgotten_without_leaking(self):
        from psnawp_api.core import PSNAWPAuthenticationError
        secret = "s" * 64
        with patch.object(credentials, "load", return_value=secret), patch.object(credentials, "forget") as forget, \
                patch("psnawp_api.PSNAWP", side_effect=PSNAWPAuthenticationError(secret)):
            code, messages = self.run_watch(psn_bridge.STORED)
        self.assertEqual(code, 1)
        forget.assert_called_once()
        self.assertNotIn(secret, json.dumps(messages))


if __name__ == "__main__":
    unittest.main()
