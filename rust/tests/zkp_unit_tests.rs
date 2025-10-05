use zkp_auth_rust::ChaumPedersenZKP;

fn small_params() -> (String, String, String, String) {
    (format!("{:x}", 23u32), format!("{:x}", 11u32), format!("{:x}", 5u32), format!("{:x}", 10u32))
}

#[test]
fn zkp_valid_and_invalid_nonce() {
    let (p, q, g, h) = small_params();
    let zkp = ChaumPedersenZKP::new_with_params(&p, &q, &g, &h);

    let username = "alice";
    let password = "password";
    let pk = zkp.register_user(username, password).unwrap();

    let nonce = "aa".repeat(32);
    let proof = zkp
        .generate_proof(username, password, &pk.salt, &pk.y1, &pk.y2, &nonce)
        .unwrap();

    assert!(zkp
        .verify_proof(&proof, &pk.y1, &pk.y2, &nonce)
        .unwrap());

    // Wrong nonce must fail
    let bad_nonce = "bb".repeat(32);
    assert!(!zkp
        .verify_proof(&proof, &pk.y1, &pk.y2, &bad_nonce)
        .unwrap());
}

#[test]
fn zkp_wrong_public_key_fails() {
    let (p, q, g, h) = small_params();
    let zkp = ChaumPedersenZKP::new_with_params(&p, &q, &g, &h);

    let pk = zkp.register_user("alice", "password").unwrap();
    let pk2 = zkp.register_user("bob", "password").unwrap();
    let nonce = "cc".repeat(32);

    let proof = zkp
        .generate_proof("alice", "password", &pk.salt, &pk.y1, &pk.y2, &nonce)
        .unwrap();

    // Using different user's public keys should fail
    assert!(!zkp
        .verify_proof(&proof, &pk2.y1, &pk2.y2, &nonce)
        .unwrap());
}
