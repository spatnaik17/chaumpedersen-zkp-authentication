#!/usr/bin/env python3
"""CLI client for ZKP Authentication System"""

import argparse
import requests
import sys
import json

sys.path.insert(0, '..')
try:
    from zkp import ChaumPedersenZKP
except Exception:
    # Fallback when running from repository root
    from ..zkp import ChaumPedersenZKP


def print_usage():
    """Print usage information"""
    print("""Usage:
  cli_client.py register <username> <password> [--host HOST] [--port PORT]
  cli_client.py login <username> <password> [--host HOST] [--port PORT]
  cli_client.py verify <token> [--host HOST] [--port PORT]

Options:
  --host HOST    Server host (default: localhost)
  --port PORT    Server port (default: 8080)
""")


def fetch_params(host: str, port: int):
    url = f"http://{host}:{port}/params"
    resp = requests.get(url)
    resp.raise_for_status()
    return resp.json()


def register_user(host: str, port: int, username: str, password: str) -> bool:
    """Register a new user"""
    try:
        params = fetch_params(host, port)
        zkp = ChaumPedersenZKP()
        zkp.set_parameters(params['p'], params['q'], params['g'], params['h'])

        pk = zkp.register_user(username, password)

        url = f"http://{host}:{port}/register"
        data = {
            'username': username,
            'y1': format(pk.y1, 'x'),
            'y2': format(pk.y2, 'x'),
            'salt': pk.salt,
        }

        response = requests.post(url, json=data)

        if response.status_code == 200:
            result = response.json()
            print(f"Success: {result['message']}")
            print(f"Username: {result['username']}")
            return True
        else:
            error = response.json()
            print(f"Error: {error.get('error', 'Unknown error')}", file=sys.stderr)
            return False

    except requests.exceptions.RequestException as e:
        print(f"Error: Failed to connect to server - {e}", file=sys.stderr)
        return False


def login_user(host: str, port: int, username: str, password: str) -> bool:
    """Authenticate a user"""
    try:
        # Fetch params and challenge
        params = fetch_params(host, port)
        zkp = ChaumPedersenZKP()
        zkp.set_parameters(params['p'], params['q'], params['g'], params['h'])

        chal = requests.post(f"http://{host}:{port}/challenge", json={'username': username})
        if chal.status_code != 200:
            error = chal.json()
            print(f"Error: {error.get('error', 'Challenge failed')}", file=sys.stderr)
            return False
        chal = chal.json()

        # Compute proof client-side
        y1 = int(chal['y1'], 16)
        y2 = int(chal['y2'], 16)
        nonce = chal['nonce']
        salt = chal['salt']
        proof = zkp.generate_proof(username, password, salt, y1, y2, nonce)

        # Send proof
        url = f"http://{host}:{port}/authenticate"
        data = {
            'username': username,
            'a1': format(proof.a1, 'x'),
            'a2': format(proof.a2, 'x'),
            's': format(proof.s, 'x'),
            'nonce': nonce,
        }
        response = requests.post(url, json=data)

        if response.status_code == 200:
            result = response.json()
            print(f"Success: {result['message']}")
            print(f"Token: {result['token']}")
            return True
        else:
            error = response.json()
            print(f"Error: {error.get('error', 'Unknown error')}", file=sys.stderr)
            return False

    except requests.exceptions.RequestException as e:
        print(f"Error: Failed to connect to server - {e}", file=sys.stderr)
        return False


def verify_token(host: str, port: int, token: str) -> bool:
    """Verify a session token"""
    url = f"http://{host}:{port}/verify"
    headers = {
        'Authorization': f'Bearer {token}'
    }

    try:
        response = requests.get(url, headers=headers)

        if response.status_code == 200:
            result = response.json()
            print(f"Success: {result['message']}")
            print(f"Valid: {result['valid']}")
            return True
        else:
            error = response.json()
            print(f"Error: {error.get('error', 'Unknown error')}", file=sys.stderr)
            return False

    except requests.exceptions.RequestException as e:
        print(f"Error: Failed to connect to server - {e}", file=sys.stderr)
        return False


def main():
    parser = argparse.ArgumentParser(
        description='ZKP Authentication CLI Client',
        add_help=False
    )
    parser.add_argument('command', nargs='?', help='Command to execute')
    parser.add_argument('args', nargs='*', help='Command arguments')
    parser.add_argument('--host', default='localhost', help='Server host')
    parser.add_argument('--port', type=int, default=8080, help='Server port')
    parser.add_argument('--help', action='store_true', help='Show help message')

    args = parser.parse_args()

    if args.help or not args.command:
        print_usage()
        return 0 if args.help else 1

    command = args.command
    host = args.host
    port = args.port

    if command == 'register':
        if len(args.args) < 2:
            print("Error: Missing username or password", file=sys.stderr)
            print_usage()
            return 1

        username = args.args[0]
        password = args.args[1]
        return 0 if register_user(host, port, username, password) else 1

    elif command == 'login':
        if len(args.args) < 2:
            print("Error: Missing username or password", file=sys.stderr)
            print_usage()
            return 1

        username = args.args[0]
        password = args.args[1]
        return 0 if login_user(host, port, username, password) else 1

    elif command == 'verify':
        if len(args.args) < 1:
            print("Error: Missing token", file=sys.stderr)
            print_usage()
            return 1

        token = args.args[0]
        return 0 if verify_token(host, port, token) else 1

    else:
        print(f"Error: Unknown command '{command}'", file=sys.stderr)
        print_usage()
        return 1


if __name__ == '__main__':
    exit(main())
