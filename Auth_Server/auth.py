import hashlib
import secrets


def generate_password_hash(password: str):

    salt = secrets.token_hex(16)

    password_hash = hashlib.pbkdf2_hmac(
        "sha256",
        password.encode("utf-8"),
        salt.encode("utf-8"),
        100_000
    )

    return password_hash.hex(), salt


def verify_password(password: str, stored_hash: str, salt: str):

    password_hash = hashlib.pbkdf2_hmac(
        "sha256",
        password.encode("utf-8"),
        salt.encode("utf-8"),
        100_000
    )

    return secrets.compare_digest(
        password_hash.hex(),
        stored_hash
    )
