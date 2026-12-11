"""Small secret store for the native app (Spotify refresh token), in the OS vault.

    python -m spechthub.vault get spotify      -> prints the secret (or nothing)
    python -m spechthub.vault set spotify      <- reads the secret from stdin
    python -m spechthub.vault delete spotify

Secrets never go through command-line arguments, files in the project or logs.
"""
import sys

NAMES = {"spotify": ("SpechtHub-Spotify", "refresh_token")}


def _keyring():
    try:
        import keyring
        return keyring
    except ImportError:
        return None


def main(argv, stdin=sys.stdin, stdout=sys.stdout):
    if len(argv) != 2 or argv[0] not in ("get", "set", "delete") or argv[1] not in NAMES:
        return 2
    vault = _keyring()
    if vault is None:
        return 1
    service, account = NAMES[argv[1]]
    try:
        if argv[0] == "get":
            stdout.write(vault.get_password(service, account) or "")
        elif argv[0] == "set":
            secret = stdin.readline(4096).strip()
            if not secret or not secret.isprintable():
                return 1
            vault.set_password(service, account, secret)
        else:
            try:
                vault.delete_password(service, account)
            except Exception:
                pass
    except Exception:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
