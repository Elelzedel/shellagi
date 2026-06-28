use std::fs::File;
use std::fs::OpenOptions;
use std::io::Write;
use std::path::Path;
use std::io::BufReader;
use std::io::BufRead;

pub struct Blocklist {
    ips: Vec<String>,
    file: File
}

impl Blocklist {
    const BLOCKLIST_FILE: &'static str = "blocklist.txt";

    fn ips_from_file() -> Vec<String> {
        let path = Path::new(Self::BLOCKLIST_FILE);
        // Return early from read closure because there is no file to read from
        if !path.exists() {
            return Vec::new();
        }

        let file = File::open(Self::BLOCKLIST_FILE).unwrap();
        let reader = BufReader::new(file);

        // Collect all lines into a Vec<String>
        let ips = reader.lines()
            .map(|l| l.expect("Could not parse line"))
            .collect();

        for line in &ips {
            println!("blocklist: [{}]", line);
        }

        return ips;

    }

    pub fn new() -> Blocklist {
        let ips = Self::ips_from_file();

        let file = OpenOptions::new()
            .append(true)
            .create(true)
            .open(Self::BLOCKLIST_FILE).unwrap();

        Blocklist {
            ips,
            file
        }
    }

    pub fn add(&mut self, ip: &String) {
        let _ = self.file.write_all(&ip.clone().into_bytes());
        let _ = self.file.write_all(b"\n");
        self.ips.push(ip.to_string());
    }

    pub fn check(&mut self, ip: &String) -> bool {
        return self.ips.contains(ip);
    }
}
