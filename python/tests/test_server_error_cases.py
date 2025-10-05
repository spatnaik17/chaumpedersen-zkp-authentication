import os
import sys
import json
import time

import pytest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))

from server.auth_server import AuthServer
from zkp import ChaumPedersenZKP


@pytest.fixture
def server_and_client(tmp_path):
    # Use small parameters for fast testing
    zkp = ChaumPedersenZKP(generate=False)
    zkp.set_parameters(format(23, 'x'), format(11, 'x'), format(5, 'x'), format(10, 'x'))
    db_path = tmp_path / 'srv_test.db'
    server = AuthServer(str(db_path), port=0, zkp=zkp)
    client = server.app.test_client()
    return server, client


def register_user(client, zkp, username, password):
    pk = zkp.register_user(username, password)
    body = {
        'username': username,
        'y1': format(pk.y1, 'x'),
        'y2': format(pk.y2, 'x'),
        'salt': pk.salt,
    }
    return client.post('/register', data=json.dumps(body), content_type='application/json')


def test_register_missing_fields(server_and_client):
    server, client = server_and_client
    resp = client.post('/register', data=json.dumps({'username': 'alice'}), content_type='application/json')
    assert resp.status_code == 400


def test_challenge_user_not_found(server_and_client):
    server, client = server_and_client
    resp = client.post('/challenge', data=json.dumps({'username': 'nouser'}), content_type='application/json')
    assert resp.status_code == 404


def test_authenticate_invalid_nonce(server_and_client):
    server, client = server_and_client
    zkp = server.zkp
    register_user(client, zkp, 'alice', 'password123')

    # Valid challenge
    chal = client.post('/challenge', data=json.dumps({'username': 'alice'}), content_type='application/json').get_json()
    y1 = int(chal['y1'], 16)
    y2 = int(chal['y2'], 16)
    salt = chal['salt']
    bad_nonce = 'ff' * 32

    proof = zkp.generate_proof('alice', 'password123', salt, y1, y2, bad_nonce)
    auth_body = {
        'username': 'alice',
        'a1': format(proof.a1, 'x'),
        'a2': format(proof.a2, 'x'),
        's': format(proof.s, 'x'),
        'nonce': bad_nonce,
    }
    resp = client.post('/authenticate', data=json.dumps(auth_body), content_type='application/json')
    assert resp.status_code == 401


def test_authenticate_expired_nonce(server_and_client):
    server, client = server_and_client
    zkp = server.zkp
    register_user(client, zkp, 'bob', 'pwd')

    res = client.post('/challenge', data=json.dumps({'username': 'bob'}), content_type='application/json')
    chal = res.get_json()
    nonce = chal['nonce']
    # Force expire nonce
    with server.nonce_lock:
        server.nonces[nonce]['expires_at'] = int(time.time()) - 1

    y1 = int(chal['y1'], 16)
    y2 = int(chal['y2'], 16)
    salt = chal['salt']
    proof = zkp.generate_proof('bob', 'pwd', salt, y1, y2, nonce)
    auth_body = {
        'username': 'bob',
        'a1': format(proof.a1, 'x'),
        'a2': format(proof.a2, 'x'),
        's': format(proof.s, 'x'),
        'nonce': nonce,
    }
    resp = client.post('/authenticate', data=json.dumps(auth_body), content_type='application/json')
    assert resp.status_code == 401


def test_authenticate_reuse_nonce(server_and_client):
    server, client = server_and_client
    zkp = server.zkp
    register_user(client, zkp, 'carol', 'pwd')

    chal = client.post('/challenge', data=json.dumps({'username': 'carol'}), content_type='application/json').get_json()
    nonce = chal['nonce']
    y1 = int(chal['y1'], 16)
    y2 = int(chal['y2'], 16)
    salt = chal['salt']
    proof = zkp.generate_proof('carol', 'pwd', salt, y1, y2, nonce)
    auth_body = {
        'username': 'carol',
        'a1': format(proof.a1, 'x'),
        'a2': format(proof.a2, 'x'),
        's': format(proof.s, 'x'),
        'nonce': nonce,
    }
    # First auth succeeds
    ok = client.post('/authenticate', data=json.dumps(auth_body), content_type='application/json')
    assert ok.status_code == 200, ok.get_data(as_text=True)
    # Reuse same nonce should fail
    bad = client.post('/authenticate', data=json.dumps(auth_body), content_type='application/json')
    assert bad.status_code == 401

