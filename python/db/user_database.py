import sqlite3
from dataclasses import dataclass
from typing import Optional


@dataclass
class UserData:
    """User data stored in database"""
    username: str
    y1: int
    y2: int
    salt: str


class UserDatabase:
    """SQLite database for user storage"""

    def __init__(self, db_path: str):
        self.db_path = db_path
        self.conn = sqlite3.connect(db_path, check_same_thread=False)
        self._initialize_database()

    def _initialize_database(self):
        """Create users table if it doesn't exist"""
        cursor = self.conn.cursor()
        cursor.execute('''
            CREATE TABLE IF NOT EXISTS users (
                username TEXT PRIMARY KEY,
                y1 TEXT NOT NULL,
                y2 TEXT NOT NULL,
                salt TEXT NOT NULL
            )
        ''')
        self.conn.commit()

    def create_user(self, username: str, y1: int, y2: int, salt: str):
        """Create a new user in the database"""
        if self.user_exists(username):
            raise ValueError("User already exists")

        y1_hex = format(y1, 'x')
        y2_hex = format(y2, 'x')
        cursor = self.conn.cursor()
        cursor.execute(
            'INSERT INTO users (username, y1, y2, salt) VALUES (?, ?, ?, ?)',
            (username, y1_hex, y2_hex, salt)
        )
        self.conn.commit()

    def get_user(self, username: str) -> Optional[UserData]:
        """Retrieve user data from database"""
        cursor = self.conn.cursor()
        cursor.execute(
            'SELECT username, y1, y2, salt FROM users WHERE username = ?',
            (username,)
        )

        row = cursor.fetchone()
        if row is None:
            return None

        return UserData(
            username=row[0],
            y1=int(row[1], 16),
            y2=int(row[2], 16),
            salt=row[3]
        )

    def user_exists(self, username: str) -> bool:
        """Check if a user exists in the database"""
        cursor = self.conn.cursor()
        cursor.execute(
            'SELECT 1 FROM users WHERE username = ? LIMIT 1',
            (username,)
        )

        return cursor.fetchone() is not None

    def close(self):
        """Close database connection"""
        if self.conn:
            self.conn.close()

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc_val, exc_tb):
        self.close()
