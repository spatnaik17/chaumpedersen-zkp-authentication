use zkp_auth_rust::{ChaumPedersenZKP, UserDatabase};

#[test]
fn test_zkp_registration() {
    let zkp = ChaumPedersenZKP::new();

    let public_key = zkp.register_user("alice", "password123").unwrap();

    assert!(!public_key.y1.is_empty());
    assert!(!public_key.y2.is_empty());
    assert!(!public_key.salt.is_empty());
}

#[test]
fn test_zkp_valid_proof() {
    let zkp = ChaumPedersenZKP::new();

    let username = "alice";
    let password = "password123";

    let public_key = zkp.register_user(username, password).unwrap();

    let nonce = "00".repeat(32);
    let proof = zkp
        .generate_proof(username, password, &public_key.salt, &public_key.y1, &public_key.y2, &nonce)
        .unwrap();

    let is_valid = zkp.verify_proof(&proof, &public_key.y1, &public_key.y2, &nonce).unwrap();

    assert!(is_valid);
}

#[test]
fn test_zkp_invalid_password() {
    let zkp = ChaumPedersenZKP::new();

    let username = "alice";
    let password = "password123";
    let wrong_password = "wrong_password";

    let public_key = zkp.register_user(username, password).unwrap();

    let nonce = "00".repeat(32);
    let proof = zkp
        .generate_proof(username, wrong_password, &public_key.salt, &public_key.y1, &public_key.y2, &nonce)
        .unwrap();

    let is_valid = zkp.verify_proof(&proof, &public_key.y1, &public_key.y2, &nonce).unwrap();

    assert!(!is_valid);
}

#[test]
fn test_database_operations() {
    let db = UserDatabase::new(":memory:").unwrap();

    // Create user
    db.create_user("alice", "y1_value", "y2_value", "salt_value")
        .unwrap();

    // Check user exists
    assert!(db.user_exists("alice").unwrap());

    // Get user
    let user = db.get_user("alice").unwrap().unwrap();
    assert_eq!(user.username, "alice");
    assert_eq!(user.y1, "y1_value");
    assert_eq!(user.y2, "y2_value");
    assert_eq!(user.salt, "salt_value");

    // User doesn't exist
    assert!(!db.user_exists("bob").unwrap());
}

#[test]
fn test_end_to_end_authentication() {
    let zkp = ChaumPedersenZKP::new();
    let db = UserDatabase::new(":memory:").unwrap();

    let username = "testuser";
    let password = "testpassword";

    // Register
    let public_key = zkp.register_user(username, password).unwrap();
    db.create_user(username, &public_key.y1, &public_key.y2, &public_key.salt)
        .unwrap();

    // Retrieve from DB
    let user_data = db.get_user(username).unwrap().unwrap();

    // Generate proof
    let nonce = "00".repeat(32);
    let proof = zkp
        .generate_proof(username, password, &user_data.salt, &user_data.y1, &user_data.y2, &nonce)
        .unwrap();

    // Verify proof
    let is_valid = zkp.verify_proof(&proof, &user_data.y1, &user_data.y2, &nonce).unwrap();

    assert!(is_valid);
}
