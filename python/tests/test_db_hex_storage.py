import os
import sys
import sqlite3

import pytest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))

from db import UserDatabase
from zkp import ChaumPedersenZKP


def is_lower_hex(s: str) -> bool:
    try:
        int(s, 16)
    except ValueError:
        return False
    return s == s.lower() and not s.startswith('0x')


@pytest.fixture
def db(tmp_path):
    path = tmp_path / 'hex_users.db'
    yield UserDatabase(str(path))


def test_db_stores_hex_strings(db):
    # Tiny params for speed
    zkp = ChaumPedersenZKP(generate=False)
    zkp.set_parameters(format(23, 'x'), format(11, 'x'), format(5, 'x'), format(10, 'x'))

    pk = zkp.register_user('alice', 'password')
    db.create_user('alice', pk.y1, pk.y2, pk.salt)

    # Directly read table
    conn = sqlite3.connect(db.db_path)
    cur = conn.cursor()
    cur.execute('SELECT y1, y2, salt FROM users WHERE username = ?', ('alice',))
    y1_hex, y2_hex, salt = cur.fetchone()
    conn.close()

    assert is_lower_hex(y1_hex)
    assert is_lower_hex(y2_hex)
    assert is_lower_hex(salt) or len(salt) == 64  # either hex salt or 64 len

