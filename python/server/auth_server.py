import secrets
import time
from threading import Lock
from flask import Flask, request, jsonify
from typing import Dict

import sys
import os
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))

from zkp import ChaumPedersenZKP, Proof
from db import UserDatabase


class Session:
    """Session data structure"""
    def __init__(self, username: str, expiry_time: int):
        self.username = username
        self.expiry_time = expiry_time


class AuthServer:
    """Authentication server with REST API"""

    def __init__(self, db_path: str, port: int = 8080, zkp: 'ChaumPedersenZKP' = None,
                 bits: int = 2048, params_mode: str = 'generate'):
        self.bits = bits
        self.params_mode = params_mode
        self.zkp = zkp if zkp is not None else ChaumPedersenZKP(
            generate=(params_mode != 'predefined'), bits=bits, mode=params_mode
        )
        self.db = UserDatabase(db_path)
        self.port = port
        self.sessions: Dict[str, Session] = {}
        self.session_lock = Lock()
        self.nonces: Dict[str, Dict] = {}
        self.nonce_lock = Lock()

        self.app = Flask(__name__)
        self._setup_routes()

    def _generate_session_token(self) -> str:
        """Generate a random session token"""
        return secrets.token_hex(32)

    def _generate_nonce(self) -> str:
        """Generate a random nonce for authentication challenge"""
        return secrets.token_hex(32)

    def _create_session(self, username: str, token: str):
        """Create a new session"""
        with self.session_lock:
            expiry_time = int(time.time()) + 3600  # 1 hour
            self.sessions[token] = Session(username, expiry_time)

    def _validate_session(self, token: str) -> bool:
        """Validate a session token"""
        with self.session_lock:
            if token not in self.sessions:
                return False

            session = self.sessions[token]
            current_time = int(time.time())

            if current_time > session.expiry_time:
                del self.sessions[token]
                return False

            return True

    def _clean_expired_sessions(self):
        """Remove expired sessions"""
        with self.session_lock:
            current_time = int(time.time())
            expired_tokens = [
                token for token, session in self.sessions.items()
                if current_time > session.expiry_time
            ]
            for token in expired_tokens:
                del self.sessions[token]

    def _setup_routes(self):
        """Setup Flask routes"""

        @self.app.route('/params', methods=['GET'])
        def params():
            # Return group parameters as hex strings
            return jsonify({
                'p': format(self.zkp.p, 'x'),
                'q': format(self.zkp.q, 'x'),
                'g': format(self.zkp.g, 'x'),
                'h': format(self.zkp.h, 'x'),
                'bits': self.bits,
                'mode': self.params_mode
            }), 200

        @self.app.route('/register', methods=['POST'])
        def register():
            try:
                data = request.get_json()

                # Expect: username, y1 (hex), y2 (hex), salt
                if not data or 'username' not in data or 'y1' not in data or 'y2' not in data or 'salt' not in data:
                    return jsonify({'error': 'Missing username, y1, y2, or salt'}), 400

                username = data['username']
                y1_hex = data['y1']
                y2_hex = data['y2']
                salt = data['salt']

                if self.db.user_exists(username):
                    return jsonify({'error': 'User already exists'}), 409

                # Store hex values in DB by converting to ints (db stores hex internally)
                y1 = int(y1_hex, 16)
                y2 = int(y2_hex, 16)
                self.db.create_user(username, y1, y2, salt)

                return jsonify({
                    'message': 'User registered successfully',
                    'username': username
                }), 200

            except Exception as e:
                return jsonify({'error': str(e)}), 400

        @self.app.route('/challenge', methods=['POST'])
        def challenge():
            try:
                data = request.get_json()

                if not data or 'username' not in data:
                    return jsonify({'error': 'Missing username'}), 400

                username = data['username']
                user_data = self.db.get_user(username)
                if user_data is None:
                    return jsonify({'error': 'User not found'}), 404

                nonce = self._generate_nonce()
                expires_at = int(time.time()) + 300  # 5 minutes
                with self.nonce_lock:
                    self.nonces[nonce] = {
                        'username': username,
                        'expires_at': expires_at,
                        'used': False,
                    }

                return jsonify({
                    'username': username,
                    'y1': format(user_data.y1, 'x'),
                    'y2': format(user_data.y2, 'x'),
                    'salt': user_data.salt,
                    'nonce': nonce,
                    'expires_at': expires_at
                }), 200

            except Exception as e:
                return jsonify({'error': str(e)}), 400

        @self.app.route('/authenticate', methods=['POST'])
        def authenticate():
            try:
                data = request.get_json()

                required = {'username', 'a1', 'a2', 's', 'nonce'}
                if not data or not required.issubset(set(data.keys())):
                    return jsonify({'error': 'Missing username, a1, a2, s, or nonce'}), 400

                username = data['username']
                a1_hex = data['a1']
                a2_hex = data['a2']
                s_hex = data['s']
                nonce = data['nonce']

                # Validate nonce
                with self.nonce_lock:
                    info = self.nonces.get(nonce)
                    if info is None or info['username'] != username:
                        return jsonify({'error': 'Invalid nonce'}), 401
                    now = int(time.time())
                    if info['used'] or now > info['expires_at']:
                        return jsonify({'error': 'Expired or used nonce'}), 401

                user_data = self.db.get_user(username)
                if user_data is None:
                    return jsonify({'error': 'Invalid credentials'}), 401

                # Convert proof components
                a1 = int(a1_hex, 16)
                a2 = int(a2_hex, 16)
                s = int(s_hex, 16)

                proof = Proof(a1=a1, a2=a2, s=s, timestamp=int(time.time()))

                if not self.zkp.verify_proof(proof, user_data.y1, user_data.y2, nonce):
                    return jsonify({'error': 'Authentication failed'}), 401

                # Mark nonce as used
                with self.nonce_lock:
                    self.nonces[nonce]['used'] = True

                token = self._generate_session_token()
                self._create_session(username, token)

                return jsonify({
                    'message': 'Authentication successful',
                    'token': token,
                    'username': username
                }), 200

            except Exception as e:
                return jsonify({'error': str(e)}), 400

        @self.app.route('/verify', methods=['GET'])
        def verify():
            try:
                auth_header = request.headers.get('Authorization')

                if not auth_header:
                    return jsonify({'error': 'Missing authorization header'}), 401

                # Extract token from "Bearer <token>" format
                token = auth_header
                if auth_header.startswith('Bearer '):
                    token = auth_header[7:]

                self._clean_expired_sessions()

                if self._validate_session(token):
                    return jsonify({
                        'valid': True,
                        'message': 'Session is valid'
                    }), 200
                else:
                    return jsonify({
                        'valid': False,
                        'error': 'Invalid or expired session'
                    }), 401

            except Exception as e:
                return jsonify({'error': str(e)}), 400

    def start(self):
        """Start the Flask server"""
        print(f"Server starting on port {self.port}...")
        self.app.run(host='0.0.0.0', port=self.port, debug=False)

    def stop(self):
        """Stop the server"""
        # Flask doesn't have a built-in stop mechanism
        # This would require additional implementation for graceful shutdown
        pass
