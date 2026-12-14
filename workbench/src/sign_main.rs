// SPDX-License-Identifier: GPL-3.0-only WITH LicenseRef-JO-Steamworks-MGSV-exception
// Copyright (C) 2026 Hound Protocol and contributors
//! jo-sign: run ONLY on the lead's own machine. Makes the manifest signing key and signs manifest.json.
//! The private key is written to a file the lead names, with owner-only access. It is never printed and never leaves that PC.
//!   jo-sign keygen <private-key-file>     writes the key file, prints only the PUBLIC key (hex) to paste into launcher.rs
//!   jo-sign sign <private-key-file> <manifest.json>   writes <manifest.json>.sig
use ed25519_dalek::{Signer, SigningKey};
use std::{fs, process::exit};

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}
fn unhex(s: &str) -> Option<Vec<u8>> {
    let s = s.trim();
    (s.len() % 2 == 0).then(|| ()).and_then(|_| (0..s.len()).step_by(2).map(|i| u8::from_str_radix(&s[i..i + 2], 16).ok()).collect())
}
fn main() {
    let a: Vec<String> = std::env::args().skip(1).collect();
    match (a.get(0).map(String::as_str), a.get(1), a.get(2)) {
        (Some("keygen"), Some(path), None) => {
            if fs::metadata(path).is_ok() {
                eprintln!("{path} already exists: refusing to overwrite a key");
                exit(1);
            }
            let mut seed = [0u8; 32];
            getrandom::getrandom(&mut seed).expect("no random source");
            let sk = SigningKey::from_bytes(&seed);
            let mut o = fs::OpenOptions::new();
            o.write(true).create_new(true);
            #[cfg(unix)]
            std::os::unix::fs::OpenOptionsExt::mode(&mut o, 0o600);
            use std::io::Write;
            o.open(path).and_then(|mut f| f.write_all(hex(&seed).as_bytes())).unwrap_or_else(|e| {
                eprintln!("cannot write the key file: {e}");
                exit(1)
            });
            println!("Private key saved to {path}. Keep it on this PC only. Never send it to anyone or any agent.");
            println!("Public key (safe to share, paste into MANIFEST_PUBKEY_HEX):\n{}", hex(&sk.verifying_key().to_bytes()));
        }
        (Some("sign"), Some(key), Some(man)) => {
            let seed: [u8; 32] = fs::read_to_string(key).ok().and_then(|s| unhex(&s)).and_then(|v| v.try_into().ok()).unwrap_or_else(|| {
                eprintln!("the key file is missing or not valid");
                exit(1)
            });
            let body = fs::read(man).unwrap_or_else(|e| {
                eprintln!("cannot read {man}: {e}");
                exit(1)
            });
            let sig = SigningKey::from_bytes(&seed).sign(&body);
            fs::write(format!("{man}.sig"), hex(&sig.to_bytes())).unwrap_or_else(|e| {
                eprintln!("cannot write the signature: {e}");
                exit(1)
            });
            println!("Signed. Wrote {man}.sig");
        }
        _ => {
            eprintln!("usage: jo-sign keygen <key-file> | jo-sign sign <key-file> <manifest.json>");
            exit(2);
        }
    }
}
