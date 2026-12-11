import contextlib
import io
import os
import types
import unittest
from unittest.mock import patch

from spechthub.psn_probe import main


class ProbePrivacyTests(unittest.TestCase):
    def test_missing_credentials_do_not_initialize_client(self):
        stderr = io.StringIO()
        with patch.dict(os.environ, {}, clear=True), contextlib.redirect_stderr(stderr):
            self.assertEqual(main(), 2)
        self.assertIn("missing", stderr.getvalue())

    def test_exception_cannot_leak_token(self):
        secret = "private-test-token"
        def fail(_token):
            raise RuntimeError(secret)
        fake_module = types.SimpleNamespace(PSNAWP=fail)
        stderr = io.StringIO()
        with patch.dict(os.environ, {"PSN_NPSSO": secret}), patch.dict("sys.modules", {"psnawp_api": fake_module}), contextlib.redirect_stderr(stderr):
            self.assertEqual(main(), 1)
        self.assertNotIn(secret, stderr.getvalue())
