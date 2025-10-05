use clap::{Parser, Subcommand};
use zkp_auth_rust::client::{login_user, register_user, verify_token};

#[derive(Parser, Debug)]
#[command(name = "zkp-client")]
#[command(about = "ZKP Authentication CLI Client", long_about = None)]
struct Args {
    #[command(subcommand)]
    command: Commands,

    /// Server host
    #[arg(short = 'H', long, default_value = "localhost", global = true)]
    host: String,

    /// Server port
    #[arg(short, long, default_value = "8080", global = true)]
    port: u16,
}

#[derive(Subcommand, Debug)]
enum Commands {
    /// Register a new user
    Register {
        /// Username
        username: String,
        /// Password
        password: String,
    },
    /// Authenticate a user
    Login {
        /// Username
        username: String,
        /// Password
        password: String,
    },
    /// Verify a session token
    Verify {
        /// Session token
        token: String,
    },
}

fn main() {
    let args = Args::parse();

    let result = match args.command {
        Commands::Register { username, password } => {
            register_user(&args.host, args.port, &username, &password)
        }
        Commands::Login { username, password } => {
            login_user(&args.host, args.port, &username, &password)
        }
        Commands::Verify { token } => verify_token(&args.host, args.port, &token),
    };

    if let Err(e) = result {
        eprintln!("Error: {}", e);
        std::process::exit(1);
    }
}
