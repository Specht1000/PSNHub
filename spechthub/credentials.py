"""Optional NPSSO storage in the operating system credential vault.

Uses keyring (Windows Credential Manager, macOS Keychain, Linux Secret Service).
Nothing is ever written to a project file; failures fall back to "not stored".
"""
SERVICE = "SpechtHub-PSN"
ACCOUNT = "npsso"


def _keyring():
    try:
        import keyring
        return keyring
    except ImportError:
        return None


def load():
    vault = _keyring()
    if vault is None:
        return ""
    try:
        token = vault.get_password(SERVICE, ACCOUNT) or ""
    except Exception:
        return ""
    return token if len(token) == 64 and token.isprintable() else ""


def save(token):
    vault = _keyring()
    if vault is None or len(token) != 64:
        return False
    try:
        vault.set_password(SERVICE, ACCOUNT, token)
        return True
    except Exception:
        return False


def forget():
    vault = _keyring()
    if vault is None:
        return False
    try:
        vault.delete_password(SERVICE, ACCOUNT)
        return True
    except Exception:
        return False
