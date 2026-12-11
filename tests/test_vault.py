import io
import unittest
from unittest import mock

from spechthub import vault


class FakeKeyring:
    def __init__(self):
        self.store = {}

    def get_password(self, service, account):
        return self.store.get((service, account))

    def set_password(self, service, account, secret):
        self.store[(service, account)] = secret

    def delete_password(self, service, account):
        self.store.pop((service, account), None)


class VaultTests(unittest.TestCase):
    def test_round_trip_and_rejections(self):
        fake = FakeKeyring()
        with mock.patch.object(vault, "_keyring", return_value=fake):
            self.assertEqual(vault.main(["set", "spotify"], stdin=io.StringIO("abc123\n")), 0)
            out = io.StringIO()
            self.assertEqual(vault.main(["get", "spotify"], stdout=out), 0)
            self.assertEqual(out.getvalue(), "abc123")
            self.assertEqual(vault.main(["get", "psn"]), 2)              # only known names
            self.assertEqual(vault.main(["set", "spotify"], stdin=io.StringIO("\n")), 1)
            self.assertEqual(vault.main(["delete", "spotify"]), 0)
            self.assertEqual(fake.store, {})


if __name__ == "__main__":
    unittest.main()
