use rusqlite::{Connection, Result};
use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct UserData {
    pub username: String,
    pub y1: String,
    pub y2: String,
    pub salt: String,
}

pub struct UserDatabase {
    conn: Connection,
}

impl UserDatabase {
    pub fn new(db_path: &str) -> Result<Self> {
        let conn = Connection::open(db_path)?;
        let db = UserDatabase { conn };
        db.initialize_database()?;
        Ok(db)
    }

    fn initialize_database(&self) -> Result<()> {
        self.conn.execute(
            "CREATE TABLE IF NOT EXISTS users (
                username TEXT PRIMARY KEY,
                y1 TEXT NOT NULL,
                y2 TEXT NOT NULL,
                salt TEXT NOT NULL
            )",
            [],
        )?;
        Ok(())
    }

    pub fn create_user(&self, username: &str, y1: &str, y2: &str, salt: &str) -> Result<()> {
        if self.user_exists(username)? {
            return Err(rusqlite::Error::ExecuteReturnedResults);
        }

        self.conn.execute(
            "INSERT INTO users (username, y1, y2, salt) VALUES (?1, ?2, ?3, ?4)",
            [username, y1, y2, salt],
        )?;
        Ok(())
    }

    pub fn get_user(&self, username: &str) -> Result<Option<UserData>> {
        let mut stmt = self.conn.prepare(
            "SELECT username, y1, y2, salt FROM users WHERE username = ?1"
        )?;

        let mut rows = stmt.query([username])?;

        if let Some(row) = rows.next()? {
            Ok(Some(UserData {
                username: row.get(0)?,
                y1: row.get(1)?,
                y2: row.get(2)?,
                salt: row.get(3)?,
            }))
        } else {
            Ok(None)
        }
    }

    pub fn user_exists(&self, username: &str) -> Result<bool> {
        let mut stmt = self.conn.prepare(
            "SELECT 1 FROM users WHERE username = ?1 LIMIT 1"
        )?;

        let exists = stmt.exists([username])?;
        Ok(exists)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_create_and_retrieve_user() {
        let db = UserDatabase::new(":memory:").unwrap();

        db.create_user("alice", "y1_value", "y2_value", "salt_value")
            .unwrap();

        let user = db.get_user("alice").unwrap().unwrap();
        assert_eq!(user.username, "alice");
        assert_eq!(user.y1, "y1_value");
        assert_eq!(user.y2, "y2_value");
        assert_eq!(user.salt, "salt_value");
    }

    #[test]
    fn test_user_exists() {
        let db = UserDatabase::new(":memory:").unwrap();

        assert!(!db.user_exists("bob").unwrap());

        db.create_user("bob", "y1", "y2", "salt").unwrap();

        assert!(db.user_exists("bob").unwrap());
    }
}
