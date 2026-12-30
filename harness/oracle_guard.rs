// Gate 3 oracle Hard Guard wrapper.
// Includes the read-only oracle guard.rs directly and exposes a tiny NDJSON
// interface: {"op":"reset","home":"..."} / {"op":"text","text":"..."} /
// {"op":"stroke","stroke":"char|enter|...","char":"..."}.
// All state lives inside the oracle Guard struct; no files are written.

#[path = "/home/leon211/Projects/cua-agent-turbo/daemon/src/guard.rs"]
mod guard;

use guard::{Guard, Stroke};
use std::io::{self, BufRead, Write};

fn esc(s: &str) -> String {
    let mut out = String::with_capacity(s.len() + 2);
    out.push('"');
    for c in s.chars() {
        match c {
            '"' => out.push_str("\\\""),
            '\\' => out.push_str("\\\\"),
            '\n' => out.push_str("\\n"),
            '\r' => out.push_str("\\r"),
            '\t' => out.push_str("\\t"),
            c if (c as u32) < 0x20 => out.push_str(&format!("\\u{:04x}", c as u32)),
            c => out.push(c),
        }
    }
    out.push('"');
    out
}

fn field<'a>(line: &'a str, key: &str) -> Option<&'a str> {
    let pat = format!("\"{}\":", key);
    let at = line.find(&pat)? + pat.len();
    let rest = line[at..].trim_start();
    if !rest.starts_with('"') {
        return None;
    }
    let mut out = String::new();
    let mut chars = rest[1..].chars();
    while let Some(c) = chars.next() {
        match c {
            '"' => return Some(Box::leak(out.into_boxed_str())),
            '\\' => match chars.next() {
                Some('"') => out.push('"'),
                Some('\\') => out.push('\\'),
                Some('n') => out.push('\n'),
                Some('r') => out.push('\r'),
                Some('t') => out.push('\t'),
                Some('/') => out.push('/'),
                Some('b') => out.push('\x08'),
                Some('f') => out.push('\x0c'),
                Some('u') => {
                    let hex: String = chars.by_ref().take(4).collect();
                    if let Ok(n) = u32::from_str_radix(&hex, 16) {
                        if let Some(ch) = char::from_u32(n) {
                            out.push(ch);
                        }
                    }
                }
                Some(other) => out.push(other),
                None => break,
            },
            c => out.push(c),
        }
    }
    None
}

fn main() {
    let stdin = io::stdin();
    let stdout = io::stdout();
    let mut out = io::BufWriter::new(stdout.lock());
    let mut guard: Option<Guard> = None;
    for line in stdin.lock().lines() {
        let Ok(line) = line else { break };
        if line.trim().is_empty() {
            continue;
        }
        let op = field(&line, "op").unwrap_or("");
        let response = match op {
            "reset" => {
                let home = field(&line, "home").unwrap_or("/home/leon");
                guard = Some(Guard::new(home));
                "{\"ok\":true}".to_string()
            }
            "text" => {
                let Some(g) = guard.as_mut() else {
                    writeln!(out, "{{\"ok\":false,\"blocked\":false,\"reason\":\"\"}}").ok();
                    continue;
                };
                let text = field(&line, "text").unwrap_or("");
                let result = g.text(text);
                match result {
                    Ok(()) => "{\"ok\":true,\"blocked\":false,\"reason\":\"\"}".to_string(),
                    Err(reason) => format!("{{\"ok\":true,\"blocked\":true,\"reason\":{}}}", esc(reason)),
                }
            }
            "stroke" => {
                let Some(g) = guard.as_mut() else {
                    writeln!(out, "{{\"ok\":false,\"blocked\":false,\"reason\":\"\"}}").ok();
                    continue;
                };
                let kind = field(&line, "stroke").unwrap_or("");
                let result = match kind {
                    "char" => {
                        let ch = field(&line, "char").unwrap_or("").chars().next().unwrap_or(' ');
                        g.stroke(Stroke::Char(ch))
                    }
                    "enter" => g.stroke(Stroke::Enter),
                    "back" => g.stroke(Stroke::Back),
                    "word" => g.stroke(Stroke::Word),
                    "delete" => g.stroke(Stroke::Delete),
                    "tab" => g.stroke(Stroke::Tab),
                    "paste" => g.stroke(Stroke::Paste),
                    "hidden" => g.stroke(Stroke::Hidden),
                    "other" => g.stroke(Stroke::Other),
                    _ => {
                        writeln!(out, "{{\"ok\":false,\"blocked\":false,\"reason\":\"invalid stroke\"}}").ok();
                        continue;
                    }
                };
                match result {
                    Ok(()) => "{\"ok\":true,\"blocked\":false,\"reason\":\"\"}".to_string(),
                    Err(reason) => format!("{{\"ok\":true,\"blocked\":true,\"reason\":{}}}", esc(reason)),
                }
            }
            _ => "{\"ok\":false,\"blocked\":false,\"reason\":\"unknown op\"}".to_string(),
        };
        writeln!(out, "{response}").ok();
        out.flush().ok();
    }
}
