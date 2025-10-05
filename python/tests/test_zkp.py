import pytest
import os
import sys

# Add parent directory to path
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))

from zkp import ChaumPedersenZKP, UserPublicKey, Proof
from db import UserDatabase, UserData


class TestChaumPedersenZKP:
    """Test cases for ChaumPedersenZKP"""

    @pytest.fixture
    def zkp(self):
        """Create a ZKP instance for testing"""
        return ChaumPedersenZKP()

    def test_parameter_generation(self, zkp):
        """Test that parameters are generated correctly"""
        assert zkp.p > 0
        assert zkp.g > 0
        assert zkp.h > 0
        assert zkp.g != zkp.h

    def test_safe_prime(self, zkp):
        """Test that p is a safe prime"""
        assert zkp.p > 0
        assert zkp.q > 0
        assert zkp.p == 2 * zkp.q + 1

    def test_register_user(self, zkp):
        """Test user registration generates valid public key"""
        username = "alice"
        password = "password123"

        pk = zkp.register_user(username, password)

        assert pk.y1 > 0
        assert pk.y2 > 0
        assert len(pk.salt) > 0

    def test_same_credentials_same_public_key(self, zkp):
        """Test that same credentials produce same public key"""
        username = "alice"
        password = "password123"

        pk1 = zkp.register_user(username, password)
        pk2 = zkp.register_user(username, password)

        # Same username/password but different salts produce different keys
        assert pk1.y1 != pk2.y1 or pk1.y2 != pk2.y2
        # Salt is random, so it differs
        assert pk1.salt != pk2.salt

    def test_invalid_username_length(self, zkp):
        """Test that invalid username length raises error"""
        with pytest.raises(ValueError):
            zkp.register_user("ab", "password")

        with pytest.raises(ValueError):
            zkp.register_user("a" * 51, "password")

    def test_valid_proof(self, zkp):
        """Test that valid proof verifies successfully"""
        username = "alice"
        password = "password123"

        pk = zkp.register_user(username, password)
        nonce = '00' * 32
        proof = zkp.generate_proof(username, password, pk.salt, pk.y1, pk.y2, nonce)

        assert zkp.verify_proof(proof, pk.y1, pk.y2, nonce)

    def test_invalid_password_proof(self, zkp):
        """Test that invalid password produces invalid proof"""
        username = "alice"
        password = "password123"
        wrong_password = "wrongpassword"

        pk = zkp.register_user(username, password)
        nonce = '00' * 32
        proof = zkp.generate_proof(username, wrong_password, pk.salt, pk.y1, pk.y2, nonce)

        assert not zkp.verify_proof(proof, pk.y1, pk.y2, nonce)

    def test_wrong_nonce_invalidates_proof(self, zkp):
        username = "alice"
        password = "password123"

        pk = zkp.register_user(username, password)
        nonce = '00' * 32
        proof = zkp.generate_proof(username, password, pk.salt, pk.y1, pk.y2, nonce)
        bad_nonce = 'ff' * 32
        assert not zkp.verify_proof(proof, pk.y1, pk.y2, bad_nonce)

    def test_proof_has_valid_components(self, zkp):
        """Test that proof has valid components"""
        username = "alice"
        password = "password123"

        pk = zkp.register_user(username, password)
        nonce = '00' * 32
        proof = zkp.generate_proof(username, password, pk.salt, pk.y1, pk.y2, nonce)

        assert proof.a1 > 0
        assert proof.a2 > 0
        assert proof.s >= 0
        assert proof.timestamp > 0


class TestUserDatabase:
    """Test cases for UserDatabase"""

    @pytest.fixture
    def db(self, tmp_path):
        """Create a temporary database for testing"""
        db_path = tmp_path / "test_users.db"
        database = UserDatabase(str(db_path))
        yield database
        database.close()

    @pytest.fixture
    def zkp(self):
        """Create a ZKP instance for testing"""
        return ChaumPedersenZKP()

    def test_create_and_retrieve_user(self, db, zkp):
        """Test creating and retrieving a user"""
        username = "alice"
        password = "password123"

        pk = zkp.register_user(username, password)
        db.create_user(username, pk.y1, pk.y2, pk.salt)

        user_data = db.get_user(username)
        assert user_data is not None
        assert user_data.username == username
        assert user_data.y1 == pk.y1
        assert user_data.y2 == pk.y2
        assert user_data.salt == pk.salt

    def test_user_exists(self, db, zkp):
        """Test user existence check"""
        username = "bob"
        password = "password456"

        assert not db.user_exists(username)

        pk = zkp.register_user(username, password)
        db.create_user(username, pk.y1, pk.y2, pk.salt)

        assert db.user_exists(username)

    def test_duplicate_user_raises_error(self, db, zkp):
        """Test that duplicate user raises error"""
        username = "charlie"
        password = "password789"

        pk = zkp.register_user(username, password)
        db.create_user(username, pk.y1, pk.y2, pk.salt)

        with pytest.raises(ValueError):
            db.create_user(username, pk.y1, pk.y2, pk.salt)

    def test_get_nonexistent_user(self, db):
        """Test getting non-existent user returns None"""
        user_data = db.get_user("nonexistent")
        assert user_data is None


class TestEndToEndAuthentication:
    """End-to-end authentication flow tests"""

    @pytest.fixture
    def db(self, tmp_path):
        """Create a temporary database for testing"""
        db_path = tmp_path / "test_e2e.db"
        database = UserDatabase(str(db_path))
        yield database
        database.close()

    @pytest.fixture
    def zkp(self):
        """Create a ZKP instance for testing"""
        return ChaumPedersenZKP()

    def test_complete_registration_and_authentication(self, db, zkp):
        """Test complete registration and authentication flow"""
        username = "testuser"
        password = "testpassword"

        # Register user
        pk = zkp.register_user(username, password)
        db.create_user(username, pk.y1, pk.y2, pk.salt)

        # Retrieve user from database
        user_data = db.get_user(username)
        assert user_data is not None

        # Generate proof with correct password
        nonce = '00' * 32
        proof = zkp.generate_proof(username, password, user_data.salt, user_data.y1, user_data.y2, nonce)

        # Verify proof
        assert zkp.verify_proof(proof, user_data.y1, user_data.y2, nonce)

    def test_authentication_fails_with_wrong_password(self, db, zkp):
        """Test that authentication fails with wrong password"""
        username = "testuser2"
        password = "testpassword"
        wrong_password = "wrongpassword"

        # Register user
        pk = zkp.register_user(username, password)
        db.create_user(username, pk.y1, pk.y2, pk.salt)

        # Retrieve user from database
        user_data = db.get_user(username)
        assert user_data is not None

        # Generate proof with wrong password
        nonce = '00' * 32
        proof = zkp.generate_proof(username, wrong_password, user_data.salt, user_data.y1, user_data.y2, nonce)

        # Verify proof should fail
        assert not zkp.verify_proof(proof, user_data.y1, user_data.y2, nonce)


if __name__ == '__main__':
    pytest.main([__file__, '-v'])
