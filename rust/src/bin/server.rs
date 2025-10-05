use clap::Parser;
use zkp_auth_rust::server::{run_server_with};
use zkp_auth_rust::ChaumPedersenZKP;
use std::sync::Arc;

#[derive(Parser, Debug)]
#[command(name = "zkp-server")]
#[command(about = "ZKP Authentication Server", long_about = None)]
struct Args {
    /// Server port
    #[arg(short, long, default_value = "8080")]
    port: u16,

    /// Database path
    #[arg(short, long, default_value = "users.db")]
    db: String,

    /// Parameter size in bits (2048 or 4096)
    #[arg(long, default_value = "2048")]
    bits: u16,

    /// Parameters mode: predefined or generate
    #[arg(long, default_value = "predefined")]
    params_mode: String,
}

#[actix_web::main]
async fn main() -> std::io::Result<()> {
    let args = Args::parse();

    println!("ZKP Authentication Server");
    println!("Port: {}", args.port);
    println!("Database: {}", args.db);
    println!("Bits: {}", args.bits);
    println!("Params mode: {}", args.params_mode);
    println!();

    let predefined = args.params_mode == "predefined";
    let zkp = Arc::new(ChaumPedersenZKP::new_with_bits(args.bits, predefined));
    let mode_str: &'static str = if predefined { "predefined" } else { "generate" };
    run_server_with(zkp, args.db, args.port, args.bits, mode_str).await
}
