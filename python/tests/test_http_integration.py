import os
import sys
import json

import pytest

# Add parent directory to path for imports
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))

from server.auth_server import AuthServer
from zkp import ChaumPedersenZKP


@pytest.fixture
def small_params():
    # Tiny safe-prime-like group for quick tests (p = 23, q = 11)
    return {
        'p': format(23, 'x'),
        'q': format(11, 'x'),
        'g': format(5, 'x'),
        'h': format(10, 'x'),
    }


@pytest.fixture
def http_app(tmp_path, small_params):
    # Create lightweight ZKP instance without generating large primes
    zkp = ChaumPedersenZKP(generate=False)
    zkp.set_parameters(small_params['p'], small_params['q'], small_params['g'], small_params['h'])

    # Use temporary database
    db_path = tmp_path / 'itest_users.db'
    server = AuthServer(str(db_path), port=0, zkp=zkp)

    app = server.app
    client = app.test_client()
    return client, small_params


def test_end_to_end_http_flow(http_app):
    client, params = http_app

    # 1) Fetch params
    r = client.get('/params')
    assert r.status_code == 200
    data = r.get_json()
    assert data['p'] == params['p']
    assert data['q'] == params['q']
    assert data['g'] == params['g']
    assert data['h'] == params['h']

    # 2) Client-side registration (compute y1, y2, salt)
    username = 'alice'
    password = 'password123'

    zkp_client = ChaumPedersenZKP(generate=False)
    zkp_client.set_parameters(params['p'], params['q'], params['g'], params['h'])
    pk = zkp_client.register_user(username, password)

    reg_body = {
        'username': username,
        'y1': format(pk.y1, 'x'),
        'y2': format(pk.y2, 'x'),
        'salt': pk.salt,
    }
    r = client.post('/register', data=json.dumps(reg_body), content_type='application/json')
    assert r.status_code == 200, r.get_data(as_text=True)

    # 3) Request challenge
    r = client.post('/challenge', data=json.dumps({'username': username}), content_type='application/json')
    assert r.status_code == 200, r.get_data(as_text=True)
    chal = r.get_json()
    assert chal['username'] == username
    assert 'nonce' in chal and 'salt' in chal and 'y1' in chal and 'y2' in chal

    # 4) Generate proof client-side
    y1 = int(chal['y1'], 16)
    y2 = int(chal['y2'], 16)
    salt = chal['salt']
    nonce = chal['nonce']
    proof = zkp_client.generate_proof(username, password, salt, y1, y2, nonce)

    auth_body = {
        'username': username,
        'a1': format(proof.a1, 'x'),
        'a2': format(proof.a2, 'x'),
        's': format(proof.s, 'x'),
        'nonce': nonce,
    }
    r = client.post('/authenticate', data=json.dumps(auth_body), content_type='application/json')
    assert r.status_code == 200, r.get_data(as_text=True)
    auth = r.get_json()
    assert auth['message'] == 'Authentication successful'
    assert auth['username'] == username
    assert 'token' in auth

    # 5) Verify session
    headers = { 'Authorization': f"Bearer {auth['token']}" }
    r = client.get('/verify', headers=headers)
    assert r.status_code == 200
    ver = r.get_json()
    assert ver['valid'] is True

