use std::thread;
use std::time::Duration;

use reqwest::blocking::Client;
use serde_json::json;
use zkp_auth_rust::{server::run_server_with, ChaumPedersenZKP};

fn small_params() -> (String, String, String, String) {
    // p=23, q=11, g=5, h=10 (toy group for tests)
    (format!("{:x}", 23u32), format!("{:x}", 11u32), format!("{:x}", 5u32), format!("{:x}", 10u32))
}

#[test]
fn test_http_end_to_end_rust_server() {
    // Prepare ZKP with tiny params
    let (p, q, g, h) = small_params();
    let zkp = ChaumPedersenZKP::new_with_params(&p, &q, &g, &h);

    // Start server in background on a fixed high port
    let port: u16 = 18089;
    let zkp_arc = std::sync::Arc::new(zkp);
    thread::spawn(move || {
        let rt = tokio::runtime::Runtime::new().unwrap();
        rt.block_on(async move {
            // Use in-memory DB
            let _ = run_server_with(zkp_arc, ":memory:".to_string(), port, 2048, "generate").await;
        });
    });

    // Wait for server to come up
    let client = Client::builder().timeout(Duration::from_secs(5)).build().unwrap();
    let base = format!("http://127.0.0.1:{}", port);

    let mut started = false;
    for _ in 0..20 {
        if let Ok(resp) = client.get(format!("{}/params", base)).send() {
            if resp.status().is_success() { started = true; break; }
        }
        thread::sleep(Duration::from_millis(150));
    }
    assert!(started, "server did not start in time");

    // Verify params
    let resp = client.get(format!("{}/params", base)).send().unwrap();
    assert!(resp.status().is_success());
    let params: serde_json::Value = resp.json().unwrap();
    assert_eq!(params["p"].as_str().unwrap(), p);
    assert_eq!(params["q"].as_str().unwrap(), q);

    // Client-side register
    let mut zkp_client = ChaumPedersenZKP::new_with_params(&p, &q, &g, &h);
    let username = "alice";
    let password = "password123";
    let pk = zkp_client.register_user(username, password).unwrap();

    let reg = json!({
        "username": username,
        "y1": pk.y1,
        "y2": pk.y2,
        "salt": pk.salt
    });
    let resp = client.post(format!("{}/register", base)).json(&reg).send().unwrap();
    assert!(resp.status().is_success(), "register failed: {:?}", resp.text().ok());

    // Challenge
    let chall_req = json!({"username": username});
    let resp = client.post(format!("{}/challenge", base)).json(&chall_req).send().unwrap();
    assert!(resp.status().is_success(), "challenge failed: {:?}", resp.text().ok());
    let chall: serde_json::Value = resp.json().unwrap();
    let y1 = chall["y1"].as_str().unwrap();
    let y2 = chall["y2"].as_str().unwrap();
    let salt = chall["salt"].as_str().unwrap();
    let nonce = chall["nonce"].as_str().unwrap();

    // Proof
    let proof = zkp_client.generate_proof(username, password, salt, y1, y2, nonce).unwrap();
    let auth = json!({
        "username": username,
        "a1": proof.a1,
        "a2": proof.a2,
        "s": proof.s,
        "nonce": nonce
    });
    let resp = client.post(format!("{}/authenticate", base)).json(&auth).send().unwrap();
    assert!(resp.status().is_success(), "auth failed: {:?}", resp.text().ok());
    let auth_json: serde_json::Value = resp.json().unwrap();
    let token = auth_json["token"].as_str().unwrap();

    // Verify token
    let resp = client
        .get(format!("{}/verify", base))
        .header("Authorization", format!("Bearer {}", token))
        .send()
        .unwrap();
    assert!(resp.status().is_success(), "verify failed");
    let v: serde_json::Value = resp.json().unwrap();
    assert!(v["valid"].as_bool().unwrap());
}
