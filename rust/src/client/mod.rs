use reqwest::blocking::Client;
use serde::{Deserialize, Serialize};
use crate::zkp::ChaumPedersenZKP;

#[derive(Debug, Serialize, Deserialize)]
struct RegisterRequest {
    username: String,
    password: String,
}

#[derive(Debug, Serialize, Deserialize)]
struct RegisterResponse {
    message: String,
    username: String,
}

#[derive(Debug, Serialize, Deserialize)]
struct AuthenticateResponse {
    message: String,
    token: String,
    username: String,
}

#[derive(Debug, Serialize, Deserialize)]
struct VerifyResponse {
    valid: bool,
    message: String,
}

#[derive(Debug, Serialize, Deserialize)]
struct ErrorResponse {
    error: String,
}

pub fn register_user(host: &str, port: u16, username: &str, password: &str) -> Result<(), String> {
    let client = Client::new();

    // Fetch params
    let params_url = format!("http://{}:{}/params", host, port);
    let params: serde_json::Value = client.get(&params_url).send().map_err(|e| e.to_string())?.json().map_err(|e| e.to_string())?;
    let mut zkp = ChaumPedersenZKP::new();
    zkp.set_parameters_hex(params["p"].as_str().unwrap(), params["q"].as_str().unwrap(), params["g"].as_str().unwrap(), params["h"].as_str().unwrap());

    // Compute public key
    let pk = zkp.register_user(username, password).map_err(|e| e)?;

    let url = format!("http://{}:{}/register", host, port);
    let body = serde_json::json!({
        "username": username,
        "y1": pk.y1,
        "y2": pk.y2,
        "salt": pk.salt
    });

    let response = client.post(&url).json(&body).send().map_err(|e| format!("Failed to connect to server: {}", e))?;
    if response.status().is_success() {
        let result: RegisterResponse = response.json().map_err(|e| format!("Failed to parse response: {}", e))?;
        println!("Success: {}", result.message);
        println!("Username: {}", result.username);
        Ok(())
    } else {
        let error: ErrorResponse = response.json().map_err(|e| format!("Failed to parse error: {}", e))?;
        Err(error.error)
    }
}

pub fn login_user(host: &str, port: u16, username: &str, password: &str) -> Result<(), String> {
    let client = Client::new();

    // Fetch params
    let params_url = format!("http://{}:{}/params", host, port);
    let params: serde_json::Value = client.get(&params_url).send().map_err(|e| e.to_string())?.json().map_err(|e| e.to_string())?;
    let mut zkp = ChaumPedersenZKP::new();
    zkp.set_parameters_hex(params["p"].as_str().unwrap(), params["q"].as_str().unwrap(), params["g"].as_str().unwrap(), params["h"].as_str().unwrap());

    // Challenge
    let chal_url = format!("http://{}:{}/challenge", host, port);
    let chal_req = serde_json::json!({"username": username});
    let chal_resp: serde_json::Value = client.post(&chal_url).json(&chal_req).send().map_err(|e| e.to_string())?.json().map_err(|e| e.to_string())?;

    let y1 = chal_resp["y1"].as_str().ok_or("missing y1")?;
    let y2 = chal_resp["y2"].as_str().ok_or("missing y2")?;
    let salt = chal_resp["salt"].as_str().ok_or("missing salt")?;
    let nonce = chal_resp["nonce"].as_str().ok_or("missing nonce")?;

    let proof = zkp.generate_proof(username, password, salt, y1, y2, nonce).map_err(|e| e)?;

    // Authenticate
    let url = format!("http://{}:{}/authenticate", host, port);
    let body = serde_json::json!({
        "username": username,
        "a1": proof.a1,
        "a2": proof.a2,
        "s": proof.s,
        "nonce": nonce
    });
    let response = client.post(&url).json(&body).send().map_err(|e| format!("Failed to connect to server: {}", e))?;

    if response.status().is_success() {
        let result: AuthenticateResponse = response.json().map_err(|e| format!("Failed to parse response: {}", e))?;
        println!("Success: {}", result.message);
        println!("Token: {}", result.token);
        Ok(())
    } else {
        let error: ErrorResponse = response.json().map_err(|e| format!("Failed to parse error: {}", e))?;
        Err(error.error)
    }
}

pub fn verify_token(host: &str, port: u16, token: &str) -> Result<(), String> {
    let client = Client::new();
    let url = format!("http://{}:{}/verify", host, port);

    let response = client
        .get(&url)
        .header("Authorization", format!("Bearer {}", token))
        .send()
        .map_err(|e| format!("Failed to connect to server: {}", e))?;

    if response.status().is_success() {
        let result: VerifyResponse = response
            .json()
            .map_err(|e| format!("Failed to parse response: {}", e))?;
        println!("Success: {}", result.message);
        println!("Valid: {}", result.valid);
        Ok(())
    } else {
        let error: serde_json::Value = response
            .json()
            .map_err(|e| format!("Failed to parse error: {}", e))?;
        Err(error
            .get("error")
            .and_then(|e| e.as_str())
            .unwrap_or("Unknown error")
            .to_string())
    }
}
