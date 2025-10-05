use actix_web::{web, App, HttpResponse, HttpServer, Result};
use serde::{Deserialize, Serialize};
use std::collections::HashMap;
use std::sync::{Arc, Mutex};
use std::time::{SystemTime, UNIX_EPOCH};

use crate::db::UserDatabase;
use crate::zkp::ChaumPedersenZKP;

#[derive(Debug, Serialize, Deserialize)]
struct RegisterRequest {
    username: String,
    y1: String,
    y2: String,
    salt: String,
}

#[derive(Debug, Serialize, Deserialize)]
struct ChallengeRequest {
    username: String,
}

#[derive(Debug, Serialize, Deserialize)]
struct AuthenticateRequest {
    username: String,
    a1: String,
    a2: String,
    s: String,
    nonce: String,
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

#[derive(Clone)]
struct Session {
    username: String,
    expiry_time: u64,
}

struct AppState {
    zkp: Arc<ChaumPedersenZKP>,
    db: Arc<Mutex<UserDatabase>>,
    sessions: Arc<Mutex<HashMap<String, Session>>>,
    nonces: Arc<Mutex<HashMap<String, Session>>>,
    bits: u16,
    mode: &'static str,
}

fn generate_session_token() -> String {
    use rand::Rng;
    let mut rng = rand::thread_rng();
    let bytes: Vec<u8> = (0..32).map(|_| rng.gen()).collect();
    hex::encode(bytes)
}

async fn params(data: web::Data<AppState>) -> Result<HttpResponse> {
    let (p, q, g, h) = data.zkp.params_hex();
    Ok(HttpResponse::Ok().json(serde_json::json!({
        "p": p, "q": q, "g": g, "h": h,
        "bits": data.bits,
        "mode": data.mode,
    })))
}

async fn register(
    data: web::Data<AppState>,
    req: web::Json<RegisterRequest>,
) -> Result<HttpResponse> {
    let username = &req.username;

    // Check if user exists
    let db = data.db.lock().unwrap();
    if db.user_exists(username).unwrap_or(false) {
        return Ok(HttpResponse::Conflict().json(ErrorResponse {
            error: "User already exists".to_string(),
        }));
    }

    // Store in database (client provided y1,y2 hex and salt)
    if let Err(_) = db.create_user(username, &req.y1, &req.y2, &req.salt) {
        return Ok(HttpResponse::InternalServerError().json(ErrorResponse {
            error: "Failed to create user".to_string(),
        }));
    }

    Ok(HttpResponse::Ok().json(RegisterResponse {
        message: "User registered successfully".to_string(),
        username: username.clone(),
    }))
}

async fn challenge(
    data: web::Data<AppState>,
    req: web::Json<ChallengeRequest>,
) -> Result<HttpResponse> {
    let username = &req.username;

    // Get user from database
    let db = data.db.lock().unwrap();
    let user_data = match db.get_user(username) {
        Ok(Some(user)) => user,
        Ok(None) => {
            return Ok(HttpResponse::NotFound().json(ErrorResponse {
                error: "User not found".to_string(),
            }));
        }
        Err(_) => {
            return Ok(HttpResponse::InternalServerError().json(ErrorResponse {
                error: "Database error".to_string(),
            }));
        }
    };
    drop(db);

    // Build challenge response
    let nonce = {
        use rand::Rng;
        let mut rng = rand::thread_rng();
        let bytes: Vec<u8> = (0..32).map(|_| rng.gen()).collect();
        hex::encode(bytes)
    };
    let now = SystemTime::now().duration_since(UNIX_EPOCH).unwrap().as_secs();
    let expires_at = now + 300;

    let mut nonces = data.nonces.lock().unwrap();
    nonces.insert(
        nonce.clone(),
        Session {
            username: username.clone(),
            expiry_time: expires_at,
        },
    );

    Ok(HttpResponse::Ok().json(serde_json::json!({
        "username": username,
        "y1": user_data.y1,
        "y2": user_data.y2,
        "salt": user_data.salt,
        "nonce": nonce,
        "expires_at": expires_at
    })))
}

async fn authenticate(
    data: web::Data<AppState>,
    req: web::Json<AuthenticateRequest>,
) -> Result<HttpResponse> {
    let username = &req.username;
    let nonce = &req.nonce;

    // Validate nonce
    let now = SystemTime::now().duration_since(UNIX_EPOCH).unwrap().as_secs();
    let mut nonces = data.nonces.lock().unwrap();
    if let Some(session) = nonces.get(nonce) {
        if &session.username != username || session.expiry_time <= now {
            return Ok(HttpResponse::Unauthorized().json(ErrorResponse { error: "Invalid or expired nonce".to_string() }));
        }
    } else {
        return Ok(HttpResponse::Unauthorized().json(ErrorResponse { error: "Invalid nonce".to_string() }));
    }

    // Get user from database
    let db = data.db.lock().unwrap();
    let user_data = match db.get_user(username) {
        Ok(Some(user)) => user,
        _ => {
            return Ok(HttpResponse::Unauthorized().json(ErrorResponse { error: "Invalid credentials".to_string() }));
        }
    };
    drop(db);

    // Build proof
    let proof = crate::zkp::Proof {
        a1: req.a1.clone(),
        a2: req.a2.clone(),
        s: req.s.clone(),
        timestamp: SystemTime::now().duration_since(UNIX_EPOCH).unwrap().as_secs(),
    };

    // Verify proof
    let valid = match data.zkp.verify_proof(&proof, &user_data.y1, &user_data.y2, nonce) {
        Ok(v) => v,
        Err(e) => { return Ok(HttpResponse::BadRequest().json(ErrorResponse { error: e })); }
    };
    if !valid { return Ok(HttpResponse::Unauthorized().json(ErrorResponse { error: "Authentication failed".to_string() })); }

    // Consume nonce
    nonces.remove(nonce);

    // Create session
    let token = generate_session_token();
    let session = Session { username: username.clone(), expiry_time: now + 3600 };
    let mut sessions = data.sessions.lock().unwrap();
    sessions.insert(token.clone(), session);

    Ok(HttpResponse::Ok().json(AuthenticateResponse { message: "Authentication successful".to_string(), token, username: username.clone() }))
}

async fn verify(data: web::Data<AppState>, req: actix_web::HttpRequest) -> Result<HttpResponse> {
    let auth_header = match req.headers().get("Authorization") {
        Some(h) => h.to_str().unwrap_or(""),
        None => {
            return Ok(HttpResponse::Unauthorized().json(ErrorResponse {
                error: "Missing authorization header".to_string(),
            }));
        }
    };

    let token = if auth_header.starts_with("Bearer ") {
        &auth_header[7..]
    } else {
        auth_header
    };

    // Clean expired sessions
    let current_time = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap()
        .as_secs();

    let mut sessions = data.sessions.lock().unwrap();
    sessions.retain(|_, session| session.expiry_time > current_time);

    // Validate session
    if let Some(session) = sessions.get(token) {
        if session.expiry_time > current_time {
            return Ok(HttpResponse::Ok().json(VerifyResponse {
                valid: true,
                message: "Session is valid".to_string(),
            }));
        }
    }

    Ok(HttpResponse::Unauthorized().json(serde_json::json!({
        "valid": false,
        "error": "Invalid or expired session"
    })))
}

pub async fn run_server(db_path: String, port: u16) -> std::io::Result<()> {
    println!("Initializing ZKP system...");
    let zkp = Arc::new(ChaumPedersenZKP::new());

    println!("Opening database...");
    let db = Arc::new(Mutex::new(
        UserDatabase::new(&db_path).expect("Failed to open database"),
    ));

    let sessions = Arc::new(Mutex::new(HashMap::new()));
    let nonces = Arc::new(Mutex::new(HashMap::new()));

    let app_state = web::Data::new(AppState {
        zkp,
        db,
        sessions,
        nonces,
        bits: 2048,
        mode: "generate",
    });

    println!("Server starting on port {}...", port);

    HttpServer::new(move || {
        App::new()
            .app_data(app_state.clone())
            .route("/params", web::get().to(params))
            .route("/register", web::post().to(register))
            .route("/challenge", web::post().to(challenge))
            .route("/authenticate", web::post().to(authenticate))
            .route("/verify", web::get().to(verify))
    })
    .bind(("0.0.0.0", port))?
    .run()
    .await
}

pub async fn run_server_with(zkp: Arc<ChaumPedersenZKP>, db_path: String, port: u16, bits: u16, mode: &'static str) -> std::io::Result<()> {
    let db = Arc::new(Mutex::new(
        UserDatabase::new(&db_path).expect("Failed to open database"),
    ));

    let sessions = Arc::new(Mutex::new(HashMap::new()));
    let nonces = Arc::new(Mutex::new(HashMap::new()));

    let app_state = web::Data::new(AppState {
        zkp,
        db,
        sessions,
        nonces,
        bits,
        mode,
    });

    HttpServer::new(move || {
        App::new()
            .app_data(app_state.clone())
            .route("/params", web::get().to(params))
            .route("/register", web::post().to(register))
            .route("/challenge", web::post().to(challenge))
            .route("/authenticate", web::post().to(authenticate))
            .route("/verify", web::get().to(verify))
    })
    .bind(("0.0.0.0", port))?
    .run()
    .await
}
