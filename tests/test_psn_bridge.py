import json
from pathlib import Path
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from spechthub.psn_bridge import collect_snapshot, run


class SnapshotTests(unittest.TestCase):
    def test_authenticated_model_maps_to_native_contract(self):
        fixture = json.loads((Path(__file__).parent / "fixtures/profile.json").read_text())
        class Client:
            online_id = fixture["onlineId"]
            def trophy_summary(self):
                return SimpleNamespace(trophy_level=fixture["level"], earned_trophies=SimpleNamespace(**fixture["counts"]))
            def trophy_titles(self, *, limit, page_size):
                self.limit = limit
                self.page_size = page_size
                return [SimpleNamespace(title_name=g["title"], progress=g["progress"]) for g in fixture["games"]]
        client = Client()
        result = collect_snapshot(client)
        result.pop("fetchedAt")
        self.assertEqual(result, fixture)
        self.assertEqual((client.limit, client.page_size), (3, 3))

    def test_missing_token_never_contacts_psn(self):
        with patch("psnawp_api.PSNAWP") as api:
            self.assertEqual(run(""), ({"error": "missing_credentials"}, 2))
            api.assert_not_called()

    def test_failed_authentication_never_exposes_secret(self):
        secret = "x" * 64
        with patch("psnawp_api.PSNAWP", side_effect=RuntimeError(secret)):
            result, code = run(secret)
        self.assertEqual(code, 1)
        self.assertNotIn(secret, json.dumps(result))

    def test_authentication_and_throttling_have_safe_error_identifiers(self):
        from psnawp_api.core import PSNAWPAuthenticationError, PSNAWPTooManyRequestsError
        for error, expected in ((PSNAWPAuthenticationError, "authentication"), (PSNAWPTooManyRequestsError, "rate_limit")):
            with self.subTest(error=expected), patch("psnawp_api.PSNAWP", side_effect=error("private error")):
                self.assertEqual(run("x" * 64), ({"error": expected}, 1))
