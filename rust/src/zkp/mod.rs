use num_bigint::{BigUint, RandBigInt};
use num_traits::{One, Zero};
use rand::thread_rng;
use sha2::{Digest, Sha256};
use serde::{Deserialize, Serialize};
use std::time::{SystemTime, UNIX_EPOCH};
mod predefined;

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct UserPublicKey {
    pub y1: String,
    pub y2: String,
    pub salt: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct Proof {
    pub a1: String,
    pub a2: String,
    pub s: String,
    pub timestamp: u64,
}

pub struct ChaumPedersenZKP {
    p: BigUint,
    q: BigUint,
    g: BigUint,
    h: BigUint,
}

impl ChaumPedersenZKP {
    pub fn new() -> Self {
        let mut zkp = ChaumPedersenZKP {
            p: BigUint::zero(),
            q: BigUint::zero(),
            g: BigUint::zero(),
            h: BigUint::zero(),
        };
        zkp.generate_parameters();
        zkp
    }

    pub fn new_with_params(p_hex: &str, q_hex: &str, g_hex: &str, h_hex: &str) -> Self {
        let mut zkp = ChaumPedersenZKP {
            p: BigUint::zero(),
            q: BigUint::zero(),
            g: BigUint::zero(),
            h: BigUint::zero(),
        };
        zkp.set_parameters_hex(p_hex, q_hex, g_hex, h_hex);
        zkp
    }

    fn generate_parameters(&mut self) {
        self.generate_parameters_with_bits(2048);
    }

    fn generate_parameters_with_bits(&mut self, bits: usize) {
        // Generate safe prime p = 2q + 1 with given size

        loop {
            let q = self.generate_probable_prime(bits - 1);
            let p = &q * 2u32 + 1u32;

            if self.is_probable_prime(&p, 25) {
                self.q = q;
                self.p = p;
                break;
            }
        }

        // Find generators g and h
        self.g = self.find_generator();
        self.h = self.find_generator();

        // Ensure g != h
        while self.h == self.g {
            self.h = self.find_generator();
        }
    }

    pub fn new_with_bits(bits: u16, predefined_mode: bool) -> Self {
        let mut zkp = ChaumPedersenZKP {
            p: BigUint::zero(),
            q: BigUint::zero(),
            g: BigUint::zero(),
            h: BigUint::zero(),
        };
        if predefined_mode {
            match bits {
                2048 => {
                    let p = BigUint::parse_bytes(predefined::P_2048.as_bytes(), 16).unwrap();
                    zkp.p = p.clone();
                    zkp.q = (&p - BigUint::one()) >> 1;
                    let gbase = BigUint::parse_bytes(predefined::G_BASE.as_bytes(), 16).unwrap();
                    zkp.g = gbase.modpow(&BigUint::from(2u32), &p); // subgroup generator of order q
                    let mut rng = thread_rng();
                    let r = rng.gen_biguint_range(&BigUint::one(), &zkp.q);
                    zkp.h = zkp.g.modpow(&r, &p);
                }
                4096 => {
                    // Placeholder prime not embedded; force generation
                    zkp.generate_parameters_with_bits(4096);
                }
                _ => zkp.generate_parameters_with_bits(bits as usize),
            }
        } else {
            zkp.generate_parameters_with_bits(bits as usize);
        }
        zkp
    }

    pub fn set_parameters_hex(&mut self, p_hex: &str, q_hex: &str, g_hex: &str, h_hex: &str) {
        self.p = BigUint::parse_bytes(p_hex.as_bytes(), 16).expect("invalid p hex");
        self.q = BigUint::parse_bytes(q_hex.as_bytes(), 16).expect("invalid q hex");
        self.g = BigUint::parse_bytes(g_hex.as_bytes(), 16).expect("invalid g hex");
        self.h = BigUint::parse_bytes(h_hex.as_bytes(), 16).expect("invalid h hex");
    }

    pub fn params_hex(&self) -> (String, String, String, String) {
        (format!("{:x}", self.p.clone()),
         format!("{:x}", self.q.clone()),
         format!("{:x}", self.g.clone()),
         format!("{:x}", self.h.clone()))
    }

    fn generate_probable_prime(&self, bits: usize) -> BigUint {
        let mut rng = thread_rng();
        loop {
            let candidate = rng.gen_biguint(bits as u64);
            if self.is_probable_prime(&candidate, 25) {
                return candidate;
            }
        }
    }

    fn is_probable_prime(&self, n: &BigUint, rounds: usize) -> bool {
        if n < &BigUint::from(2u32) {
            return false;
        }
        if n == &BigUint::from(2u32) || n == &BigUint::from(3u32) {
            return true;
        }
        if n.clone() % 2u32 == BigUint::zero() {
            return false;
        }

        // Miller-Rabin primality test
        let one = BigUint::one();
        let two = BigUint::from(2u32);
        let n_minus_one = n - &one;

        let mut d = n_minus_one.clone();
        let mut r = 0;
        while d.clone() % &two == BigUint::zero() {
            d /= &two;
            r += 1;
        }

        let mut rng = thread_rng();

        'witness: for _ in 0..rounds {
            let a = rng.gen_biguint_range(&two, &n_minus_one);
            let mut x = a.modpow(&d, n);

            if x == one || x == n_minus_one {
                continue 'witness;
            }

            for _ in 0..r - 1 {
                x = x.modpow(&two, n);
                if x == n_minus_one {
                    continue 'witness;
                }
            }

            return false;
        }

        true
    }

    fn find_generator(&self) -> BigUint {
        let mut rng = thread_rng();
        let two = BigUint::from(2u32);

        loop {
            let candidate = rng.gen_biguint_range(&two, &self.p);

            if self.is_generator(&candidate) {
                return candidate;
            }
        }
    }

    fn is_generator(&self, candidate: &BigUint) -> bool {
        let one = BigUint::one();
        let two = BigUint::from(2u32);

        if candidate <= &one || candidate >= &self.p {
            return false;
        }

        // Check candidate^2 mod p != 1 and candidate^q mod p != 1
        let exp2 = candidate.modpow(&two, &self.p);
        let expq = candidate.modpow(&self.q, &self.p);

        exp2 != one && expq != one
    }

    fn generate_salt(&self) -> String {
        let mut rng = thread_rng();
        let salt: BigUint = rng.gen_biguint(256);
        format!("{:x}", salt)
    }

    fn derive_x(&self, username: &str, password: &str, salt: &str) -> BigUint {
        let combined = format!("{}{}{}", username, password, salt);
        let mut hasher = Sha256::new();
        hasher.update(combined.as_bytes());
        let hash = hasher.finalize();

        let x = BigUint::from_bytes_be(&hash);
        let x_mod = x % &self.q;

        if x_mod == BigUint::zero() {
            BigUint::one()
        } else {
            x_mod
        }
    }

    pub fn register_user(&self, username: &str, password: &str) -> Result<UserPublicKey, String> {
        if username.len() < 3 || username.len() > 50 {
            return Err("Username must be 3-50 characters".to_string());
        }

        let salt = self.generate_salt();
        let x = self.derive_x(username, password, &salt);

        let y1 = self.g.modpow(&x, &self.p);
        let y2 = self.h.modpow(&x, &self.p);

        Ok(UserPublicKey {
            y1: format!("{:x}", y1),
            y2: format!("{:x}", y2),
            salt,
        })
    }

    fn compute_challenge(&self, a1: &BigUint, a2: &BigUint, y1: &BigUint, y2: &BigUint, nonce_hex: &str) -> BigUint {
        let combined = format!("{:x}|{:x}|{:x}|{:x}|{}", a1, a2, y1, y2, nonce_hex.to_lowercase());
        let mut hasher = Sha256::new();
        hasher.update(combined.as_bytes());
        let hash = hasher.finalize();

        let c = BigUint::from_bytes_be(&hash);
        c % &self.q
    }

    pub fn generate_proof(
        &self,
        username: &str,
        password: &str,
        salt: &str,
        y1_str: &str,
        y2_str: &str,
        nonce_hex: &str,
    ) -> Result<Proof, String> {
        let x = self.derive_x(username, password, salt);

        let y1 = BigUint::parse_bytes(y1_str.as_bytes(), 16)
            .ok_or("Invalid y1 format")?;
        let y2 = BigUint::parse_bytes(y2_str.as_bytes(), 16)
            .ok_or("Invalid y2 format")?;

        // Generate random k
        let mut rng = thread_rng();
        let one = BigUint::one();
        let k = rng.gen_biguint_range(&one, &self.q);

        // Compute commitments
        let a1 = self.g.modpow(&k, &self.p);
        let a2 = self.h.modpow(&k, &self.p);

        // Compute challenge
        let c = self.compute_challenge(&a1, &a2, &y1, &y2, nonce_hex);

        // Compute response: s = k - c*x mod q
        let c_times_x = (&c * &x) % &self.q;
        let s = if k >= c_times_x {
            (k - c_times_x) % &self.q
        } else {
            let q_minus_cx = &self.q - c_times_x;
            (k + q_minus_cx) % &self.q
        };

        // Get timestamp
        let timestamp = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_secs();

        Ok(Proof {
            a1: format!("{:x}", a1),
            a2: format!("{:x}", a2),
            s: format!("{:x}", s),
            timestamp,
        })
    }

    pub fn verify_proof(&self, proof: &Proof, y1_str: &str, y2_str: &str, nonce_hex: &str) -> Result<bool, String> {

        // Parse values
        let a1 = BigUint::parse_bytes(proof.a1.as_bytes(), 16)
            .ok_or("Invalid a1 format")?;
        let a2 = BigUint::parse_bytes(proof.a2.as_bytes(), 16)
            .ok_or("Invalid a2 format")?;
        let s = BigUint::parse_bytes(proof.s.as_bytes(), 16)
            .ok_or("Invalid s format")?;
        let y1 = BigUint::parse_bytes(y1_str.as_bytes(), 16)
            .ok_or("Invalid y1 format")?;
        let y2 = BigUint::parse_bytes(y2_str.as_bytes(), 16)
            .ok_or("Invalid y2 format")?;

        // Recompute challenge
        let c = self.compute_challenge(&a1, &a2, &y1, &y2, nonce_hex);

        // Verify equation 1: g^s * y1^c = a1 mod p
        let gs = self.g.modpow(&s, &self.p);
        let y1c = y1.modpow(&c, &self.p);
        let left1 = (gs * y1c) % &self.p;

        if left1 != a1 {
            return Ok(false);
        }

        // Verify equation 2: h^s * y2^c = a2 mod p
        let hs = self.h.modpow(&s, &self.p);
        let y2c = y2.modpow(&c, &self.p);
        let left2 = (hs * y2c) % &self.p;

        if left2 != a2 {
            return Ok(false);
        }

        Ok(true)
    }
}

impl Default for ChaumPedersenZKP {
    fn default() -> Self {
        Self::new()
    }
}
