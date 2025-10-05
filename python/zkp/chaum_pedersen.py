import hashlib
import secrets
import time
from dataclasses import dataclass
from typing import Tuple
from sympy import isprime, randprime
try:
    from .params import P_2048, P_4096, G_BASE
except Exception:
    try:
        from zkp.params import P_2048, P_4096, G_BASE
    except Exception:
        P_2048 = None
        P_4096 = None
        G_BASE = '2'


@dataclass
class UserPublicKey:
    """User's public key components"""
    y1: int
    y2: int
    salt: str


@dataclass
class Proof:
    """Zero-knowledge proof"""
    a1: int
    a2: int
    s: int
    timestamp: int


class ChaumPedersenZKP:
    """Chaum-Pedersen Zero-Knowledge Proof implementation"""

    def __init__(self, generate: bool = True, bits: int = 2048, mode: str = 'generate'):
        self.p = None
        self.q = None
        self.g = None
        self.h = None
        if mode == 'predefined' and bits == 2048 and P_2048 is not None:
            self._set_predefined(bits)
        elif generate:
            self.generate_parameters(bits)
        else:
            # Allow later manual set_parameters in tests/clients
            pass

    @staticmethod
    def _to_hex(n: int) -> str:
        return format(n, 'x')

    @staticmethod
    def _from_hex(s: str) -> int:
        return int(s, 16)

    def set_parameters(self, p_hex: str, q_hex: str, g_hex: str, h_hex: str):
        """Set p, q, g, h from hex strings (for clients using server params)"""
        self.p = self._from_hex(p_hex)
        self.q = self._from_hex(q_hex)
        self.g = self._from_hex(g_hex)
        self.h = self._from_hex(h_hex)

    def generate_parameters(self, bits: int = 2048):
        """Generate system parameters: safe prime p = 2q + 1 with given bit size"""

        # Generate safe prime p = 2q + 1
        while True:
            # Generate q (prime)
            q = randprime(2**(bits - 2), 2**(bits - 1))
            p = 2 * q + 1

            # Check if p is also prime (making it a safe prime)
            if isprime(p):
                self.q = q
                self.p = p
                break

        # Find generators g and h
        self.g = self._find_generator()
        self.h = self._find_generator()

        # Ensure g != h
        while self.h == self.g:
            self.h = self._find_generator()

    def _set_predefined(self, bits: int):
        if bits == 2048 and P_2048 is not None:
            p_hex = P_2048
        elif bits == 4096 and P_4096 is not None and len(P_4096) > 100:
            p_hex = P_4096
        else:
            raise ValueError("Unsupported or missing predefined parameters; use generate mode")

        self.p = int(p_hex, 16)
        self.q = (self.p - 1) // 2
        g_base = int(G_BASE, 16)
        # Use subgroup generator of order q: g = (g_base)^2 mod p
        self.g = pow(g_base, 2, self.p)
        # Derive independent second generator h = g^r mod p, r∈[1,q-1]
        r = secrets.randbelow(self.q - 1) + 1
        self.h = pow(self.g, r, self.p)

    def _find_generator(self) -> int:
        """Find a valid generator for the group"""
        while True:
            candidate = secrets.randbelow(self.p - 2) + 2

            if self._is_generator(candidate):
                return candidate

    def _is_generator(self, candidate: int) -> bool:
        """Check if candidate is a valid generator"""
        if candidate <= 1 or candidate >= self.p:
            return False

        # Check candidate^2 mod p != 1 and candidate^q mod p != 1
        exp2 = pow(candidate, 2, self.p)
        expq = pow(candidate, self.q, self.p)

        return exp2 != 1 and expq != 1

    def _generate_salt(self) -> str:
        """Generate a random salt"""
        return secrets.token_hex(32)

    def _derive_x(self, username: str, password: str, salt: str) -> int:
        """Derive secret x from username, password, and salt"""
        combined = f"{username}{password}{salt}".encode('utf-8')
        hash_digest = hashlib.sha256(combined).digest()

        # Convert hash to integer
        x = int.from_bytes(hash_digest, byteorder='big')
        x = x % self.q

        # Ensure x is not zero
        if x == 0:
            x = 1

        return x

    def register_user(self, username: str, password: str) -> UserPublicKey:
        """Register a new user and return public key"""
        if len(username) < 3 or len(username) > 50:
            raise ValueError("Username must be 3-50 characters")

        salt = self._generate_salt()
        x = self._derive_x(username, password, salt)

        # Compute public keys: y1 = g^x mod p, y2 = h^x mod p
        y1 = pow(self.g, x, self.p)
        y2 = pow(self.h, x, self.p)

        return UserPublicKey(y1=y1, y2=y2, salt=salt)

    def _compute_challenge(self, a1: int, a2: int, y1: int, y2: int, nonce_hex: str) -> int:
        """Compute Fiat-Shamir challenge using canonical hex and server nonce"""
        a1_hex = self._to_hex(a1)
        a2_hex = self._to_hex(a2)
        y1_hex = self._to_hex(y1)
        y2_hex = self._to_hex(y2)
        combined = f"{a1_hex}|{a2_hex}|{y1_hex}|{y2_hex}|{nonce_hex.lower()}".encode('utf-8')
        hash_digest = hashlib.sha256(combined).digest()

        c = int.from_bytes(hash_digest, byteorder='big')
        c = c % self.q

        return c

    def generate_proof(
        self,
        username: str,
        password: str,
        salt: str,
        y1: int,
        y2: int,
        nonce_hex: str
    ) -> Proof:
        """Generate a zero-knowledge proof bound to a server-provided nonce"""
        x = self._derive_x(username, password, salt)

        # Generate random k
        k = secrets.randbelow(self.q - 1) + 1

        # Compute commitments: a1 = g^k mod p, a2 = h^k mod p
        a1 = pow(self.g, k, self.p)
        a2 = pow(self.h, k, self.p)

        # Compute Fiat-Shamir challenge (binds to server nonce)
        c = self._compute_challenge(a1, a2, y1, y2, nonce_hex)

        # Compute response: s = k - c*x mod q
        s = (k - c * x) % self.q

        # Get current timestamp
        timestamp = int(time.time())

        return Proof(a1=a1, a2=a2, s=s, timestamp=timestamp)

    def verify_proof(self, proof: Proof, y1: int, y2: int, nonce_hex: str) -> bool:
        """Verify a zero-knowledge proof using the nonce-bound challenge"""
        # Recompute challenge with nonce
        c = self._compute_challenge(proof.a1, proof.a2, y1, y2, nonce_hex)

        # Verify: g^s * y1^c = a1 mod p
        left1 = (pow(self.g, proof.s, self.p) * pow(y1, c, self.p)) % self.p
        if left1 != proof.a1:
            return False

        # Verify: h^s * y2^c = a2 mod p
        left2 = (pow(self.h, proof.s, self.p) * pow(y2, c, self.p)) % self.p
        if left2 != proof.a2:
            return False

        return True
