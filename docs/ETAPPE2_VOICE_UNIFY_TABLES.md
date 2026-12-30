# ETAPPE 2d / Gate 8a — Voice/Unify Tabellen-Dump (`packages/voice/` + `packages/app/`)
Programmatisch extrahiert (inline stdin Python, `python3 - <<'PY' ... PY`), keine Temp-Skripte, keine Code-Edits. Quellen strikt read-only: `stoop` @ `b74bb2ea2aaa460c4d8a8e8c2640ae9e245057cc` (`/home/leon211/Projects/cua-agent-turbo`), Blood `blood 0.0.26 (#9278c48e, store vintage #33f2e756)`. Jede Tabelle unten ist ein wörtlicher Dump ab Platte — keine Hand-Zusammenfassung, keine Teil-Listen.
Vollständige Quelldateien sind pro Abschnitt zusätzlich verbatim angehängt (Vierfach-Backtick-Fences), damit jeder benannte Eintrag auch ohne Parser-Annahme im Dokument steht.
## 1. Wake-Word, Meaning, Segmenter & Language Tables
Quellen: `ui/src/voice/words.rs`, `ui/src/voice/mod.rs`, `ui/src/voice/segment.rs`, `ui/src/settings.rs`
### 1.1 Index aller Wortlisten-`const`-[&str]-Arrays (balanciert geparst, Kommentare entfernt)

| Datei | Konstante | Deklariert `[&str; N]` | Strings im Literal (kommentarbereinigt) |
|---|---|---|---|
| `ui/src/voice/words.rs` | `STOP` | 37 | 37 |
| `ui/src/voice/words.rs` | `FILLER` | 41 | 41 |
| `ui/src/voice/words.rs` | `PAUSE` | 2 | 24 |
| `ui/src/voice/words.rs` | `RESUME` | 2 | 28 |
| `ui/src/voice/words.rs` | `APPROVAL` | 14 | 14 |
| `ui/src/voice/words.rs` | `LAST` | 7 | 7 |
| `ui/src/voice/words.rs` | `AFTERWARDS` | 12 | 12 |
| `ui/src/voice/words.rs` | `LEAD` | 5 | 5 |
| `ui/src/voice/words.rs` | `NO_STOP` | 8 | 8 |
| `ui/src/voice/words.rs` | `QUOTING` | 13 | 13 |
| `ui/src/voice/words.rs` | `NAME` | 10 | 10 |
| `ui/src/voice/words.rs` | `LIKELY` | 7 | 7 |
| `ui/src/voice/words.rs` | `ORDER` | (String) | 1 |
| `ui/src/voice/words.rs` | `GLUED` | 3 | 3 |
| `ui/src/voice/words.rs` | `NOT_NAME` | 6 | 6 |
| `ui/src/voice/words.rs` | `CALL` | 9 | 9 |
| `ui/src/voice/words.rs` | `OPEN` | 66 | 66 |
| `ui/src/voice/words.rs` | `TALK` | 34 | 34 |
| `ui/src/voice/words.rs` | `NOT` | 5 | 5 |
| `ui/src/voice/words.rs` | `FIRM` | 6 | 6 |
| `ui/src/voice/words.rs` | `SHORTCUT` | 23 | 23 |
| `ui/src/voice/words.rs` | `GERMAN` | 24 | 24 |
| `ui/src/settings.rs` | `TURBO` | (String) | 1 |

Gesamt Strings über alle geparsten Wortlisten: **383** (distinct: 300). Skalare `const`s (FRAME/START/BEFORE/LONGEST/CHECK/PATIENT/ALONE/APART/WINDOW/DEAF/RATE u.a.) stehen in §1.2; die Lauflisten selbst verbatim in §1.6–§1.9.
### 1.2 Alle `const`-Zeilen (Numerik/Timing/Schwellen) aus §1-Dateien
#### `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/words.rs`
````text
7: const STOP: [&str; 37] = [
47: const FILLER: [&str; 41] = [
91: const PAUSE: [&[&str]; 2] = [
95: const RESUME: [&[&str]; 2] = [
102: const APPROVAL: [&str; 14] =
106: const LAST: [&str; 7] = ["stop", "stopp", "halt", "abbrechen", "abbruch", "cancel", "abort"];
108: const AFTERWARDS: [&str; 12] = ["it", "that", "now", "please", "everything", "bitte", "jetzt", "sofort", "das", "alles", "mal", "doch"];
110: const LEAD: [&str; 5] = ["nein", "nee", "no", "falsch", "wrong"];
112: const NO_STOP: [&str; 8] = ["bus", "tram", "train", "next", "nearest", "don't", "dont", "non"];
114: const QUOTING: [&str; 13] =
119: const NAME: [&str; 10] = ["stoop", "stoops", "stoup", "stoob", "zoop", "zoup", "shoop", "stup", "stupe", "stub"];
121: const CLEAR: usize = 7;
124: const LIKELY: [&str; 7] = ["stu", "stew", "soup", "tube", "tub", "tup", "dupe"];
125: const ORDER: &str = "öffne schreib schreibe scroll scrolle klick klicke such suche starte schließ schließe tipp tippe zeig zeige \
130: const GLUED: [&str; 3] = ["stoop", "stup", "stub"];
131: const NOT_NAME: [&str; 6] = ["stupid", "stubb", "stube", "stupor", "stupen", "stups"];
133: const CALL: [&str; 9] = ["hey", "hi", "hallo", "hello", "okay", "ok", "ja", "yes", "so"];
136: const OPEN: [&str; 66] = [
143: const TALK: [&str; 34] = [
235:     const NOT: [&str; 5] = ["nicht", "not", "don't", "never", "nie"];
241:     const FIRM: [&str; 6] = ["stoppe", "stoppen", "aufhören", "anhalten", "quit", "schluss"];
265: const SHORTCUT: [&str; 23] = [
384:     const GERMAN: [&str; 24] = [
````
#### `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/mod.rs`
````text
33: const TAIL: usize = RATE as usize / 5;
35: const SHORTEST: usize = RATE as usize * 2 / 5;
37: const LONGEST: usize = RATE as usize * 60;
40: const LEAD: usize = RATE as usize * 3 / 10;
42: const WINDOW: usize = 78 * FRAME;
45: const CALM: Duration = Duration::from_millis(400);
46: const CHATTER: usize = RATE as usize * 3 / 2;
48: const APART: usize = 10;
50: const CHECK: usize = 18;
51: const PATIENT: usize = 28;
52: const UNFINISHED: usize = 60;
54: const ATTENTIVE: usize = 250;
56: const ALONE: usize = 22;
58: const PAUSE: usize = 6;
60: const BRIEF: usize = 22;
63: const LATE: Duration = Duration::from_secs(1);
65: const DEAF: Duration = Duration::from_secs(3);
67: const UNLOAD: Duration = Duration::from_secs(300);
801:     const LONG_SILENCE: usize = 70;
````
#### `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/segment.rs`
````text
6: pub const FRAME: usize = 512;
8: pub const BEFORE: usize = 16;
10: const START: usize = 3;
12: const SHORTEST: usize = 5;
14: const LONGEST: usize = 1875;
99:     const SILENCE: usize = 22;
````
#### `/home/leon211/Projects/cua-agent-turbo/ui/src/settings.rs`
````text
23:     pub const ALL: [Self; 3] = [Self::Auto, Self::De, Self::En];
69: const TURBO: &str = "turbo";
````
### 1.3 Schwellen/`Duration`/Geschwindigkeits-Zahlen (Grep: `0\.`, `Duration`, `RATE`, `DEAF`, `glance`, `FRAME`, `WINDOW`)
#### `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/words.rs`
````text
196:     for _ in 0..3 {
537:             // Already at the first word, a glance while speaking would have stopped it.
````
#### `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/mod.rs`
````text
21:     time::{Duration, Instant},
27: use mic::{Mic, PATIENCE, RATE};
28: use segment::{Edge, FRAME, Segmenter};
33: const TAIL: usize = RATE as usize / 5;
35: const SHORTEST: usize = RATE as usize * 2 / 5;
37: const LONGEST: usize = RATE as usize * 60;
40: const LEAD: usize = RATE as usize * 3 / 10;
42: const WINDOW: usize = 78 * FRAME;
45: const CALM: Duration = Duration::from_millis(400);
46: const CHATTER: usize = RATE as usize * 3 / 2;
47: /// A sentence meant for someone else is over after 0.3 seconds of silence. The next one could start with the name.
49: /// A command may have short pauses. After 0.6 seconds it is clear whether it is stuck in the middle of a sentence.
50: const CHECK: usize = 18;
51: const PATIENT: usize = 28;
52: const UNFINISHED: usize = 60;
59: /// What lasts at most this long (0.7 seconds) can be a misheard "stop".
61: /// A glance at the sentence may compute for this long. After that, the agent pauses without waiting for speech
63: const LATE: Duration = Duration::from_secs(1);
65: const DEAF: Duration = Duration::from_secs(3);
67: const UNLOAD: Duration = Duration::from_secs(300);
229:         let (mut sum, mut count) = (0.0, 0);
233:             if count >= RATE as usize / 20 {
237:                 (sum, count) = (0.0, 0);
251:     ((10.0 * power.max(1e-9).log10() + 50.0) / 40.0).clamp(0.0, 1.0)
300:     /// Length of the sentence at the last glance at it
301:     glanced: usize,
302:     /// The last glance already fell into the silence after it. Until the next sound, the result would always be the
336:             glanced: 0,
347:                 _ if self.hands_free => DEAF,
349:                 _ => Duration::MAX,
353:                 if wait == Duration::MAX { inputs.recv().map_err(|_| RecvTimeoutError::Disconnected) } else { inputs.recv_timeout(wait) };
367:             self.glance();
390:                 self.talk = Some(Talk { lead: pcm.len(), end: LONGEST + pcm.len(), pcm });
473:             && (pcm.iter().any(|sample| *sample != 0.0) || at.elapsed() > Duration::from_millis(500))
493:         let (frames, remainder) = rest.as_chunks::<FRAME>();
510:                     (self.glanced, self.settled, self.obeyed, self.draft) = (self.segmenter.speech.len(), false, false, None);
542:             (Sentence::Mine, Some(text)) if words::is_stop(text) || matches!(meaning(text), Meaning::Pause | Meaning::Resume) => CHECK,
543:             (Sentence::Mine, Some(text)) if words::is_unfinished(text) => UNFINISHED,
544:             (Sentence::Mine, _) => PATIENT,
565:             eprintln!("[voice] {} ms of sound in {} ms: {result:?}", pcm.len() * 1000 / RATE as usize, start.elapsed().as_millis());
583:         let mut pcm: Vec<f32> = (talk.lead..LEAD).map(|n| (n as f32 * 1.7).sin() * 0.0005).collect();
600:     fn glance(&mut self) {
602:         let often = self.backend.as_ref().map_or(Duration::ZERO, Backend::glance);
603:         let is_calm = self.busy == Busy::No || self.sentence == Sentence::Unknown && length > CHATTER + segment::BEFORE * FRAME;
604:         let pause = if is_calm { often.max(CALM) } else { often }.as_millis() as usize * RATE as usize / 1000;
605:         let is_due = length >= self.glanced + pause && !self.settled;
609:             Sentence::Mine if self.segmenter.silent >= CHECK => {
617:             Sentence::Mine if is_due && length <= WINDOW && matches!(self.busy, Busy::Agent | Busy::Asking) => {
618:                 (self.glanced, self.settled) = (length, self.segmenter.silent >= PAUSE);
629:             Sentence::Unknown if self.busy == Busy::No && length > WINDOW => self.sentence = Sentence::Other,
632:                 (self.glanced, self.settled) = (length, self.segmenter.silent >= PAUSE);
633:                 let pcm = self.segmenter.speech[length.saturating_sub(WINDOW)..].to_vec();
636:                 if length <= WINDOW && !self.obeyed && after_name(&text).is_some() {
674:         let start = if sentence == Sentence::Unknown { &pcm[..pcm.len().min(WINDOW)] } else { &pcm[..] };
678:                 if pcm.len() > WINDOW && self.busy != Busy::No {
679:                     text = self.transcribe(&pcm[pcm.len() - WINDOW..]).unwrap_or_default();
683:             if pcm.len() > WINDOW {
762:             for frame in pcm.chunks(FRAME) {
793:         for _ in 0..frames {
794:             engine.take(Input::Audio(vec![word as f32; FRAME]));
795:             engine.glance();
915:                 Ok(if pcm.len() < 25 * FRAME { self.0 } else { self.1 }.into())
936:                 for gap in 0..75 {
970:         engine.ears = Some(Box::new(|_: &[f32]| 0.0));
973:         inputs.send(Input::Audio(vec![0.0; FRAME])).unwrap();
974:         thread::sleep(DEAF + Duration::from_millis(300));
985:                 thread::sleep(LATE + Duration::from_millis(100));
1096:                 (seed >> 8) as f32 / 16_777_216.0 - 0.5
1098:             (0..count * FRAME).map(|_| next() * 0.002).collect()
1104:                 std::fs::read(file).unwrap()[44..].as_chunks::<2>().0.iter().map(|b| f32::from(i16::from_le_bytes(*b)) / 32768.0).collect();
1106:             for frame in sound.chunks(FRAME) {
1108:                 engine.glance();
````
#### `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/segment.rs`
````text
6: pub const FRAME: usize = 512;
8: pub const BEFORE: usize = 16;
10: const START: usize = 3;
14: const LONGEST: usize = 1875;
44:             let excess = self.before.len().saturating_sub(BEFORE * FRAME);
46:             self.voiced = if probability >= 0.5 { self.voiced + 1 } else { 0 };
47:             if self.voiced < START {
51:             self.lead = self.speech.len() / FRAME - START;
56:         if probability >= 0.35 {
62:         if self.silent < patience && self.speech.len() < LONGEST * FRAME {
69:         let quiet = self.silent.min(BEFORE) * FRAME;
81:         (self.speech.len() / FRAME).saturating_sub(self.silent + self.lead)
86:         let end = &self.speech[self.speech.len().saturating_sub(BEFORE * FRAME)..];
102:         (0..count).filter_map(|_| segmenter.push(&[probability; FRAME], probability, SILENCE)).collect()
108:         assert_eq!(feed(&mut s, 50, 0.1), []);
109:         assert_eq!(feed(&mut s, 20, 0.9), [Edge::Start]);
110:         assert_eq!(feed(&mut s, 10, 0.1), [], "eine kurze Pause beendet den Satz nicht");
111:         assert_eq!(feed(&mut s, 5, 0.9), []);
112:         assert_eq!(feed(&mut s, SILENCE, 0.1), [Edge::End]);
114:         assert_eq!(s.speech.len(), (BEFORE + 17 + 10 + 5 + SILENCE) * FRAME);
116:         assert_eq!(feed(&mut s, 3, 0.9), [Edge::Start]);
123:         feed(&mut s, 30, 0.9);
124:         assert_eq!(feed(&mut s, SILENCE, 0.1), [Edge::End]);
125:         assert_eq!((s.recent().len(), s.recent()[0]), (BEFORE * FRAME, 0.1));
126:         assert_eq!(feed(&mut s, START, 0.9), [Edge::Start]);
128:         assert_eq!(s.speech.len(), BEFORE * FRAME);
129:         assert_eq!((s.speech[0], s.spoken()), (0.1, 3));
135:         assert_eq!(feed(&mut s, 2, 0.9), []);
136:         assert_eq!(feed(&mut s, 5, 0.1), []);
137:         assert_eq!(feed(&mut s, 4, 0.9), [Edge::Start]);
138:         assert_eq!(feed(&mut s, SILENCE, 0.1), [Edge::Noise]);
139:         assert_eq!(feed(&mut s, LONGEST - BEFORE + START, 0.9), [Edge::Start, Edge::End]);
````
#### `/home/leon211/Projects/cua-agent-turbo/ui/src/settings.rs`
````text
(no matches)
````
### 1.4 `forbids()`-Regeln (Block + alle Grep-Treffer)
#### `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/words.rs` grep
````text
234: fn forbids(clause: &[String]) -> bool {
243:     halts(clause) && (count(&LAST) + count(&FIRM) > 0 || count(&STOP) > 1) || forbids(clause)
````
#### `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/words.rs` forbids-Block
````rust
fn forbids(clause: &[String]) -> bool {
    const NOT: [&str; 5] = ["nicht", "not", "don't", "never", "nie"];
    clause.iter().any(|word| NOT.contains(&word.as_str())) && only(clause, RESUME[0], &[RESUME[1], &NOT, &["do", "mehr"]])
}
````
### 1.5 Unit-Test-Funktionsnamen (`#[test]` → `fn`)
- `words.rs` (`7`): `stop_words_and_commands`, `only_a_clear_stop_needs_no_name`, `a_sentence_can_hang_in_the_middle`, `the_name_is_cut_off`, `a_half_heard_name_is_not_a_clear_one`, `only_a_clear_resume_needs_no_name`, `picks_the_voice`
- `voice/mod.rs` (`21`): `reloading_discards_both_cached_models_even_when_the_backend_is_unchanged`, `only_the_name_starts_something`, `a_new_command_replaces_the_run`, `after_the_name_alone_the_next_sentence_counts`, `a_command_may_hang_in_the_middle`, `stop_interrupts_while_the_word_is_still_spoken`, `what_follows_a_stop_starts_nothing`, `a_lone_misheard_word_stops_but_talk_does_not`, `pause_and_go_on`, `a_name_that_was_none_after_all_starts_nothing`, `a_stop_counts_after_any_pause_and_never_starts_something`, `a_named_stop_is_never_a_new_task`, `a_stop_counts_in_a_talk_that_began_before_the_agent`, `a_microphone_that_falls_silent_is_reported`, `a_slow_recognition_lets_the_agent_rest`, `a_yes_does_not_answer_the_question`, `own_voice_is_ignored_except_for_stop`, `push_to_talk_keeps_the_last_syllable`, `push_to_talk_keeps_the_first_word`, `what_is_forgotten_never_arrives`, `real_recordings`
### 1.6 Verbatim: `words.rs`
````rust
//! What a spoken sentence means and whether it is meant for stoop.
//!
//! The rule behind it: a mishearing must never cause the agent to keep going. Every speech recognition sometimes
//! misunderstands short words ("Stopp" as "Shop"). That is why a single misunderstood word stops it.

/// Stop alone or with filler words.
const STOP: [&str; 37] = [
    "stop",
    "stopp",
    "stoppe",
    "stoppen",
    "stoppt",
    "halt",
    "anhalten",
    "abbrechen",
    "abbruch",
    "aufhören",
    "auf",
    "cancel",
    "abort",
    "quit",
    "enough",
    "genug",
    "schluss",
    "ende",
    "nein",
    "no",
    "nicht",
    "stops",
    "stopping",
    "aus",
    "brich",
    "ab",
    "hör",
    "höre",
    // This is how Parakeet often hears a short "Stopp".
    "shop",
    "schopp",
    "stob",
    "top",
    "topp",
    "chop",
    "hop",
    "hopp",
    "stock",
];
const FILLER: [&str; 41] = [
    "bitte",
    "please",
    "jetzt",
    "now",
    "sofort",
    "immediately",
    "it",
    "that",
    "this",
    "the",
    "das",
    "den",
    "die",
    "alles",
    "everything",
    "all",
    "agent",
    "stoop",
    "hey",
    "okay",
    "ok",
    "mal",
    "doch",
    "damit",
    "right",
    "away",
    "oh",
    "äh",
    "uh",
    "und",
    "and",
    "on",
    "a",
    "just",
    "einfach",
    "sofortiger",
    "task",
    "run",
    "job",
    "aufgabe",
    "kurz",
];
/// One from the first list must appear, alongside only the second and [`FILLER`].
const PAUSE: [&[&str]; 2] = [
    &["pause", "paused", "ause", "phase", "faze", "pausiere", "pausieren", "pausier", "warte", "warten", "wait", "moment", "hold"],
    &["mach", "mache", "machen", "eine", "einen", "for", "one", "second", "sec", "minute", "sekunde"],
];
const RESUME: [&[&str]; 2] = [
    &["weiter", "weitermachen", "fortsetzen", "fortfahren", "fort", "continue", "resume", "unpause", "go on", "carry on", "keep going"],
    &[
        "mach", "mache", "machen", "setz", "setze", "fahr", "fahre", "geht", "geht's", "go", "carry", "keep", "going", "kannst", "du",
        "you", "can",
    ],
];
const APPROVAL: [&str; 14] =
    ["ja", "yes", "yeah", "yep", "jo", "allow", "erlauben", "erlaube", "ok", "okay", "mach", "genau", "sure", "do"];

/// At the end of a sentence only these stop, "Mach Bluetooth aus" is a command.
const LAST: [&str; 7] = ["stop", "stopp", "halt", "abbrechen", "abbruch", "cancel", "abort"];
/// What may still come after the "Stopp".
const AFTERWARDS: [&str; 12] = ["it", "that", "now", "please", "everything", "bitte", "jetzt", "sofort", "das", "alles", "mal", "doch"];
/// Often stands before a "Stopp" without a comma.
const LEAD: [&str; 5] = ["nein", "nee", "no", "falsch", "wrong"];
/// After these words, "stop" is not a command.
const NO_STOP: [&str; 8] = ["bus", "tram", "train", "next", "nearest", "don't", "dont", "non"];
/// These are the starts of words after which "Stopp" is a button label or a text.
const QUOTING: [&str; 13] =
    ["klick", "click", "drück", "press", "tipp", "tap", "type", "wähl", "select", "choose", "schreib", "write", "button"];

/// A sentence meant for stoop begins with these. Next to the name is how Parakeet still understood it with six voices.
/// "So", "Zu" and "Stop" are missing, because other sentences begin with them too.
const NAME: [&str; 10] = ["stoop", "stoops", "stoup", "stoob", "zoop", "zoup", "shoop", "stup", "stupe", "stub"];
/// The first of these are not a word otherwise. The rest could also be the start of another word.
const CLEAR: usize = 7;
/// Parakeet also understands the name this way with some voices. But these words really exist, so they only count
/// directly before a command: "Tube scroll down", not "Tube strikes are back".
const LIKELY: [&str; 7] = ["stu", "stew", "soup", "tube", "tub", "tup", "dupe"];
const ORDER: &str = "öffne schreib schreibe scroll scrolle klick klicke such suche starte schließ schließe tipp tippe zeig zeige \
    geh gehe spiel spiele lösch lösche kopier kopiere füg füge drück drücke wechsel wechsle lies lade stell \
    stelle schalte mach mache wähl wähle markier markiere open tell type write click search start close show go \
    play delete copy paste press switch read set turn find select launch run send download save create make look";
/// This is how the name sticks to the next word ("Stubscroll weiter"), except in [`NOT_NAME`].
const GLUED: [&str; 3] = ["stoop", "stup", "stub"];
const NOT_NAME: [&str; 6] = ["stupid", "stubb", "stube", "stupor", "stupen", "stups"];
/// May stand before the name.
const CALL: [&str; 9] = ["hey", "hi", "hallo", "hello", "okay", "ok", "ja", "yes", "so"];

/// Something still comes after this.
const OPEN: [&str; 66] = [
    "und", "oder", "aber", "dass", "weil", "wenn", "ob", "also", "dann", "sondern", "denn", "als", "wie", "wo", "der", "die", "das", "den",
    "dem", "des", "ein", "eine", "einen", "einem", "einer", "mein", "meine", "meinen", "im", "in", "auf", "an", "am", "mit", "für", "von",
    "vom", "zu", "zum", "zur", "bei", "beim", "nach", "ähm", "äh", "and", "or", "but", "that", "because", "if", "then", "the", "a", "an",
    "my", "to", "of", "with", "for", "from", "at", "into", "um", "uh", "so",
];
/// People also say these alone to others or to themselves. A misheard "Stopp" sounds different.
const TALK: [&str; 34] = [
    "also", "hm", "hmm", "mhm", "aha", "ach", "na", "naja", "tja", "äh", "ähm", "uh", "um", "oh", "wow", "danke", "thanks", "was", "what",
    "wie", "hä", "tschüss", "bye", "stimmt", "gut", "good", "super", "cool", "nice", "klar", "krass", "scheiße", "shit", "fertig",
];

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Meaning {
    /// Nothing understood
    Nothing,
    /// Only stop
    Stop,
    /// Let it rest until [`Meaning::Resume`] comes
    Pause,
    Resume,
    /// A yes. The caller decides whether it should answer an approval prompt.
    Approval,
    /// Stop and then carry out this command
    Command,
}

pub fn words(text: &str) -> Vec<String> {
    let clean: String =
        text.to_lowercase().replace('’', "'").chars().map(|c| if c.is_alphanumeric() || c == '\'' { c } else { ' ' }).collect();
    clean.split_whitespace().map(str::to_owned).collect()
}

/// Whether at least one word from `needed` appears and otherwise only words from `allowed` and [`FILLER`].
fn only(words: &[String], needed: &[&str], allowed: &[&[&str]]) -> bool {
    let is_needed = |word: &String| needed.contains(&word.as_str());
    let pairs = words.windows(2).map(|pair| pair.join(" "));
    (words.iter().any(is_needed) || pairs.into_iter().any(|pair| needed.contains(&pair.as_str())))
        && words
            .iter()
            .all(|word| is_needed(word) || FILLER.contains(&word.as_str()) || allowed.iter().any(|list| list.contains(&word.as_str())))
}

/// "Hey Stoop" sometimes becomes one word, with German voices also "Heißtube".
fn is_called(word: &str) -> bool {
    let name = ["heiß", "high", "hey"].iter().find_map(|call| word.strip_prefix(call)).unwrap_or_default();
    word.ends_with("stoop") || ["toop", "tub", "tube", "tup", "stub", "stube", "stup"].contains(&name)
}

/// Whether that is a command and not just any sentence.
fn orders(text: &str) -> bool {
    let words = words(text);
    words.first().is_some_and(|first| ORDER.split(' ').any(|order| order == first))
        || halts(&words)
        || matches!(meaning(text), Meaning::Pause | Meaning::Resume)
}

/// What comes after the name. Without the name at the start, the sentence is meant for someone else.
pub fn after_name(text: &str) -> Option<&str> {
    let mut rest = text;
    for _ in 0..3 {
        rest = rest.trim_start_matches(|c: char| !c.is_alphanumeric());
        let end = rest.find(|c: char| !c.is_alphanumeric()).unwrap_or(rest.len());
        let word = rest[..end].to_lowercase();
        let is_glued =
            |start: &&&str| word.len() > start.len() + 2 && word.starts_with(**start) && !NOT_NAME.iter().any(|not| word.starts_with(not));
        let cut = if NAME.contains(&word.as_str()) || is_called(&word) || LIKELY.contains(&word.as_str()) && orders(&rest[end..]) {
            end
        } else if let Some(start) = GLUED.iter().find(is_glued) {
            start.len()
        } else if CALL.contains(&word.as_str()) {
            rest = &rest[end..];
            continue;
        } else {
            return None;
        };
        return Some(rest[cut..].trim_start_matches(|c: char| !c.is_alphanumeric()));
    }
    None
}

/// Whether the name was said so clearly that a later mishearing no longer calls it into question. Otherwise a "Stup"
/// in the middle of a word becomes "Stupide Idee" at the end.
pub fn is_clear_name(text: &str) -> bool {
    words(text).iter().take(3).any(|word| NAME[..CLEAR].contains(&word.as_str()) || word.starts_with("stoop") || is_called(word))
}

fn sentences(text: &str) -> impl DoubleEndedIterator<Item = Vec<String>> {
    text.split(['.', '!', '?', '…']).map(words).filter(|sentence| !sentence.is_empty())
}

fn halts(sentence: &[String]) -> bool {
    let has = |list: &[&str]| sentence.iter().any(|word| list.contains(&word.as_str()));
    // "Mach das auf" and "Mach den Shop auf" are commands, "Mach Schluss" is not.
    only(sentence, &STOP, &PAUSE) && (!has(&["mach", "mache", "machen"]) || has(&LAST) || has(&["schluss", "ende", "aufhören", "genug"]))
}

/// "Nicht weitermachen"
fn forbids(clause: &[String]) -> bool {
    const NOT: [&str; 5] = ["nicht", "not", "don't", "never", "nie"];
    clause.iter().any(|word| NOT.contains(&word.as_str())) && only(clause, RESUME[0], &[RESUME[1], &NOT, &["do", "mehr"]])
}

/// A clause that is nothing but a clear "Stopp", also "hör auf" or "brich ab".
fn is_firm(clause: &[String]) -> bool {
    const FIRM: [&str; 6] = ["stoppe", "stoppen", "aufhören", "anhalten", "quit", "schluss"];
    let count = |list: &[&str]| clause.iter().filter(|word| list.contains(&word.as_str())).count();
    halts(clause) && (count(&LAST) + count(&FIRM) > 0 || count(&STOP) > 1) || forbids(clause)
}

fn clauses(text: &str) -> impl DoubleEndedIterator<Item = Vec<String>> {
    text.split([',', '.', '!', '?', '…', ';', '–', '\u{2014}']).map(words).filter(|clause| !clause.is_empty())
}

/// Whether nothing but stopping is meant, also with weak words like "nein" or "genug".
pub fn is_only_stop(text: &str) -> bool {
    halts(&words(text))
}

/// Whether the sentence hangs in the middle, for example after "und" or "dass". Parakeet then puts no period either.
/// A single word alone is not yet a command.
pub fn is_unfinished(text: &str) -> bool {
    let text = text.trim_end();
    words(text).len() == 1
        || text.ends_with([',', ':', '-', '…'])
        || !text.ends_with(['.', '!', '?']) && words(text).last().is_some_and(|word| OPEN.contains(&word.as_str()))
}

/// Single words that `stoop` carries out at once, see `agent/src/instant.ts`. None of them sounds like a "Stopp".
const SHORTCUT: [&str; 23] = [
    "runter",
    "hoch",
    "zurück",
    "vorwärts",
    "suchen",
    "kopieren",
    "einfügen",
    "rückgängig",
    "wiederholen",
    "aktualisieren",
    "leertaste",
    "enter",
    "escape",
    "space",
    "reload",
    "refresh",
    "back",
    "forward",
    "find",
    "undo",
    "redo",
    "copy",
    "paste",
];

/// Whether the text is one such word and nothing else. That only counts while nothing runs.
pub fn is_shortcut(text: &str) -> bool {
    matches!(&words(text)[..], [word] if SHORTCUT.contains(&word.as_str()))
}

/// Whether the text begins with a clear "Stopp" on its own. What comes after it no longer counts.
fn opens_with_stop(text: &str) -> bool {
    clauses(text).next().is_some_and(|clause| is_firm(&clause))
}

/// Whether the last clause is a clear "Stopp" on its own: "Das ist falsch, stopp!"
fn ends_with_stop(text: &str) -> bool {
    clauses(text).next_back().is_some_and(|clause| is_firm(&clause))
}

/// A clear "Stopp" while an agent is running, even without the name before it. Then it counts in every place where it
/// stands on its own, because stopping once too often does no harm. Single words like "nein" are also said to others.
pub fn is_urgent(text: &str) -> bool {
    let words = words(text);
    let is_word = |at: Option<usize>| at.is_some_and(|at| ["stop", "stopp"].contains(&words[at].as_str()));
    // Punctuation is often missing: "Nein stopp das ist falsch", "Das ist falsch stopp"
    let first = words.iter().position(|word| ![&LEAD[..], &CALL[..], &TALK[..]].iter().any(|list| list.contains(&word.as_str())));
    let last = words.iter().rposition(|word| !AFTERWARDS.contains(&word.as_str()));
    let is_told = |at: usize| at > 0 && (words[at - 1] == "not" || NO_STOP.contains(&words[at - 1].as_str()));
    clauses(text).any(|clause| is_firm(&clause))
        || text.split(':').map(self::words).any(|part| is_firm(&part))
        || sentences(text).next_back().is_some_and(|last| is_firm(&last))
        || is_word(first)
        || is_word(last) && !last.is_some_and(is_told)
}

/// Whether the text wants to stop: its first or last sentence consists only of that, or it ends with it. If you say
/// "Öffne den Rechner … stopp!" in one breath, you want no new run, and after "Stopp!" the rest no longer counts
/// either. "Klick auf Abbrechen" stays a command.
pub fn is_stop(text: &str) -> bool {
    let words = words(text);
    let last = words.iter().rposition(|word| !AFTERWARDS.contains(&word.as_str()));
    let quoted = || words.iter().any(|word| QUOTING.iter().any(|start| word.starts_with(start)));
    // "Show me the nearest bus stop"
    let is_place = |at: usize| at > 0 && NO_STOP.contains(&words[at - 1].as_str());
    opens_with_stop(text)
        || ends_with_stop(text)
        // A "Nein." at the end of "Schreib Anna: Hast du Zeit? Nein." belongs to the text.
        || sentences(text).next_back().is_some_and(|last| halts(&last)) && !quoted()
        || last.is_some_and(|at| LAST.contains(&words[at].as_str()) && !is_place(at)) && !quoted()
}

/// A "Weiter" that counts even without the name. People also say "Und weiter?" or "Go on" to others.
pub fn is_clear_resume(text: &str) -> bool {
    let words = words(text);
    let clear = ["weiter", "weitermachen", "fortsetzen", "fortfahren", "continue", "resume", "unpause"];
    meaning(text) == Meaning::Resume
        && !text.contains('?')
        && words.iter().any(|word| clear.contains(&word.as_str()))
        // "Mach du mal weiter" is usually meant for someone in the room.
        && !words.iter().any(|word| ["und", "and", "du", "you"].contains(&word.as_str()))
}

pub fn meaning(text: &str) -> Meaning {
    let words = words(text);
    match words.len() {
        0 => Meaning::Nothing,
        _ if only(&words, PAUSE[0], &PAUSE) => Meaning::Pause,
        _ if only(&words, RESUME[0], &RESUME) => Meaning::Resume,
        1..=4
            if words.iter().all(|word| {
                APPROVAL.contains(&word.as_str()) || ["bitte", "please", "das", "it", "go", "ahead"].contains(&word.as_str())
            }) =>
        {
            Meaning::Approval
        }
        // A single word is not a usable command, but often a misheard "Stopp".
        1 => Meaning::Stop,
        _ if is_stop(text) => Meaning::Stop,
        _ => Meaning::Command,
    }
}

/// A word on its own that is neither approval nor a filler word. Spoken during a pause, it is often a misheard "Stopp".
pub fn is_odd(text: &str) -> bool {
    let words = words(text);
    words.len() == 1
        && ![&APPROVAL[..], &FILLER[..], &CALL[..], &NAME[..], &LIKELY[..], &TALK[..]].iter().any(|list| list.contains(&words[0].as_str()))
}

/// Whether that sounds like the answer to an approval prompt, even half misheard ("Ja, erlauben" as "Yeah, eleven").
pub fn is_answer(text: &str) -> bool {
    let words = words(text);
    meaning(text) == Meaning::Approval || words.len() <= 3 && words.first().is_some_and(|word| APPROVAL.contains(&word.as_str()))
}

/// Whether a result should be read aloud in German.
pub fn is_german(text: &str) -> bool {
    const GERMAN: [&str; 24] = [
        "der",
        "die",
        "das",
        "und",
        "ist",
        "ich",
        "nicht",
        "ein",
        "eine",
        "wurde",
        "habe",
        "hat",
        "mit",
        "auf",
        "für",
        "zu",
        "den",
        "dem",
        "im",
        "sind",
        "geöffnet",
        "fertig",
        "zeigt",
        "jetzt",
    ];
    let words = words(text);
    let hits = words.iter().filter(|word| GERMAN.contains(&word.as_str())).count();
    text.contains(['ä', 'ö', 'ü', 'ß', 'Ä', 'Ö', 'Ü']) || hits * 6 > words.len()
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn stop_words_and_commands() {
        for text in [
            "Stopp!",
            "Stop.",
            "stopp, stopp!",
            "Halt!",
            "Abbrechen!",
            "Nein, abbrechen!",
            "Hör auf!",
            "Hör jetzt bitte auf damit.",
            "Cancel that.",
            "Stop it now!",
            "Abort!",
            "Okay stop.",
            "Brich das ab!",
            "Stop everything.",
            // What comes after that is not a new command.
            "Stopp, öffne stattdessen Firefox.",
            "Stopp! Ich meinte den anderen Chat.",
            "Nein, warte, stopp!",
            // Without a pause after another sentence, or with a noise before it
            "Open the calculator and compute twelve times. Stop it!",
            "Open the calculator and stop.",
            "Chop stop.",
            "Öffne den Rechner, nein, stopp bitte!",
            "Press the button. Stop!",
            // Misheard "Stop it" and "Stopp" at the end
            "Top it.",
            "Open the calculator and compute 12 times 12. Top it.",
            "Öffne den Rechner. Shop.",
            "Mach Schluss!",
            "Mach das aus, stopp!",
            "Schreib Anna: Hast du Zeit? Stopp!",
        ] {
            assert_eq!(meaning(text), Meaning::Stop, "{text}");
        }
        // This is how Parakeet understood "Stopp", "Halt" and "Cancel" with a bad voice.
        for text in ["Shop.", "sep", "Heißt", "Oppression.", "Chopstop", "Council.", "Top."] {
            assert_eq!(meaning(text), Meaning::Stop, "{text}");
        }
        for text in [
            "Öffne den Taschenrechner.",
            "Nein, öffne stattdessen Firefox.",
            "Pause the music",
            "Wait for the download and open it",
            "Geh auf die nächste Seite",
            "Go away from this page",
            "Scroll weiter nach unten.",
            "Stop the music player",
            "Open settings",
            "Schreib nicht zu viel.",
            "Klick auf Abbrechen.",
            "Press stop now",
            "Mach Bluetooth aus.",
            "Open the shop",
            "Scroll to the top",
            "Öffne Firefox. Und dann den Rechner.",
            "Open example.com",
            "Mach das auf.",
            "Mach das aus!",
            "Mach den Shop auf.",
            "Show me the nearest bus stop.",
            "Play Don't Stop.",
            "Play Don’t Stop.",
            "Schreib Anna: Hast du Zeit? Nein.",
        ] {
            assert_eq!(meaning(text), Meaning::Command, "{text}");
        }
        for text in ["Ja.", "Yes please", "Okay.", "Ja, mach das."] {
            assert_eq!(meaning(text), Meaning::Approval, "{text}");
        }
        for text in ["Pause!", "Mach mal kurz Pause.", "Warte bitte.", "Wait a second.", "Hold on.", "Moment mal"] {
            assert_eq!(meaning(text), Meaning::Pause, "{text}");
        }
        for text in
            ["Weiter.", "Mach weiter!", "Okay, weiter geht's.", "Continue please.", "Go on.", "Keep going!", "Du kannst weitermachen."]
        {
            assert_eq!(meaning(text), Meaning::Resume, "{text}");
        }
        assert_eq!(meaning(" … "), Meaning::Nothing);
        assert!(is_answer("Yeah, eleven.") && is_answer("Ja, mach das bitte."));
        assert!(!is_answer("Nein") && !is_answer("Öffne Firefox") && !is_answer("Okay, öffne stattdessen Firefox") && !is_answer(""));
    }

    #[test]
    fn only_a_clear_stop_needs_no_name() {
        for text in [
            "Stopp!",
            "Stop.",
            "Halt!",
            "Abbrechen",
            "Hör auf!",
            "Nein, nein.",
            "Ich glaube, das ist falsch. Stopp!",
            "Stopp, warte!",
            "Stop, that is wrong.",
            "Shit, stop!",
            "Ja, stopp!",
            "Das ist falsch, stopp!",
            "Falsches Fenster, abbrechen!",
            "Falsches Fenster, brich ab!",
            "Das ist falsch stopp",
            "Das ist falsch – stopp!",
            "Ich sagte stopp!",
            "Das ist falsch, hör auf!",
            "Das ist falsch. Aufhören!",
            "That's wrong, quit!",
            "Stop don't do that",
            "Stopp das ist falsch",
            "Oh nein stopp das ist das falsche Fenster",
            "Nein, stopp, das ist das falsche Fenster!",
            "Schreib Anna: hör auf!",
            "Nicht weitermachen!",
            "Mach das nicht weiter.",
            "Don't go on.",
            "Ja Stopp",
            "Klick da nicht hin stopp",
            // Already at the first word, a glance while speaking would have stopped it.
            "Stopp mal den Film",
        ] {
            assert!(is_urgent(text), "{text}");
        }
        for text in [
            "Nein",
            "Warte",
            "auf",
            "Das ist halt",
            "Stell dir vor",
            "The bus did not stop",
            "Er hat nicht gehalten.",
            "Ich komme später, nein",
            "The bus just did not stop",
            "Where is the next stop?",
            "I am not done with it",
            "Mach nicht so weiter wie gestern",
            "",
        ] {
            assert!(!is_urgent(text), "{text}");
        }
        assert!(is_odd("Shop.") && is_odd("Oppression") && !is_odd("Okay.") && !is_odd("Stoop") && !is_odd("so was") && !is_odd("äh"));
    }

    #[test]
    fn a_sentence_can_hang_in_the_middle() {
        for text in ["Kannst du im Composer hinzufügen, dass", "Open the calculator and", "Schreib Anna,", "Öffne den", "Öffne"] {
            assert!(is_unfinished(text), "{text}");
        }
        for text in ["Öffne den Rechner.", "Schalte Bluetooth an.", "Open the settings", ""] {
            assert!(!is_unfinished(text), "{text}");
        }
    }

    #[test]
    fn the_name_is_cut_off() {
        for (text, rest) in [
            ("Stoop, öffne den Rechner.", "öffne den Rechner."),
            ("Hey Stoop! Open the browser.", "Open the browser."),
            ("Okay, hey, stoop open it", "open it"),
            ("Stoop.", ""),
            ("Soup tell Gemini that this is working.", "tell Gemini that this is working."),
            ("Tube scroll down a bit.", "scroll down a bit."),
            ("Dupe open the calculator.", "open the calculator."),
            ("Tup, schreib Anna, dass ich später komme.", "schreib Anna, dass ich später komme."),
            ("Stu Pause.", "Pause."),
            ("Dupe stop.", "stop."),
            ("Zoup, öffne den Browser", "öffne den Browser"),
            ("Heißtoop macht den Browser auf.", "macht den Browser auf."),
            ("HeysTube macht den Browser auf.", "macht den Browser auf."),
            ("Stub, schreib Anna", "schreib Anna"),
            ("Stubscroll weiter nach unten.", "scroll weiter nach unten."),
            ("HeStoop macht den Browser auf.", "macht den Browser auf."),
        ] {
            assert_eq!(after_name(text), Some(rest), "{text}");
        }
        for text in [
            "",
            "Hey",
            "Das Programm heißt Stoop.",
            "Öffne den Rechner",
            "Stupid idea",
            "Stubborn cat",
            "Stopp, das ist falsch",
            "Super, danke",
            "So machen wir das",
            "Soup is ready, come downstairs.",
            "Okay, soup or salad?",
            "Stu, can you call me later?",
            "Tube strikes are back tomorrow.",
            "Studenten haben heute frei.",
            "Soup.",
            "Stu!",
            "The tube is closed.",
            "Hast du den Browser auf?",
            "Heute geht das nicht.",
            "Zoopark ist heute geschlossen.",
            "Stupsnasen sind süß.",
            "Heimatstube Müller hat offen.",
        ] {
            assert_eq!(after_name(text), None, "{text}");
        }
    }

    #[test]
    fn a_half_heard_name_is_not_a_clear_one() {
        assert!(is_clear_name("Stoop") && is_clear_name("Hey Stoop, open") && is_clear_name("HeStoop macht") && is_clear_name("Zoop"));
        assert!(!is_clear_name("Stup") && !is_clear_name("Stub") && !is_clear_name("Soup") && !is_clear_name(""));
        assert!(!is_clear_name("Zoopark") && !is_clear_name("Stubschreib Anna") && is_clear_name("Stoopöffne den Browser"));
    }

    #[test]
    fn only_a_clear_resume_needs_no_name() {
        for text in ["Weiter.", "Mach weiter!", "Okay, weiter geht's.", "Continue please.", "Bitte weitermachen."] {
            assert!(is_clear_resume(text), "{text}");
        }
        for text in [
            "Und weiter?",
            "Weiter?",
            "Go on.",
            "Keep going!",
            "Carry on",
            "Okay und weiter",
            "Mach du mal weiter.",
            "Kannst du weitermachen",
            "Nicht weitermachen.",
            "",
        ] {
            assert!(!is_clear_resume(text), "{text}");
        }
    }

    #[test]
    fn picks_the_voice() {
        assert!(is_german("Der Taschenrechner zeigt 69.104."));
        assert!(is_german("Erledigt, Bluetooth ist aus."));
        assert!(!is_german("The calculator shows 69,104."));
        assert!(!is_german("Done."));
    }
}
````
### 1.7 Verbatim: `voice/segment.rs`
````rust
//! Cuts individual sentences out of the running audio.

use std::collections::VecDeque;

/// One VAD frame, 32 ms.
pub const FRAME: usize = 512;
/// This much audio before the detected start still belongs to it, otherwise the first sound is missing (half a second).
pub const BEFORE: usize = 16;
/// Three speech frames in a row are a start.
const START: usize = 3;
/// A short word has about ten speech frames, a knock fewer than five.
const SHORTEST: usize = 5;
/// 60 seconds, as with the speak button
const LONGEST: usize = 1875;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Edge {
    Start,
    End,
    /// It was only noise.
    Noise,
}

#[derive(Default)]
pub struct Segmenter {
    /// The last audio while nobody is speaking
    before: VecDeque<f32>,
    /// The current sentence including lead-in
    pub speech: Vec<f32>,
    pub active: bool,
    voiced: usize,
    /// Frames in `speech` before the first sound. Shortly after opening the microphone, that is fewer than usual.
    lead: usize,
    /// Silent frames in a row
    pub silent: usize,
}

impl Segmenter {
    /// `probability` is the probability of speech in this frame. After `patience` silent frames, the sentence has
    /// ended.
    pub fn push(&mut self, frame: &[f32], probability: f32, patience: usize) -> Option<Edge> {
        if !self.active {
            self.before.extend(frame);
            let excess = self.before.len().saturating_sub(BEFORE * FRAME);
            self.before.drain(..excess);
            self.voiced = if probability >= 0.5 { self.voiced + 1 } else { 0 };
            if self.voiced < START {
                return None;
            }
            self.speech = self.before.drain(..).collect();
            self.lead = self.speech.len() / FRAME - START;
            (self.active, self.silent) = (true, 0);
            return Some(Edge::Start);
        }
        self.speech.extend(frame);
        if probability >= 0.35 {
            self.voiced += 1;
            self.silent = 0;
        } else {
            self.silent += 1;
        }
        if self.silent < patience && self.speech.len() < LONGEST * FRAME {
            return None;
        }
        let voiced = std::mem::take(&mut self.voiced);
        self.active = false;
        // The silence at the end is already the lead-in for the next sentence. Otherwise someone who keeps speaking
        // would lose the start.
        let quiet = self.silent.min(BEFORE) * FRAME;
        self.before = self.speech[self.speech.len() - quiet..].iter().copied().collect();
        Some(if voiced < SHORTEST { Edge::Noise } else { Edge::End })
    }

    /// Whether the current sentence is more than a knock.
    pub fn is_word(&self) -> bool {
        self.active && self.voiced >= SHORTEST
    }

    /// Frames from the first to the last sound, even after the end of the sentence
    pub fn spoken(&self) -> usize {
        (self.speech.len() / FRAME).saturating_sub(self.silent + self.lead)
    }

    /// The audio up to now, at most half a second.
    pub fn recent(&self) -> Vec<f32> {
        let end = &self.speech[self.speech.len().saturating_sub(BEFORE * FRAME)..];
        if self.active { end.into() } else { self.before.iter().copied().collect() }
    }

    pub fn reset(&mut self) {
        *self = Self::default();
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const SILENCE: usize = 22;

    fn feed(segmenter: &mut Segmenter, count: usize, probability: f32) -> Vec<Edge> {
        (0..count).filter_map(|_| segmenter.push(&[probability; FRAME], probability, SILENCE)).collect()
    }

    #[test]
    fn cuts_out_a_sentence() {
        let mut s = Segmenter::default();
        assert_eq!(feed(&mut s, 50, 0.1), []);
        assert_eq!(feed(&mut s, 20, 0.9), [Edge::Start]);
        assert_eq!(feed(&mut s, 10, 0.1), [], "eine kurze Pause beendet den Satz nicht");
        assert_eq!(feed(&mut s, 5, 0.9), []);
        assert_eq!(feed(&mut s, SILENCE, 0.1), [Edge::End]);
        // Lead-in, already containing the first three speech frames, then the rest
        assert_eq!(s.speech.len(), (BEFORE + 17 + 10 + 5 + SILENCE) * FRAME);
        assert_eq!(s.spoken(), 20 + 10 + 5);
        assert_eq!(feed(&mut s, 3, 0.9), [Edge::Start]);
        assert_eq!((s.spoken(), s.is_word()), (3, false));
    }

    #[test]
    fn a_sentence_right_after_another_keeps_its_beginning() {
        let mut s = Segmenter::default();
        feed(&mut s, 30, 0.9);
        assert_eq!(feed(&mut s, SILENCE, 0.1), [Edge::End]);
        assert_eq!((s.recent().len(), s.recent()[0]), (BEFORE * FRAME, 0.1));
        assert_eq!(feed(&mut s, START, 0.9), [Edge::Start]);
        // No sound from the previous sentence, but all the silence before it
        assert_eq!(s.speech.len(), BEFORE * FRAME);
        assert_eq!((s.speech[0], s.spoken()), (0.1, 3));
    }

    #[test]
    fn ignores_noise_and_limits_length() {
        let mut s = Segmenter::default();
        assert_eq!(feed(&mut s, 2, 0.9), []);
        assert_eq!(feed(&mut s, 5, 0.1), []);
        assert_eq!(feed(&mut s, 4, 0.9), [Edge::Start]);
        assert_eq!(feed(&mut s, SILENCE, 0.1), [Edge::Noise]);
        assert_eq!(feed(&mut s, LONGEST - BEFORE + START, 0.9), [Edge::Start, Edge::End]);
    }
}
````
### 1.8 Verbatim: `settings.rs`
````rust
//! Settings and environment variables. Full Access and hands-free are deliberately not here:
//! Both start turned off after every launch.

use std::{env, fs, path::PathBuf};

use serde::{Deserialize, Serialize};

use crate::voice::{
    piper::{VOICES, Voice},
    words::is_german,
};

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "lowercase")]
pub enum Language {
    #[default]
    Auto,
    De,
    En,
}

impl Language {
    pub const ALL: [Self; 3] = [Self::Auto, Self::De, Self::En];

    pub fn name(self) -> &'static str {
        ["Auto", "DE", "EN"][self as usize]
    }

    /// Code for speech recognition. Without a code, it detects the language itself.
    pub fn code(self) -> Option<&'static str> {
        [None, Some("de"), Some("en")][self as usize]
    }
}

/// Who reads results aloud. Without Piper or its voice, the system does it anyway.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "lowercase")]
pub enum Engine {
    #[default]
    Piper,
    System,
}

#[derive(Clone, Debug, Default, PartialEq, Serialize, Deserialize)]
#[serde(default)]
pub struct Settings {
    pub language: Language,
    /// Identifier from [`crate::voice::stt::Backend`].
    pub speech_model: String,
    pub speak_results: bool,
    pub speech_engine: Engine,
    /// Automatic follows `language` and the text. Otherwise everything is read in this one.
    pub speech_language: Language,
    /// Identifiers from [`VOICES`]. An unknown one stands for the first voice of its language.
    pub german_voice: String,
    pub english_voice: String,
    /// As long as nothing is set here, `STOOP_PROFILE` applies.
    pub turbo: Option<bool>,
    pub orb_hidden: bool,
    /// Where you put the floating orb
    pub orb_at: Option<(i32, i32)>,
    /// Do not show where the agent clicks.
    pub marker_hidden: bool,
    /// You did not want the shortcut, so GNOME does not ask at every start.
    pub no_shortcut: bool,
}

/// The agent profile with the fastest model.
const TURBO: &str = "turbo";

impl Settings {
    pub fn is_turbo(&self) -> bool {
        self.turbo.unwrap_or_else(|| secret("STOOP_PROFILE").is_some_and(|profile| profile == TURBO))
    }

    /// German or English, whichever this text is read in
    pub fn spoken(&self, text: &str) -> Language {
        match (self.speech_language, self.language) {
            (Language::Auto, Language::Auto) if is_german(text) => Language::De,
            (Language::Auto, Language::Auto) => Language::En,
            (Language::Auto, fixed) | (fixed, _) => fixed,
        }
    }

    /// The chosen voice of this language
    pub fn voice(&self, language: Language) -> &'static Voice {
        let id = if language == Language::De { &self.german_voice } else { &self.english_voice };
        let mut voices = VOICES.iter().filter(|voice| voice.language == language);
        voices.clone().find(|voice| voice.id == id).or_else(|| voices.next()).unwrap_or(&VOICES[0])
    }

    pub fn choose(&mut self, voice: &Voice) {
        let id = if voice.language == Language::De { &mut self.german_voice } else { &mut self.english_voice };
        *id = voice.id.into();
    }

    pub fn load() -> Self {
        if cfg!(test) {
            return Self::default();
        }
        fs::read(path()).ok().and_then(|data| serde_json::from_slice(&data).ok()).unwrap_or_default()
    }

    pub fn save(&self) {
        if cfg!(test) {
            return; // Tests must not overwrite the settings of whoever runs them.
        }
        let path = path();
        let _ = fs::create_dir_all(path.parent().unwrap_or(&path));
        if let Err(e) = fs::write(&path, serde_json::to_vec_pretty(self).unwrap_or_default()) {
            eprintln!("Settings not saved: {e}");
        }
    }
}

fn path() -> PathBuf {
    folder("XDG_CONFIG_HOME", ".config").join("control-center.json")
}

/// The stoop folder under one of the XDG directories.
pub fn folder(variable: &str, default: &str) -> PathBuf {
    let base = env::var_os(variable).filter(|value| !value.is_empty()).map(PathBuf::from);
    base.unwrap_or_else(|| PathBuf::from(env::var_os("HOME").unwrap_or_default()).join(default)).join("stoop")
}

/// The file with the keys. Tests get a path that can neither be read nor written, they must never see the real one.
pub fn env_file() -> PathBuf {
    if cfg!(test) { "/dev/null/stoop/.env".into() } else { folder("XDG_CONFIG_HOME", ".config").join(".env") }
}

/// Value from the environment or from `~/.config/stoop/.env`, as with the agent.
pub fn secret(name: &str) -> Option<String> {
    let value = env::var(name).ok().or_else(|| crate::env::value(&crate::env::read(&env_file()).ok()?, name));
    value.filter(|value| !value.is_empty())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn settings_from_before_the_voices_still_count() {
        let old = r#"{ "language": "de", "speech_model": "whisper-small", "speak_results": true, "turbo": true, "orb_hidden": true,
                       "orb_at": [5, 6], "marker_hidden": true, "no_shortcut": true }"#;
        let mut settings: Settings = serde_json::from_str(old).unwrap();
        let expected = Settings {
            language: Language::De,
            speech_model: "whisper-small".into(),
            speak_results: true,
            turbo: Some(true),
            orb_hidden: true,
            orb_at: Some((5, 6)),
            marker_hidden: true,
            no_shortcut: true,
            ..Settings::default()
        };
        assert_eq!(settings, expected);
        assert_eq!((settings.speech_engine, settings.speech_language), (Engine::Piper, Language::Auto));
        assert_eq!(serde_json::from_str::<Settings>("{}").unwrap(), Settings::default());
        // And what is chosen now is there again after the next start.
        settings.choose(&VOICES[1]);
        (settings.speech_engine, settings.speech_language) = (Engine::System, Language::En);
        assert_eq!(serde_json::from_slice::<Settings>(&serde_json::to_vec_pretty(&settings).unwrap()).unwrap(), settings);
    }

    #[test]
    fn the_language_of_the_text_picks_the_voice_unless_you_do() {
        let (german, english) = ("Der Taschenrechner zeigt 69.104.", "The calculator shows 69,104.");
        let mut settings = Settings::default();
        let spoken = |settings: &Settings| [german, english].map(|text| settings.spoken(text));
        assert_eq!(spoken(&settings), [Language::De, Language::En]);
        // Automatic also respects the language you speak in.
        settings.language = Language::De;
        assert_eq!(spoken(&settings), [Language::De; 2]);
        // By hand wins over everything.
        settings.speech_language = Language::En;
        assert_eq!(spoken(&settings), [Language::En; 2]);
        (settings.language, settings.speech_language) = (Language::Auto, Language::De);
        assert_eq!(spoken(&settings), [Language::De; 2]);
    }

    #[test]
    fn every_language_has_its_own_voice() {
        let mut settings = Settings::default();
        for language in [Language::De, Language::En] {
            assert_eq!(settings.voice(language).language, language);
        }
        for voice in &VOICES {
            let other = if voice.language == Language::De { Language::En } else { Language::De };
            let before = settings.voice(other);
            settings.choose(voice);
            assert_eq!((settings.voice(voice.language), settings.voice(other)), (voice, before));
        }
        // A voice that is gone from the list, or one of the other language
        for id in ["de_DE-nobody-low", "en_US-amy-medium"] {
            settings.german_voice = id.into();
            assert_eq!(settings.voice(Language::De), &VOICES[0]);
        }
    }
}
````
### 1.9 Verbatim: `voice/mod.rs`
````rust
//! Voice control: microphone, speech detection and speech recognition in their own threads.
//!
//! In hands-free mode, only what starts with the name "Stoop" counts. A running agent never waits for the end of a
//! sentence: while someone is still speaking, speech recognition looks at what has been said so far several times per
//! second and reports a "stop" immediately, even without the name before it.

pub mod mic;
pub mod piper;
pub mod segment;
pub mod speak;
pub mod stt;
pub mod words;

use std::{
    sync::{
        Arc,
        atomic::{AtomicBool, AtomicUsize, Ordering},
        mpsc::{self, Receiver, RecvTimeoutError, Sender},
    },
    thread,
    time::{Duration, Instant},
};

use iced::futures::channel::mpsc::{UnboundedReceiver, UnboundedSender, unbounded};

use crate::settings::Language;
use mic::{Mic, PATIENCE, RATE};
use segment::{Edge, FRAME, Segmenter};
use stt::{Backend, Transcriber};
use words::{Meaning, after_name, meaning};

/// After releasing the speak button, this much audio still belongs to it, otherwise the last syllable is missing.
const TAIL: usize = RATE as usize / 5;
/// Shorter than this, nobody said anything.
const SHORTEST: usize = RATE as usize * 2 / 5;
/// The speak button is held for at most this long.
const LONGEST: usize = RATE as usize * 60;
/// If the audio starts in the middle of a sound, speech recognition swallows the first word. With this much silence
/// before it, that is rarer.
const LEAD: usize = RATE as usize * 3 / 10;
/// The name is at the start. Nobody looks for it further than 2.5 seconds in.
const WINDOW: usize = 78 * FRAME;
/// Speech recognition looks less often when nothing is running or someone has been talking about something else
/// for this many values (1.5 seconds). Otherwise the graphics card would keep computing alongside every conversation.
const CALM: Duration = Duration::from_millis(400);
const CHATTER: usize = RATE as usize * 3 / 2;
/// A sentence meant for someone else is over after 0.3 seconds of silence. The next one could start with the name.
const APART: usize = 10;
/// A command may have short pauses. After 0.6 seconds it is clear whether it is stuck in the middle of a sentence.
const CHECK: usize = 18;
const PATIENT: usize = 28;
const UNFINISHED: usize = 60;
/// After the name alone, there is this much time for the command (8 seconds).
const ATTENTIVE: usize = 250;
/// A single word without the name only counts if it stands alone: this many silent frames before it …
const ALONE: usize = 22;
/// … and this many after it.
const PAUSE: usize = 6;
/// What lasts at most this long (0.7 seconds) can be a misheard "stop".
const BRIEF: usize = 22;
/// A glance at the sentence may compute for this long. After that, the agent pauses without waiting for speech
/// recognition.
const LATE: Duration = Duration::from_secs(1);
/// An open microphone also delivers silence. If nothing at all arrives for this long, it is gone.
const DEAF: Duration = Duration::from_secs(3);
/// After that, an unused model frees its memory.
const UNLOAD: Duration = Duration::from_secs(300);

/// What is happening right now. This determines which words count without the name.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum Busy {
    #[default]
    No,
    Agent,
    /// The agent is waiting for the click on an approval prompt.
    Asking,
    /// Everything rests until someone says "continue".
    Paused,
    /// The microphone picks up its own speech output.
    Speaking,
}

#[derive(Clone, Debug, PartialEq)]
pub enum Event {
    /// The microphone delivers sound.
    Live,
    /// Volume from 0 to 1, only while someone is talking to stoop
    Level(f32),
    /// Hands-free: the name was said, or the sentence after it has ended.
    Hearing(bool),
    /// Speech recognition cannot keep up. The agent should rest until it is clear whether that was a "stop".
    Late(bool),
    Loading(bool),
    /// Stop immediately. What is said afterwards no longer belongs to it.
    Interrupt(String),
    Pause,
    Resume,
    /// A finished command, without the name
    Heard(String),
    /// The recording with the speak button is done. Whether an answer from speech recognition still follows is
    /// included.
    TalkOver(bool),
    NotUnderstood,
    /// Someone answered an approval prompt with "yes". That does not count.
    OnlyClicks,
    Failed(String),
}

enum Input {
    Audio(Vec<f32>),
    Failed(String),
    /// The microphone was just opened.
    Opened,
    Talk(bool),
    HandsFree(bool),
    Reload,
    Prepare,
    /// Forget everything that was said up to here.
    Forget,
    Busy(Busy),
    Use(Option<Backend>, Language),
}

/// The handle for the UI. The microphone hangs directly on it so that it opens immediately, even if speech
/// recognition is still computing or loading its model.
pub struct Voice {
    inputs: Sender<Input>,
    events: UnboundedSender<Event>,
    mic: Option<Mic>,
    /// Whether the volume is of interest right now.
    meter: Arc<AtomicBool>,
    /// This many [`Input::Forget`] are still in flight. Until then, nothing understood counts.
    forgetting: Arc<AtomicUsize>,
    pressed: bool,
    hands_free: bool,
}

impl Voice {
    pub fn new() -> (Self, UnboundedReceiver<Event>) {
        let (inputs, receiver) = mpsc::channel();
        let (events, stream) = unbounded();
        let (meter, forgetting) = (Arc::new(AtomicBool::new(false)), Arc::new(AtomicUsize::new(0)));
        let engine = Engine::new(events.clone(), meter.clone(), forgetting.clone());
        if let Err(e) = thread::Builder::new().name("voice".into()).spawn(move || engine.run(&receiver)) {
            eprintln!("No thread for the speech recognition: {e}");
        }
        (Self { inputs, events, mic: None, meter, forgetting, pressed: false, hands_free: false }, stream)
    }

    pub fn select(&self, backend: Option<Backend>, language: Language) {
        self.send(Input::Use(backend, language));
    }

    /// The files changed even if the selected backend stayed the same.
    pub fn reload(&self) {
        self.send(Input::Reload);
    }

    #[cfg(test)]
    pub fn track_reloads(&mut self) -> impl Fn() -> usize + use<> {
        let (inputs, receiver) = mpsc::channel();
        self.inputs = inputs;
        move || receiver.try_iter().filter(|input| matches!(input, Input::Reload)).count()
    }

    /// Loads the model before the first sentence. The first time, the graphics card needs a few seconds for that.
    pub fn prepare(&self) {
        self.send(Input::Prepare);
    }

    pub fn busy(&self, busy: Busy) {
        self.send(Input::Busy(busy));
    }

    /// Discards what is being said right now or is still in speech recognition. The microphone stays as it is.
    pub fn forget(&self) {
        self.forgetting.fetch_add(1, Ordering::Relaxed);
        self.send(Input::Forget);
    }

    /// Speak button. On release, the microphone stays open until [`Event::TalkOver`]. If it was already open before,
    /// pressing returns `true`. Otherwise [`Event::Live`] follows as soon as actual sound arrives.
    pub fn talk(&mut self, pressed: bool) -> bool {
        self.pressed = pressed;
        let open = self.mic.is_some();
        if pressed {
            self.meter.store(true, Ordering::Relaxed);
            self.open();
        }
        self.send(Input::Talk(pressed));
        open
    }

    /// After [`Event::TalkOver`]. The button may already be pressed again.
    pub fn talk_over(&mut self) {
        if !self.pressed {
            self.meter.store(false, Ordering::Relaxed);
            self.close_unused();
        }
    }

    pub fn hands_free(&mut self, on: bool) {
        self.hands_free = on;
        self.send(Input::HandsFree(on));
        if on { self.open() } else { self.close_unused() }
    }

    /// Closes the microphone and forgets everything not yet processed.
    pub fn off(&mut self) {
        (self.pressed, self.hands_free) = (false, false);
        self.meter.store(false, Ordering::Relaxed);
        self.mic = None;
        self.forget();
        self.send(Input::HandsFree(false));
    }

    fn close_unused(&mut self) {
        if !self.pressed && !self.hands_free {
            self.mic = None;
        }
    }

    fn open(&mut self) {
        if self.mic.is_some() {
            return;
        }
        self.send(Input::Opened);
        let (inputs, failed, events, meter) = (self.inputs.clone(), self.inputs.clone(), self.events.clone(), self.meter.clone());
        let (mut sum, mut count) = (0.0, 0);
        let heard = move |pcm: &[f32]| {
            sum += pcm.iter().map(|sample| sample * sample).sum::<f32>();
            count += pcm.len();
            if count >= RATE as usize / 20 {
                if meter.load(Ordering::Relaxed) {
                    let _ = events.unbounded_send(Event::Level(loudness(sum / count as f32)));
                }
                (sum, count) = (0.0, 0);
            }
            let _ = inputs.send(Input::Audio(pcm.into()));
        };
        self.mic = Some(Mic::open(heard, move |why| drop(failed.send(Input::Failed(why)))));
    }

    fn send(&self, input: Input) {
        let _ = self.inputs.send(input);
    }
}

/// From -50 dB to -10 dB, as the ear hears it.
fn loudness(power: f32) -> f32 {
    ((10.0 * power.max(1e-9).log10() + 50.0) / 40.0).clamp(0.0, 1.0)
}

struct Talk {
    pcm: Vec<f32>,
    /// This much of it is lead-in.
    lead: usize,
    /// After release: it ends at this many values.
    end: usize,
}

/// Who the current sentence is meant for.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
enum Sentence {
    #[default]
    Unknown,
    Mine,
    Other,
}

struct Engine {
    events: UnboundedSender<Event>,
    meter: Arc<AtomicBool>,
    forgetting: Arc<AtomicUsize>,
    backend: Option<Backend>,
    language: Language,
    speech: Option<Box<dyn Transcriber>>,
    ears: Option<Ears>,
    busy: Busy,
    hands_free: bool,
    talk: Option<Talk>,
    segmenter: Segmenter,
    /// Sound that does not fill a whole frame yet
    rest: Vec<f32>,
    sentence: Sentence,
    /// Whether the name was said so clearly that it counts even without the finished text.
    sure: bool,
    /// The current sentence has already caused something. After that, only a clear "stop" counts in it.
    obeyed: bool,
    /// The current sentence began after a pause.
    alone: bool,
    /// Silent frames since the last sentence
    quiet: usize,
    /// For this many silent frames, the next sentence counts even without the name.
    attentive: usize,
    /// Whether [`Event::Hearing`] is on right now
    hearing: bool,
    /// The text of your own sentence up to its last pause
    draft: Option<String>,
    /// Length of the sentence at the last glance at it
    glanced: usize,
    /// The last glance already fell into the silence after it. Until the next sound, the result would always be the
    /// same.
    settled: bool,
    opened: Option<Instant>,
    /// With `STOOP_TRACE=1`, every recognition is printed in the terminal.
    trace: bool,
}

/// Speech detection: whether anyone is talking. Tests replace it with a simple function.
type Ears = Box<dyn FnMut(&[f32]) -> f32 + Send>;

impl Engine {
    fn new(events: UnboundedSender<Event>, meter: Arc<AtomicBool>, forgetting: Arc<AtomicUsize>) -> Self {
        Self {
            events,
            meter,
            forgetting,
            backend: None,
            language: Language::Auto,
            speech: None,
            ears: None,
            busy: Busy::No,
            hands_free: false,
            talk: None,
            segmenter: Segmenter::default(),
            rest: Vec::new(),
            sentence: Sentence::Unknown,
            sure: false,
            obeyed: false,
            alone: false,
            quiet: ALONE,
            attentive: 0,
            hearing: false,
            draft: None,
            glanced: 0,
            settled: false,
            opened: None,
            trace: std::env::var_os("STOOP_TRACE").is_some(),
        }
    }

    fn run(mut self, inputs: &Receiver<Input>) {
        loop {
            let wait = match (self.opened, &self.speech) {
                (Some(at), _) => PATIENCE.saturating_sub(at.elapsed()),
                _ if self.hands_free => DEAF,
                (None, Some(_)) if self.talk.is_none() => UNLOAD,
                _ => Duration::MAX,
            };
            // `recv_timeout` does not accept an infinite duration.
            let input =
                if wait == Duration::MAX { inputs.recv().map_err(|_| RecvTimeoutError::Disconnected) } else { inputs.recv_timeout(wait) };
            match input {
                Ok(input) => self.take(input),
                Err(RecvTimeoutError::Disconnected) => return,
                Err(RecvTimeoutError::Timeout) if self.opened.take().is_some() || self.hands_free => {
                    self.hands_free = false;
                    self.tell(Event::Failed("There is no sound from the microphone".into()));
                }
                Err(RecvTimeoutError::Timeout) => (self.speech, self.ears) = (None, None),
            }
            // Catch up first, then compute.
            while let Ok(input) = inputs.try_recv() {
                self.take(input);
            }
            self.glance();
        }
    }

    fn tell(&self, event: Event) {
        let result = matches!(event, Event::Heard(_) | Event::Interrupt(_) | Event::Pause | Event::Resume | Event::NotUnderstood);
        if !result || self.forgetting.load(Ordering::Relaxed) == 0 {
            let _ = self.events.unbounded_send(event);
        }
    }

    fn take(&mut self, input: Input) {
        match input {
            Input::Audio(pcm) => self.audio(&pcm),
            Input::Failed(why) => {
                self.opened = None;
                self.tell(Event::Failed(why));
            }
            Input::Opened => self.opened = Some(Instant::now()),
            Input::Talk(true) => {
                // With an open microphone, the start is already there, even if the finger comes later than the word.
                let mut pcm = if self.hands_free { self.segmenter.recent() } else { Vec::new() };
                pcm.append(&mut self.rest);
                self.talk = Some(Talk { lead: pcm.len(), end: LONGEST + pcm.len(), pcm });
                self.forget_sentence();
                self.prepare();
            }
            Input::Talk(false) => match &mut self.talk {
                Some(talk) => talk.end = talk.end.min(talk.pcm.len() + TAIL),
                // The recording was already full or has been forgotten.
                None => self.tell(Event::TalkOver(false)),
            },
            Input::HandsFree(on) => {
                self.hands_free = on;
                self.forget_sentence();
                if on {
                    self.prepare();
                } else if self.talk.take().is_some() || self.opened.take().is_some() {
                    self.tell(Event::TalkOver(false));
                }
            }
            Input::Reload => {
                (self.speech, self.ears) = (None, None);
                if self.hands_free || self.talk.is_some() {
                    self.prepare();
                }
            }
            Input::Prepare => self.prepare(),
            Input::Forget => {
                self.forgetting.fetch_sub(1, Ordering::Relaxed);
                self.forget_sentence();
                self.talk = None;
                // Maybe the UI has already read that another text follows.
                self.tell(Event::TalkOver(false));
            }
            Input::Busy(busy) => {
                // If an agent starts in the middle of a conversation, a "stop" in it must still count.
                if self.busy == Busy::No && self.sentence == Sentence::Other {
                    (self.sentence, self.obeyed) = (Sentence::Unknown, true);
                }
                self.busy = busy;
            }
            Input::Use(backend, language) => {
                self.language = language;
                if self.backend != backend {
                    (self.backend, self.speech) = (backend, None);
                    if self.hands_free {
                        self.prepare();
                    }
                }
            }
        }
    }

    /// What follows until the sentence ends only counts if it itself starts with the name.
    fn forget_sentence(&mut self) {
        self.segmenter.reset();
        self.rest.clear();
        (self.sentence, self.draft, self.attentive, self.quiet) = (Sentence::Unknown, None, 0, 0);
        self.attention(false);
    }

    /// Loads the models while nobody is waiting for them yet.
    fn prepare(&mut self) {
        let mut done = Ok(());
        if self.speech.is_none()
            && let Some(backend) = &self.backend
        {
            self.tell(Event::Loading(true));
            done = backend.load().map(|speech| self.speech = Some(speech));
            self.tell(Event::Loading(false));
        }
        #[cfg(feature = "local-stt")]
        if self.hands_free && self.ears.is_none() {
            done = done.and(stt::local::Vad::load(&crate::models::VAD).map(|mut vad| {
                self.ears = Some(Box::new(move |frame: &[f32]| vad.probability(frame)));
            }));
        }
        if let Err(why) = done {
            self.tell(Event::Failed(why));
        }
    }

    fn audio(&mut self, pcm: &[f32]) {
        // A device that is just waking up delivers zeros first. A muted one delivers nothing else.
        if let Some(at) = self.opened
            && (pcm.iter().any(|sample| *sample != 0.0) || at.elapsed() > Duration::from_millis(500))
        {
            self.opened = None;
            self.tell(Event::Live);
            if self.trace {
                eprintln!("[voice] first sound {} ms after opening the microphone", at.elapsed().as_millis());
            }
        }
        if let Some(talk) = &mut self.talk {
            talk.pcm.extend(pcm);
            if talk.pcm.len() >= talk.end {
                self.finish_talk();
            }
            return;
        }
        if !self.hands_free {
            return;
        }
        self.rest.extend(pcm);
        let rest = std::mem::take(&mut self.rest);
        let (frames, remainder) = rest.as_chunks::<FRAME>();
        self.rest = remainder.into();
        for frame in frames {
            let Some(ears) = &mut self.ears else { return };
            let probability = ears(frame);
            let patience = self.patience();
            match self.segmenter.push(frame, probability, patience) {
                None if self.segmenter.active => {
                    if self.segmenter.silent == 0 {
                        (self.draft, self.settled) = (None, false);
                    }
                }
                None => self.wait_for_more(),
                Some(Edge::Start) => {
                    self.sure = self.attentive > 0;
                    self.sentence = if self.sure { Sentence::Mine } else { Sentence::Unknown };
                    self.alone = std::mem::take(&mut self.quiet) >= ALONE;
                    (self.glanced, self.settled, self.obeyed, self.draft) = (self.segmenter.speech.len(), false, false, None);
                }
                Some(Edge::Noise) => {
                    self.quiet = self.segmenter.silent;
                    if self.attentive == 0 {
                        self.attention(false);
                    }
                }
                Some(Edge::End) => {
                    self.finish_sentence();
                    self.quiet = self.segmenter.silent;
                }
            }
        }
    }

    /// A silent frame between two sentences
    fn wait_for_more(&mut self) {
        self.quiet += 1;
        if self.attentive > 0 {
            self.attentive -= 1;
            if self.attentive == 0 {
                self.attention(false);
            }
        }
    }

    /// After this many silent frames, the current sentence has ended.
    fn patience(&self) -> usize {
        let draft = self.draft.as_deref().map(|text| after_name(text).unwrap_or(text));
        match (self.sentence, draft) {
            // Stop, pause and resume need no thinking time.
            (Sentence::Mine, Some(text)) if words::is_stop(text) || matches!(meaning(text), Meaning::Pause | Meaning::Resume) => CHECK,
            (Sentence::Mine, Some(text)) if words::is_unfinished(text) => UNFINISHED,
            (Sentence::Mine, _) => PATIENT,
            // "Also … ich glaube" is not a misheard "stop".
            (Sentence::Unknown, _) if self.alone && self.busy != Busy::No && self.segmenter.spoken() < BRIEF => ALONE,
            _ => APART,
        }
    }

    /// Whether stoop is meant right now.
    fn attention(&mut self, on: bool) {
        if self.hearing != on {
            self.hearing = on;
            self.meter.store(on, Ordering::Relaxed);
            self.tell(Event::Hearing(on));
        }
    }

    fn transcribe(&mut self, pcm: &[f32]) -> Option<String> {
        let speech = self.speech.as_mut()?;
        let start = Instant::now();
        let result = speech.transcribe(pcm, self.language);
        if self.trace {
            eprintln!("[voice] {} ms of sound in {} ms: {result:?}", pcm.len() * 1000 / RATE as usize, start.elapsed().as_millis());
        }
        match result {
            Ok(text) => Some(text),
            Err(why) => {
                self.tell(Event::Failed(why));
                None
            }
        }
    }

    fn finish_talk(&mut self) {
        let Some(talk) = self.talk.take() else { return };
        let is_wanted = self.forgetting.load(Ordering::Relaxed) == 0;
        self.tell(Event::TalkOver(is_wanted));
        if !is_wanted {
            return;
        }
        let mut pcm: Vec<f32> = (talk.lead..LEAD).map(|n| (n as f32 * 1.7).sin() * 0.0005).collect();
        let text = if talk.pcm.len() - talk.lead < SHORTEST {
            Some(String::new())
        } else {
            pcm.extend(talk.pcm);
            self.transcribe(&pcm)
        };
        match text {
            // The reason has already been reported.
            None => self.tell(Event::TalkOver(false)),
            Some(text) if self.obey(after_name(&text).unwrap_or(&text)) => {}
            Some(_) => self.tell(Event::NotUnderstood),
        }
    }

    /// Looks into a sentence that is still running: whether it starts with the name and whether it should stop
    /// something.
    fn glance(&mut self) {
        let length = self.segmenter.speech.len();
        let often = self.backend.as_ref().map_or(Duration::ZERO, Backend::glance);
        let is_calm = self.busy == Busy::No || self.sentence == Sentence::Unknown && length > CHATTER + segment::BEFORE * FRAME;
        let pause = if is_calm { often.max(CALM) } else { often }.as_millis() as usize * RATE as usize / 1000;
        let is_due = length >= self.glanced + pause && !self.settled;
        match self.sentence {
            _ if !self.segmenter.is_word() => {}
            Sentence::Other => {}
            Sentence::Mine if self.segmenter.silent >= CHECK => {
                if self.draft.is_none() {
                    let pcm = self.segmenter.speech.clone();
                    self.draft = self.transcribe(&pcm);
                }
            }
            // "Stoop, stopp" does not wait for the end of the sentence, and what comes after it no longer belongs
            // to it.
            Sentence::Mine if is_due && length <= WINDOW && matches!(self.busy, Busy::Agent | Busy::Asking) => {
                (self.glanced, self.settled) = (length, self.segmenter.silent >= PAUSE);
                let pcm = self.segmenter.speech.clone();
                let text = self.transcribe(&pcm).unwrap_or_default();
                let text = after_name(&text).unwrap_or(&text);
                if words::is_urgent(text) {
                    self.tell(Event::Interrupt(text.into()));
                    (self.sentence, self.attentive) = (Sentence::Other, 0);
                    self.attention(false);
                }
            }
            Sentence::Mine => {}
            Sentence::Unknown if self.busy == Busy::No && length > WINDOW => self.sentence = Sentence::Other,
            Sentence::Unknown if !is_due => {}
            Sentence::Unknown => {
                (self.glanced, self.settled) = (length, self.segmenter.silent >= PAUSE);
                let pcm = self.segmenter.speech[length.saturating_sub(WINDOW)..].to_vec();
                let (text, late) = self.transcribe_in_time(&pcm);
                let text = text.unwrap_or_default();
                if length <= WINDOW && !self.obeyed && after_name(&text).is_some() {
                    (self.sentence, self.sure) = (Sentence::Mine, words::is_clear_name(&text));
                    self.attention(true);
                } else {
                    self.overhear(&text, false);
                }
                if late {
                    self.tell(Event::Late(false));
                }
            }
        }
    }

    /// Lets an agent pause after [`LATE`] if speech recognition is still computing then. The second value reports
    /// that.
    fn transcribe_in_time(&mut self, pcm: &[f32]) -> (Option<String>, bool) {
        if self.busy != Busy::Agent {
            return (self.transcribe(pcm), false);
        }
        let (done, waiting) = mpsc::channel::<()>();
        let events = self.events.clone();
        thread::scope(|scope| {
            let clock = scope.spawn(move || {
                let late = waiting.recv_timeout(LATE) == Err(RecvTimeoutError::Timeout);
                late && events.unbounded_send(Event::Late(true)).is_ok()
            });
            let text = self.transcribe(pcm);
            drop(done);
            (text, clock.join().unwrap_or_default())
        })
    }

    fn finish_sentence(&mut self) {
        let pcm = std::mem::take(&mut self.segmenter.speech);
        let (sentence, draft) = (std::mem::take(&mut self.sentence), self.draft.take());
        if sentence == Sentence::Other || sentence == Sentence::Unknown && self.speech.is_none() {
            return;
        }
        let start = if sentence == Sentence::Unknown { &pcm[..pcm.len().min(WINDOW)] } else { &pcm[..] };
        let Some(mut text) = draft.or_else(|| self.transcribe(start)) else { return };
        if sentence == Sentence::Unknown {
            if self.obeyed || after_name(&text).is_none() {
                if pcm.len() > WINDOW && self.busy != Busy::No {
                    text = self.transcribe(&pcm[pcm.len() - WINDOW..]).unwrap_or_default();
                }
                return self.overhear(&text, true);
            }
            if pcm.len() > WINDOW {
                self.sure = words::is_clear_name(&text);
                text = self.transcribe(&pcm).unwrap_or_default();
            }
        }
        let named = after_name(&text);
        if named.is_none() && !self.sure {
            // "Stup…" was the start of "Stupide Idee" after all.
            self.attention(false);
            return self.overhear(&text, true);
        }
        if self.obey(named.unwrap_or(&text)) {
            self.attentive = 0;
        } else if self.busy == Busy::Paused && words::is_clear_name(&text) {
            // A misheard "stop" should not wake anyone. A clear "Stoop" alone means "continue".
            self.tell(Event::Resume);
            self.attentive = 0;
        } else if named.is_some() || sentence == Sentence::Unknown {
            self.attentive = ATTENTIVE;
            self.attention(true);
        }
        if self.attentive == 0 {
            self.attention(false);
        }
    }

    /// Does what someone said to stoop. Returns `false` if there was nothing to do.
    fn obey(&mut self, text: &str) -> bool {
        let event = match meaning(text) {
            Meaning::Nothing => return false,
            // While something is running, "Das ist falsch, hör auf!" does not start a new task.
            _ if matches!(self.busy, Busy::Agent | Busy::Asking) && words::is_urgent(text) => Event::Interrupt(text.into()),
            _ if self.busy == Busy::Asking && words::is_answer(text) && !words::is_stop(text) => Event::OnlyClicks,
            Meaning::Approval => return false,
            Meaning::Stop => Event::Interrupt(text.into()),
            Meaning::Pause => Event::Pause,
            Meaning::Resume => Event::Resume,
            Meaning::Command => Event::Heard(text.into()),
        };
        self.tell(event);
        true
    }

    /// Listens in on sentences that do not start with the name. A clear "stop" counts immediately, a single word only
    /// if it stands alone. Everything else is a conversation with someone else.
    fn overhear(&mut self, text: &str, ended: bool) {
        if self.busy == Busy::No {
            return;
        }
        let alone = self.alone && (ended || self.segmenter.silent >= PAUSE);
        let running = matches!(self.busy, Busy::Agent | Busy::Asking);
        let event = match meaning(text) {
            _ if words::is_urgent(text) => Event::Interrupt(text.into()),
            _ if self.obeyed || !alone || self.busy == Busy::Speaking => return,
            Meaning::Pause if self.busy == Busy::Agent => Event::Pause,
            Meaning::Resume if self.busy == Busy::Paused && words::is_clear_resume(text) => Event::Resume,
            _ if self.busy == Busy::Asking && words::is_answer(text) && !words::is_stop(text) => Event::OnlyClicks,
            Meaning::Stop if running && (words::is_only_stop(text) || ended && words::is_odd(text)) => Event::Interrupt(text.into()),
            _ => return,
        };
        self.obeyed = true;
        if matches!(event, Event::Interrupt(_)) {
            self.sentence = Sentence::Other;
        }
        self.tell(event);
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// Instead of sound: the first value of each frame is the number of the word, 0 is silence.
    struct Script(&'static [&'static str]);

    impl Transcriber for Script {
        fn transcribe(&mut self, pcm: &[f32], _: Language) -> Result<String, String> {
            let mut words: Vec<&str> = Vec::new();
            let mut last = 0;
            for frame in pcm.chunks(FRAME) {
                let word = frame[0] as usize;
                if word != last && word > 0 {
                    words.push(self.0[word - 1]);
                }
                last = word;
            }
            Ok(words.join(" "))
        }
    }

    fn engine(busy: Busy, script: &'static [&'static str]) -> (Engine, UnboundedReceiver<Event>) {
        let (events, stream) = unbounded();
        let mut engine = Engine::new(events, Arc::default(), Arc::default());
        engine.speech = Some(Box::new(Script(script)));
        engine.ears = Some(Box::new(|frame: &[f32]| f32::from(frame[0] >= 1.0)));
        (engine.hands_free, engine.busy) = (true, busy);
        (engine, stream)
    }

    #[test]
    fn reloading_discards_both_cached_models_even_when_the_backend_is_unchanged() {
        let (mut engine, _stream) = engine(Busy::No, &[]);
        engine.take(Input::HandsFree(false));
        assert!(engine.speech.is_some() && engine.ears.is_some());
        engine.take(Input::Reload);
        assert!(engine.speech.is_none() && engine.ears.is_none());
    }

    fn feed(engine: &mut Engine, stream: &mut UnboundedReceiver<Event>, word: usize, frames: usize) -> Vec<Event> {
        let mut seen = Vec::new();
        for _ in 0..frames {
            engine.take(Input::Audio(vec![word as f32; FRAME]));
            engine.glance();
            seen.extend(std::iter::from_fn(|| stream.try_recv().ok()));
        }
        seen
    }

    const LONG_SILENCE: usize = 70;

    /// Speaks each word for ten frames after a silence, with this many silent frames before each.
    fn say(busy: Busy, script: &'static [&'static str], gaps: &[usize]) -> Vec<Event> {
        let (mut e, mut s) = engine(busy, script);
        let mut seen = feed(&mut e, &mut s, 0, 40);
        for word in 1..=script.len() {
            seen.extend(feed(&mut e, &mut s, 0, gaps.get(word - 1).copied().unwrap_or(0)));
            seen.extend(feed(&mut e, &mut s, word, 10));
        }
        seen.extend(feed(&mut e, &mut s, 0, LONG_SILENCE));
        seen
    }

    fn interrupt(text: &str) -> Event {
        Event::Interrupt(text.into())
    }

    /// A command together with the glow before and after it
    fn order(event: Event) -> [Event; 3] {
        [Event::Hearing(true), event, Event::Hearing(false)]
    }

    #[test]
    fn only_the_name_starts_something() {
        assert_eq!(say(Busy::No, &["Stoop", "öffne", "jetzt", "Firefox"], &[]), order(Event::Heard("öffne jetzt Firefox".into())));
        assert_eq!(say(Busy::No, &["Hey", "Stoop", "öffne", "Firefox"], &[]), order(Event::Heard("öffne Firefox".into())));
        for busy in [Busy::No, Busy::Agent, Busy::Asking, Busy::Paused, Busy::Speaking] {
            assert_eq!(say(busy, &["öffne", "jetzt", "Firefox"], &[]), [], "{busy:?}");
            assert_eq!(say(busy, &["ich", "habe", "heute", "Stoop", "benutzt"], &[0, 0, 12, 0, 12]), [], "{busy:?}");
        }
        // After a pause in the middle of a conversation
        let talk = say(Busy::No, &["Moment", "mal", "Stoop", "öffne", "Firefox"], &[0, 0, 12]);
        assert_eq!(talk, order(Event::Heard("öffne Firefox".into())));
    }

    #[test]
    fn a_new_command_replaces_the_run() {
        assert_eq!(say(Busy::Agent, &["Stoop", "öffne", "den", "Editor"], &[]), order(Event::Heard("öffne den Editor".into())));
    }

    #[test]
    fn after_the_name_alone_the_next_sentence_counts() {
        let seen = say(Busy::No, &["Stoop", "öffne", "Firefox"], &[0, 90]);
        assert_eq!(seen, order(Event::Heard("öffne Firefox".into())));
        let (mut e, mut s) = engine(Busy::No, &["Stoop", "ach", "egal"]);
        assert_eq!(feed(&mut e, &mut s, 1, 10), []);
        assert_eq!(feed(&mut e, &mut s, 0, 100), [Event::Hearing(true)]);
        assert_eq!(feed(&mut e, &mut s, 0, ATTENTIVE), [Event::Hearing(false)]);
        assert_eq!([feed(&mut e, &mut s, 2, 10), feed(&mut e, &mut s, 3, 10), feed(&mut e, &mut s, 0, 40)].concat(), []);
    }

    #[test]
    fn a_command_may_hang_in_the_middle() {
        let seen = say(Busy::No, &["Stoop", "öffne", "Firefox", "und", "schreib", "Hallo"], &[0, 0, 20, 0, 45]);
        assert_eq!(seen, order(Event::Heard("öffne Firefox und schreib Hallo".into())));
    }

    #[test]
    fn stop_interrupts_while_the_word_is_still_spoken() {
        let (mut e, mut s) = engine(Busy::Agent, &["Stopp", "sofort"]);
        assert_eq!(feed(&mut e, &mut s, 1, 8), [interrupt("Stopp")]);
        assert_eq!([feed(&mut e, &mut s, 2, 10), feed(&mut e, &mut s, 0, 40)].concat(), []);
        assert_eq!(say(Busy::Agent, &["Stoop", "stopp"], &[]), order(interrupt("stopp")));
        // Also at the end of a long sentence in which nobody is looking for the name anymore
        let long = &["ich", "habe", "gestern", "lange", "mit", "Anna", "geredet", "und", "dann", "gegessen.", "Stopp"];
        let seen = say(Busy::Agent, long, &[]);
        assert!(matches!(&seen[..], [Event::Interrupt(text)] if text.ends_with("gegessen. Stopp")), "{seen:?}");
    }

    #[test]
    fn what_follows_a_stop_starts_nothing() {
        for gap in [0, 12, 30] {
            let seen = say(Busy::Agent, &["Stopp", "öffne", "den", "Rechner"], &[0, gap]);
            assert_eq!(seen, [interrupt("Stopp")], "{gap}");
            let seen = say(Busy::Agent, &["Stoop", "stopp", "öffne", "Firefox"], &[0, 0, gap]);
            assert_eq!(seen, order(interrupt("stopp")), "{gap}");
        }
    }

    #[test]
    fn a_lone_misheard_word_stops_but_talk_does_not() {
        assert_eq!(say(Busy::Agent, &["Shop"], &[]), [interrupt("Shop")]);
        assert_eq!(say(Busy::Agent, &["nein"], &[]), [interrupt("nein")]);
        assert_eq!(say(Busy::Agent, &["Also", "Montag", "geht", "nicht"], &[0, 15, 0, 15]), []);
        assert_eq!(say(Busy::Agent, &["nein", "das", "passt"], &[]), []);
        assert_eq!(say(Busy::No, &["Shop"], &[]), []);
    }

    #[test]
    fn pause_and_go_on() {
        assert_eq!(say(Busy::Agent, &["Pause"], &[]), [Event::Pause]);
        assert_eq!(say(Busy::Agent, &["Stoop", "Pause"], &[]), order(Event::Pause));
        assert_eq!(say(Busy::No, &["Stoop", "Pause"], &[]), order(Event::Pause));
        assert_eq!(say(Busy::Agent, &["die", "Pause", "war", "kurz"], &[]), []);
        assert_eq!(say(Busy::Paused, &["weiter"], &[]), [Event::Resume]);
        assert_eq!(say(Busy::Paused, &["Stoop", "weiter"], &[]), order(Event::Resume));
        assert_eq!(say(Busy::Paused, &["Stoop"], &[]), order(Event::Resume));
        assert_eq!(say(Busy::Paused, &["Stoop", "öffne", "Firefox"], &[]), order(Event::Heard("öffne Firefox".into())));
        assert_eq!(say(Busy::Paused, &["Shop"], &[]), []);
        // That can also be a misheard "stop".
        assert!(!say(Busy::Paused, &["Stup"], &[]).contains(&Event::Resume));
        for talk in [&["Go", "on."][..], &["Und", "weiter?"], &["Keep", "going!"]] {
            assert_eq!(say(Busy::Paused, talk, &[]), [], "{talk:?}");
        }
        assert_eq!(say(Busy::Paused, &["Stoop", "go", "on"], &[]), order(Event::Resume));
    }

    #[test]
    fn a_name_that_was_none_after_all_starts_nothing() {
        /// Understands a start differently from the whole sentence.
        struct Grows(&'static str, &'static str);
        impl Transcriber for Grows {
            fn transcribe(&mut self, pcm: &[f32], _: Language) -> Result<String, String> {
                Ok(if pcm.len() < 25 * FRAME { self.0 } else { self.1 }.into())
            }
        }
        let hear = |busy, start, whole| {
            let (mut e, mut s) = engine(busy, &[]);
            e.speech = Some(Box::new(Grows(start, whole)));
            [feed(&mut e, &mut s, 1, 30), feed(&mut e, &mut s, 0, LONG_SILENCE)].concat()
        };
        let flicker = [Event::Hearing(true), Event::Hearing(false)];
        assert_eq!(hear(Busy::No, "Stup", "Stupide Idee von dir."), flicker);
        assert_eq!(hear(Busy::No, "Stub", "Stub öffne den Rechner."), order(Event::Heard("öffne den Rechner.".into())));
        // A clear name counts, even if it sounds different at the end.
        assert_eq!(hear(Busy::No, "Stoop", "Zu öffne den Rechner."), order(Event::Heard("Zu öffne den Rechner.".into())));
        // After a "stop", the same sentence no longer becomes a task.
        assert_eq!(hear(Busy::Agent, "Stopp", "Stoop öffne den Rechner."), [interrupt("Stopp")]);
    }

    #[test]
    fn a_stop_counts_after_any_pause_and_never_starts_something() {
        for busy in [Busy::Agent, Busy::Asking] {
            for first in ["Moment", "Pause", "Stoop", "Stup", "Shop", "Ja", "falsch.", "Montag.", "Weiter", "Tube"] {
                for gap in 0..75 {
                    let seen = say(busy, vec![first, "Stopp"].leak(), &[0, gap]);
                    assert!(seen.iter().any(|event| matches!(event, Event::Interrupt(_))), "{busy:?} {first} {gap} {seen:?}");
                    assert!(!seen.iter().any(|event| matches!(event, Event::Heard(_) | Event::Resume)), "{busy:?} {first} {gap} {seen:?}");
                }
            }
        }
        assert_eq!(say(Busy::Agent, &["Pause", "stopp"], &[0, 8]), [Event::Pause, interrupt("Pause stopp")]);
    }

    #[test]
    fn a_named_stop_is_never_a_new_task() {
        for words in [&["Stoop,", "das", "ist", "falsch,", "hör", "auf!"][..], &["Stoop,", "klick", "da", "nicht", "hin", "stopp"]] {
            let seen = say(Busy::Agent, words, &[]);
            assert!(matches!(&seen[..], [Event::Hearing(true), Event::Interrupt(_), Event::Hearing(false)]), "{seen:?}");
        }
        assert!(!say(Busy::Paused, &["Stoop,", "nicht", "weitermachen!"], &[]).contains(&Event::Resume));
    }

    #[test]
    fn a_stop_counts_in_a_talk_that_began_before_the_agent() {
        let (mut e, mut s) = engine(Busy::No, &["bla", "blub.", "Stopp!"]);
        feed(&mut e, &mut s, 0, 40);
        assert_eq!(feed(&mut e, &mut s, 1, 90), []);
        e.take(Input::Busy(Busy::Agent));
        let seen =
            [feed(&mut e, &mut s, 2, 60), feed(&mut e, &mut s, 0, 8), feed(&mut e, &mut s, 3, 20), feed(&mut e, &mut s, 0, 40)].concat();
        assert!(matches!(&seen[..], [Event::Interrupt(_)]), "{seen:?}");
    }

    #[test]
    fn a_microphone_that_falls_silent_is_reported() {
        let (events, mut stream) = unbounded();
        let (mut engine, (inputs, receiver)) = (Engine::new(events, Arc::default(), Arc::default()), mpsc::channel());
        engine.ears = Some(Box::new(|_: &[f32]| 0.0));
        engine.hands_free = true;
        let thread = thread::spawn(move || engine.run(&receiver));
        inputs.send(Input::Audio(vec![0.0; FRAME])).unwrap();
        thread::sleep(DEAF + Duration::from_millis(300));
        assert!(matches!(stream.try_recv(), Ok(Event::Failed(_))) && stream.try_recv().is_err());
        drop(inputs);
        thread.join().unwrap();
    }

    #[test]
    fn a_slow_recognition_lets_the_agent_rest() {
        struct Slow;
        impl Transcriber for Slow {
            fn transcribe(&mut self, _: &[f32], _: Language) -> Result<String, String> {
                thread::sleep(LATE + Duration::from_millis(100));
                Ok("wir sehen uns morgen".into())
            }
        }
        let (mut e, mut s) = engine(Busy::Agent, &[]);
        e.speech = Some(Box::new(Slow));
        assert_eq!(feed(&mut e, &mut s, 1, 5), [Event::Late(true), Event::Late(false)]);
    }

    #[test]
    fn a_yes_does_not_answer_the_question() {
        assert_eq!(say(Busy::Asking, &["Ja"], &[]), [Event::OnlyClicks]);
        assert_eq!(say(Busy::Asking, &["Yeah", "eleven"], &[]), [Event::OnlyClicks]);
        assert_eq!(say(Busy::Asking, &["Stoop", "ja", "mach", "das"], &[]), order(Event::OnlyClicks));
        assert_eq!(say(Busy::Asking, &["Nein"], &[]), [interrupt("Nein")]);
        for (text, words) in [
            ("Okay, stopp!", &["Okay,", "stopp!"]),
            ("Yes, cancel.", &["Yes,", "cancel."]),
            ("Okay, aufhören!", &["Okay,", "aufhören!"]),
            ("Okay, nein.", &["Okay,", "nein."]),
            ("Mach Schluss!", &["Mach", "Schluss!"]),
        ] {
            assert_eq!(say(Busy::Asking, words, &[]), [interrupt(text)]);
            let (mut e, mut s) = engine(Busy::Asking, words);
            assert_eq!(talk(&mut e, &mut s, &[1, 2]), [Event::TalkOver(true), interrupt(text)]);
        }
    }

    #[test]
    fn own_voice_is_ignored_except_for_stop() {
        assert_eq!(say(Busy::Speaking, &["The", "calculator", "is", "open"], &[]), []);
        assert_eq!(say(Busy::Speaking, &["Okay"], &[]), []);
        assert_eq!(say(Busy::Speaking, &["Stop"], &[]), [interrupt("Stop")]);
    }

    fn talk(engine: &mut Engine, stream: &mut UnboundedReceiver<Event>, words: &[usize]) -> Vec<Event> {
        engine.take(Input::Talk(true));
        let mut seen: Vec<Event> = words.iter().flat_map(|&word| feed(engine, stream, word, 14)).collect();
        engine.take(Input::Talk(false));
        seen.extend(feed(engine, stream, 0, 7));
        seen
    }

    #[test]
    fn push_to_talk_keeps_the_last_syllable() {
        let (mut e, mut s) = engine(Busy::No, &["öffne", "Firefox", "Stoop", "Stopp"]);
        e.hands_free = false;
        assert_eq!(talk(&mut e, &mut s, &[1, 2]), [Event::TalkOver(true), Event::Heard("öffne Firefox".into())]);
        // The name does not hurt, and after "stop" nothing more comes.
        assert_eq!(talk(&mut e, &mut s, &[3, 1, 2]), [Event::TalkOver(true), Event::Heard("öffne Firefox".into())]);
        assert_eq!(talk(&mut e, &mut s, &[4]), [Event::TalkOver(true), interrupt("Stopp")]);
        // Only briefly tapped
        assert_eq!(talk(&mut e, &mut s, &[]), [Event::TalkOver(true), Event::NotUnderstood]);
    }

    /// With an open microphone, what arrived shortly before the button press also counts.
    #[test]
    fn push_to_talk_keeps_the_first_word() {
        let (mut e, mut s) = engine(Busy::No, &["Tell", "Gemini", "that", "it", "works"]);
        feed(&mut e, &mut s, 0, 20);
        feed(&mut e, &mut s, 1, 6);
        assert_eq!(talk(&mut e, &mut s, &[2, 3, 4, 5]).last(), Some(&Event::Heard("Tell Gemini that it works".into())));
    }

    #[test]
    fn what_is_forgotten_never_arrives() {
        let (mut e, mut s) = engine(Busy::No, &["öffne", "Firefox"]);
        // In the middle of recording: the UI reported "cancel", but speech recognition has not read anything
        // about it yet.
        e.take(Input::Talk(true));
        [feed(&mut e, &mut s, 1, 14), feed(&mut e, &mut s, 2, 14)].concat();
        e.forgetting.fetch_add(1, Ordering::Relaxed);
        e.take(Input::Talk(false));
        assert_eq!(feed(&mut e, &mut s, 0, 7), [Event::TalkOver(false)]);
        e.take(Input::Forget);
        assert_eq!(s.try_recv().ok(), Some(Event::TalkOver(false)));
        // The text was already on its way: even then, "Thinking" does not stay stuck.
        assert_eq!(talk(&mut e, &mut s, &[1, 2])[0], Event::TalkOver(true));
        e.forgetting.fetch_add(1, Ordering::Relaxed);
        e.take(Input::Forget);
        assert_eq!(s.try_recv().ok(), Some(Event::TalkOver(false)));
        assert_eq!(talk(&mut e, &mut s, &[1, 2]).last(), Some(&Event::Heard("öffne Firefox".into())));
        // Forgotten while speaking: releasing afterwards no longer waits for any text.
        e.take(Input::Talk(true));
        feed(&mut e, &mut s, 1, 14);
        e.forgetting.fetch_add(1, Ordering::Relaxed);
        e.take(Input::Forget);
        e.take(Input::Talk(false));
        assert_eq!([s.try_recv().unwrap(), s.try_recv().unwrap()], [Event::TalkOver(false), Event::TalkOver(false)]);
        assert!(s.try_recv().is_err());
    }

    /// Real recordings through the real model: `STOOP_CLIPS="de-*.wav …"` and `STOOP_BUSY=agent` or nothing.
    /// For each file (16 kHz, mono), prints what the UI would get from it.
    #[cfg(feature = "local-stt")]
    #[test]
    #[ignore = "needs the speech models and recordings in STOOP_CLIPS"]
    fn real_recordings() {
        let busy = match std::env::var("STOOP_BUSY").as_deref() {
            Ok("agent") => Busy::Agent,
            Ok("paused") => Busy::Paused,
            _ => Busy::No,
        };
        let (events, mut stream) = unbounded();
        let mut engine = Engine::new(events, Arc::default(), Arc::default());
        (engine.backend, engine.hands_free) = (Backend::all().into_iter().next(), true);
        engine.prepare();
        let mut seed = 1u32;
        let mut noise = |count: usize| -> Vec<f32> {
            let mut next = || {
                seed = seed.wrapping_mul(1_664_525).wrapping_add(1_013_904_223);
                (seed >> 8) as f32 / 16_777_216.0 - 0.5
            };
            (0..count * FRAME).map(|_| next() * 0.002).collect()
        };
        for file in std::env::var("STOOP_CLIPS").unwrap().split_whitespace() {
            engine.take(Input::HandsFree(true));
            engine.take(Input::Busy(busy));
            let clip =
                std::fs::read(file).unwrap()[44..].as_chunks::<2>().0.iter().map(|b| f32::from(i16::from_le_bytes(*b)) / 32768.0).collect();
            let sound = [noise(30), clip, noise(75)].concat();
            for frame in sound.chunks(FRAME) {
                engine.take(Input::Audio(frame.into()));
                engine.glance();
            }
            let seen: Vec<Event> = std::iter::from_fn(|| stream.try_recv().ok())
                .filter(|event| !matches!(event, Event::Hearing(_) | Event::Loading(_)))
                .collect();
            println!("{}: {seen:?}", file.rsplit('/').next().unwrap());
        }
    }
}
````
## 2. Voice, Piper, Model Pin & STT Endpoint Tables
Quellen: `ui/src/voice/piper.rs`, `speak.rs`, `stt.rs`, `ui/src/voices.rs`, `models.rs`, `management.rs`
### 2.1 Piper-Runtime-Pin (Grep)
````text
26: /// same name, and [`PROGRAM`] crashes with those.
27: const REVISION: &str = "217ddc79818708b078d0d14a8fae9608b9d77141";
31: const PROGRAM: (&str, u64, &str) = (
38: pub const EXECUTABLE: (u64, &str) = (4_999_768, "12672a94ca6716e5a8f335cfa68bf43bd9a33284960e3f9d16b85090bf7aab6b");
40: /// Whether [`PROGRAM`] runs on this processor.
44: const PATIENCE: Duration = Duration::from_secs(10);
47: const SESSION: [&str; 5] = ["DISPLAY", "WAYLAND_DISPLAY", "WAYLAND_SOCKET", "XDG_RUNTIME_DIR", "DBUS_SESSION_BUS_ADDRESS"];
50: const USUAL_RATE: u32 = 22_050;
183:             url: format!("https://huggingface.co/rhasspy/piper-voices/resolve/{REVISION}/{}/{}.{extension}", voice.folder, voice.id),
194:         let (url, bytes, sha256) = PROGRAM;
226:         Some((command, rate.unwrap_or(USUAL_RATE)))
230: /// The program `piper` from the PATH, if it is the one that speaks. This may take [`PATIENCE`].
233: pub fn in_path() -> Option<PathBuf> {
234:     super::speak::program("piper").filter(|path| !is_mouse_tool(path) && speaks(path, PATIENCE))
244:         for name in SESSION {
270: fn is_mouse_tool(path: &Path) -> bool {
273:     String::from_utf8_lossy(&start).contains("gi.repository")
287:         assert!(is_hex(REVISION, 40));
296:                 assert!(part.url.starts_with(&format!("https://huggingface.co/rhasspy/piper-voices/resolve/{REVISION}/")), "{}", part.url);
361:             ("mouse", "#!/usr/bin/env python3\n\nimport gi\ngi.require_version('Gtk', '3.0')\nfrom gi.repository import Gio, Gtk\n", true),
367:             assert_eq!(is_mouse_tool(&path), is_mouse, "{name}");
388:             assert_eq!(speaks(&mock(&folder.0, name, &script), PATIENCE), is_piper, "{name}");
390:         assert!(!speaks(&folder.0.join("gone"), PATIENCE));
416:         assert!(!speaks(&mock(&folder.0, "yes", "exec yes"), PATIENCE));
````
### 2.2 `VOICES`-Block verbatim (alle 6 Stimmen: id/name/lang/folder/bytes/SHA/Preview)
Geparste Voice-`id`s in Reihenfolge: ['de_DE-kerstin-low', 'de_DE-ramona-low', 'de_DE-eva_k-x_low', 'en_US-amy-medium', 'en_US-kristin-medium', 'en_GB-alba-medium']
````rust
pub const VOICES: [Voice; 6] = [
    Voice {
        id: "de_DE-kerstin-low",
        name: "Kerstin",
        language: Language::De,
        folder: "de/de_DE/kerstin/low",
        model: (63_104_526, "d352a7641892cebf2903859af94e9ba81a141110215fe3943bcda7f7da401b7a"),
        config: (4158, "56e708556b7b9b7a53c4f8957e021421e69f11a600962bba554cffbe72cf2d47"),
    },
    Voice {
        id: "de_DE-ramona-low",
        name: "Ramona",
        language: Language::De,
        folder: "de/de_DE/ramona/low",
        model: (63_104_526, "a1068592532aad8c49bf3d1a01b8749c11d7dba726689ee28ad64e7b627ae4c5"),
        config: (4157, "64906ab7a050ac685fa3dcea044baa798f67ed77be164f9c668a69298c6487d2"),
    },
    Voice {
        id: "de_DE-eva_k-x_low",
        name: "Eva",
        language: Language::De,
        folder: "de/de_DE/eva_k/x_low",
        model: (20_628_813, "e88cf290fbfb768bf111330d2e8a46e376b0d85e3423a28bfebbc863a260dad8"),
        config: (4158, "ef14b3dcb279ab4b18422a7a132877bee7a148821bd91152fb7ae9c4b3d79625"),
    },
    Voice {
        id: "en_US-amy-medium",
        name: "Amy",
        language: Language::En,
        folder: "en/en_US/amy/medium",
        model: (63_201_294, "b3a6e47b57b8c7fbe6a0ce2518161a50f59a9cdd8a50835c02cb02bdd6206c18"),
        config: (4882, "95a23eb4d42909d38df73bb9ac7f45f597dbfcde2d1bf9526fdeaf5466977d77"),
    },
    Voice {
        id: "en_US-kristin-medium",
        name: "Kristin",
        language: Language::En,
        folder: "en/en_US/kristin/medium",
        model: (63_531_379, "5849957f929cbf720c258f8458692d6103fff2f0e3d3b19c8259474bb06a18d4"),
        config: (4968, "5681426d4aead22195de70531eeeeddb46493cfaffc5764b2ea3db73428b651c"),
    },
    Voice {
        id: "en_GB-alba-medium",
        name: "Alba",
        language: Language::En,
        folder: "en/en_GB/alba/medium",
        model: (63_201_294, "401369c4a81d09fdd86c32c5c864440811dbdcc66466cde2d64f7133a66ad03b"),
        config: (4888, "aa965a2f02ecced632c2694e1fc72bbff6d65f265fab567ca945918c73dd89f4"),
    },
];
````
### 2.3 `limit()`-Formel + `in_path()` (Blöcke)
````rust
(block not found)
````
````rust
pub fn in_path() -> Option<PathBuf> {
    super::speak::program("piper").filter(|path| !is_mouse_tool(path) && speaks(path, PATIENCE))
}
````
````rust
fn is_mouse_tool(path: &Path) -> bool {
    let mut start = Vec::new();
    let _ = fs::File::open(path).and_then(|file| file.take(4096).read_to_end(&mut start));
    String::from_utf8_lossy(&start).contains("gi.repository")
}
````
### 2.4 STT-Modelle + Silero VAD (`models.rs` Kopf, verbatim Zeilen 1–130)
Geparste Modell-`id`s: ['parakeet', 'whisper-turbo', 'whisper-small', 'vad']; SHA-256: `['007a59761e9258779f189df396b50d12b83bb5b79e66df4b955c230d2f2a0a59', '06fc9923c09fb3ae878ea12c34d1be3ed18fad039ab14b4b045c7b6c40af56b2', '9b9c8811bbcc82a7766f0fb0925614bdacb0923b2cc630daeac17108b655b860', '0d871a800c420fdd5d1b17a3aea4296d1c39608f0ff4a9295eb76457eb1c88e6']`
````rust
//! Speech models: what exists, where it is stored and how it gets here after your approval.

use std::{
    env,
    ffi::OsStr,
    fs::{self, File, OpenOptions, TryLockError},
    hash::{BuildHasher, Hasher, RandomState},
    io::{self, Read, Seek, SeekFrom, Write},
    os::unix::fs::{DirBuilderExt, MetadataExt, OpenOptionsExt},
    path::{Component, Path, PathBuf},
    process::{Command, Stdio},
    sync::{
        atomic::{AtomicBool, Ordering},
        mpsc::{Receiver, RecvTimeoutError, SyncSender, sync_channel},
    },
    thread,
    time::Duration,
};

use rustix::{
    fs::{CWD, OFlags, RenameFlags, renameat_with},
    io::Errno,
};
use sha2::{Digest, Sha256};

use crate::settings::folder;

/// How often a download that waits for something looks whether it should stop.
const LOOK: Duration = Duration::from_millis(50);
const CHUNK: usize = 64 * 1024;
/// A server that sends nothing for this long is gone.
const SILENCE: Duration = Duration::from_secs(30);
/// This file is in a folder that came from here. Only such a folder may be replaced.
const MARKER: &str = ".stoop-piper";
/// The list of what is in an archive has to be shorter than this.
const LIST: u64 = 1 << 20;

#[derive(Debug, PartialEq, Eq)]
pub struct Model {
    pub id: &'static str,
    pub name: &'static str,
    file: &'static str,
    repository: &'static str,
    revision: &'static str,
    pub bytes: u64,
    sha256: &'static str,
}

/// The first model is the default.
pub const MODELS: [Model; 3] = [
    Model {
        id: "parakeet",
        name: "Parakeet",
        file: "parakeet-ultra-Q8_0.gguf",
        repository: "parakeet-ultra-gguf",
        revision: "a1539be1b849ea7463b88343e5277b373d0c4ea9",
        bytes: 740_363_168,
        sha256: "007a59761e9258779f189df396b50d12b83bb5b79e66df4b955c230d2f2a0a59",
    },
    Model {
        id: "whisper-turbo",
        name: "Whisper Turbo",
        file: "whisper-large-v3-turbo-Q5_K_M.gguf",
        repository: "whisper-large-v3-turbo-gguf",
        revision: "18ada752005f5fddef499256f9a458d0b37a203a",
        bytes: 619_628_096,
        sha256: "06fc9923c09fb3ae878ea12c34d1be3ed18fad039ab14b4b045c7b6c40af56b2",
    },
    Model {
        id: "whisper-small",
        name: "Whisper Small",
        file: "whisper-small-Q8_0.gguf",
        repository: "whisper-small-gguf",
        revision: "4afdc7942ecf1997f359deae48a63506b062eac4",
        bytes: 269_751_136,
        sha256: "9b9c8811bbcc82a7766f0fb0925614bdacb0923b2cc630daeac17108b655b860",
    },
];

/// Only detects whether someone is speaking.
pub const VAD: Model = Model {
    id: "vad",
    name: "Silero VAD",
    file: "silero-vad-v6.2-F32.gguf",
    repository: "silero-vad-v6.2-gguf",
    revision: "a9b2d61c20ae4ddf3644edb34969e8185a485448",
    bytes: 1_241_056,
    sha256: "0d871a800c420fdd5d1b17a3aea4296d1c39608f0ff4a9295eb76457eb1c88e6",
};

pub fn directory() -> PathBuf {
    if let Some(path) = env::var_os("STOOP_MODELS") {
        return PathBuf::from(path);
    }
    if cfg!(test) {
        return env::temp_dir().join(format!("stoop-ui-{}", std::process::id())).join("models");
    }
    folder("XDG_DATA_HOME", ".local/share").join("models")
}

impl Model {
    pub fn path(&self) -> PathBuf {
        directory().join(self.file)
    }

    pub fn exists(&self) -> bool {
        self.path().is_file()
    }

    pub fn part(&self) -> Part {
        Part {
            name: self.name,
            url: format!("https://huggingface.co/handy-computer/{}/resolve/{}/{}", self.repository, self.revision, self.file),
            path: self.path(),
            bytes: self.bytes,
            sha256: self.sha256.into(),
            allow_link: true,
            is_archive: false,
        }
    }
}

/// One file to download. Its content is known before, so it does not matter who delivers it.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Part {
    pub name: &'static str,
    pub url: String,
    pub path: PathBuf,
    pub bytes: u64,
    pub sha256: String,
````
Download-URL-Template (Grep `resolve`/`format!` URL):
````text
113:             url: format!("https://huggingface.co/handy-computer/{}/resolve/{}/{}", self.repository, self.revision, self.file),
651:     /// Stands for huggingface.co and github.com, on this computer.
798:             assert!(!part.url.contains("/resolve/main/"));
799:             let revision = part.url.split_once("/resolve/").unwrap().1.split('/').next().unwrap();
````
### 2.5 Player-argv-Tabelle (Grep `pw-play|paplay|aplay|spd-say|--cancel` in `speak.rs`)
````text
2: //! (`spd-say`) if that is what you chose or Piper cannot.
45: /// How long a `spd-say --cancel` may take, and a killed process to end.
54: /// Without sound output, `spd-say` waits forever, and for that long hands-free only listened for "stop".
71:     /// `spd-say`
96:             let players = player.map_or_else(|| ["pw-play", "paplay", "aplay"].into_iter().filter_map(program).collect(), |one| vec![one]);
97:             Self { piper: Piper::known(), system: program("spd-say"), players, cancels: Cancels::default() }
188:         let program = self.system.as_ref().ok_or("There is no speech output, spd-say is missing")?;
193:         let mut child = speech.start(&mut command, Some((program, &self.cancels))).map_err(|e| format!("spd-say does not start: {e}"))?;
196:             Ok(Ok(status)) => Err(format!("spd-say failed with {status}")),
197:             Ok(Err(e)) => Err(format!("spd-say: {e}")),
322: /// Plays raw sound from stdin. An unknown player gets what `pw-play` gets.
327:         Some("paplay") => command.args(["--raw", "--format=s16le", "--channels=1"]).arg(format!("--rate={rate}")),
328:         Some("aplay") => command.args(["-q", "-t", "raw", "-f", "S16_LE", "-c", "1", "-r", &rate, "-"]),
335: /// How many `spd-say --cancel` are on their way. Each of them ends whatever the system is saying when it arrives, so
352:         let Ok(mut child) = std::process::Command::new(program).arg("--cancel").stdin(Stdio::null()).spawn() else { return };
438:     /// `spd-say` only passes the text on, so ending it is not enough.
536:             let (system, player) = (mock(&folder.0, "spd-say", SYSTEM), mock(&folder.0, "pw-play", player));
585:         assert_eq!(stage.read("pw-play.sound").unwrap(), "some sound");
586:         assert_eq!(stage.read("pw-play.args").unwrap(), "--raw --format s16 --channels 1 --rate 16000 -\n");
587:         assert_eq!(stage.read("spd-say.args"), None);
595:         assert_eq!((stage.read("own-piper.args"), stage.read("spd-say.args")), (None, None));
605:         let processes = [stage.started("own-piper").await, stage.started("pw-play").await];
614:         assert_eq!(stage.read("spd-say.args"), None);
618:         assert_eq!((late.await, stage.read("own-piper.pid"), stage.read("spd-say.args")), (None, None, None));
626:         let processes = [stage.started("own-piper").await, stage.started("pw-play").await];
636:         stage.speaker.system = Some(mock(&stage.folder.0, "spd-say", &format!("{SYSTEM}; [ \"$1\" = --cancel ] || {{ {ENDLESS}; }}")));
640:         let process = stage.started("spd-say").await;
644:             if stage.read("spd-say.args").unwrap().contains("--cancel") {
649:         assert_eq!(stage.read("spd-say.args").unwrap(), "--wait --language de -- Das ist fertig\n--cancel\n");
667:             assert_eq!(stage.read("spd-say.args"), spoken, "{script}");
673:         assert_eq!((stage.read("spd-say.args"), stage.read("own-piper.args")), (spoken.clone(), None));
678:         assert_eq!(stage.read("spd-say.args"), spoken);
694:             assert_eq!(stage.read("spd-say.args").unwrap(), "--wait --language en -- Hello\n");
696:             assert!(fs::metadata(stage.folder.0.join("pw-play.sound")).map_or(0, |meta| meta.len()) <= MOST as u64);
710:         stage.started("pw-play").await;
757:         let script = "if [ \"$1\" = --cancel ]; then sleep 0.2; echo cancel >> \"$0.log\"; exit; fi
760:         stage.speaker.system = Some(mock(&stage.folder.0, "spd-say", script));
769:             processes.push(stage.started("spd-say").await);
770:             fs::remove_file(stage.folder.0.join("spd-say.pid")).unwrap();
783:         assert_eq!(stage.read("spd-say.log").unwrap(), "one\ncancel\ntwo\ncancel\nthree\ncancel\nlast\n");
792:         let script = format!("[ \"$1\" = --cancel ] || [ \"$5\" = first ] || {{ {SYSTEM}; exit; }}; {ENDLESS}");
793:         stage.speaker.system = Some(mock(&stage.folder.0, "spd-say", &script));
797:         let first = stage.started("spd-say").await;
798:         fs::remove_file(stage.folder.0.join("spd-say.pid")).unwrap();
804:         let cancel = stage.started("spd-say").await;
807:         assert_eq!(stage.read("spd-say.args").unwrap(), "--wait --language en -- second\n");
815:         let (gone, broken) = (stage.folder.0.join("gone"), mock(&stage.folder.0, "aplay", "head -c 70000 > /dev/null; exit 1"));
818:         assert_eq!(stage.read("pw-play.sound").unwrap(), (1..=100_000).map(|n| format!("{n}\n")).collect::<String>());
822:         assert_eq!(stage.read("spd-say.args").unwrap(), "--wait --language en -- Hello\n");
873:         assert_eq!(args("/usr/bin/pw-play"), "--raw --format s16 --channels 1 --rate 22050 -");
874:         assert_eq!(args("/usr/bin/paplay"), "--raw --format=s16le --channels=1 --rate=22050");
875:         assert_eq!(args("/usr/bin/aplay"), "-q -t raw -f S16_LE -c 1 -r 22050 -");
892:         assert_eq!(stage.read("pw-play.sound").as_deref(), Some("some sound"));
893:         assert_eq!(stage.read("spd-say.args"), None);
914:         assert_eq!(stage.read("pw-play.sound").as_deref(), Some("some sound"));
915:         assert_eq!(stage.read("spd-say.args"), None);
957:         assert_eq!(stage.read("pw-play.sound").as_deref(), Some("some sound"));
958:         assert_eq!(stage.read("spd-say.args"), None);
960:         // If a reused warm Piper fails after receiving text, spd-say still takes over automatically.
968:         assert_eq!(stage.read("spd-say.args").as_deref(), Some("--wait --language en -- Hello\n"));
983:         let player_pid = stage.started("pw-play").await;
989:         assert_eq!(stage.read("spd-say.args"), None);
1002:         assert_eq!(stage.read("spd-say.args"), None);
1013:         assert_eq!(stage.read("spd-say.args"), None);
1081:         assert_eq!(stage.read("pw-play.sound").as_deref(), Some("some sound"));
1082:         assert_eq!(stage.read("spd-say.args"), None);
````
`player_command`-Block verbatim:
````rust
fn player_command(player: &Path, rate: u32) -> Command {
    let mut command = Command::new(player);
    let rate = rate.to_string();
    match player.file_name().and_then(|name| name.to_str()) {
        Some("paplay") => command.args(["--raw", "--format=s16le", "--channels=1"]).arg(format!("--rate={rate}")),
        Some("aplay") => command.args(["-q", "-t", "raw", "-f", "S16_LE", "-c", "1", "-r", &rate, "-"]),
        _ => command.args(["--raw", "--format", "s16", "--channels", "1", "--rate", &rate, "-"]),
    };
    command.stdout(Stdio::null()).stderr(Stdio::null());
    command
}
````
`spd-say`-Start-Block (Grep-Kontext `system`/`Command::new`):
````text
191:         let mut command = Command::new(program);
192:         command.args(["--wait", "--language", language.code().unwrap_or("en"), "--", text]).stdin(Stdio::null());
324:     let mut command = Command::new(player);
327:         Some("paplay") => command.args(["--raw", "--format=s16le", "--channels=1"]).arg(format!("--rate={rate}")),
352:         let Ok(mut child) = std::process::Command::new(program).arg("--cancel").stdin(Stdio::null()).spawn() else { return };
512:         let mut shell = std::process::Command::new("sh");
513:         let mut shell = shell.args(["-c", "cat > \"$0\" && chmod 755 \"$0\""]).arg(&path).stdin(Stdio::piped()).spawn().unwrap();
720:             let mut command = Command::new("sh");
````
### 2.6 `STOOP_STT_URL`-Endpoint-Spezifikation (nur Env-Namen)
Env-Variablennamen (keine Werte) in `stt.rs`: `['GROQ_API_KEY', 'STOOP_STT_KEY', 'STOOP_STT_MODEL', 'STOOP_STT_NAME', 'STOOP_STT_URL']`
````text
62:         if let Some(url) = secret("STOOP_STT_URL") {
106: fn is_loopback(url: &str) -> bool {
128:             .timeout_global(Some(Duration::from_secs(10)))
131:             .max_redirects(0)
140:         const BOUNDARY: &str = "stoop-7f3a9c51e2d84b06";
143:             body.extend(format!("--{BOUNDARY}\r\nContent-Disposition: form-data; name=\"{name}\"\r\n\r\n{value}\r\n").bytes());
152:                 "--{BOUNDARY}\r\nContent-Disposition: form-data; name=\"file\"; filename=\"speech.wav\"\r\nContent-Type: audio/wav\r\n\r\n"
157:         body.extend(format!("\r\n--{BOUNDARY}--\r\n").bytes());
158:         let mut request = self.agent.post(&self.url).header("Content-Type", format!("multipart/form-data; boundary={BOUNDARY}"));
160:             request = request.header("Authorization", format!("Bearer {key}"));
175: fn wav(pcm: &[f32]) -> Vec<u8> {
273:     fn only_this_computer_counts_as_local() {
289:     fn talks_to_an_openai_compatible_endpoint() {
314:         for part in ["Bearer geheim", "name=\"model\"\r\n\r\nwhisper-1", "name=\"language\"\r\n\r\nde", "RIFF"] {
321:     fn wav_header() {
````
`wav()`-Block verbatim (44-Byte-Header-Parameter):
````rust
fn wav(pcm: &[f32]) -> Vec<u8> {
    let size = pcm.len() as u32 * 2;
    let mut out = Vec::with_capacity(44 + size as usize);
    out.extend(b"RIFF");
    out.extend((36 + size).to_le_bytes());
    out.extend(b"WAVEfmt ");
    out.extend(16u32.to_le_bytes());
    // PCM, one channel
    out.extend([1, 0, 1, 0]);
    out.extend(RATE.to_le_bytes());
    out.extend((RATE * 2).to_le_bytes());
    out.extend([2, 0, 16, 0]);
    out.extend(b"data");
    out.extend(size.to_le_bytes());
    out.extend(pcm.iter().flat_map(|sample| ((sample.clamp(-1.0, 1.0) * 32767.0) as i16).to_le_bytes()));
    out
}
````
`only_this_computer_counts_as_local`-Block verbatim (alle Loopback-Testvektoren):
````rust
    fn only_this_computer_counts_as_local() {
        for url in ["http://localhost:8080/v1", "http://127.0.0.1:8000", "http://[::1]:9000/v1", "http://127.0.0.53/"] {
            assert!(is_loopback(url), "{url}");
        }
        for url in [
            "https://api.groq.com/openai/v1",
            "http://192.168.1.5:8080",
            "http://localhost.evil.com",
            "http://localhost@evil.com/v1",
            "http://127.0.0.1.evil.com",
        ] {
            assert!(!is_loopback(url), "{url}");
        }
    }
````
HTTP-Client/`transcribe`-Block verbatim:
````rust
(block not found)
````
### 2.7 Verbatim: `voice/piper.rs`
````rust
//! Piper: natural voices that are computed on this computer. What there is, where it is stored and how it is called.
//!
//! The program and each voice only come here after a click. Nothing of it runs while idle: a preloaded Piper belongs to
//! one run and ends with it.

use std::{
    env, fs,
    io::{self, Read},
    os::unix::process::CommandExt,
    path::{Path, PathBuf},
    process::Stdio,
    sync::mpsc::channel,
    thread,
    time::Duration,
};

use rustix::process::{Pid, Signal, kill_process_group};
use tokio::process::Command;

use crate::{
    models::{self, Part},
    settings::Language,
};

/// All voices come from exactly this state of the repository. In November 2026 some of them were trained again under the
/// same name, and [`PROGRAM`] crashes with those.
const REVISION: &str = "217ddc79818708b078d0d14a8fae9608b9d77141";

/// The last official release for Linux. GitHub knows no checksum for it, this one is also in the package `piper-tts-bin`
/// of Arch Linux.
const PROGRAM: (&str, u64, &str) = (
    "https://github.com/rhasspy/piper/releases/download/2023.11.14-2/piper_linux_x86_64.tar.gz",
    26_460_462,
    "a50cb45f355b7af1f6d758c1b360717877ba0a398cc8cbe6d2a7a3a26e225992",
);

/// The executable inside the pinned, checksum-verified Linux archive.
pub const EXECUTABLE: (u64, &str) = (4_999_768, "12672a94ca6716e5a8f335cfa68bf43bd9a33284960e3f9d16b85090bf7aab6b");

/// Whether [`PROGRAM`] runs on this processor.
pub const IS_AVAILABLE: bool = cfg!(target_arch = "x86_64");

/// How long a program may take to say what it can do. In Python, Piper loads all of its libraries before that.
const PATIENCE: Duration = Duration::from_secs(10);
/// Through these, a program finds the screen or a part of itself that is already running. Without a name, Wayland looks
/// into the folder of the session, so that has to go too.
const SESSION: [&str; 5] = ["DISPLAY", "WAYLAND_DISPLAY", "WAYLAND_SOCKET", "XDG_RUNTIME_DIR", "DBUS_SESSION_BUS_ADDRESS"];

/// What Piper does itself if the file of a voice does not say it.
const USUAL_RATE: u32 = 22_050;

#[derive(Debug, PartialEq, Eq)]
pub struct Voice {
    pub id: &'static str,
    pub name: &'static str,
    pub language: Language,
    /// In the repository
    folder: &'static str,
    /// Size and SHA-256
    model: (u64, &'static str),
    config: (u64, &'static str),
}

/// Women's voices. The first one of each language is the default.
pub const VOICES: [Voice; 6] = [
    Voice {
        id: "de_DE-kerstin-low",
        name: "Kerstin",
        language: Language::De,
        folder: "de/de_DE/kerstin/low",
        model: (63_104_526, "d352a7641892cebf2903859af94e9ba81a141110215fe3943bcda7f7da401b7a"),
        config: (4158, "56e708556b7b9b7a53c4f8957e021421e69f11a600962bba554cffbe72cf2d47"),
    },
    Voice {
        id: "de_DE-ramona-low",
        name: "Ramona",
        language: Language::De,
        folder: "de/de_DE/ramona/low",
        model: (63_104_526, "a1068592532aad8c49bf3d1a01b8749c11d7dba726689ee28ad64e7b627ae4c5"),
        config: (4157, "64906ab7a050ac685fa3dcea044baa798f67ed77be164f9c668a69298c6487d2"),
    },
    Voice {
        id: "de_DE-eva_k-x_low",
        name: "Eva",
        language: Language::De,
        folder: "de/de_DE/eva_k/x_low",
        model: (20_628_813, "e88cf290fbfb768bf111330d2e8a46e376b0d85e3423a28bfebbc863a260dad8"),
        config: (4158, "ef14b3dcb279ab4b18422a7a132877bee7a148821bd91152fb7ae9c4b3d79625"),
    },
    Voice {
        id: "en_US-amy-medium",
        name: "Amy",
        language: Language::En,
        folder: "en/en_US/amy/medium",
        model: (63_201_294, "b3a6e47b57b8c7fbe6a0ce2518161a50f59a9cdd8a50835c02cb02bdd6206c18"),
        config: (4882, "95a23eb4d42909d38df73bb9ac7f45f597dbfcde2d1bf9526fdeaf5466977d77"),
    },
    Voice {
        id: "en_US-kristin-medium",
        name: "Kristin",
        language: Language::En,
        folder: "en/en_US/kristin/medium",
        model: (63_531_379, "5849957f929cbf720c258f8458692d6103fff2f0e3d3b19c8259474bb06a18d4"),
        config: (4968, "5681426d4aead22195de70531eeeeddb46493cfaffc5764b2ea3db73428b651c"),
    },
    Voice {
        id: "en_GB-alba-medium",
        name: "Alba",
        language: Language::En,
        folder: "en/en_GB/alba/medium",
        model: (63_201_294, "401369c4a81d09fdd86c32c5c864440811dbdcc66466cde2d64f7133a66ad03b"),
        config: (4888, "aa965a2f02ecced632c2694e1fc72bbff6d65f265fab567ca945918c73dd89f4"),
    },
];

impl Voice {
    pub fn bytes(&self) -> u64 {
        self.model.0 + self.config.0
    }
}

/// Where Piper and its voices are
#[derive(Clone, Debug)]
pub struct Piper {
    /// The one you installed yourself
    program: Option<PathBuf>,
    /// The folder `piper` with the downloaded program
    home: PathBuf,
    models: PathBuf,
}

impl Piper {
    /// Everything except a program that is only called `piper`, see [`in_path`].
    pub fn known() -> Self {
        let models = models::directory();
        // `STOOP_MODELS` keeps everything in one place.
        let above = if env::var_os("STOOP_MODELS").is_some() { Some(models.as_path()) } else { models.parent() };
        let home = above.unwrap_or(&models).join("piper");
        let named = env::var_os("STOOP_PIPER_BIN").filter(|path| !path.is_empty()).map(PathBuf::from);
        Self { program: named.or_else(|| super::speak::program("piper-tts")), home, models }
    }

    /// Whether you installed one yourself.
    pub fn has_own(&self) -> bool {
        self.program.is_some()
    }

    pub fn find_own(&mut self) {
        self.program = in_path();
    }

    pub fn adopt(&mut self, program: PathBuf) {
        self.program = Some(program);
    }

    /// Everything below this folder, and only there
    #[cfg(test)]
    pub fn below(folder: &Path, program: Option<PathBuf>) -> Self {
        Self { program, home: folder.join("piper"), models: folder.join("models") }
    }

    pub fn program(&self) -> Option<PathBuf> {
        self.program.iter().chain([&self.home.join("piper")]).find(|program| program.is_file()).cloned()
    }

    pub fn has_program(&self) -> bool {
        self.program().is_some()
    }

    fn files(&self, voice: &Voice) -> [PathBuf; 2] {
        ["onnx", "onnx.json"].map(|extension| self.models.join(format!("{}.{extension}", voice.id)))
    }

    /// Whether this voice can speak right away.
    pub fn is_ready(&self, voice: &Voice) -> bool {
        self.has_program() && self.files(voice).iter().all(|file| file.is_file())
    }

    pub fn parts(&self, voice: &Voice) -> [Part; 2] {
        let [model, config] = self.files(voice);
        let part = |extension, path, (bytes, sha256): (u64, &str)| Part {
            name: voice.name,
            url: format!("https://huggingface.co/rhasspy/piper-voices/resolve/{REVISION}/{}/{}.{extension}", voice.folder, voice.id),
            path,
            bytes,
            sha256: sha256.into(),
            allow_link: false,
            is_archive: false,
        };
        [part("onnx.json", config, voice.config), part("onnx", model, voice.model)]
    }

    pub fn runtime(&self) -> Part {
        let (url, bytes, sha256) = PROGRAM;
        Part { name: "Piper", url: url.into(), path: self.home.clone(), bytes, sha256: sha256.into(), allow_link: false, is_archive: true }
    }

    /// What has to be downloaded before this voice can speak, the small files first.
    pub fn missing(&self, voice: &Voice) -> Vec<Part> {
        let program = (!self.has_program()).then(|| self.runtime());
        program.into_iter().chain(self.parts(voice).into_iter().filter(|part| !part.path.is_file())).collect()
    }

    /// Deletes the files of this voice, also those of an interrupted download.
    pub fn remove(&self, voice: &Voice) -> Result<(), String> {
        for file in self.files(voice) {
            for file in [file.with_extension("part"), file] {
                match fs::remove_file(&file) {
                    Err(e) if e.kind() != std::io::ErrorKind::NotFound => {
                        return Err(format!("{} could not be removed: {e}", voice.name));
                    }
                    _ => {}
                }
            }
        }
        Ok(())
    }

    /// Reads a text from stdin and writes 16-bit mono sound to stdout, with this many values per second.
    pub fn command(&self, voice: &Voice) -> Option<(Command, u32)> {
        let [model, config] = self.files(voice);
        let mut command = Command::new(self.program()?);
        command.arg("--model").arg(model).arg("--config").arg(&config).arg("--output_raw");
        let about: Option<serde_json::Value> = fs::read(config).ok().and_then(|data| serde_json::from_slice(&data).ok());
        let rate = about.and_then(|about| about["audio"]["sample_rate"].as_u64()).and_then(|rate| rate.try_into().ok());
        Some((command, rate.unwrap_or(USUAL_RATE)))
    }
}

/// The program `piper` from the PATH, if it is the one that speaks. This may take [`PATIENCE`].
///
/// `piper` is also the name of a GNOME tool for gaming mice, a Python script with GTK. That one does not even start.
pub fn in_path() -> Option<PathBuf> {
    super::speak::program("piper").filter(|path| !is_mouse_tool(path) && speaks(path, PATIENCE))
}

/// Whether the help of this program lists what [`Piper::command`] needs. It cannot open a window and gets no input, and
/// nothing of it is left afterwards.
fn speaks(path: &Path, patience: Duration) -> bool {
    let ask = || -> io::Result<String> {
        let (reader, writer) = io::pipe()?;
        let mut command = std::process::Command::new(path);
        command.arg("--help").stdin(Stdio::null()).stdout(writer.try_clone()?).stderr(writer).process_group(0);
        for name in SESSION {
            command.env_remove(name);
        }
        let mut child = command.spawn()?;
        // Its ends of the pipe have to be closed here, or the answer never ends.
        drop(command);
        let (sender, answer) = channel();
        thread::spawn(move || {
            let mut text = Vec::new();
            let _ = reader.take(1 << 16).read_to_end(&mut text);
            let _ = sender.send(String::from_utf8_lossy(&text).into_owned());
        });
        let answer = answer.recv_timeout(patience);
        // Also whatever a script has started
        if let Some(group) = Pid::from_raw(child.id().cast_signed()) {
            let _ = kill_process_group(group, Signal::KILL);
        }
        child.wait()?;
        answer.map_err(io::Error::other)
    };
    ask().is_ok_and(|help| {
        let has = |flag: &str| help.split(|c: char| !(c.is_ascii_alphanumeric() || matches!(c, '-' | '_'))).any(|word| word == flag);
        has("--model") && has("--config") && has("--output_raw")
    })
}

fn is_mouse_tool(path: &Path) -> bool {
    let mut start = Vec::new();
    let _ = fs::File::open(path).and_then(|file| file.take(4096).read_to_end(&mut start));
    String::from_utf8_lossy(&start).contains("gi.repository")
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{env::tests::Folder, voice::speak::tests::mock, voice::words};

    fn is_hex(text: &str, length: usize) -> bool {
        text.len() == length && text.bytes().all(|byte| matches!(byte, b'0'..=b'9' | b'a'..=b'f'))
    }

    #[test]
    fn every_file_is_pinned_to_one_state_and_its_checksum() {
        assert!(is_hex(REVISION, 40));
        let piper = Piper::below(std::path::Path::new("/dev/null/stoop"), None);
        let mut checksums = Vec::new();
        for voice in &VOICES {
            let parts = piper.missing(voice);
            let [program, config, model] = &parts[..] else { panic!("{parts:?}") };
            assert!(program.is_archive && !config.is_archive && !model.is_archive);
            assert!(program.url.starts_with("https://github.com/rhasspy/piper/releases/download/2023.11.14-2/"));
            for (part, end) in [(config, ".onnx.json"), (model, ".onnx")] {
                assert!(part.url.starts_with(&format!("https://huggingface.co/rhasspy/piper-voices/resolve/{REVISION}/")), "{}", part.url);
                assert!(part.url.ends_with(&format!("/{}{end}", voice.id)) && part.path.ends_with(format!("{}{end}", voice.id)));
                // de_DE-kerstin-low is in de/de_DE/kerstin/low.
                let [locale, name, quality]: [&str; 3] = voice.id.split('-').collect::<Vec<_>>().try_into().unwrap();
                assert!(part.url.contains(&format!("/{}/{locale}/{name}/{quality}/", &locale[..2])), "{}", part.url);
                assert_eq!(voice.language.code(), Some(&locale[..2]));
                checksums.push(part.sha256.clone());
            }
            for part in &parts {
                assert!(!part.url.contains("/main/") && is_hex(&part.sha256, 64) && part.bytes > 1000, "{part:?}");
            }
            assert!(model.bytes > 10_000_000 && config.bytes < 100_000);
            assert_eq!(voice.bytes(), model.bytes + config.bytes);
        }
        // No checksum was copied from another file by mistake.
        checksums.sort();
        checksums.dedup();
        assert_eq!(checksums.len(), 2 * VOICES.len());
        for language in [Language::De, Language::En] {
            assert!(VOICES.iter().filter(|voice| voice.language == language).count() >= 2);
        }
    }

    #[test]
    fn only_what_is_missing_gets_downloaded_and_removed() {
        let folder = Folder::create();
        let (piper, voice, other) = (Piper::below(&folder.0, None), &VOICES[0], &VOICES[1]);
        fs::create_dir_all(&piper.models).unwrap();
        fs::create_dir_all(&piper.home).unwrap();
        for file in piper.files(voice).iter().chain(&piper.files(other)) {
            fs::write(file, "").unwrap();
        }
        // A voice without the program cannot speak.
        assert!(!piper.is_ready(voice) && !piper.has_program());
        assert_eq!(piper.missing(voice).iter().map(|part| part.name).collect::<Vec<_>>(), ["Piper"]);
        mock(&piper.home, "piper", "true");
        assert!(piper.is_ready(voice) && piper.missing(voice).is_empty());
        let unfinished = piper.files(voice)[0].with_extension("part");
        fs::write(&unfinished, "").unwrap();
        assert_eq!(piper.remove(voice), Ok(()));
        assert!(!piper.is_ready(voice) && !unfinished.exists() && piper.is_ready(other));
        assert_eq!(piper.missing(voice).len(), 2);
        // Nothing is there anymore, and that is fine.
        assert_eq!(piper.remove(voice), Ok(()));
    }

    #[test]
    fn the_voice_says_how_fast_its_sound_is() {
        let folder = Folder::create();
        let piper = Piper::below(&folder.0, Some(mock(&folder.0, "own-piper", "true")));
        let config = &piper.files(&VOICES[0])[1];
        fs::create_dir_all(&piper.models).unwrap();
        for (text, rate) in [(r#"{"audio":{"sample_rate":16000,"quality":"low"}}"#, 16_000), ("{}", 22_050), ("no JSON", 22_050)] {
            fs::write(config, text).unwrap();
            let (command, found) = piper.command(&VOICES[0]).unwrap();
            assert_eq!(found, rate, "{text}");
            assert!(command.as_std().get_program().to_str().unwrap().ends_with("own-piper"));
        }
        assert!(Piper::below(&folder.0, None).command(&VOICES[0]).is_none());
    }

    #[test]
    fn a_tool_for_mice_is_no_voice() {
        let folder = Folder::create();
        for (name, start, is_mouse) in [
            ("mouse", "#!/usr/bin/env python3\n\nimport gi\ngi.require_version('Gtk', '3.0')\nfrom gi.repository import Gio, Gtk\n", true),
            ("pip", "#!/usr/bin/python3\nimport sys\nfrom piper_tts.__main__ import main\n", false),
            ("official", "\u{7f}ELF", false),
        ] {
            let path = folder.0.join(name);
            fs::write(&path, start).unwrap();
            assert_eq!(is_mouse_tool(&path), is_mouse, "{name}");
        }
    }

    #[test]
    fn only_a_program_that_speaks_is_piper() {
        let folder = Folder::create();
        // The official one, the one in Python, and a wrapper around either
        let official = "usage: piper [options]\n   -m  FILE  --model FILE  path to onnx model file\n   -c  FILE  --config FILE\n   --output_raw  output raw audio to stdout";
        let python =
            "usage: piper [-h] -m MODEL [-c CONFIG]\n  -m MODEL, --model MODEL\n  -c CONFIG, --config CONFIG\n  --output-raw, --output_raw";
        for (name, script, is_piper) in [
            ("official", format!("[ \"$*\" = --help ] && echo '{official}' >&2"), true),
            ("python", format!("[ \"$*\" = --help ] && echo '{python}'"), true),
            ("wrapper", format!("sh -c \"echo '{python}'\""), true),
            // Whoever imports GTK later on is not recognized by the beginning of the file.
            ("mouse wrapper", "exec python3 -c 'print(\"Usage: piper [--version] [--model]\")'".into(), false),
            ("mouse", "echo 'Configure your gaming mouse'".into(), false),
            ("nearly", format!("echo '{}'", python.replace("--output_raw", "--output_raw_file")), false),
            ("silent", "exit 1".into(), false),
        ] {
            assert_eq!(speaks(&mock(&folder.0, name, &script), PATIENCE), is_piper, "{name}");
        }
        assert!(!speaks(&folder.0.join("gone"), PATIENCE));
    }

    #[test]
    fn a_program_that_does_not_answer_leaves_nothing_behind() {
        let folder = Folder::create();
        // It waits for input that never comes, or starts something else that goes on.
        for script in ["read line; exec sleep 60", "sleep 60 & echo $! > \"$0.pid\"; wait", "sleep 60 & echo $! > \"$0.pid\""] {
            let path = mock(&folder.0, "piper", script);
            let start = std::time::Instant::now();
            assert!(!speaks(&path, Duration::from_millis(300)), "{script}");
            assert!(start.elapsed() < Duration::from_secs(5), "{script}");
            if let Ok(pid) = fs::read_to_string(folder.0.join("piper.pid")) {
                let state = || fs::read_to_string(format!("/proc/{}/stat", pid.trim())).unwrap_or_default();
                let is_over = || state().rsplit(')').next().is_none_or(|rest| rest.is_empty() || rest.starts_with(" Z"));
                assert!(
                    (0..200).any(|_| is_over() || {
                        thread::sleep(Duration::from_millis(5));
                        false
                    }),
                    "{script}: {}",
                    state()
                );
            }
        }
        // Whoever writes without an end does not get to fill the memory either.
        assert!(!speaks(&mock(&folder.0, "yes", "exec yes"), PATIENCE));
    }

    /// With hands-free on, the microphone hears the preview.
    #[test]
    fn a_preview_neither_calls_nor_stops_stoop() {
        use crate::voices::Sample;
        let system = [Language::De, Language::En].map(Sample::System);
        for sample in VOICES.iter().map(Sample::Voice).chain(system) {
            let text = sample.text();
            for part in text.split_inclusive(['.', ',']).chain([text.as_str()]) {
                assert!(!words::is_urgent(part) && !words::is_stop(part) && words::after_name(part).is_none(), "{part}");
            }
            assert_eq!(words::is_german(&text), sample.language() == Language::De, "{text}");
        }
    }

    /// The real files, from the real servers, spoken by the real program: cargo test -p stoop-ui real_voices -- --ignored
    #[tokio::test(flavor = "multi_thread")]
    #[ignore = "downloads 360 MB"]
    async fn the_real_voices_speak() {
        use crate::voice::speak::{Plan, Speaker, Speech, tests::PLAYER};
        use std::process::Command;
        let folder = Folder::create();
        let piper = Piper::below(&folder.0, None);
        let speaker = Speaker::with(piper.clone(), None, vec![mock(&folder.0, "pw-play", PLAYER)]);
        for voice in &VOICES {
            let load = |part: Part| (part.clone(), std::thread::spawn(move || part.download_while(|_| true)));
            let threads: Vec<_> = piper.missing(voice).into_iter().map(load).collect();
            for (part, thread) in threads {
                assert_eq!(thread.join().unwrap(), Ok(()));
                assert!(part.is_archive || fs::metadata(&part.path).unwrap().len() == part.bytes, "{part:?}");
            }
            let plan = Plan { language: voice.language, voice: Some(voice) };
            assert_eq!(speaker.clone().say(Speech::default(), crate::voices::Sample::Voice(voice).text(), plan).await, None);
            let (_, rate) = piper.command(voice).unwrap();
            let seconds = fs::metadata(folder.0.join("pw-play.sound")).unwrap().len() as f32 / 2.0 / rate as f32;
            assert!((2.0..12.0).contains(&seconds), "{}: {seconds} s", voice.name);
            println!("{}: {seconds:.1} s at {rate} Hz", voice.name);
            assert!(piper.remove(voice).is_ok() && piper.has_program());
        }
        let left = Command::new("pgrep").args(["-f", folder.0.to_str().unwrap()]).output().unwrap();
        assert!(left.stdout.is_empty());
    }
}
````
### 2.8 Verbatim: `voice/stt.rs`
````rust
//! Speech recognition behind a common interface. For every backend it is fixed whether your audio leaves the computer.

use std::time::Duration;

use serde_json::Value;

use crate::{
    models::{MODELS, Model},
    settings::{Language, secret},
};

use super::mic::RATE;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Place {
    /// Computes on this computer.
    Local,
    /// Sends the audio to another computer.
    Cloud,
}

/// Converts audio (16 kHz, mono) into text.
pub trait Transcriber: Send {
    fn transcribe(&mut self, pcm: &[f32], language: Language) -> Result<String, String>;
}

#[derive(Clone, Debug, PartialEq)]
pub struct Backend {
    /// Stored like this in the settings.
    pub id: String,
    pub name: String,
    kind: Kind,
}

#[derive(Clone, Debug, PartialEq)]
enum Kind {
    Model(&'static Model),
    /// OpenAI-style endpoint: `whisper-server`, a Parakeet server or a cloud service
    Endpoint {
        url: String,
        model: String,
        key: Option<String>,
    },
}

impl std::fmt::Display for Backend {
    fn fmt(&self, f: &mut std::fmt::Formatter) -> std::fmt::Result {
        f.write_str(&self.name)
    }
}

impl Backend {
    /// What is available to choose. Cloud services only appear once their key is stored.
    pub fn all() -> Vec<Self> {
        let mut all: Vec<Self> = Vec::new();
        if cfg!(feature = "local-stt") {
            all.extend(MODELS.iter().map(|model| Self { id: model.id.into(), name: model.name.into(), kind: Kind::Model(model) }));
        }
        let mut endpoint = |id: &str, name: String, url: String, model: String, key| {
            all.push(Self { id: id.into(), name, kind: Kind::Endpoint { url, model, key } });
        };
        if let Some(url) = secret("STOOP_STT_URL") {
            let model = secret("STOOP_STT_MODEL").unwrap_or_else(|| "whisper-1".into());
            endpoint("endpoint", secret("STOOP_STT_NAME").unwrap_or_else(|| "My server".into()), url, model, secret("STOOP_STT_KEY"));
        }
        if let Some(key) = secret("GROQ_API_KEY") {
            let (url, model) = ("https://api.groq.com/openai/v1".into(), "whisper-large-v3-turbo".into());
            endpoint("groq", "Groq Whisper".into(), url, model, Some(key));
        }
        all
    }

    pub fn place(&self) -> Place {
        match &self.kind {
            Kind::Model(_) => Place::Local,
            Kind::Endpoint { url, .. } if is_loopback(url) => Place::Local,
            Kind::Endpoint { .. } => Place::Cloud,
        }
    }

    /// The model that still has to be loaded first.
    pub fn missing(&self) -> Option<&'static Model> {
        match self.kind {
            Kind::Model(model) if !model.exists() => Some(model),
            _ => None,
        }
    }

    /// How often a glance at a running sentence is worth it. Every glance at an endpoint is a request.
    pub fn glance(&self) -> Duration {
        Duration::from_millis(if matches!(self.kind, Kind::Model(_)) { 120 } else { 700 })
    }

    pub fn load(&self) -> Result<Box<dyn Transcriber>, String> {
        match &self.kind {
            #[cfg(feature = "local-stt")]
            Kind::Model(model) => Ok(Box::new(local::Local::load(model)?)),
            #[cfg(not(feature = "local-stt"))]
            Kind::Model(_) => Err("Not included in this build".into()),
            Kind::Endpoint { url, model, key } => Ok(Box::new(Endpoint::new(url, model, key.as_deref()))),
        }
    }
}

/// Only what safely stays on this computer is called "Local".
fn is_loopback(url: &str) -> bool {
    let rest = url.split_once("://").map_or(url, |(_, rest)| rest);
    let host = rest.split(['/', '?', '#']).next().unwrap_or_default();
    let host = host.rsplit('@').next().unwrap_or_default();
    let host = match host.strip_prefix('[') {
        Some(v6) => v6.split(']').next().unwrap_or_default(),
        None => host.split(':').next().unwrap_or_default(),
    };
    host == "localhost" || host.parse::<std::net::IpAddr>().is_ok_and(|ip| ip.is_loopback())
}

struct Endpoint {
    agent: ureq::Agent,
    url: String,
    model: String,
    key: Option<String>,
}

impl Endpoint {
    fn new(url: &str, model: &str, key: Option<&str>) -> Self {
        let agent = ureq::Agent::config_builder()
            .user_agent("stoop-ui")
            .timeout_global(Some(Duration::from_secs(10)))
            .http_status_as_error(false)
            // An endpoint on this computer should not send the audio outside via a redirect.
            .max_redirects(0)
            .build()
            .into();
        Self { agent, url: format!("{}/audio/transcriptions", url.trim_end_matches('/')), model: model.into(), key: key.map(Into::into) }
    }
}

impl Transcriber for Endpoint {
    fn transcribe(&mut self, pcm: &[f32], language: Language) -> Result<String, String> {
        const BOUNDARY: &str = "stoop-7f3a9c51e2d84b06";
        let mut body = Vec::new();
        let mut field = |name: &str, value: &str| {
            body.extend(format!("--{BOUNDARY}\r\nContent-Disposition: form-data; name=\"{name}\"\r\n\r\n{value}\r\n").bytes());
        };
        field("model", &self.model);
        field("response_format", "json");
        if let Some(code) = language.code() {
            field("language", code);
        }
        body.extend(
            format!(
                "--{BOUNDARY}\r\nContent-Disposition: form-data; name=\"file\"; filename=\"speech.wav\"\r\nContent-Type: audio/wav\r\n\r\n"
            )
            .bytes(),
        );
        body.extend(wav(pcm));
        body.extend(format!("\r\n--{BOUNDARY}--\r\n").bytes());
        let mut request = self.agent.post(&self.url).header("Content-Type", format!("multipart/form-data; boundary={BOUNDARY}"));
        if let Some(key) = &self.key {
            request = request.header("Authorization", format!("Bearer {key}"));
        }
        let mut response = request.send(&body[..]).map_err(|e| format!("Speech service: {e}"))?;
        let text = response.body_mut().read_to_string().map_err(|e| format!("Speech service: {e}"))?;
        let answer: Value = serde_json::from_str(&text).unwrap_or_default();
        match answer["text"].as_str() {
            Some(text) if response.status().is_success() => Ok(text.trim().into()),
            _ => {
                let why = answer["error"]["message"].as_str().unwrap_or("no text in the answer");
                Err(format!("Speech service: HTTP {}, {why}", response.status().as_u16()))
            }
        }
    }
}

fn wav(pcm: &[f32]) -> Vec<u8> {
    let size = pcm.len() as u32 * 2;
    let mut out = Vec::with_capacity(44 + size as usize);
    out.extend(b"RIFF");
    out.extend((36 + size).to_le_bytes());
    out.extend(b"WAVEfmt ");
    out.extend(16u32.to_le_bytes());
    // PCM, one channel
    out.extend([1, 0, 1, 0]);
    out.extend(RATE.to_le_bytes());
    out.extend((RATE * 2).to_le_bytes());
    out.extend([2, 0, 16, 0]);
    out.extend(b"data");
    out.extend(size.to_le_bytes());
    out.extend(pcm.iter().flat_map(|sample| ((sample.clamp(-1.0, 1.0) * 32767.0) as i16).to_le_bytes()));
    out
}

#[cfg(feature = "local-stt")]
pub mod local {
    use std::{path::Path, sync::Once};

    use transcribe_cpp::{Backend, Model as Weights, ModelOptions, RunOptions, Session, SessionOptions, VadSession};

    use super::*;

    fn weights(path: &Path, backend: Backend) -> Result<Weights, String> {
        static READY: Once = Once::new();
        READY.call_once(|| {
            transcribe_cpp::disable_logging();
            let _ = transcribe_cpp::init_backends_default();
        });
        Weights::load_with(path, &ModelOptions { backend, ..Default::default() })
            .map_err(|e| format!("The speech model does not load: {e}"))
    }

    /// Parakeet and Whisper, both via transcribe.cpp. On the graphics card if the build knows it.
    ///
    /// Every glance computes the whole audio again. None of the models in [`crate::models::MODELS`] can take it piece
    /// by piece: `Session::stream` answers `NotImplemented` (transcribe-cpp 0.6.0, `Capabilities::supports_streaming`).
    pub struct Local(Session);

    impl Local {
        pub fn load(model: &Model) -> Result<Self, String> {
            // Two cores stay free for the rest of the system.
            let threads = std::thread::available_parallelism().map_or(2, |count| count.get()).saturating_sub(2).clamp(2, 8);
            let options = SessionOptions { n_threads: threads as i32, ..Default::default() };
            let session = weights(&model.path(), Backend::Auto)?.session_with(&options).map_err(|e| e.to_string())?;
            let mut this = Self(session);
            // The graphics card compiles its programs on the first run, different ones depending on length. Without
            // this probe, the first "stop" costs up to five seconds.
            if cfg!(feature = "vulkan") {
                for length in [512, 768, 1024, 2048, 4096, 8192] {
                    let noise: Vec<f32> = (0..RATE as usize * length / 1000).map(|n| (n as f32 * n as f32 * 0.37).sin() * 0.05).collect();
                    let _ = this.transcribe(&noise, Language::Auto);
                }
            }
            Ok(this)
        }
    }

    impl Transcriber for Local {
        fn transcribe(&mut self, pcm: &[f32], language: Language) -> Result<String, String> {
            let options = RunOptions { language: language.code().map(Into::into), ..Default::default() };
            self.0.run(pcm, &options).map(|transcript| transcript.text.trim().into()).map_err(|e| format!("Speech recognition: {e}"))
        }
    }

    /// Detects in every frame whether someone is speaking. Always on the processor, for so little work the graphics
    /// card is not worth it.
    pub struct Vad(VadSession);

    impl Vad {
        pub fn load(model: &Model) -> Result<Self, String> {
            weights(&model.path(), Backend::Cpu)?.vad_session().map(Self).map_err(|e| e.to_string())
        }

        pub fn probability(&mut self, frame: &[f32]) -> f32 {
            self.0.stream_feed(frame).ok().and_then(|result| result.probs.last().copied()).unwrap_or(0.0)
        }

        pub fn reset(&mut self) {
            self.0.stream_reset();
        }
    }
}

#[cfg(test)]
mod tests {
    use std::{
        io::{Read, Write},
        net::TcpListener,
        thread,
    };

    use super::*;

    #[test]
    fn only_this_computer_counts_as_local() {
        for url in ["http://localhost:8080/v1", "http://127.0.0.1:8000", "http://[::1]:9000/v1", "http://127.0.0.53/"] {
            assert!(is_loopback(url), "{url}");
        }
        for url in [
            "https://api.groq.com/openai/v1",
            "http://192.168.1.5:8080",
            "http://localhost.evil.com",
            "http://localhost@evil.com/v1",
            "http://127.0.0.1.evil.com",
        ] {
            assert!(!is_loopback(url), "{url}");
        }
    }

    #[test]
    fn talks_to_an_openai_compatible_endpoint() {
        let server = TcpListener::bind("127.0.0.1:0").unwrap();
        let url = format!("http://{}/v1/", server.local_addr().unwrap());
        let handle = thread::spawn(move || {
            let answers = [
                "HTTP/1.1 200 OK\r\ncontent-length: 20\r\n\r\n{\"text\":\" Hallo.  \"}",
                "HTTP/1.1 401 Unauthorized\r\ncontent-length: 29\r\n\r\n{\"error\":{\"message\":\"falsch\"}}",
            ];
            answers.map(|answer| {
                let (mut stream, _) = server.accept().unwrap();
                let (mut request, mut buffer) = (Vec::new(), [0; 4096]);
                while !request.ends_with(b"51e2d84b06--\r\n") {
                    let count = stream.read(&mut buffer).unwrap();
                    request.extend(&buffer[..count]);
                }
                stream.write_all(answer.as_bytes()).unwrap();
                String::from_utf8_lossy(&request).into_owned()
            })
        });
        let mut endpoint = Endpoint::new(&url, "whisper-1", Some("geheim"));
        assert_eq!(endpoint.transcribe(&[0.0; 160], Language::De), Ok("Hallo.".into()));
        let error = Endpoint::new(&url, "whisper-1", None).transcribe(&[0.0; 160], Language::Auto).unwrap_err();
        assert!(!error.contains("geheim"), "{error}");
        let [first, second] = handle.join().unwrap();
        assert!(first.starts_with("POST /v1/audio/transcriptions "));
        for part in ["Bearer geheim", "name=\"model\"\r\n\r\nwhisper-1", "name=\"language\"\r\n\r\nde", "RIFF"] {
            assert!(first.contains(part), "{part}");
        }
        assert!(!second.contains("name=\"language\"") && !second.to_lowercase().contains("authorization"));
    }

    #[test]
    fn wav_header() {
        let wav = wav(&[0.5, -2.0]);
        assert_eq!((wav.len(), &wav[..4], &wav[8..16]), (48, &b"RIFF"[..], &b"WAVEfmt "[..]));
        assert_eq!(wav[44..], [255, 63, 1, 128]);
    }
}
````
### 2.9 Verbatim: `voices.rs`
````rust
//! The tab for voices: which ones are on this computer, and what is being downloaded or played.

use std::{
    path::PathBuf,
    sync::{
        Arc,
        atomic::{AtomicBool, Ordering},
    },
};

use crate::{
    models::Part,
    settings::Language,
    voice::{
        piper::{VOICES, Voice},
        speak::Speaker,
    },
};

/// What a preview plays
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Sample {
    Voice(&'static Voice),
    /// The speech output of the system, in this language
    System(Language),
}

impl Sample {
    pub fn language(self) -> Language {
        match self {
            Self::Voice(voice) => voice.language,
            Self::System(language) => language,
        }
    }

    /// With hands-free on, the microphone hears this too. So there is no "stop" in it, and not the name.
    pub fn text(self) -> String {
        let name = if let Self::Voice(voice) = self { voice.name } else { "stoop" };
        match (self, self.language()) {
            (Self::Voice(_), Language::De) => format!("Hallo, ich bin {name}. So klingt es, wenn ich dir ein Ergebnis vorlese."),
            (Self::Voice(_), _) => format!("Hello, I am {name}. This is how I read a result to you."),
            (Self::System(_), Language::De) => "Hallo, so hört es sich an, wenn dein System dir ein Ergebnis vorliest.".into(),
            (Self::System(_), _) => "Hello, this is how your system reads a result to you.".into(),
        }
    }
}

/// A download that is running
#[derive(Debug)]
pub struct Fetch {
    /// What an earlier attempt still reports does not count.
    pub id: u64,
    pub voice: &'static Voice,
    pub total: u64,
    pub done: u64,
    pub go_on: Arc<AtomicBool>,
    /// Whether anyone can see the progress. While an agent works, nothing may move on the screen.
    pub is_seen: Arc<AtomicBool>,
    /// How it ended. That waits here until it may appear on the screen.
    ended: Option<Result<(), String>>,
}

/// No download without a display. What is already there stays for next time.
impl Drop for Fetch {
    fn drop(&mut self) {
        self.go_on.store(false, Ordering::Relaxed);
    }
}

#[derive(Debug)]
pub struct Voices {
    pub speaker: Speaker,
    /// How much each of [`VOICES`] still has to download before it can speak
    missing: [u64; VOICES.len()],
    pub has_program: bool,
    pub fetch: Option<Fetch>,
    /// Counts the downloads.
    fetches: u64,
    /// Something may have changed on the disk.
    pub is_stale: bool,
    /// The Piper you installed yourself, if it turned out to be one after the start
    pub found: Option<PathBuf>,
    /// What came of the last click
    pub feedback: Option<Result<String, String>>,
}

impl Voices {
    pub fn new(speaker: Speaker) -> Self {
        let mut new = Self {
            speaker,
            missing: Default::default(),
            has_program: false,
            fetch: None,
            fetches: 0,
            is_stale: false,
            found: None,
            feedback: None,
        };
        new.look();
        new
    }

    /// Looks up what is on the disk, so that drawing the window does not have to.
    pub fn look(&mut self) {
        let piper = &self.speaker.piper;
        self.has_program = piper.has_program();
        self.missing = VOICES.each_ref().map(|voice| piper.missing(voice).iter().map(|part| part.bytes).sum());
    }

    /// Bytes until this voice can speak, 0 if it can
    pub fn missing(&self, voice: &Voice) -> u64 {
        VOICES.iter().position(|known| known == voice).map_or(0, |at| self.missing[at])
    }

    /// Begins a download. The caller has to fetch these parts, as long as [`Fetch::go_on`] says so.
    pub fn begin(&mut self, voice: &'static Voice) -> Vec<Part> {
        let parts = self.speaker.piper.missing(voice);
        self.feedback = None;
        self.fetches += 1;
        self.fetch = Some(Fetch {
            id: self.fetches,
            voice,
            total: parts.iter().map(|part| part.bytes).sum(),
            done: 0,
            go_on: Arc::new(AtomicBool::new(true)),
            is_seen: Arc::new(AtomicBool::new(true)),
            ended: None,
        });
        parts
    }

    /// So much of this download is there.
    pub fn progress(&mut self, id: u64, done: u64) {
        if let Some(fetch) = self.fetch.as_mut().filter(|fetch| fetch.id == id) {
            fetch.done = done;
        }
    }

    /// This download has ended by itself. Nothing changes before [`Voices::settle`].
    pub fn end(&mut self, id: u64, result: Result<(), String>) {
        if let Some(fetch) = self.fetch.as_mut().filter(|fetch| fetch.id == id) {
            fetch.ended = Some(result);
        }
    }

    /// Shows everything that has happened since the last time, and says whether there was anything. While an agent works,
    /// nobody may call this: it would take the new picture for the result of its click.
    pub fn settle(&mut self) -> bool {
        if let Some(mut fetch) = self.fetch.take_if(|fetch| fetch.ended.is_some())
            && let Some(result) = fetch.ended.take()
        {
            self.feedback = Some(result.map(|()| format!("{} is ready.", fetch.voice.name)));
            self.is_stale = true;
        }
        if let Some(program) = self.found.take() {
            self.speaker.piper.adopt(program);
            self.is_stale = true;
        }
        let is_stale = std::mem::take(&mut self.is_stale);
        if is_stale {
            self.look();
        }
        is_stale
    }

    /// Stops the download. If it had already ended, there is nothing to stop anymore.
    pub fn cancel(&mut self) {
        if let Some(fetch) = self.fetch.take_if(|fetch| fetch.ended.is_none()) {
            self.feedback = Some(Ok(format!("Stopped. The next click goes on with {} where it was.", fetch.voice.name)));
        }
    }

    pub fn remove(&mut self, voice: &Voice) {
        let result = self.speaker.piper.remove(voice);
        self.look();
        self.feedback = Some(result.map(|()| format!("{} was removed.", voice.name)));
    }
}
````
### 2.10 Verbatim: `management.rs`
````rust
//! The local model inventory and its one cancellable operation. Drawing only reads cached state.

use std::sync::{
    Arc,
    atomic::{AtomicBool, Ordering},
};

use crate::{
    models::{MODELS, Model, Part, Snapshot, State, VAD},
    voice::piper::{Piper, VOICES, Voice},
};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Item {
    Speech(&'static Model),
    Voice(&'static Voice),
    Runtime,
}

impl Item {
    pub fn name(self) -> &'static str {
        match self {
            Self::Speech(model) => model.name,
            Self::Voice(voice) => voice.name,
            Self::Runtime => "Piper runtime",
        }
    }

    fn parts(self, piper: &Piper) -> Vec<Part> {
        match self {
            Self::Speech(model) => vec![model.part()],
            Self::Voice(voice) => piper.parts(voice).into(),
            Self::Runtime => vec![piper.runtime()],
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Action {
    Verify,
    Repair,
    Download,
    Remove,
}

#[derive(Clone, Debug)]
pub struct Entry {
    pub item: Item,
    pub state: State,
    pub bytes: u64,
    stamps: Vec<Snapshot>,
}

impl Entry {
    pub(crate) fn inspect(item: Item, parts: &[Part]) -> Self {
        let (states, stamps): (Vec<_>, Vec<_>) = parts.iter().map(Part::inspect).unzip();
        let state = if states.contains(&State::Corrupted) {
            State::Corrupted
        } else if states.iter().all(|s| *s == State::Installed) {
            State::Installed
        } else if states.iter().all(|s| *s == State::NotInstalled) {
            State::NotInstalled
        } else {
            State::Partial
        };
        Self { item, state, bytes: parts.iter().map(|p| p.bytes).sum(), stamps }
    }

    pub fn linked(&self) -> bool {
        self.stamps.iter().any(|stamp| stamp.linked)
    }

    pub fn allows(&self, action: Action) -> bool {
        if self.linked() && action != Action::Verify {
            return false;
        }
        match action {
            Action::Verify => matches!(self.state, State::Installed | State::Verified),
            Action::Repair => matches!(self.state, State::Partial | State::Corrupted),
            Action::Download => matches!(self.state, State::NotInstalled | State::Partial),
            Action::Remove => self.state != State::NotInstalled,
        }
    }
}

#[derive(Debug)]
pub struct Work {
    pub id: u64,
    pub item: Item,
    pub action: Action,
    go_on: Arc<AtomicBool>,
    pub ended: Option<Result<Entry, String>>,
}

impl Drop for Work {
    fn drop(&mut self) {
        self.go_on.store(false, Ordering::Relaxed);
    }
}

#[derive(Default)]
pub struct Management {
    pub open: bool,
    pub entries: Vec<Entry>,
    pub work: Option<Work>,
    serial: u64,
}

impl Management {
    pub fn refresh(&mut self, piper: &Piper) {
        let items = MODELS
            .iter()
            .chain([&VAD])
            .map(Item::Speech)
            .chain([Item::Runtime])
            .chain(VOICES.iter().map(Item::Voice))
            .map(|item| (item, item.parts(piper)));
        self.refresh_items(items);
    }

    fn refresh_items(&mut self, items: impl IntoIterator<Item = (Item, Vec<Part>)>) {
        self.entries = items
            .into_iter()
            .map(|(item, parts)| {
                let mut entry = Entry::inspect(item, &parts);
                if entry.state == State::Installed
                    && let Some(previous) = self.entries.iter().find(|old| old.item == item && old.stamps == entry.stamps)
                {
                    entry.state = previous.state;
                }
                entry
            })
            .collect();
    }

    pub fn begin(
        &mut self,
        item: Item,
        action: Action,
        piper: &Piper,
    ) -> Option<impl FnOnce() -> Result<Entry, String> + Send + 'static + use<>> {
        if !self.open || self.work.is_some() {
            return None;
        }
        let entry = self.entries.iter().find(|e| e.item == item && e.allows(action))?.clone();
        let parts = item.parts(piper);
        let go_on = Arc::new(AtomicBool::new(true));
        self.serial += 1;
        self.work = Some(Work { id: self.serial, item, action, go_on: go_on.clone(), ended: None });
        Some(move || perform(&entry, action, &parts, &go_on))
    }
}

fn perform(expected: &Entry, action: Action, parts: &[Part], go_on: &AtomicBool) -> Result<Entry, String> {
    let item = expected.item;
    let before = Entry::inspect(item, parts);
    let repair_digest = action == Action::Repair && expected.state == State::Corrupted && !before.linked();
    if before.stamps != expected.stamps || !(before.allows(action) || repair_digest) {
        return Err("The files changed. Check the model list again.".into());
    }
    let mut verified = true;
    for part in parts {
        if !go_on.load(Ordering::Relaxed) {
            return Err("Stopped.".into());
        }
        match action {
            Action::Remove => part.remove(go_on).map_err(|e| e.to_string())?,
            Action::Verify => verified &= part.verify(go_on).map_err(|e| e.to_string())? == State::Verified,
            Action::Repair => part.repair(go_on, |_| {})?,
            Action::Download if part.inspect().0 == State::Installed => {
                verified &= part.verify(go_on).map_err(|e| e.to_string())? == State::Verified;
            }
            Action::Download => part.download(go_on, |_| {})?,
        }
    }
    let mut entry = Entry::inspect(item, parts);
    if action == Action::Verify && before.stamps != entry.stamps {
        return Err("The files changed during verification.".into());
    }
    if entry.state == State::Installed {
        entry.state = if verified { State::Verified } else { State::Corrupted };
    }
    Ok(entry)
}

#[cfg(test)]
mod tests {
    use std::fs;

    use super::*;
    use crate::{
        env::tests::Folder,
        models::tests::{Server, speech_model},
    };

    #[test]
    fn linked_speech_models_allow_only_read_only_verification_even_after_a_bad_digest() {
        let folder = Folder::create();
        let model = speech_model(&folder);
        let item = Item::Speech(model);
        let parts = [model.part()];
        let target = folder.0.join("external");
        fs::write(&target, b"good").unwrap();
        fs::hard_link(&target, folder.0.join("shared")).unwrap();
        std::os::unix::fs::symlink(&target, model.path()).unwrap();
        let go_on = AtomicBool::new(true);
        let check = |entry: &Entry| {
            assert!(entry.linked());
            for action in [Action::Download, Action::Repair, Action::Remove] {
                assert!(!entry.allows(action));
                assert!(perform(entry, action, &parts, &go_on).is_err());
            }
        };
        let installed = Entry::inspect(item, &parts);
        check(&installed);
        assert!(installed.allows(Action::Verify));
        let verified = perform(&installed, Action::Verify, &parts, &go_on).unwrap();
        check(&verified);
        assert_eq!(verified.state, State::Verified);
        let replacement = folder.0.join("replacement");
        std::os::unix::fs::symlink(folder.0.join("shared"), &replacement).unwrap();
        fs::rename(replacement, model.path()).unwrap();
        assert!(perform(&verified, Action::Verify, &parts, &go_on).is_err());
        fs::write(&target, b"oops").unwrap();
        let corrupt = perform(&Entry::inspect(item, &parts), Action::Verify, &parts, &go_on).unwrap();
        check(&corrupt);
        assert_eq!(corrupt.state, State::Corrupted);
        fs::write(&target, b"short").unwrap();
        let wrong_size = Entry::inspect(item, &parts);
        check(&wrong_size);
        assert_eq!(wrong_size.state, State::Corrupted);
        fs::remove_file(target).unwrap();
        check(&Entry::inspect(item, &parts));
    }

    #[test]
    fn refresh_drops_cached_verification_across_link_and_file_swaps() {
        let folder = Folder::create();
        let model = speech_model(&folder);
        let item = Item::Speech(model);
        let parts = vec![model.part()];
        let good = folder.0.join("good");
        let shared = folder.0.join("shared");
        let evil = folder.0.join("evil");
        fs::write(&good, b"good").unwrap();
        fs::hard_link(&good, &shared).unwrap();
        fs::write(&evil, b"evil").unwrap();

        let go_on = AtomicBool::new(true);
        let mut management = Management::default();
        let refresh = |management: &mut Management| -> Entry {
            management.refresh_items([(item, parts.clone())]);
            management.entries[0].clone()
        };
        let verify = |management: &mut Management| -> Entry {
            let current = refresh(management);
            let verified = perform(&current, Action::Verify, &parts, &go_on).unwrap();
            assert_eq!(verified.state, State::Verified);
            management.entries[0] = verified.clone();
            // Without any file or link swap, refresh preserves the cached verification.
            let kept = refresh(management);
            assert_eq!(kept.state, State::Verified);
            kept
        };

        // 1. Atomic swap of symlink to another file of the same size invalidates Verified.
        std::os::unix::fs::symlink(&good, model.path()).unwrap();
        assert!(verify(&mut management).linked());
        let tmp = folder.0.join("tmp-link");
        std::os::unix::fs::symlink(&evil, &tmp).unwrap();
        fs::rename(&tmp, model.path()).unwrap();
        let swapped = refresh(&mut management);
        assert_eq!(swapped.state, State::Installed);
        assert!(swapped.linked());

        // 2. Unlink + recreate symlink to another file of the same size invalidates Verified.
        fs::remove_file(model.path()).unwrap();
        std::os::unix::fs::symlink(&good, model.path()).unwrap();
        verify(&mut management);
        fs::remove_file(model.path()).unwrap();
        std::os::unix::fs::symlink(&evil, model.path()).unwrap();
        let swapped = refresh(&mut management);
        assert_eq!(swapped.state, State::Installed);
        assert!(swapped.linked());

        // 3. Swapping symlink target path even to a hard link of the same inode invalidates Verified.
        fs::remove_file(model.path()).unwrap();
        std::os::unix::fs::symlink(&good, model.path()).unwrap();
        verify(&mut management);
        fs::remove_file(model.path()).unwrap();
        std::os::unix::fs::symlink(&shared, model.path()).unwrap();
        let swapped = refresh(&mut management);
        assert_eq!(swapped.state, State::Installed);
        assert!(swapped.linked());

        // 4. Repointing an intermediate symlink to a same-size file invalidates Verified.
        let mid = folder.0.join("mid");
        std::os::unix::fs::symlink(&good, &mid).unwrap();
        fs::remove_file(model.path()).unwrap();
        std::os::unix::fs::symlink(&mid, model.path()).unwrap();
        verify(&mut management);
        std::os::unix::fs::symlink(&evil, &tmp).unwrap();
        fs::rename(&tmp, &mid).unwrap();
        let swapped = refresh(&mut management);
        assert_eq!(swapped.state, State::Installed);
        assert!(swapped.linked());

        // 5. Replacing a symlink with a direct hard link to the same inode invalidates Verified.
        fs::remove_file(model.path()).unwrap();
        std::os::unix::fs::symlink(&good, model.path()).unwrap();
        verify(&mut management);
        fs::remove_file(model.path()).unwrap();
        fs::hard_link(&good, model.path()).unwrap();
        let hard = refresh(&mut management);
        assert_eq!(hard.state, State::Installed);
        assert!(hard.linked());
        assert!(hard.allows(Action::Verify) && !hard.allows(Action::Repair) && !hard.allows(Action::Remove));

        // 6. Verifying a direct hard link, then unlinking the other names turns it into an unverified regular file.
        assert!(verify(&mut management).linked());
        fs::remove_file(&good).unwrap();
        fs::remove_file(&shared).unwrap();
        let owned = refresh(&mut management);
        assert_eq!(owned.state, State::Installed);
        assert!(!owned.linked());

        // 7. Verifying a regular file, then hard-linking it marks it linked and invalidates Verified.
        assert!(!verify(&mut management).linked());
        fs::hard_link(model.path(), &good).unwrap();
        let relinked = refresh(&mut management);
        assert_eq!(relinked.state, State::Installed);
        assert!(relinked.linked());

        // 8. Replacing a verified symlink by moving the exact same target file into place invalidates Verified.
        fs::remove_file(model.path()).unwrap();
        std::os::unix::fs::symlink(&good, model.path()).unwrap();
        assert!(verify(&mut management).linked());
        fs::rename(&good, model.path()).unwrap();
        let moved = refresh(&mut management);
        assert_eq!(moved.state, State::Installed);
        assert!(!moved.linked());

        // 9. Moving a verified regular file out and replacing it with a symlink to the same inode invalidates Verified.
        assert!(!verify(&mut management).linked());
        fs::rename(model.path(), &good).unwrap();
        std::os::unix::fs::symlink(&good, model.path()).unwrap();
        let back_to_link = refresh(&mut management);
        assert_eq!(back_to_link.state, State::Installed);
        assert!(back_to_link.linked());
    }

    #[test]
    fn both_files_of_a_voice_must_pass_and_a_bad_digest_can_be_repaired() {
        let folder = Folder::create();
        let piper = Piper::below(&folder.0, None);
        let voice = &VOICES[0];
        let item = Item::Voice(voice);
        let server = Server::start(vec![("config", b"{}".to_vec()), ("model", b"good".to_vec())]);
        let [config, model] = piper.parts(voice);
        let parts = [server.serve(config, "config", b"{}"), server.serve(model, "model", b"good")];
        let go_on = AtomicBool::new(true);
        let run = |entry: &Entry, action| perform(entry, action, &parts, &go_on).unwrap();
        let empty = Entry::inspect(item, &parts);
        assert_eq!(empty.state, State::NotInstalled);
        let downloaded = run(&empty, Action::Download);
        assert_eq!(downloaded.state, State::Verified);
        server.asked();
        assert_eq!(run(&downloaded, Action::Verify).state, State::Verified);
        fs::write(&parts[1].path, "goof").unwrap();
        let corrupt = run(&Entry::inspect(item, &parts), Action::Verify);
        assert_eq!(corrupt.state, State::Corrupted);
        assert!(server.asked().is_empty());
        fs::write(parts[1].path.with_extension("part"), "bad").unwrap();
        let repaired = run(&corrupt, Action::Repair);
        assert_eq!(repaired.state, State::Verified);
        assert_eq!(server.asked(), [("config".into(), 0), ("model".into(), 0)]);
        assert_eq!(run(&repaired, Action::Verify).state, State::Verified);
        fs::remove_file(&parts[0].path).unwrap();
        let partial = Entry::inspect(item, &parts);
        assert_eq!(partial.state, State::Partial);
        assert_eq!(run(&partial, Action::Remove).state, State::NotInstalled);
    }
}
````
### 2.11 Verbatim: `voice/speak.rs`
````rust
//! Reads results aloud, locally: with a natural voice from Piper, or through the speech output of the system
//! (`spd-say`) if that is what you chose or Piper cannot.
//!
//! Every process here belongs to one text, or is preloaded for one active run to speak its result once, and ends with it.

use std::{
    env, io,
    os::{fd::OwnedFd, unix::fs::PermissionsExt},
    path::{Path, PathBuf},
    pin::pin,
    process::Stdio,
    sync::{Arc, Mutex, PoisonError},
    thread,
    time::{Duration, Instant},
};

use rustix::process::{Pid, PidfdFlags, Signal, pidfd_open, pidfd_send_signal};
use tokio::{
    io::{AsyncReadExt, AsyncWriteExt},
    join,
    process::{Child, Command},
    select,
    sync::{
        mpsc::{Receiver, Sender, channel},
        watch,
    },
    time::timeout,
};

use super::piper::{Piper, Voice};
use crate::settings::{Engine, Language, Settings};

/// Nobody likes to listen to longer texts to the end.
const LONGEST: usize = 400;
/// As much sound as fits into a pipe. At 16 kHz that is two seconds.
const CHUNK: usize = 1 << 16;
/// So many chunks wait for the player. After that, Piper waits too.
const WAITING: usize = 4;
/// About six minutes of sound. Even [`LONGEST`] digits are over before that, so whoever writes more is broken.
const MOST: usize = 1 << 24;
/// This much is kept of what Piper says about itself. The reason for a failure is at the end.
const LOG: usize = 1 << 13;
/// A player that takes none of it for this long has no sound output.
const STUCK: Duration = Duration::from_secs(10);
/// How long a `spd-say --cancel` may take, and a killed process to end.
const SOON: Duration = Duration::from_secs(2);

/// An executable from the PATH
pub fn program(name: &str) -> Option<PathBuf> {
    let is_program = |path: &PathBuf| path.metadata().is_ok_and(|meta| meta.is_file() && meta.permissions().mode() & 0o111 != 0);
    env::split_paths(&env::var_os("PATH")?).map(|folder| folder.join(name)).find(is_program)
}

/// Without sound output, `spd-say` waits forever, and for that long hands-free only listened for "stop".
fn limit(text: &str) -> Duration {
    Duration::from_millis(5000 + 100 * text.chars().count() as u64)
}

/// How one text is read
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Plan {
    pub language: Language,
    /// Without one, the system speaks.
    pub voice: Option<&'static Voice>,
}

/// The programs that can speak on this computer
#[derive(Clone, Debug)]
pub struct Speaker {
    pub piper: Piper,
    /// `spd-say`
    system: Option<PathBuf>,
    /// In the order in which they are tried
    players: Vec<PathBuf>,
    cancels: Cancels,
}

impl Speaker {
    /// Everything on this computer. This may take seconds, see [`super::piper::in_path`].
    pub fn find() -> Self {
        let mut new = Self::known();
        if !cfg!(test) && !new.piper.has_own() {
            new.piper.find_own();
        }
        new
    }

    /// Everything that can be found without starting a program. Tests find nothing: they must neither make a sound nor see
    /// the voices of whoever runs them.
    pub fn known() -> Self {
        #[cfg(test)]
        return Self::with(Piper::below(Path::new("/dev/null/stoop"), None), None, Vec::new());
        #[cfg(not(test))]
        {
            let player = env::var_os("STOOP_AUDIO_PLAYER").filter(|path| !path.is_empty()).map(PathBuf::from);
            let players = player.map_or_else(|| ["pw-play", "paplay", "aplay"].into_iter().filter_map(program).collect(), |one| vec![one]);
            Self { piper: Piper::known(), system: program("spd-say"), players, cancels: Cancels::default() }
        }
    }

    #[cfg(test)]
    pub fn with(piper: Piper, system: Option<PathBuf>, players: Vec<PathBuf>) -> Self {
        Self { piper, system, players, cancels: Cancels::default() }
    }

    pub fn has_system(&self) -> bool {
        self.system.is_some()
    }

    /// Whether this voice can be heard.
    pub fn is_ready(&self, voice: &Voice) -> bool {
        !self.players.is_empty() && self.piper.is_ready(voice)
    }

    /// Whether anything here can read a result.
    pub fn can_speak(&self, settings: &Settings) -> bool {
        self.has_system() || [Language::De, Language::En].iter().any(|language| self.is_ready(settings.voice(*language)))
    }

    /// Picks language and voice. The system takes over for a voice that is not there, and the other way round.
    pub fn plan(&self, settings: &Settings, text: &str) -> Plan {
        let language = settings.spoken(text);
        let is_wanted = settings.speech_engine == Engine::Piper || !self.has_system();
        Plan { language, voice: Some(settings.voice(language)).filter(|voice| is_wanted && self.is_ready(voice)) }
    }

    /// Starts Piper ahead of time with the expected voice of a running task, so that it loads the model in the meantime.
    pub fn warm(&self, settings: &Settings, task: &str) -> Option<WarmPiper> {
        let voice = settings.voice(settings.spoken(task));
        let is_wanted = settings.speak_results && settings.speech_engine == Engine::Piper;
        if !is_wanted || !self.is_ready(voice) || tokio::runtime::Handle::try_current().is_err() {
            return None;
        }
        let (mut command, rate) = self.piper.command(voice)?;
        let program = PathBuf::from(command.as_std().get_program());
        command.stdin(Stdio::piped()).stdout(Stdio::piped()).stderr(Stdio::piped()).kill_on_drop(true);
        Some(WarmPiper { voice_id: voice.id, program, rate, child: Some(command.spawn().ok()?) })
    }

    /// Returns when the text has been spoken or cancelled with [`Speech::hush`], and then says what went wrong. After a
    /// problem with Piper, the system has read the text instead.
    pub async fn say(self, speech: Speech, text: String, plan: Plan) -> Option<String> {
        self.say_with_warm(speech, text, plan, None).await
    }

    /// Like [`Speaker::say`], reusing a preloaded Piper process when it still matches `plan.voice` and is alive.
    pub fn say_with_warm(
        self,
        speech: Speech,
        text: String,
        plan: Plan,
        warm: Option<WarmPiper>,
    ) -> impl Future<Output = Option<String>> + Send + 'static {
        // Piper would make a separate text out of every line.
        let text: String = text.split_whitespace().collect::<Vec<_>>().join(" ").chars().take(LONGEST).collect();
        // Right here and not at the first poll: from now on it belongs to this text, or it ends.
        let fits = |warm: &WarmPiper| plan.voice.is_some_and(|voice| warm.matches(voice, self.piper.program().as_deref()));
        let warm = warm.filter(|warm| !text.is_empty() && fits(warm)).and_then(|warm| speech.adopt(warm));
        async move {
            if text.is_empty() || speech.is_over() {
                return None;
            }
            let problem = match plan.voice {
                Some(voice) => match self.say_with_piper(&speech, &text, voice, warm).await {
                    Ok(()) => return None,
                    Err(why) => Some(why),
                },
                None => None,
            };
            if speech.is_over() {
                return None;
            }
            let system = self.say_with_system(&speech, &text, plan.language).await;
            // Whoever wanted silence does not want to hear why there is some.
            if speech.is_over() {
                return None;
            }
            let problem = match (problem, system) {
                (Some(why), Ok(())) => Some(format!("The system voice took over. {why}.")),
                (Some(why), Err(_)) | (None, Err(why)) => Some(format!("{why}.")),
                (None, Ok(())) => None,
            };
            problem.inspect(|problem| eprintln!("Speech output: {problem}"))
        }
    }

    async fn say_with_system(&self, speech: &Speech, text: &str, language: Language) -> Result<(), String> {
        let program = self.system.as_ref().ok_or("There is no speech output, spd-say is missing")?;
        // Otherwise the end of the previous text would also be the end of this one.
        self.cancels.arrived().await;
        let mut command = Command::new(program);
        command.args(["--wait", "--language", language.code().unwrap_or("en"), "--", text]).stdin(Stdio::null());
        let mut child = speech.start(&mut command, Some((program, &self.cancels))).map_err(|e| format!("spd-say does not start: {e}"))?;
        match timeout(limit(text), child.wait()).await {
            Ok(Ok(status)) if status.success() => Ok(()),
            Ok(Ok(status)) => Err(format!("spd-say failed with {status}")),
            Ok(Err(e)) => Err(format!("spd-say: {e}")),
            Err(_) => {
                speech.state().silence();
                let _ = timeout(SOON, child.wait()).await;
                Err("The speech output of the system does not answer".into())
            }
        }
    }

    /// The first words are heard while Piper still computes the rest.
    async fn say_with_piper(&self, speech: &Speech, text: &str, voice: &Voice, warm: Option<WarmPiper>) -> Result<(), String> {
        let (piper, rate) = match warm.and_then(WarmPiper::into_alive) {
            Some(ready) => ready,
            None => {
                let (mut command, rate) = self.piper.command(voice).ok_or("Piper is not installed")?;
                command.stdin(Stdio::piped()).stdout(Stdio::piped()).stderr(Stdio::piped());
                let piper = speech.start(&mut command, None).map_err(|e| format!("Piper does not start: {e}"))?;
                (piper, rate)
            }
        };
        let (sender, sound) = channel(WAITING);
        let (mut computed, mut played) = (pin!(compute(piper, text, sender, limit(text))), pin!(self.play(speech, rate, sound)));
        // Without Piper, there is no reason to play the rest: the system reads the whole text. Without a player, Piper may
        // still say what was wrong. Whoever is not done yet ends with this function.
        select! {
            result = &mut computed => {
                result?;
                played.await
            }
            result = &mut played => computed.await.and(result),
        }
    }

    /// If a player fails, for example because PipeWire does not run, the next one starts from the beginning.
    async fn play(&self, speech: &Speech, rate: u32, mut sound: Receiver<Vec<u8>>) -> Result<(), String> {
        let mut heard = sound.recv().await.ok_or("Piper made no sound")?;
        for player in &self.players {
            let Ok(mut child) = speech.start(player_command(player, rate).stdin(Stdio::piped()), None) else { continue };
            let Some(mut stdin) = child.stdin.take() else { continue };
            let mut sent = 0;
            loop {
                if sent == heard.len() {
                    let Some(more) = sound.recv().await else { break };
                    heard.extend(more);
                }
                let next = heard.len().min(sent + CHUNK);
                match timeout(STUCK, stdin.write_all(&heard[sent..next])).await {
                    Ok(Ok(())) => sent = next,
                    // It has ended, and its status says why.
                    Ok(Err(_)) => break,
                    Err(_) => return Err("There is no sound output".into()),
                }
            }
            drop(stdin);
            match timeout(STUCK, child.wait()).await {
                Ok(Ok(status)) if status.success() => return Ok(()),
                Ok(_) => {}
                Err(_) => return Err("There is no sound output".into()),
            }
        }
        Err("No program could play the sound".into())
    }
}

/// Passes on what Piper makes of the text, until it has ended. The time in which it has to wait for the player does not
/// count.
async fn compute(mut piper: Child, text: &str, sound: Sender<Vec<u8>>, mut patience: Duration) -> Result<(), String> {
    const SLOW: &str = "Piper takes too long";
    const ENDLESS: &str = "Piper does not come to an end";
    let (Some(mut stdin), Some(mut stdout), Some(mut stderr)) = (piper.stdin.take(), piper.stdout.take(), piper.stderr.take()) else {
        return Err("Piper does not start".into());
    };
    let give = async move {
        // If it does not read, its status says why.
        let _ = stdin.write_all(format!("{text}\n").as_bytes()).await;
    };
    let listen = async move {
        let (mut log, mut chunk, mut all) = (Vec::new(), vec![0; LOG], 0);
        while let Ok(count @ 1..) = stderr.read(&mut chunk).await {
            all += count;
            if all > MOST {
                return Err(ENDLESS);
            }
            log.extend_from_slice(&chunk[..count]);
            log.drain(..log.len().saturating_sub(LOG));
        }
        Ok(log)
    };
    let mut talk = pin!(async { join!(give, listen).1 });
    let (mut said, mut chunk, mut all) = (None, vec![0; CHUNK], 0);
    loop {
        let start = Instant::now();
        let count = select! {
            count = timeout(patience, stdout.read(&mut chunk)) => count.map_err(|_| SLOW)?.unwrap_or(0),
            log = &mut talk, if said.is_none() => {
                said = Some(log?);
                patience = patience.saturating_sub(start.elapsed());
                continue;
            }
        };
        patience = patience.saturating_sub(start.elapsed());
        all += count;
        if count == 0 {
            break;
        }
        if all > MOST {
            return Err(ENDLESS.into());
        }
        // Even if nobody plays it anymore, Piper gets to its end and can say what was wrong.
        let _ = sound.send(chunk[..count].to_vec()).await;
    }
    drop(sound);
    let end = async {
        let log = if let Some(log) = said { log } else { talk.await? };
        Ok::<_, String>((log, piper.wait().await.map_err(|e| format!("Piper failed: {e}"))?))
    };
    let (log, status) = timeout(patience, end).await.map_err(|_| SLOW)??;
    if status.success() {
        return Ok(());
    }
    let log = String::from_utf8_lossy(&log);
    let why = log.lines().rfind(|line| !line.trim().is_empty()).map_or(status.to_string(), |line| line.trim().into());
    Err(format!("Piper failed: {why}"))
}

/// Plays raw sound from stdin. An unknown player gets what `pw-play` gets.
fn player_command(player: &Path, rate: u32) -> Command {
    let mut command = Command::new(player);
    let rate = rate.to_string();
    match player.file_name().and_then(|name| name.to_str()) {
        Some("paplay") => command.args(["--raw", "--format=s16le", "--channels=1"]).arg(format!("--rate={rate}")),
        Some("aplay") => command.args(["-q", "-t", "raw", "-f", "S16_LE", "-c", "1", "-r", &rate, "-"]),
        _ => command.args(["--raw", "--format", "s16", "--channels", "1", "--rate", &rate, "-"]),
    };
    command.stdout(Stdio::null()).stderr(Stdio::null());
    command
}

/// How many `spd-say --cancel` are on their way. Each of them ends whatever the system is saying when it arrives, so
/// nothing new begins until then.
#[derive(Clone, Debug, Default)]
struct Cancels(Arc<watch::Sender<usize>>);

/// One of them, until its process is gone
struct OnItsWay(Cancels);

impl Drop for OnItsWay {
    fn drop(&mut self) {
        self.0.0.send_modify(|count| *count -= 1);
    }
}

impl Cancels {
    /// Does not wait. A thread sees to it that the process ends and leaves no zombie behind.
    fn send(&self, program: &Path) {
        let Ok(mut child) = std::process::Command::new(program).arg("--cancel").stdin(Stdio::null()).spawn() else { return };
        self.0.send_modify(|count| *count += 1);
        let on_its_way = OnItsWay(self.clone());
        let watch = move || {
            let _on_its_way = on_its_way;
            let start = Instant::now();
            while start.elapsed() < SOON && matches!(child.try_wait(), Ok(None)) {
                thread::sleep(Duration::from_millis(5));
            }
            let _ = child.kill();
            let _ = child.wait();
        };
        let _ = thread::Builder::new().spawn(watch);
    }

    /// Takes a little more than [`SOON`] at most.
    async fn arrived(&self) {
        let _ = self.0.subscribe().wait_for(|count| *count == 0).await;
    }
}

/// A Piper process preloaded for one active task. Dropping it kills and reaps it without blocking.
#[derive(Debug)]
pub struct WarmPiper {
    voice_id: &'static str,
    program: PathBuf,
    rate: u32,
    child: Option<Child>,
}

impl WarmPiper {
    #[cfg(test)]
    pub fn voice_id(&self) -> &'static str {
        self.voice_id
    }

    #[cfg(test)]
    pub fn program(&self) -> &Path {
        &self.program
    }

    #[cfg(test)]
    pub fn id(&self) -> Option<u32> {
        self.child.as_ref().and_then(Child::id)
    }

    /// Returns whether the preloaded process is still running, reaping it if it already exited.
    pub fn is_alive(&mut self) -> bool {
        matches!(self.child.as_mut().map(Child::try_wait), Some(Ok(None)))
    }

    fn matches(&self, voice: &Voice, program: Option<&Path>) -> bool {
        self.voice_id == voice.id && program == Some(self.program.as_path())
    }

    /// The process and its sample rate, unless it has ended in the meantime.
    fn into_alive(mut self) -> Option<(Child, u32)> {
        if self.is_alive() { Some((self.child.take()?, self.rate)) } else { None }
    }
}

impl Drop for WarmPiper {
    fn drop(&mut self) {
        if !self.is_alive() {
            return;
        }
        let Some(mut child) = self.child.take() else { return };
        let _ = child.start_kill();
        // Not a task: the runtime may end before the process does. A killed one always ends, so there is no limit.
        let _ = thread::Builder::new().spawn(move || {
            while matches!(child.try_wait(), Ok(None)) {
                thread::sleep(Duration::from_millis(5));
            }
        });
    }
}

/// The handle to silence one text, from any thread and without waiting.
#[derive(Clone, Debug, Default)]
pub struct Speech(Arc<Mutex<State>>);

#[derive(Debug, Default)]
struct State {
    is_over: bool,
    /// A process ID could already belong to someone else, these cannot.
    processes: Vec<OwnedFd>,
    /// `spd-say` only passes the text on, so ending it is not enough.
    system: Option<(PathBuf, Cancels)>,
}

impl State {
    /// From now on, silence also ends this process.
    fn track(&mut self, child: &Child) -> io::Result<()> {
        if let Some(pid) = child.id().and_then(|id| Pid::from_raw(id.cast_signed())) {
            self.processes.push(pidfd_open(pid, PidfdFlags::empty())?);
        }
        Ok(())
    }

    fn silence(&mut self) {
        for process in self.processes.drain(..) {
            // One that has already ended does not mind.
            let _ = pidfd_send_signal(process, Signal::KILL);
        }
        if let Some((program, cancels)) = self.system.take() {
            cancels.send(&program);
        }
    }
}

impl Speech {
    fn state(&self) -> std::sync::MutexGuard<'_, State> {
        self.0.lock().unwrap_or_else(PoisonError::into_inner)
    }

    /// Nothing starts anymore after [`Speech::hush`], and nothing slips through in between.
    fn start(&self, command: &mut Command, system: Option<(&PathBuf, &Cancels)>) -> io::Result<Child> {
        let mut state = self.state();
        if state.is_over {
            return Err(io::ErrorKind::Interrupted.into());
        }
        let child = command.kill_on_drop(true).spawn()?;
        state.track(&child)?;
        state.system = system.map(|(program, cancels)| (program.clone(), cancels.clone()));
        Ok(child)
    }

    /// From here on, [`Speech::hush`] also ends this preloaded Piper. After a hush, it ends right away.
    fn adopt(&self, warm: WarmPiper) -> Option<WarmPiper> {
        let mut state = self.state();
        if state.is_over {
            return None;
        }
        state.track(warm.child.as_ref()?).ok()?;
        Some(warm)
    }

    fn is_over(&self) -> bool {
        self.state().is_over
    }

    /// Silence at once, and for good.
    pub fn hush(&self) {
        let mut state = self.state();
        state.is_over = true;
        state.silence();
    }
}

#[cfg(test)]
pub mod tests {
    use std::{fs, io::Write, time::Instant};

    use super::*;
    use crate::{env::tests::Folder, voice::piper::VOICES};

    /// A program that is a shell script. Another process writes it: as long as a file is open for writing somewhere, it
    /// does not start, and other tests start programs at the same time, which inherit open files for a moment.
    pub fn mock(folder: &Path, name: &str, script: &str) -> PathBuf {
        let path = folder.join(name);
        let mut shell = std::process::Command::new("sh");
        let mut shell = shell.args(["-c", "cat > \"$0\" && chmod 755 \"$0\""]).arg(&path).stdin(Stdio::piped()).spawn().unwrap();
        write!(shell.stdin.take().unwrap(), "#!/bin/sh\n{script}\n").unwrap();
        assert!(shell.wait().unwrap().success());
        path
    }

    /// Says what it was asked to do and makes this sound.
    pub const PIPER: &str = "printf '%s\\n' \"$*\" > \"$0.args\"; cat > \"$0.text\"; printf 'some sound'";
    pub const PLAYER: &str = "printf '%s\\n' \"$*\" > \"$0.args\"; cat > \"$0.sound\"";
    pub const SYSTEM: &str = "printf '%s\\n' \"$*\" >> \"$0.args\"";
    /// Begins and does not end by itself.
    pub const ENDLESS: &str = "printf 'some sound'; echo $$ > \"$0.new\"; mv \"$0.new\" \"$0.pid\"; exec sleep 60";

    /// A folder with programs that make no sound, and with all voices
    pub struct Stage {
        pub speaker: Speaker,
        pub folder: Folder,
    }

    impl Stage {
        pub fn new(piper: &str, player: &str) -> Self {
            let folder = Folder::create();
            let own = Some(mock(&folder.0, "own-piper", piper));
            let (system, player) = (mock(&folder.0, "spd-say", SYSTEM), mock(&folder.0, "pw-play", player));
            fs::create_dir(folder.0.join("models")).unwrap();
            for voice in &VOICES {
                fs::write(folder.0.join(format!("models/{}.onnx", voice.id)), "").unwrap();
                fs::write(folder.0.join(format!("models/{}.onnx.json", voice.id)), r#"{"audio":{"sample_rate":16000}}"#).unwrap();
            }
            Self { speaker: Speaker::with(Piper::below(&folder.0, own), Some(system), vec![player]), folder }
        }

        pub fn read(&self, name: &str) -> Option<String> {
            fs::read_to_string(self.folder.0.join(name)).ok()
        }

        pub async fn started(&self, name: &str) -> u32 {
            for _ in 0..1000 {
                if let Some(id) = self.read(&format!("{name}.pid")) {
                    return id.trim().parse().unwrap();
                }
                tokio::time::sleep(Duration::from_millis(5)).await;
            }
            panic!("{name} did not start");
        }

        async fn say(&self, text: &str, settings: &Settings) -> Option<String> {
            self.speaker.clone().say(Speech::default(), text.into(), self.speaker.plan(settings, text)).await
        }
    }

    /// Whether this process ends within a second. A dead one nobody asked about yet counts as ended.
    pub async fn ends(id: u32) -> bool {
        for _ in 0..200 {
            let state = fs::read_to_string(format!("/proc/{id}/stat")).ok();
            if state.is_none_or(|state| state.rsplit(')').next().unwrap().trim_start().starts_with(['Z', 'X'])) {
                return true;
            }
            tokio::time::sleep(Duration::from_millis(5)).await;
        }
        false
    }

    #[tokio::test]
    async fn piper_speaks_through_the_player() {
        let stage = Stage::new(PIPER, PLAYER);
        assert_eq!(stage.say("Der Rechner\n ist  offen.", &Settings::default()).await, None);
        let models = stage.folder.0.join("models");
        let model = models.join(VOICES[0].id).display().to_string();
        assert_eq!(stage.read("own-piper.args").unwrap(), format!("--model {model}.onnx --config {model}.onnx.json --output_raw\n"));
        // One line is one text for Piper.
        assert_eq!(stage.read("own-piper.text").unwrap(), "Der Rechner ist offen.\n");
        assert_eq!(stage.read("pw-play.sound").unwrap(), "some sound");
        assert_eq!(stage.read("pw-play.args").unwrap(), "--raw --format s16 --channels 1 --rate 16000 -\n");
        assert_eq!(stage.read("spd-say.args"), None);
        // Another language is another voice, and nobody listens to more than this.
        stage.say(&"word ".repeat(200), &Settings::default()).await;
        assert!(stage.read("own-piper.args").unwrap().contains("en_US-amy-medium.onnx "));
        assert_eq!(stage.read("own-piper.text").unwrap().trim_end().chars().count(), LONGEST - 1);
        // Without words there is nothing to start.
        fs::remove_file(stage.folder.0.join("own-piper.args")).unwrap();
        assert_eq!(stage.say(" \n ", &Settings::default()).await, None);
        assert_eq!((stage.read("own-piper.args"), stage.read("spd-say.args")), (None, None));
    }

    #[tokio::test]
    async fn silence_comes_at_once_and_stays() {
        // Whoever computes and whoever plays, both in the middle of it
        let stage = Stage::new(ENDLESS, ENDLESS);
        let speech = Speech::default();
        let plan = stage.speaker.plan(&Settings::default(), "Hello");
        let said = tokio::spawn(stage.speaker.clone().say(speech.clone(), "Hello".into(), plan));
        let processes = [stage.started("own-piper").await, stage.started("pw-play").await];
        let start = Instant::now();
        speech.hush();
        for process in processes {
            assert!(ends(process).await);
        }
        assert_eq!(said.await.unwrap(), None);
        assert!(start.elapsed() < Duration::from_secs(1), "{:?}", start.elapsed());
        // The system neither takes over nor hears about a text it never got.
        assert_eq!(stage.read("spd-say.args"), None);
        // Even what was just about to start does not anymore.
        let late = stage.speaker.clone().say(speech, "Hello".into(), plan);
        let _ = fs::remove_file(stage.folder.0.join("own-piper.pid"));
        assert_eq!((late.await, stage.read("own-piper.pid"), stage.read("spd-say.args")), (None, None, None));
    }

    #[tokio::test]
    async fn an_abandoned_text_leaves_no_process() {
        let stage = Stage::new(ENDLESS, ENDLESS);
        let plan = stage.speaker.plan(&Settings::default(), "Hello");
        let said = tokio::spawn(stage.speaker.clone().say(Speech::default(), "Hello".into(), plan));
        let processes = [stage.started("own-piper").await, stage.started("pw-play").await];
        said.abort();
        for process in processes {
            assert!(ends(process).await);
        }
    }

    #[tokio::test]
    async fn silence_also_reaches_the_speech_output_of_the_system() {
        let mut stage = Stage::new(PIPER, PLAYER);
        stage.speaker.system = Some(mock(&stage.folder.0, "spd-say", &format!("{SYSTEM}; [ \"$1\" = --cancel ] || {{ {ENDLESS}; }}")));
        let (speech, settings) = (Speech::default(), Settings { speech_engine: Engine::System, ..Settings::default() });
        let plan = stage.speaker.plan(&settings, "Das ist fertig");
        let said = tokio::spawn(stage.speaker.clone().say(speech.clone(), "Das ist fertig".into(), plan));
        let process = stage.started("spd-say").await;
        speech.hush();
        assert!(ends(process).await && said.await.unwrap().is_none());
        for _ in 0..200 {
            if stage.read("spd-say.args").unwrap().contains("--cancel") {
                break;
            }
            tokio::time::sleep(Duration::from_millis(5)).await;
        }
        assert_eq!(stage.read("spd-say.args").unwrap(), "--wait --language de -- Das ist fertig\n--cancel\n");
        assert_eq!(stage.read("own-piper.args"), None);
    }

    #[tokio::test]
    async fn the_system_takes_over_when_piper_cannot() {
        let text = "Der Rechner ist offen.";
        let spoken = Some(format!("--wait --language de -- {text}\n"));
        for (script, reason) in [
            ("cat > /dev/null; echo loading >&2; echo '  what():  no such voice' >&2; exit 134", Some("what():  no such voice")),
            ("exit 3", Some("exit status: 3")),
            ("cat > /dev/null", Some("no sound")),
            // It breaks in the middle.
            ("cat > /dev/null; printf 'some'; exit 1", Some("exit status: 1")),
        ] {
            let stage = Stage::new(script, PLAYER);
            let problem = stage.say(text, &Settings::default()).await;
            assert!(problem.as_ref().zip(reason).is_some_and(|(problem, reason)| problem.contains(reason)), "{problem:?}");
            assert_eq!(stage.read("spd-say.args"), spoken, "{script}");
        }
        // A voice that was never downloaded is no problem worth a word.
        let stage = Stage::new(PIPER, PLAYER);
        fs::remove_file(stage.folder.0.join("models/de_DE-kerstin-low.onnx")).unwrap();
        assert_eq!(stage.say(text, &Settings::default()).await, None);
        assert_eq!((stage.read("spd-say.args"), stage.read("own-piper.args")), (spoken.clone(), None));
        // Neither is a missing program.
        let mut stage = Stage::new(PIPER, PLAYER);
        stage.speaker.piper = Piper::below(&stage.folder.0, None);
        assert_eq!(stage.say(text, &Settings::default()).await, None);
        assert_eq!(stage.read("spd-say.args"), spoken);
        // Nobody is left to speak.
        let mut stage = Stage::new("exit 1", PLAYER);
        stage.speaker.system = None;
        assert!(stage.say(text, &Settings::default()).await.unwrap().starts_with("Piper failed"));
    }

    #[tokio::test]
    async fn a_piper_without_an_end_is_stopped_and_the_system_speaks() {
        for script in ["cat > /dev/null; exec cat /dev/zero", "cat > /dev/null; exec cat /dev/zero >&2"] {
            let stage = Stage::new(&format!("echo $$ > \"$0.pid\"; {script}"), PLAYER);
            let start = Instant::now();
            let problem = stage.say("Hello", &Settings::default()).await.unwrap();
            assert!(problem.contains("The system voice took over") && problem.contains("does not come to an end"), "{problem}");
            // Not only after the time for the whole text is up
            assert!(start.elapsed() < limit("Hello"), "{:?}", start.elapsed());
            assert_eq!(stage.read("spd-say.args").unwrap(), "--wait --language en -- Hello\n");
            assert!(is_gone(stage.started("own-piper").await).await);
            assert!(fs::metadata(stage.folder.0.join("pw-play.sound")).map_or(0, |meta| meta.len()) <= MOST as u64);
        }
        // Much, but not too much: the reason is at the end, and nobody keeps the rest.
        let stage = Stage::new("cat > /dev/null; head -c 3000000 /dev/zero >&2; printf '\\nno such voice\\n' >&2; exit 1", PLAYER);
        assert_eq!(stage.say("Hello", &Settings::default()).await.unwrap(), "The system voice took over. Piper failed: no such voice.");
    }

    #[tokio::test]
    async fn piper_waits_for_the_player() {
        // The player takes nothing, so what Piper makes has nowhere to go.
        let script = "cat > /dev/null; head -c 100000 /dev/zero; echo > \"$0.some\"; head -c 3000000 /dev/zero; echo > \"$0.all\"";
        let stage = Stage::new(script, ENDLESS);
        let (speech, plan) = (Speech::default(), stage.speaker.plan(&Settings::default(), "Hello"));
        let said = tokio::spawn(stage.speaker.clone().say(speech.clone(), "Hello".into(), plan));
        stage.started("pw-play").await;
        tokio::time::sleep(Duration::from_millis(300)).await;
        assert!(stage.read("own-piper.some").is_some() && stage.read("own-piper.all").is_none());
        speech.hush();
        assert_eq!(said.await.unwrap(), None);
    }

    #[tokio::test]
    async fn only_piper_itself_can_take_too_long() {
        let start = |script: &str| {
            let mut command = Command::new("sh");
            let command = command.args(["-c", script]).stdin(Stdio::piped()).stdout(Stdio::piped()).stderr(Stdio::piped());
            (command.kill_on_drop(true).spawn().unwrap(), channel::<Vec<u8>>(1))
        };
        // The player needs longer than Piper may take.
        let (piper, (sender, mut sound)) = start("cat > /dev/null; head -c 1000000 /dev/zero");
        let play = async {
            tokio::time::sleep(Duration::from_millis(1500)).await;
            let mut heard = 0;
            while let Some(chunk) = sound.recv().await {
                heard += chunk.len();
            }
            heard
        };
        assert_eq!(join!(compute(piper, "Hello", sender, Duration::from_secs(1)), play), (Ok(()), 1_000_000));
        // Silent from the beginning, with half of the sound, and after its end
        for script in ["exec sleep 60", "printf some; exec sleep 60", "exec 1>&-; exec sleep 60", "exec 1>&- 2>&-; exec sleep 60"] {
            let (piper, (sender, _sound)) = start(script);
            let result = compute(piper, "Hello", sender, Duration::from_millis(200)).await;
            assert_eq!(result, Err("Piper takes too long".into()), "{script}");
        }
    }

    /// Whether nothing is left of this process, not even a zombie.
    pub async fn is_gone(id: u32) -> bool {
        for _ in 0..400 {
            if !Path::new(&format!("/proc/{id}")).exists() {
                return true;
            }
            tokio::time::sleep(Duration::from_millis(5)).await;
        }
        false
    }

    #[tokio::test]
    async fn an_old_cancel_never_ends_the_next_text() {
        // Like the real one, it takes a moment. Every text that is not silenced goes on for a while.
        let script = "if [ \"$1\" = --cancel ]; then sleep 0.2; echo cancel >> \"$0.log\"; exit; fi
            echo \"$5\" >> \"$0.log\"; echo $$ > \"$0.new\"; mv \"$0.new\" \"$0.pid\"; [ \"$5\" = last ] || exec sleep 60";
        let mut stage = Stage::new(PIPER, PLAYER);
        stage.speaker.system = Some(mock(&stage.folder.0, "spd-say", script));
        let plan = Plan { language: Language::En, voice: None };
        let say = |text: &str| {
            let speech = Speech::default();
            (speech.clone(), tokio::spawn(stage.speaker.clone().say(speech, text.into(), plan)))
        };
        let mut processes = Vec::new();
        for text in ["one", "two", "three"] {
            let (speech, said) = say(text);
            processes.push(stage.started("spd-say").await);
            fs::remove_file(stage.folder.0.join("spd-say.pid")).unwrap();
            // The way the window does it
            speech.hush();
            said.abort();
        }
        // These two do not even get to their first word.
        for text in ["four", "five"] {
            let (speech, said) = say(text);
            tokio::task::yield_now().await;
            speech.hush();
            said.abort();
        }
        assert_eq!(say("last").1.await.unwrap(), None);
        assert_eq!(stage.read("spd-say.log").unwrap(), "one\ncancel\ntwo\ncancel\nthree\ncancel\nlast\n");
        for process in processes {
            assert!(is_gone(process).await);
        }
    }

    #[tokio::test]
    async fn a_cancel_that_hangs_is_ended() {
        let mut stage = Stage::new(PIPER, PLAYER);
        let script = format!("[ \"$1\" = --cancel ] || [ \"$5\" = first ] || {{ {SYSTEM}; exit; }}; {ENDLESS}");
        stage.speaker.system = Some(mock(&stage.folder.0, "spd-say", &script));
        let plan = Plan { language: Language::En, voice: None };
        let speech = Speech::default();
        let said = tokio::spawn(stage.speaker.clone().say(speech.clone(), "first".into(), plan));
        let first = stage.started("spd-say").await;
        fs::remove_file(stage.folder.0.join("spd-say.pid")).unwrap();
        let start = Instant::now();
        speech.hush();
        // Whoever wants silence does not wait for it.
        assert!(start.elapsed() < Duration::from_millis(500));
        assert_eq!(said.await.unwrap(), None);
        let cancel = stage.started("spd-say").await;
        assert_eq!(stage.speaker.clone().say(Speech::default(), "second".into(), plan).await, None);
        assert!((SOON..SOON * 2).contains(&start.elapsed()), "{:?}", start.elapsed());
        assert_eq!(stage.read("spd-say.args").unwrap(), "--wait --language en -- second\n");
        assert!(is_gone(first).await && is_gone(cancel).await);
    }

    #[tokio::test]
    async fn the_next_player_begins_from_the_start() {
        // More than fits into a pipe, and the first player gives up in the middle of it.
        let mut stage = Stage::new("cat > /dev/null; seq 100000", PLAYER);
        let (gone, broken) = (stage.folder.0.join("gone"), mock(&stage.folder.0, "aplay", "head -c 70000 > /dev/null; exit 1"));
        stage.speaker.players.splice(0..0, [gone, broken]);
        assert_eq!(stage.say("Hello", &Settings::default()).await, None);
        assert_eq!(stage.read("pw-play.sound").unwrap(), (1..=100_000).map(|n| format!("{n}\n")).collect::<String>());
        // Without any player the system speaks.
        stage.speaker.players.pop();
        assert!(stage.say("Hello", &Settings::default()).await.unwrap().contains("No program could play"));
        assert_eq!(stage.read("spd-say.args").unwrap(), "--wait --language en -- Hello\n");
    }

    #[test]
    fn the_plan_follows_the_settings() {
        let stage = Stage::new(PIPER, PLAYER);
        let (german, english) = ("Der Rechner ist offen.", "The calculator is open.");
        let mut settings = Settings::default();
        let plan = |settings: &Settings, text| {
            let Plan { language, voice } = stage.speaker.plan(settings, text);
            (language, voice.map(|voice| voice.name))
        };
        assert_eq!(plan(&settings, german), (Language::De, Some("Kerstin")));
        assert_eq!(plan(&settings, english), (Language::En, Some("Amy")));
        settings.choose(&VOICES[1]);
        settings.choose(&VOICES[5]);
        assert_eq!(plan(&settings, german), (Language::De, Some("Ramona")));
        assert_eq!(plan(&settings, english), (Language::En, Some("Alba")));
        settings.speech_language = Language::De;
        assert_eq!(plan(&settings, english), (Language::De, Some("Ramona")));
        settings.speech_engine = Engine::System;
        assert_eq!(plan(&settings, english), (Language::De, None));
        // Piper is better than silence.
        let mut speaker = stage.speaker.clone();
        speaker.system = None;
        assert!(speaker.plan(&settings, english).voice.is_some());
    }

    #[test]
    fn one_way_to_speak_is_enough() {
        let stage = Stage::new(PIPER, PLAYER);
        let settings = Settings::default();
        let mut speaker = stage.speaker.clone();
        assert!(speaker.can_speak(&settings));
        speaker.system = None;
        assert!(speaker.can_speak(&settings));
        for voice in [&VOICES[0], &VOICES[3]] {
            assert!(speaker.can_speak(&settings));
            speaker.piper.remove(voice).unwrap();
        }
        // The other voices are there, but nobody chose them.
        assert!(!speaker.can_speak(&settings) && stage.speaker.can_speak(&settings));
        assert!(!Speaker::find().can_speak(&settings));
    }

    #[test]
    fn every_player_understands_its_own_words() {
        let args = |name: &str| {
            let command = player_command(Path::new(name), 22_050);
            command.as_std().get_args().map(|arg| arg.to_str().unwrap()).collect::<Vec<_>>().join(" ")
        };
        assert_eq!(args("/usr/bin/pw-play"), "--raw --format s16 --channels 1 --rate 22050 -");
        assert_eq!(args("/usr/bin/paplay"), "--raw --format=s16le --channels=1 --rate=22050");
        assert_eq!(args("/usr/bin/aplay"), "-q -t raw -f S16_LE -c 1 -r 22050 -");
    }

    #[tokio::test]
    async fn warm_piper_is_reused_by_say_with_same_pid_and_single_spawn() {
        let script = "echo $$ >> \"$0.spawns\"; echo $$ > \"$0.new\"; mv \"$0.new\" \"$0.pid\"; printf '%s\\n' \"$*\" > \"$0.args\"; cat > \"$0.text\"; printf 'some sound'";
        let stage = Stage::new(script, PLAYER);
        let settings = Settings { speak_results: true, ..Settings::default() };
        let warm = stage.speaker.warm(&settings, "The calculator is open.").unwrap();
        let warm_pid = stage.started("own-piper").await;
        assert_eq!(warm.id(), Some(warm_pid));
        assert_eq!(warm.voice_id(), VOICES[3].id);
        let plan = stage.speaker.plan(&settings, "The calculator is open.");
        assert_eq!(stage.speaker.clone().say_with_warm(Speech::default(), "The calculator is open.".into(), plan, Some(warm)).await, None);
        let spawns: Vec<_> = stage.read("own-piper.spawns").unwrap().lines().map(str::to_owned).collect();
        assert_eq!(spawns, vec![warm_pid.to_string()]);
        assert_eq!(stage.read("own-piper.text").as_deref(), Some("The calculator is open.\n"));
        assert_eq!(stage.read("pw-play.sound").as_deref(), Some("some sound"));
        assert_eq!(stage.read("spd-say.args"), None);
        assert!(is_gone(warm_pid).await);
    }

    #[tokio::test]
    async fn warm_piper_mismatch_discards_old_process_and_uses_requested_voice() {
        let script = "echo \"$$ $*\" >> \"$0.spawns\"; echo $$ > \"$0.new\"; mv \"$0.new\" \"$0.pid\"; printf '%s\\n' \"$*\" > \"$0.args\"; cat > \"$0.text\"; printf 'some sound'";
        let stage = Stage::new(script, PLAYER);
        let settings = Settings { speak_results: true, ..Settings::default() };
        // Warm for German, then speak English: warm process must die and English voice must be spawned.
        let warm = stage.speaker.warm(&settings, "Der Rechner ist offen.").unwrap();
        assert_eq!(warm.voice_id(), VOICES[0].id);
        let warm_pid = stage.started("own-piper").await;
        let plan = stage.speaker.plan(&settings, "The calculator is open.");
        assert_eq!(stage.speaker.clone().say_with_warm(Speech::default(), "The calculator is open.".into(), plan, Some(warm)).await, None);
        assert!(is_gone(warm_pid).await);
        let spawns: Vec<_> = stage.read("own-piper.spawns").unwrap().lines().map(str::to_owned).collect();
        assert_eq!(spawns.len(), 2, "{spawns:?}");
        assert!(spawns[0].starts_with(&format!("{warm_pid} ")) && spawns[0].contains(VOICES[0].id));
        assert!(!spawns[1].starts_with(&format!("{warm_pid} ")) && spawns[1].contains(VOICES[3].id));
        assert_eq!(stage.read("own-piper.text").as_deref(), Some("The calculator is open.\n"));
        assert_eq!(stage.read("pw-play.sound").as_deref(), Some("some sound"));
        assert_eq!(stage.read("spd-say.args"), None);

        // Program path mismatch also discards the warm process and spawns the newly resolved Piper binary.
        let stage = Stage::new(script, PLAYER);
        let warm = stage.speaker.warm(&settings, "Hello").unwrap();
        let warm_pid = stage.started("own-piper").await;
        let other = mock(&stage.folder.0, "other-piper", PIPER);
        let mut speaker = stage.speaker.clone();
        speaker.piper.adopt(other.clone());
        assert_ne!(warm.program(), other.as_path());
        let plan = speaker.plan(&settings, "Hello");
        assert_eq!(speaker.say_with_warm(Speech::default(), "Hello".into(), plan, Some(warm)).await, None);
        assert!(is_gone(warm_pid).await);
        assert_eq!(stage.read("other-piper.text").as_deref(), Some("Hello\n"));
        assert_eq!(stage.read("own-piper.text").as_deref().unwrap_or(""), "");
        assert_eq!(stage.read("own-piper.spawns").unwrap().lines().count(), 1);
    }

    #[tokio::test]
    async fn warm_piper_that_exited_early_falls_back_to_fresh_piper_spawn() {
        let script = "echo $$ >> \"$0.spawns\"
            if [ ! -f \"$0.first\" ]; then
                : > \"$0.first\"
                echo $$ > \"$0.new\"; mv \"$0.new\" \"$0.pid\"
                exit 1
            fi
            printf '%s\\n' \"$*\" > \"$0.args\"
            cat > \"$0.text\"
            printf 'some sound'";
        let stage = Stage::new(script, PLAYER);
        let settings = Settings { speak_results: true, ..Settings::default() };
        let warm = stage.speaker.warm(&settings, "Hello").unwrap();
        let first_pid = stage.started("own-piper").await;
        assert!(ends(first_pid).await);
        let plan = stage.speaker.plan(&settings, "Hello");
        assert_eq!(stage.speaker.clone().say_with_warm(Speech::default(), "Hello".into(), plan, Some(warm)).await, None);
        assert!(is_gone(first_pid).await);
        let spawns: Vec<_> = stage.read("own-piper.spawns").unwrap().lines().map(str::to_owned).collect();
        assert_eq!(spawns.len(), 2, "{spawns:?}");
        assert_eq!(spawns[0], first_pid.to_string());
        assert_ne!(spawns[1], first_pid.to_string());
        assert_eq!(stage.read("own-piper.text").as_deref(), Some("Hello\n"));
        assert_eq!(stage.read("pw-play.sound").as_deref(), Some("some sound"));
        assert_eq!(stage.read("spd-say.args"), None);

        // If a reused warm Piper fails after receiving text, spd-say still takes over automatically.
        let failing = "echo $$ > \"$0.new\"; mv \"$0.new\" \"$0.pid\"; cat > /dev/null; echo 'broken model' >&2; exit 1";
        let stage = Stage::new(failing, PLAYER);
        let warm = stage.speaker.warm(&settings, "Hello").unwrap();
        let pid = stage.started("own-piper").await;
        let plan = stage.speaker.plan(&settings, "Hello");
        let problem = stage.speaker.clone().say_with_warm(Speech::default(), "Hello".into(), plan, Some(warm)).await.unwrap();
        assert!(problem.contains("The system voice took over") && problem.contains("broken model"), "{problem}");
        assert_eq!(stage.read("spd-say.args").as_deref(), Some("--wait --language en -- Hello\n"));
        assert!(is_gone(pid).await);
    }

    #[tokio::test]
    async fn speech_hush_kills_adopted_warm_piper_immediately() {
        let settings = Settings { speak_results: true, ..Settings::default() };

        // 1. Hush while the adopted warm Piper is actively streaming to the player.
        let stage = Stage::new(ENDLESS, ENDLESS);
        let warm = stage.speaker.warm(&settings, "Hello").unwrap();
        let warm_pid = stage.started("own-piper").await;
        let speech = Speech::default();
        let plan = stage.speaker.plan(&settings, "Hello");
        let said = tokio::spawn(stage.speaker.clone().say_with_warm(speech.clone(), "Hello".into(), plan, Some(warm)));
        let player_pid = stage.started("pw-play").await;
        let start = Instant::now();
        speech.hush();
        assert!(is_gone(warm_pid).await && ends(player_pid).await);
        assert_eq!(said.await.unwrap(), None);
        assert!(start.elapsed() < Duration::from_secs(1), "{:?}", start.elapsed());
        assert_eq!(stage.read("spd-say.args"), None);

        // 2. Hush after say_with_warm was called, before the future is polled.
        let stage = Stage::new(ENDLESS, PLAYER);
        let warm = stage.speaker.warm(&settings, "Hello").unwrap();
        let warm_pid = stage.started("own-piper").await;
        let speech = Speech::default();
        let plan = stage.speaker.plan(&settings, "Hello");
        let pending = stage.speaker.clone().say_with_warm(speech.clone(), "Hello".into(), plan, Some(warm));
        speech.hush();
        assert!(ends(warm_pid).await);
        assert_eq!(pending.await, None);
        assert!(is_gone(warm_pid).await);
        assert_eq!(stage.read("spd-say.args"), None);

        // 3. Hush already requested before say_with_warm is called.
        let stage = Stage::new(ENDLESS, PLAYER);
        let warm = stage.speaker.warm(&settings, "Hello").unwrap();
        let warm_pid = stage.started("own-piper").await;
        let speech = Speech::default();
        speech.hush();
        let plan = stage.speaker.plan(&settings, "Hello");
        assert_eq!(stage.speaker.clone().say_with_warm(speech, "Hello".into(), plan, Some(warm)).await, None);
        assert!(is_gone(warm_pid).await);
        assert_eq!(stage.read("spd-say.args"), None);
    }

    #[tokio::test]
    async fn warm_piper_drop_kills_and_reaps_without_blocking() {
        let stage = Stage::new(ENDLESS, PLAYER);
        let settings = Settings { speak_results: true, ..Settings::default() };

        let warm = stage.speaker.warm(&settings, "Hello").unwrap();
        let pid = stage.started("own-piper").await;
        let start = Instant::now();
        drop(warm);
        assert!(start.elapsed() < Duration::from_millis(200), "{:?}", start.elapsed());
        assert!(is_gone(pid).await);

        fs::remove_file(stage.folder.0.join("own-piper.pid")).unwrap();
        let warm = stage.speaker.warm(&settings, "Hello").unwrap();
        let pid = stage.started("own-piper").await;
        let start = Instant::now();
        // Also on a thread without a runtime
        thread::spawn(move || drop(warm)).join().unwrap();
        assert!(start.elapsed() < Duration::from_millis(200), "{:?}", start.elapsed());
        assert!(is_gone(pid).await);
    }

    #[test]
    fn a_warm_piper_nobody_polls_leaves_no_zombie_when_the_runtime_ends() {
        let settings = Settings { speak_results: true, ..Settings::default() };
        for (is_adopted, is_late) in [(false, false), (false, true), (true, false), (true, true)] {
            let stage = Stage::new(ENDLESS, PLAYER);
            let runtime = tokio::runtime::Builder::new_current_thread().enable_all().build().unwrap();
            let (mut warm, pid) = runtime.block_on(async { (stage.speaker.warm(&settings, "Hello"), stage.started("own-piper").await) });
            assert_eq!(warm.as_ref().and_then(WarmPiper::id), Some(pid));
            let plan = stage.speaker.plan(&settings, "Hello");
            let pending = is_adopted.then(|| stage.speaker.clone().say_with_warm(Speech::default(), "Hello".into(), plan, warm.take()));
            if is_late {
                drop(runtime);
                drop((warm, pending));
            } else {
                runtime.block_on(async { drop((warm, pending)) });
                drop(runtime);
            }
            // It only has a clock. One that handles processes would reap it as well and hide the zombie.
            let clock = tokio::runtime::Builder::new_current_thread().enable_time().build().unwrap();
            assert!(clock.block_on(is_gone(pid)), "adopted: {is_adopted}, after the runtime: {is_late}");
        }
    }

    #[tokio::test]
    async fn an_adopted_piper_that_ends_before_the_first_poll_is_replaced() {
        let script = "echo $$ >> \"$0.spawns\"
            if [ ! -f \"$0.pid\" ]; then
                echo $$ > \"$0.new\"; mv \"$0.new\" \"$0.pid\"
                exec sleep 60
            fi
            cat > \"$0.text\"
            printf 'some sound'";
        let stage = Stage::new(script, PLAYER);
        let settings = Settings { speak_results: true, ..Settings::default() };
        let warm = stage.speaker.warm(&settings, "Hello").unwrap();
        let pid = stage.started("own-piper").await;
        let plan = stage.speaker.plan(&settings, "Hello");
        let pending = stage.speaker.clone().say_with_warm(Speech::default(), "Hello".into(), plan, Some(warm));
        rustix::process::kill_process(Pid::from_raw(pid.cast_signed()).unwrap(), Signal::KILL).unwrap();
        assert!(ends(pid).await);
        assert_eq!(pending.await, None);
        assert_eq!(stage.read("own-piper.spawns").unwrap().lines().count(), 2);
        assert_eq!(stage.read("own-piper.text").as_deref(), Some("Hello\n"));
        assert_eq!(stage.read("pw-play.sound").as_deref(), Some("some sound"));
        assert_eq!(stage.read("spd-say.args"), None);
        assert!(is_gone(pid).await);
    }

    #[tokio::test]
    async fn warm_skips_when_disabled_system_engine_or_unready() {
        let stage = Stage::new(ENDLESS, PLAYER);
        assert!(stage.speaker.warm(&Settings::default(), "Hello").is_none());

        let system_settings = Settings { speak_results: true, speech_engine: Engine::System, ..Settings::default() };
        assert!(stage.speaker.warm(&system_settings, "Hello").is_none());
        let mut without_system = stage.speaker.clone();
        without_system.system = None;
        assert!(without_system.warm(&system_settings, "Hello").is_none());

        let piper_settings = Settings { speak_results: true, speech_engine: Engine::Piper, ..Settings::default() };
        let mut without_players = stage.speaker.clone();
        without_players.players.clear();
        assert!(without_players.warm(&piper_settings, "Hello").is_none());

        stage.speaker.piper.remove(&VOICES[3]).unwrap();
        assert!(stage.speaker.warm(&piper_settings, "Hello").is_none());
        assert_eq!(stage.read("own-piper.pid"), None);
    }
}
````
### 2.12 Verbatim: `models.rs`
````rust
//! Speech models: what exists, where it is stored and how it gets here after your approval.

use std::{
    env,
    ffi::OsStr,
    fs::{self, File, OpenOptions, TryLockError},
    hash::{BuildHasher, Hasher, RandomState},
    io::{self, Read, Seek, SeekFrom, Write},
    os::unix::fs::{DirBuilderExt, MetadataExt, OpenOptionsExt},
    path::{Component, Path, PathBuf},
    process::{Command, Stdio},
    sync::{
        atomic::{AtomicBool, Ordering},
        mpsc::{Receiver, RecvTimeoutError, SyncSender, sync_channel},
    },
    thread,
    time::Duration,
};

use rustix::{
    fs::{CWD, OFlags, RenameFlags, renameat_with},
    io::Errno,
};
use sha2::{Digest, Sha256};

use crate::settings::folder;

/// How often a download that waits for something looks whether it should stop.
const LOOK: Duration = Duration::from_millis(50);
const CHUNK: usize = 64 * 1024;
/// A server that sends nothing for this long is gone.
const SILENCE: Duration = Duration::from_secs(30);
/// This file is in a folder that came from here. Only such a folder may be replaced.
const MARKER: &str = ".stoop-piper";
/// The list of what is in an archive has to be shorter than this.
const LIST: u64 = 1 << 20;

#[derive(Debug, PartialEq, Eq)]
pub struct Model {
    pub id: &'static str,
    pub name: &'static str,
    file: &'static str,
    repository: &'static str,
    revision: &'static str,
    pub bytes: u64,
    sha256: &'static str,
}

/// The first model is the default.
pub const MODELS: [Model; 3] = [
    Model {
        id: "parakeet",
        name: "Parakeet",
        file: "parakeet-ultra-Q8_0.gguf",
        repository: "parakeet-ultra-gguf",
        revision: "a1539be1b849ea7463b88343e5277b373d0c4ea9",
        bytes: 740_363_168,
        sha256: "007a59761e9258779f189df396b50d12b83bb5b79e66df4b955c230d2f2a0a59",
    },
    Model {
        id: "whisper-turbo",
        name: "Whisper Turbo",
        file: "whisper-large-v3-turbo-Q5_K_M.gguf",
        repository: "whisper-large-v3-turbo-gguf",
        revision: "18ada752005f5fddef499256f9a458d0b37a203a",
        bytes: 619_628_096,
        sha256: "06fc9923c09fb3ae878ea12c34d1be3ed18fad039ab14b4b045c7b6c40af56b2",
    },
    Model {
        id: "whisper-small",
        name: "Whisper Small",
        file: "whisper-small-Q8_0.gguf",
        repository: "whisper-small-gguf",
        revision: "4afdc7942ecf1997f359deae48a63506b062eac4",
        bytes: 269_751_136,
        sha256: "9b9c8811bbcc82a7766f0fb0925614bdacb0923b2cc630daeac17108b655b860",
    },
];

/// Only detects whether someone is speaking.
pub const VAD: Model = Model {
    id: "vad",
    name: "Silero VAD",
    file: "silero-vad-v6.2-F32.gguf",
    repository: "silero-vad-v6.2-gguf",
    revision: "a9b2d61c20ae4ddf3644edb34969e8185a485448",
    bytes: 1_241_056,
    sha256: "0d871a800c420fdd5d1b17a3aea4296d1c39608f0ff4a9295eb76457eb1c88e6",
};

pub fn directory() -> PathBuf {
    if let Some(path) = env::var_os("STOOP_MODELS") {
        return PathBuf::from(path);
    }
    if cfg!(test) {
        return env::temp_dir().join(format!("stoop-ui-{}", std::process::id())).join("models");
    }
    folder("XDG_DATA_HOME", ".local/share").join("models")
}

impl Model {
    pub fn path(&self) -> PathBuf {
        directory().join(self.file)
    }

    pub fn exists(&self) -> bool {
        self.path().is_file()
    }

    pub fn part(&self) -> Part {
        Part {
            name: self.name,
            url: format!("https://huggingface.co/handy-computer/{}/resolve/{}/{}", self.repository, self.revision, self.file),
            path: self.path(),
            bytes: self.bytes,
            sha256: self.sha256.into(),
            allow_link: true,
            is_archive: false,
        }
    }
}

/// One file to download. Its content is known before, so it does not matter who delivers it.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Part {
    pub name: &'static str,
    pub url: String,
    pub path: PathBuf,
    pub bytes: u64,
    pub sha256: String,
    /// External speech models may be read through a link, never written through one.
    pub allow_link: bool,
    /// A `.tar.gz` with one folder in it, which gets the name `path`
    pub is_archive: bool,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum State {
    NotInstalled,
    Partial,
    Installed,
    Verified,
    Corrupted,
}

/// Invalidate an earlier verification when the file is replaced or modified.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Stamp {
    device: u64,
    inode: u64,
    links: u64,
    size: u64,
    modified: (i64, i64),
    changed: (i64, i64),
}

impl From<fs::Metadata> for Stamp {
    fn from(meta: fs::Metadata) -> Self {
        Self {
            device: meta.dev(),
            inode: meta.ino(),
            links: meta.nlink(),
            size: meta.len(),
            modified: (meta.mtime(), meta.mtime_nsec()),
            changed: (meta.ctime(), meta.ctime_nsec()),
        }
    }
}

/// A cached verification belongs to the link, its target and the file it resolved to.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Snapshot {
    pub linked: bool,
    link: Option<(Stamp, PathBuf)>,
    file: Option<Stamp>,
}

impl Part {
    fn installed_path(&self) -> PathBuf {
        if self.is_archive { self.path.join("piper") } else { self.path.clone() }
    }

    /// Cheap metadata for the list. Never open a file or walk through an unowned runtime directory.
    pub fn inspect(&self) -> (State, Snapshot) {
        let mut snapshot = Snapshot::default();
        let meta = match fs::symlink_metadata(&self.path) {
            Err(e) if e.kind() == io::ErrorKind::NotFound => {
                let state = match fs::symlink_metadata(self.path.with_extension("part")) {
                    Ok(meta) if meta.is_file() && meta.nlink() == 1 => State::Partial,
                    Err(e) if e.kind() == io::ErrorKind::NotFound => State::NotInstalled,
                    _ => State::Corrupted,
                };
                return (state, snapshot);
            }
            Err(_) => return (State::Corrupted, snapshot),
            Ok(_) if self.is_archive && !is_own(&self.path) => return (State::Corrupted, snapshot),
            Ok(meta) => meta,
        };
        let installed = if self.is_archive {
            fs::symlink_metadata(self.installed_path())
        } else if self.allow_link && meta.is_symlink() {
            snapshot.linked = true;
            let Ok(target) = fs::read_link(&self.path) else { return (State::Corrupted, snapshot) };
            snapshot.link = Some((meta.into(), target));
            fs::metadata(&self.path)
        } else {
            if self.allow_link && meta.is_file() && meta.nlink() > 1 {
                snapshot.linked = true;
            }
            Ok(meta)
        };
        let Ok(meta) = installed else { return (State::Corrupted, snapshot) };
        let (bytes, _) = self.installed_manifest();
        if !meta.is_file() || !snapshot.linked && meta.nlink() != 1 || meta.len() != bytes || self.is_archive && meta.mode() & 0o111 == 0 {
            return (State::Corrupted, snapshot);
        }
        snapshot.file = Some(meta.into());
        (State::Installed, snapshot)
    }

    fn installed_manifest(&self) -> (u64, &str) {
        if self.is_archive { crate::voice::piper::EXECUTABLE } else { (self.bytes, &self.sha256) }
    }

    /// Verify the installed file locally, including the executable rather than the compressed archive.
    pub fn verify(&self, go_on: &AtomicBool) -> io::Result<State> {
        check(go_on)?;
        let (state, snapshot) = self.inspect();
        if state != State::Installed {
            return Ok(state);
        }
        let path = self.installed_path();
        let flags = if snapshot.link.is_some() { OFlags::NONBLOCK } else { OFlags::NOFOLLOW | OFlags::NONBLOCK };
        let mut file = OpenOptions::new().read(true).custom_flags(flags.bits().cast_signed()).open(&path)?;
        if Some(Stamp::from(file.metadata()?)) != snapshot.file || !snapshot.linked && !is_at(&file, &path) {
            return Ok(State::Corrupted);
        }
        let valid = sha256(&mut file, go_on)? == self.installed_manifest().1 && self.inspect().1 == snapshot;
        Ok(if valid { State::Verified } else { State::Corrupted })
    }

    pub fn remove(&self, go_on: &AtomicBool) -> io::Result<()> {
        check(go_on)?;
        let unfinished = self.path.with_extension("part");
        if fs::symlink_metadata(&unfinished).is_ok() {
            let file = claim(&unfinished, go_on)?;
            check(go_on)?;
            if is_at(&file, &unfinished) {
                fs::remove_file(unfinished)?;
            }
        }
        check(go_on)?;
        match fs::symlink_metadata(&self.path) {
            Err(e) if e.kind() == io::ErrorKind::NotFound => Ok(()),
            Err(e) => Err(e),
            Ok(meta) if !self.is_archive && meta.is_file() && meta.nlink() == 1 => fs::remove_file(&self.path),
            Ok(_) if self.is_archive && is_own(&self.path) => fs::remove_dir_all(&self.path),
            Ok(_) => Err(foreign(&self.path)),
        }
    }

    /// Downloads the file and reports the number of bytes along the way. An interrupted download resumes where it
    /// stopped. Only after the checksum passes does it get its name. As soon as `go_on` is off, the download stops,
    /// whatever it is waiting for, and changes nothing anymore.
    pub fn download(&self, go_on: &AtomicBool, progress: impl FnMut(u64)) -> Result<(), String> {
        self.attempt(go_on, progress, false).map_err(|e| match go_on.load(Ordering::Relaxed) {
            true => format!("{} could not be downloaded: {e}", self.name),
            false => "The download is paused".into(),
        })
    }

    /// Discard the old prefix under the download lock. Keep the final name until atomic replacement succeeds.
    pub fn repair(&self, go_on: &AtomicBool, progress: impl FnMut(u64)) -> Result<(), String> {
        self.attempt(go_on, progress, true).map_err(|e| format!("{} could not be repaired: {e}", self.name))
    }

    fn attempt(&self, go_on: &AtomicBool, progress: impl FnMut(u64), restart: bool) -> io::Result<()> {
        check(go_on)?;
        let unfinished = self.path.with_extension("part");
        fs::create_dir_all(self.path.parent().unwrap_or(&self.path))?;
        self.may_replace()?;
        let mut file = claim(&unfinished, go_on)?;
        check(go_on)?;
        if restart {
            file.set_len(0)?;
        }
        let digest = self.fill(&mut file, go_on, progress)?;
        check(go_on)?;
        if digest.as_deref() != Some(&self.sha256) || file.metadata()?.len() != self.bytes {
            if is_at(&file, &unfinished) {
                let _ = fs::remove_file(&unfinished);
            }
            return Err(io::Error::other("the file is damaged, please try again"));
        }
        if self.is_archive {
            if !is_at(&file, &unfinished) {
                return Err(io::Error::other("something else took the place of the file"));
            }
            unpack(&file, &self.path, go_on, || self.may_replace())?;
            // The lock is still there, so this is no file of the next attempt.
            return if is_at(&file, &unfinished) { fs::remove_file(&unfinished) } else { Ok(()) };
        }
        self.may_replace()?;
        if !is_at(&file, &unfinished) {
            return Err(io::Error::other("something else took the place of the file"));
        }
        check(go_on)?;
        fs::rename(&unfinished, &self.path)
    }

    /// Whether the result may go to its place. What stoop did not put there stays, links included.
    fn may_replace(&self) -> io::Result<()> {
        let is_free = match fs::symlink_metadata(&self.path) {
            Err(e) => e.kind() == io::ErrorKind::NotFound,
            Ok(there) if self.is_archive => there.is_dir() && (is_own(&self.path) || fs::read_dir(&self.path)?.next().is_none()),
            Ok(there) => there.is_file() && there.nlink() == 1,
        };
        if is_free { Ok(()) } else { Err(foreign(&self.path)) }
    }

    /// Hash only the prefix the server accepted and each incoming chunk. None means an invalid length.
    fn fill(&self, file: &mut File, go_on: &AtomicBool, mut progress: impl FnMut(u64)) -> io::Result<Option<String>> {
        let mut hash = Sha256::new();
        // Advisory locks alone cannot detect another writer changing bytes already hashed.
        let mut stamp = Stamp::from(file.metadata()?);
        let mut done = file.seek(SeekFrom::End(0))?;
        let answers = request(self.url.clone(), done)?;
        loop {
            check(go_on)?;
            match answers.recv_timeout(LOOK) {
                Ok(Answer::Status(status @ (206 | 416))) => {
                    if done > self.bytes {
                        return Ok(None);
                    }
                    hash_prefix(file, &mut hash, done, go_on)?;
                    if status == 416 {
                        break;
                    }
                }
                Ok(Answer::Status(200)) => {
                    done = 0;
                    file.set_len(0)?;
                    stamp = file.metadata()?.into();
                    file.rewind()?;
                }
                Ok(Answer::Status(status)) => return Err(io::Error::other(format!("HTTP {status}"))),
                Ok(Answer::Data(data)) if data.is_empty() => break,
                Ok(Answer::Data(data)) => {
                    if data.len() as u64 > self.bytes - done {
                        return Ok(None);
                    }
                    progress(done);
                    check(go_on)?;
                    if !unchanged(file, &stamp)? {
                        return Ok(None);
                    }
                    file.write_all(&data)?;
                    stamp = file.metadata()?.into();
                    hash.update(&data);
                    done += data.len() as u64;
                }
                Ok(Answer::Failed(why)) => return Err(io::Error::other(why)),
                Err(RecvTimeoutError::Timeout) => {}
                Err(RecvTimeoutError::Disconnected) => return Err(io::Error::other("the transfer broke off")),
            }
        }
        Ok((done == self.bytes && unchanged(file, &stamp)?).then(|| format!("{:x}", hash.finalize())))
    }
}

/// What the server says, in this order
enum Answer {
    Status(u16),
    /// Nothing in it means that this was all.
    Data(Vec<u8>),
    Failed(String),
}

/// Asks for a file, from this byte on. A thread of its own waits for the network and touches no file, so whoever stops a
/// download does not have to wait with it. It ends by itself, at the latest after [`SILENCE`].
fn request(url: String, from: u64) -> io::Result<Receiver<Answer>> {
    let (sender, receiver) = sync_channel(4);
    thread::Builder::new().name("download".into()).spawn(move || {
        if let Err(e) = transfer(&url, from, &sender) {
            let _ = sender.send(Answer::Failed(e.to_string()));
        }
    })?;
    Ok(receiver)
}

fn transfer(url: &str, from: u64, to: &SyncSender<Answer>) -> Result<(), ureq::Error> {
    let config = ureq::Agent::config_builder()
        .user_agent("stoop-ui")
        .timeout_resolve(Some(SILENCE))
        .timeout_connect(Some(Duration::from_secs(20)))
        .timeout_recv_response(Some(SILENCE))
        .timeout_per_read(Some(SILENCE))
        .timeout_per_write(Some(SILENCE))
        .http_status_as_error(false);
    let mut request = ureq::Agent::from(config.build()).get(url);
    if from > 0 {
        request = request.header("Range", format!("bytes={from}-"));
    }
    let mut response = request.call()?;
    let mut goes_on = to.send(Answer::Status(response.status().as_u16())).is_ok();
    let mut source = response.body_mut().with_config().limit(u64::MAX).reader();
    let mut buffer = vec![0; CHUNK];
    while goes_on {
        let count = source.read(&mut buffer)?;
        goes_on = to.send(Answer::Data(buffer[..count].to_vec())).is_ok() && count > 0;
    }
    Ok(())
}

fn check(go_on: &AtomicBool) -> io::Result<()> {
    if go_on.load(Ordering::Relaxed) { Ok(()) } else { Err(io::Error::other("stopped")) }
}

fn foreign(path: &Path) -> io::Error {
    io::Error::other(format!("{} is in the way. stoop did not create it, so it stays as it is", path.display()))
}

/// Opens the unfinished file for one attempt at a time. A link with this name is not followed, not even to look at it.
fn claim(path: &Path, go_on: &AtomicBool) -> io::Result<File> {
    let mut options = OpenOptions::new();
    options.read(true).write(true).create(true).truncate(false).custom_flags(OFlags::NOFOLLOW.bits().cast_signed());
    claim_with(path, go_on, || options.open(path))
}

fn claim_with(path: &Path, go_on: &AtomicBool, mut open: impl FnMut() -> io::Result<File>) -> io::Result<File> {
    // More often than this, nobody ends an attempt in between.
    for _ in 0..10 {
        let file = open().map_err(|e| if e.raw_os_error() == Some(Errno::LOOP.raw_os_error()) { foreign(path) } else { e })?;
        let about = file.metadata()?;
        // With a second name it is also the file of someone else.
        if !about.is_file() || about.nlink() > 1 {
            return Err(foreign(path));
        }
        // An earlier attempt may still be about to end.
        loop {
            check(go_on)?;
            match file.try_lock() {
                Ok(()) => break,
                Err(TryLockError::WouldBlock) => thread::sleep(LOOK),
                Err(TryLockError::Error(e)) => return Err(e),
            }
        }
        // It may also have published or deleted the file in the meantime.
        if is_at(&file, path) {
            return Ok(file);
        }
    }
    Err(io::Error::other("something else keeps taking the place of the file"))
}

/// Whether the path names this open file itself, and not a link to it.
fn is_at(file: &File, path: &Path) -> bool {
    let (Ok(open), Ok(named)) = (file.metadata(), fs::symlink_metadata(path)) else { return false };
    open.nlink() == 1 && (open.dev(), open.ino()) == (named.dev(), named.ino())
}

fn unchanged(file: &File, stamp: &Stamp) -> io::Result<bool> {
    let meta = file.metadata()?;
    if meta.nlink() != 1 {
        return Err(io::Error::other("something else took the place of the file"));
    }
    Ok(Stamp::from(meta) == *stamp)
}

fn hash_prefix(file: &mut File, hash: &mut Sha256, mut remaining: u64, go_on: &AtomicBool) -> io::Result<()> {
    file.rewind()?;
    let mut buffer = vec![0; CHUNK];
    while remaining > 0 {
        check(go_on)?;
        let chunk = &mut buffer[..remaining.min(CHUNK as u64) as usize];
        file.read_exact(chunk)?;
        hash.update(&*chunk);
        remaining -= chunk.len() as u64;
    }
    check(go_on)
}

fn sha256(file: &mut File, go_on: &AtomicBool) -> io::Result<String> {
    let mut hash = Sha256::new();
    hash_prefix(file, &mut hash, file.metadata()?.len(), go_on)?;
    Ok(format!("{:x}", hash.finalize()))
}

/// Whether this folder came from here.
fn is_own(folder: &Path) -> bool {
    fs::symlink_metadata(folder).is_ok_and(|meta| meta.is_dir())
        && fs::symlink_metadata(folder.join(MARKER)).is_ok_and(|meta| meta.is_file() && meta.nlink() == 1)
}

/// A folder of one attempt alone, into which nobody else can look. It goes away with everything in it.
struct Staging(PathBuf);

impl Staging {
    fn beside(path: &Path) -> io::Result<Self> {
        let mut name = path.file_name().unwrap_or_default().to_owned();
        name.push(format!(".new-{}-{:016x}", std::process::id(), RandomState::new().build_hasher().finish()));
        let staging = path.with_file_name(name);
        // Fails if there is already something with this name.
        fs::DirBuilder::new().mode(0o700).create(&staging)?;
        Ok(Self(staging))
    }
}

impl Drop for Staging {
    fn drop(&mut self) {
        if let Err(e) = fs::remove_dir_all(&self.0) {
            eprintln!("{} could not be removed: {e}", self.0.display());
        }
    }
}

/// The folder appears as a whole or not at all, so a program in it never misses one of its libraries.
fn unpack(archive: &File, to: &Path, go_on: &AtomicBool, may_replace: impl Fn() -> io::Result<()>) -> io::Result<()> {
    let name = to.file_name().unwrap_or_default();
    let tar = |arguments: &[&str]| {
        // It reads the file that was checked, not whatever has its name by now.
        let mut archive = archive;
        archive.rewind()?;
        let mut tar = Command::new("tar");
        tar.args(arguments).stdin(archive.try_clone()?).env("LC_ALL", "C").env_remove("TAR_OPTIONS");
        io::Result::Ok(tar)
    };
    let list = run(&mut tar(&["-P", "--numeric-owner", "--quoting-style=c", "-tvzf", "-"])?, go_on)?;
    if let Some(line) = String::from_utf8_lossy(&list).lines().find(|line| !is_harmless(line, name)) {
        return Err(io::Error::other(format!("the archive wants to write outside of its folder: {line}")));
    }
    let staging = Staging::beside(to)?;
    run(tar(&["-xzf", "-", "-C"])?.arg(&staging.0), go_on)?;
    let new = staging.0.join(name);
    if !fs::symlink_metadata(&new)?.is_dir() {
        return Err(io::Error::other("there is no folder in the archive"));
    }
    OpenOptions::new().write(true).create_new(true).open(new.join(MARKER))?;
    may_replace()?;
    check(go_on)?;
    if !is_own(to) {
        // Also replaces an empty folder, and fails if it is no longer empty.
        return fs::rename(&new, to);
    }
    // What was there before goes away with the staging folder.
    match renameat_with(CWD, &new, CWD, to, RenameFlags::EXCHANGE) {
        Err(Errno::INVAL | Errno::NOSYS | Errno::OPNOTSUPP) => replace_in_two_steps(&new, to),
        result => result.map_err(Into::into),
    }
}

/// For file systems that cannot swap two folders. If the second step fails, the old folder comes back.
fn replace_in_two_steps(new: &Path, to: &Path) -> io::Result<()> {
    let old = new.with_file_name("old");
    fs::rename(to, &old)?;
    fs::rename(new, to).inspect_err(|_| drop(fs::rename(&old, to)))
}

/// Whether this line from the list of an archive stays inside of its folder. A link may only point further down: without
/// any `..`, no detour over other links leads out either.
fn is_harmless(line: &str, folder: &OsStr) -> bool {
    let goes_down = |path: &str| {
        let mut parts = Path::new(path).components().peekable();
        parts.peek().is_some() && parts.all(|part| matches!(part, Component::Normal(_)))
    };
    let is_inside = |path: &str| goes_down(path) && Path::new(path).starts_with(folder);
    let Some((name, rest)) = quoted(line) else { return false };
    let target = quoted(rest).filter(|(_, rest)| rest.is_empty()).map(|(target, _)| target);
    is_inside(name)
        && match line.as_bytes()[0] {
            b'd' => rest.is_empty(),
            b'-' => rest.is_empty() && Path::new(name) != folder,
            b'l' => target.is_some_and(goes_down) && Path::new(name) != folder,
            b'h' => target.is_some_and(is_inside) && Path::new(name) != folder,
            // Neither devices nor pipes
            _ => false,
        }
}

/// The first text in quotes, and what is behind it. Inside, a quote has a backslash in front of it.
fn quoted(line: &str) -> Option<(&str, &str)> {
    let (_, text) = line.split_once('"')?;
    let mut is_escaped = false;
    let end = text.bytes().position(|byte| {
        let is_end = byte == b'"' && !is_escaped;
        is_escaped = byte == b'\\' && !is_escaped;
        is_end
    })?;
    Some((&text[..end], &text[end + 1..]))
}

/// Runs a program to its end, or until the download stops, and returns what it wrote.
fn run(command: &mut Command, go_on: &AtomicBool) -> io::Result<Vec<u8>> {
    // Whoever writes more than this finds its pipe closed.
    fn collect(pipe: Option<impl Read + Send + 'static>, most: u64) -> thread::JoinHandle<Vec<u8>> {
        thread::spawn(move || {
            let mut text = Vec::new();
            let _ = pipe.map(|pipe| pipe.take(most).read_to_end(&mut text));
            text
        })
    }
    let mut child = command.stdout(Stdio::piped()).stderr(Stdio::piped()).spawn()?;
    let (text, log) = (collect(child.stdout.take(), LIST), collect(child.stderr.take(), 1 << 13));
    let status = loop {
        if let Err(stopped) = check(go_on) {
            let _ = child.kill();
            child.wait()?;
            return Err(stopped);
        }
        if let Some(status) = child.try_wait()? {
            break status;
        }
        thread::sleep(Duration::from_millis(5));
    };
    let (text, log) = (text.join().unwrap_or_default(), log.join().unwrap_or_default());
    // A list without its end says nothing about the rest. Whoever wrote it may have failed only because of that.
    if text.len() as u64 == LIST {
        return Err(io::Error::other("there is too much in the archive"));
    }
    if status.success() {
        return Ok(text);
    }
    let log = String::from_utf8_lossy(&log);
    Err(io::Error::other(if log.trim().is_empty() { status.to_string() } else { log.trim().to_owned() }))
}

#[cfg(test)]
pub mod tests {
    use std::{
        io::{BufRead, BufReader},
        net::TcpListener,
        sync::{Arc, Mutex},
        time::Instant,
    };

    use super::*;
    use crate::env::tests::Folder;

    pub fn sha256(data: &[u8]) -> String {
        Sha256::digest(data).iter().map(|byte| format!("{byte:02x}")).collect()
    }

    impl Part {
        /// Goes on for as long as the answer to every progress is yes.
        pub fn download_while(&self, mut progress: impl FnMut(u64) -> bool) -> Result<(), String> {
            let go_on = AtomicBool::new(true);
            self.download(&go_on, |done| go_on.store(progress(done), Ordering::Relaxed))
        }
    }

    /// Stands for huggingface.co and github.com, on this computer.
    pub struct Server {
        url: String,
        /// The path of every request, and where its range starts
        asked: Arc<Mutex<Vec<(String, u64)>>>,
        /// While this is on, only the first half of a file arrives.
        pub is_slow: Arc<AtomicBool>,
    }

    impl Server {
        pub fn start(files: Vec<(&'static str, Vec<u8>)>) -> Self {
            let listener = TcpListener::bind("127.0.0.1:0").unwrap();
            let url = format!("http://{}", listener.local_addr().unwrap());
            let (asked, is_slow) = (Arc::<Mutex<Vec<_>>>::default(), Arc::new(AtomicBool::new(false)));
            let (log, slow, files) = (asked.clone(), is_slow.clone(), Arc::new(files));
            thread::spawn(move || {
                for stream in listener.incoming() {
                    let (log, slow, files) = (log.clone(), slow.clone(), files.clone());
                    thread::spawn(move || {
                        let mut stream = stream.unwrap();
                        let head: Vec<String> = BufReader::new(stream.try_clone().unwrap())
                            .lines()
                            .map_while(Result::ok)
                            .take_while(|line| !line.is_empty())
                            .map(|line| line.to_lowercase())
                            .collect();
                        let path = head[0].split(' ').nth(1).unwrap().trim_start_matches('/').to_owned();
                        let from = head.iter().find_map(|line| line.strip_prefix("range: bytes=")?.trim_end_matches('-').parse().ok());
                        log.lock().unwrap().push((path.clone(), from.unwrap_or(0)));
                        let Some((_, body)) = files.iter().find(|(name, _)| *name == path) else {
                            return stream.write_all(b"HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n").unwrap();
                        };
                        let start = from.unwrap_or(0) as usize;
                        if start >= body.len() {
                            return stream.write_all(b"HTTP/1.1 416 Range Not Satisfiable\r\nContent-Length: 0\r\n\r\n").unwrap();
                        }
                        let (status, body) = (if from.is_some() { "206 Partial Content" } else { "200 OK" }, &body[start..]);
                        write!(stream, "HTTP/1.1 {status}\r\nContent-Length: {}\r\nConnection: close\r\n\r\n", body.len()).unwrap();
                        // Whoever cancels closes the connection.
                        let _ = stream.write_all(&body[..body.len() / 2]);
                        while slow.load(Ordering::Relaxed) {
                            thread::sleep(Duration::from_millis(5));
                        }
                        let _ = stream.write_all(&body[body.len() / 2..]);
                    });
                }
            });
            Self { url, asked, is_slow }
        }

        /// The same part, but from here and with this content
        pub fn serve(&self, part: Part, file: &str, content: &[u8]) -> Part {
            Part { url: format!("{}/{file}", self.url), bytes: content.len() as u64, sha256: sha256(content), ..part }
        }

        pub fn asked(&self) -> Vec<(String, u64)> {
            std::mem::take(&mut self.asked.lock().unwrap())
        }
    }

    /// Like the archive of Piper: one folder with a program, a library and a link to it
    pub fn archive(script: &str) -> Vec<u8> {
        let folder = Folder::create();
        let home = folder.0.join("piper");
        fs::create_dir(&home).unwrap();
        crate::voice::speak::tests::mock(&home, "piper", script);
        fs::write(home.join("libpiper.so.1"), "library").unwrap();
        std::os::unix::fs::symlink("libpiper.so.1", home.join("libpiper.so")).unwrap();
        Command::new("tar").args(["-czf", "-", "-C"]).arg(&folder.0).arg("piper").output().unwrap().stdout
    }

    fn part(folder: &Folder) -> Part {
        let path = folder.0.join("models/voice.onnx");
        Part { name: "Kerstin", url: String::new(), path, bytes: 0, sha256: String::new(), allow_link: false, is_archive: false }
    }

    pub fn speech_model(folder: &Folder) -> &'static Model {
        let file = folder.0.join("test.gguf").to_str().unwrap().to_owned().leak();
        Box::leak(Box::new(Model { file, bytes: 4, sha256: sha256(b"good").leak(), ..VAD }))
    }

    #[test]
    fn a_link_to_a_shared_speech_model_is_read_only() {
        let folder = Folder::create();
        let model = speech_model(&folder);
        let target = folder.0.join("external");
        fs::write(&target, b"good").unwrap();
        fs::hard_link(&target, folder.0.join("second")).unwrap();
        std::os::unix::fs::symlink(&target, model.path()).unwrap();
        let stamps = || (Stamp::from(fs::symlink_metadata(model.path()).unwrap()), Stamp::from(fs::metadata(&target).unwrap()));
        let before = stamps();
        let go_on = AtomicBool::new(true);
        let part = model.part();
        assert!(model.exists());
        assert_eq!(part.verify(&go_on).unwrap(), State::Verified);
        assert!(part.repair(&go_on, |_| {}).is_err());
        assert!(part.remove(&go_on).is_err());
        assert_eq!(stamps(), before);
        assert_eq!(fs::read_link(model.path()).unwrap(), target);
        assert_eq!(fs::metadata(&target).unwrap().nlink(), 2);
        assert_eq!(fs::read(&target).unwrap(), b"good");
        fs::remove_file(target).unwrap();
        assert!(!model.exists());
        assert_eq!(part.verify(&go_on).unwrap(), State::Corrupted);
        // A direct hard link to a shared speech model is also readable and read-only.
        fs::remove_file(model.path()).unwrap();
        let shared = folder.0.join("second");
        fs::hard_link(&shared, model.path()).unwrap();
        let before = Stamp::from(fs::symlink_metadata(model.path()).unwrap());
        assert!(model.exists());
        assert_eq!(part.inspect().0, State::Installed);
        assert!(part.inspect().1.linked);
        assert_eq!(part.verify(&go_on).unwrap(), State::Verified);
        assert!(part.repair(&go_on, |_| {}).is_err());
        assert!(part.remove(&go_on).is_err());
        assert_eq!(Stamp::from(fs::symlink_metadata(model.path()).unwrap()), before);
        assert_eq!(fs::metadata(&shared).unwrap().nlink(), 2);
        assert_eq!(fs::read(&shared).unwrap(), b"good");
    }

    #[test]
    fn claim_retries_when_the_previous_attempt_unlinks_the_open_file() {
        let folder = Folder::create();
        let path = folder.0.join("model.part");
        let mut attempts = 0;
        let claimed = claim_with(&path, &AtomicBool::new(true), || {
            attempts += 1;
            let file = File::create_new(&path)?;
            if attempts == 1 {
                fs::remove_file(&path)?;
                assert_eq!(file.metadata()?.nlink(), 0);
            }
            Ok(file)
        })
        .unwrap();
        assert_eq!(attempts, 2);
        assert!(is_at(&claimed, &path));
    }

    #[test]
    fn every_hugging_face_file_uses_a_commit_instead_of_a_branch() {
        use crate::voice::piper::{Piper, VOICES};
        let folder = Folder::create();
        let piper = Piper::below(&folder.0, None);
        let speech = MODELS.iter().chain([&VAD]).map(Model::part);
        let voices = VOICES.iter().flat_map(|voice| piper.parts(voice));
        for part in speech.chain(voices) {
            assert!(!part.url.contains("/resolve/main/"));
            let revision = part.url.split_once("/resolve/").unwrap().1.split('/').next().unwrap();
            assert!(revision.len() == 40 && revision.bytes().all(|b| b.is_ascii_hexdigit()), "{}", part.url);
            if part.url.contains("piper-voices") {
                assert_eq!(revision, "217ddc79818708b078d0d14a8fae9608b9d77141");
            }
        }
    }

    #[test]
    fn wrong_prefix_wrong_length_and_excess_bytes_are_never_published() {
        let folder = Folder::create();
        let content = vec![6; 3 * CHUNK + 1];
        let server = Server::start(vec![("model", content.clone())]);
        let part = server.serve(part(&folder), "model", &content);
        let unfinished = part.path.with_extension("part");
        assert!(part.download(&AtomicBool::new(false), |_| panic!()).is_err());
        assert!(!unfinished.exists() && server.asked().is_empty());
        fs::create_dir_all(part.path.parent().unwrap()).unwrap();
        for size in [CHUNK + 1, content.len(), content.len() + 1] {
            let mut prefix = vec![6; size];
            prefix[CHUNK] ^= 1;
            fs::write(&unfinished, prefix).unwrap();
            assert!(part.download_while(|_| true).unwrap_err().contains("damaged"));
            assert!(!part.path.exists() && !unfinished.exists());
            assert_eq!(server.asked(), [("model".into(), size as u64)]);
        }
        for bytes in [1, part.bytes - 1, part.bytes + 1] {
            let wrong = Part { bytes, ..part.clone() };
            assert!(wrong.download_while(|done| done < bytes).unwrap_err().contains("damaged"));
            assert!(!wrong.path.exists() && !unfinished.exists());
        }
    }

    #[test]
    fn an_ignored_range_restarts_both_the_file_and_the_hash() {
        let folder = Folder::create();
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let content = b"start again";
        let part = Part {
            path: folder.0.join("file"),
            url: format!("http://{}/file", listener.local_addr().unwrap()),
            bytes: content.len() as u64,
            sha256: sha256(content),
            ..part(&folder)
        };
        fs::write(part.path.with_extension("part"), "wrong").unwrap();
        let server = thread::spawn(move || {
            let mut stream = listener.accept().unwrap().0;
            let headers = BufReader::new(&stream).lines().map_while(Result::ok).take_while(|line| !line.is_empty()).collect::<Vec<_>>();
            assert!(headers.iter().any(|line| line.to_lowercase() == "range: bytes=5-"));
            write!(stream, "HTTP/1.1 200 OK\r\nContent-Length: {}\r\n\r\n", content.len()).unwrap();
            stream.write_all(content).unwrap();
        });
        let mut first = None;
        part.download_while(|n| *first.get_or_insert(n) == 0).unwrap();
        assert_eq!(fs::read(&part.path).unwrap(), content);
        server.join().unwrap();
    }

    #[test]
    fn offline_verification_and_clean_repair_reject_links() {
        use std::os::unix::fs::symlink;
        let folder = Folder::create();
        let content = vec![9; CHUNK + 17];
        let server = Server::start(vec![("voice", content.clone())]);
        let part = server.serve(part(&folder), "voice", &content);
        let unfinished = part.path.with_extension("part");
        let go_on = AtomicBool::new(true);
        assert_eq!(part.verify(&go_on).unwrap(), State::NotInstalled);
        fs::create_dir_all(part.path.parent().unwrap()).unwrap();
        fs::write(&unfinished, b"junk").unwrap();
        assert_eq!(part.verify(&go_on).unwrap(), State::Partial);
        fs::write(&part.path, b"short").unwrap();
        assert_eq!(part.verify(&go_on).unwrap(), State::Corrupted);
        fs::write(&part.path, &content).unwrap();
        assert_eq!(part.inspect().0, State::Installed);
        assert_eq!(part.verify(&go_on).unwrap(), State::Verified);
        assert!(part.verify(&AtomicBool::new(false)).is_err());
        let mut wrong = content.clone();
        wrong[CHUNK] ^= 1;
        fs::write(&part.path, wrong).unwrap();
        assert_eq!(part.verify(&go_on).unwrap(), State::Corrupted);
        assert!(server.asked().is_empty());
        part.repair(&go_on, |_| {}).unwrap();
        assert_eq!(server.asked(), [("voice".into(), 0)]);
        assert_eq!(part.verify(&go_on).unwrap(), State::Verified);
        assert!(!unfinished.exists());
        let mine = folder.0.join("mine");
        fs::rename(&part.path, &mine).unwrap();
        symlink(&mine, &part.path).unwrap();
        assert_eq!(part.verify(&go_on).unwrap(), State::Corrupted);
        assert!(part.repair(&go_on, |_| {}).is_err() && part.remove(&go_on).is_err());
        fs::remove_file(&part.path).unwrap();
        symlink(&mine, &unfinished).unwrap();
        assert!(part.repair(&go_on, |_| {}).is_err() && part.remove(&go_on).is_err());
        assert_eq!(fs::read(&mine).unwrap(), content);
        assert!(server.asked().is_empty());
    }

    #[test]
    fn runtime_needs_ownership_an_executable_and_the_exact_binary() {
        use std::os::unix::fs::{PermissionsExt, symlink};
        let folder = Folder::create();
        let runtime = crate::voice::piper::Piper::below(&folder.0, None).runtime();
        let binary = runtime.path.join("piper");
        let marker = runtime.path.join(MARKER);
        fs::create_dir(&runtime.path).unwrap();
        let file = File::create(&binary).unwrap();
        file.set_len(crate::voice::piper::EXECUTABLE.0).unwrap();
        assert_eq!(runtime.inspect().0, State::Corrupted);
        let go_on = AtomicBool::new(true);
        assert!(runtime.remove(&go_on).is_err());
        fs::write(&marker, "").unwrap();
        assert_eq!(runtime.inspect().0, State::Corrupted);
        file.set_permissions(fs::Permissions::from_mode(0o755)).unwrap();
        assert_eq!(runtime.inspect().0, State::Installed);
        assert_eq!(runtime.verify(&go_on).unwrap(), State::Corrupted);
        fs::remove_file(&binary).unwrap();
        symlink("/dev/null", &binary).unwrap();
        assert_eq!(runtime.verify(&go_on).unwrap(), State::Corrupted);
        runtime.remove(&go_on).unwrap();
        assert!(!runtime.path.exists());
    }

    #[test]
    fn a_file_gets_its_name_only_after_the_check() {
        let (folder, content) = (Folder::create(), vec![7; 300_000]);
        let server = Server::start(vec![("voice.onnx", content.clone())]);
        let part = server.serve(part(&folder), "voice.onnx", &content);
        let unfinished = part.path.with_extension("part");
        assert_eq!(part.download_while(|_| true), Ok(()));
        assert!(fs::read(&part.path).unwrap() == content && !unfinished.exists());
        // Something else than expected
        fs::remove_file(&part.path).unwrap();
        let other = Part { sha256: sha256(b"something else"), ..part.clone() };
        assert!(other.download_while(|_| true).unwrap_err().contains("damaged"));
        assert!(!part.path.exists() && !unfinished.exists());
        let gone = server.serve(part.clone(), "gone.onnx", &content);
        assert!(gone.download_while(|_| true).unwrap_err().contains("HTTP 404"));
        assert!(!part.path.exists());
    }

    #[test]
    fn a_stopped_download_goes_on_where_it_was() {
        let (folder, content) = (Folder::create(), (0..3_000_000_u32).map(|n| n as u8).collect::<Vec<u8>>());
        let server = Server::start(vec![("voice.onnx", content.clone())]);
        let part = server.serve(part(&folder), "voice.onnx", &content);
        let unfinished = part.path.with_extension("part");
        assert_eq!(part.download_while(|done| done == 0), Err("The download is paused".into()));
        let have = fs::metadata(&unfinished).unwrap().len();
        assert!(0 < have && have < part.bytes && !part.path.exists());
        assert_eq!(part.download_while(|done| done >= have), Ok(()));
        assert!(fs::read(&part.path).unwrap() == content && !unfinished.exists());
        assert_eq!(server.asked(), [("voice.onnx".into(), 0), ("voice.onnx".into(), have)]);
        // It was complete, and only the check was missing.
        fs::rename(&part.path, &unfinished).unwrap();
        assert_eq!(part.download_while(|_| panic!("nothing is left to download")), Ok(()));
        assert!(part.path.exists());
    }

    #[test]
    fn an_archive_becomes_a_folder_as_a_whole() {
        use std::os::unix::fs::PermissionsExt;
        let (folder, content) = (Folder::create(), archive("true"));
        let server = Server::start(vec![("piper.tar.gz", content.clone()), ("broken.tar.gz", b"no archive".to_vec())]);
        let part = Part { path: folder.0.join("piper"), is_archive: true, ..part(&folder) };
        let broken = server.serve(part.clone(), "broken.tar.gz", b"no archive");
        assert!(broken.download_while(|_| true).is_err() && !part.path.exists());
        // What is left of an earlier attempt does not get in the way.
        fs::create_dir(&part.path).unwrap();
        fs::remove_file(part.path.with_extension("part")).unwrap();
        let part = server.serve(part, "piper.tar.gz", &content);
        assert_eq!(part.download_while(|_| true), Ok(()));
        assert_eq!(fs::metadata(part.path.join("piper")).unwrap().permissions().mode() & 0o111, 0o111);
        assert_eq!(fs::read_to_string(part.path.join("libpiper.so")).unwrap(), "library");
        assert_eq!(fs::read_dir(&folder.0).unwrap().count(), 1);
    }

    /// Everything below this folder: what it is, where a link points and what is in a file
    fn all_in(folder: &Path) -> Vec<(PathBuf, String)> {
        let mut all = Vec::new();
        for entry in fs::read_dir(folder).unwrap() {
            let path = entry.unwrap().path();
            let meta = fs::symlink_metadata(&path).unwrap();
            if meta.is_dir() {
                all.extend(all_in(&path));
            }
            let content = match () {
                () if meta.is_symlink() => format!("link to {}", fs::read_link(&path).unwrap().display()),
                () if meta.is_dir() => "folder".into(),
                () => fs::read_to_string(&path).unwrap(),
            };
            all.push((path, content));
        }
        all.sort();
        all
    }

    /// An archive with these entries, which `tar` itself would not write like that: type, name, where it points
    fn crafted(entries: &[(u8, &str, &str)]) -> Vec<u8> {
        let mut tar = Vec::new();
        for (kind, name, target) in entries {
            let content: &[u8] = if *kind == b'0' { b"evil" } else { b"" };
            let mut block = [0_u8; 512];
            let mut put = |at: usize, text: &[u8]| block[at..at + text.len()].copy_from_slice(text);
            put(0, name.as_bytes());
            put(100, b"0000755\x000001750\x000001750\0");
            put(124, format!("{:011o}\x0000000000000\0        ", content.len()).as_bytes());
            put(156, &[*kind]);
            put(157, target.as_bytes());
            put(257, b"ustar\x0000");
            let sum: u32 = block.iter().map(|byte| u32::from(*byte)).sum();
            block[148..156].copy_from_slice(format!("{sum:06o}\0 ").as_bytes());
            tar.extend(block);
            tar.extend(content);
            tar.resize(tar.len().next_multiple_of(512), 0);
        }
        tar.resize(tar.len() + 1024, 0);
        let mut gzip = Command::new("gzip").stdin(Stdio::piped()).stdout(Stdio::piped()).spawn().unwrap();
        gzip.stdin.take().unwrap().write_all(&tar).unwrap();
        gzip.wait_with_output().unwrap().stdout
    }

    /// The program of Piper, but with this content and from this computer
    fn program(folder: &Folder, content: &[u8]) -> (Server, Part) {
        let server = Server::start(vec![("piper.tar.gz", content.to_vec())]);
        let part = Part { path: folder.0.join("piper"), is_archive: true, ..part(folder) };
        let part = server.serve(part, "piper.tar.gz", content);
        (server, part)
    }

    #[test]
    fn a_folder_of_someone_else_stays_as_it_is() {
        type Put = fn(&Path);
        let foreign: [(&str, Put); 4] = [
            ("folder", |path| {
                fs::create_dir(path).unwrap();
                fs::write(path.join("mice.conf"), "mine").unwrap();
            }),
            ("file", |path| fs::write(path, "mine").unwrap()),
            // Not even if stoop owns where it points
            ("link", |path| {
                let other = path.with_file_name("other");
                fs::create_dir(&other).unwrap();
                fs::write(other.join(MARKER), "").unwrap();
                std::os::unix::fs::symlink(&other, path).unwrap();
            }),
            ("marker that is a link", |path| {
                fs::create_dir(path).unwrap();
                std::os::unix::fs::symlink("/dev/null", path.join(MARKER)).unwrap();
            }),
        ];
        for (name, put) in foreign {
            let folder = Folder::create();
            let (server, part) = program(&folder, &archive("true"));
            put(&part.path);
            // The name that earlier versions unpacked into may also belong to someone else.
            fs::create_dir(folder.0.join("piper.new")).unwrap();
            fs::write(folder.0.join("piper.new/notes"), "also mine").unwrap();
            let before = all_in(&folder.0);
            let problem = part.download_while(|_| true).unwrap_err();
            assert!(problem.contains("is in the way. stoop did not create it"), "{name}: {problem}");
            assert_eq!(all_in(&folder.0), before, "{name}");
            // And nobody downloads 26 MB to find out.
            assert!(server.asked().is_empty(), "{name}");
        }
    }

    #[test]
    fn what_appears_during_the_download_also_stays() {
        let folder = Folder::create();
        let (_server, part) = program(&folder, &archive("true"));
        let mine = part.path.join("mice.conf");
        let put = |_| {
            let _ = fs::create_dir(&part.path);
            fs::write(&mine, "mine").unwrap();
            true
        };
        assert!(part.download_while(put).unwrap_err().contains("is in the way"));
        assert_eq!(fs::read_to_string(&mine).unwrap(), "mine");
        // Of the attempt, only the finished download is left.
        assert_eq!(fs::read_dir(&folder.0).unwrap().count(), 2);
    }

    #[test]
    fn an_archive_cannot_write_outside_of_its_folder() {
        let folder = (b'5', "piper/", "");
        let cases = [
            vec![folder, (b'0', "piper/../../evil", "")],
            vec![folder, (b'0', "../evil", "")],
            vec![folder, (b'0', "/tmp/stoop-evil", "")],
            vec![folder, (b'0', "evil", "")],
            vec![folder, (b'0', "piperevil/file", "")],
            vec![folder, (b'2', "piper/lib.so", "../../evil")],
            vec![folder, (b'2', "piper/lib.so", "/etc/passwd")],
            // Harmless one by one, but the second one goes through the first one.
            vec![folder, (b'2', "piper/a", "."), (b'2', "piper/b", "a/../..")],
            vec![folder, (b'1', "piper/lib.so", "../evil")],
            vec![folder, (b'1', "piper/lib.so", "/etc/passwd")],
            vec![folder, (b'6', "piper/pipe", "")],
            vec![(b'2', "piper", "elsewhere")],
            vec![(b'0', "piper", "")],
            vec![],
        ];
        for entries in cases {
            let above = Folder::create();
            let folder = Folder(above.0.join("models"));
            fs::create_dir(&folder.0).unwrap();
            fs::write(above.0.join("evil"), "mine").unwrap();
            let (_server, part) = program(&folder, &crafted(&entries));
            let problem = part.download_while(|_| true).unwrap_err();
            let is_empty = entries.is_empty();
            assert!(is_empty || problem.contains("the archive wants to write outside of its folder"), "{entries:?}: {problem}");
            // Neither the folder nor anything of the attempt, and nothing above it
            let names = |folder: &Path| fs::read_dir(folder).unwrap().map(|entry| entry.unwrap().file_name()).collect::<Vec<_>>();
            assert_eq!(names(&folder.0), ["piper.part"], "{entries:?}");
            assert!(names(&above.0).len() == 2 && fs::read_to_string(above.0.join("evil")).unwrap() == "mine", "{entries:?}");
        }
        assert!(!Path::new("/tmp/stoop-evil").exists());
        // A quote in a name does not hide what comes after it.
        for (line, is_fine) in [
            (r#"-rw-r--r-- 0/0 1 2023-11-14 20:09 "piper/a \" -> \"b""#, true),
            (r#"lrwxrwxrwx 0/0 0 2023-11-14 20:09 "piper/a\\" -> "../b""#, false),
            (r#"lrwxrwxrwx 0/0 0 2023-11-14 20:09 "piper/a\" -> \"b" -> "/b""#, false),
            (r#"lrwxrwxrwx 0/0 0 2023-11-14 20:09 "piper/a" -> "a.1""#, true),
            (r#"hrw-r--r-- 0/0 0 2023-11-14 20:09 "piper/a" link to "piper/b""#, true),
            (r#"hrw-r--r-- 0/0 0 2023-11-14 20:09 "piper/a" link to "b""#, false),
            ("", false),
        ] {
            assert_eq!(is_harmless(line, OsStr::new("piper")), is_fine, "{line}");
        }
    }

    #[test]
    fn an_own_folder_is_replaced_as_a_whole() {
        let folder = Folder::create();
        let (_server, part) = program(&folder, &archive("echo old"));
        assert_eq!(part.download_while(|_| true), Ok(()));
        assert!(is_own(&part.path));
        fs::write(part.path.join("left-over"), "old").unwrap();
        // As if the program had been lost
        fs::remove_file(part.path.join("piper")).unwrap();
        let (_server, new) = program(&folder, &archive("echo new"));
        assert_eq!(new.download_while(|_| true), Ok(()));
        assert!(fs::read_to_string(part.path.join("piper")).unwrap().contains("echo new"));
        assert!(is_own(&part.path) && !part.path.join("left-over").exists());
        assert_eq!(fs::read_dir(&folder.0).unwrap().count(), 1);
        // An update that fails leaves the old one alone.
        let before = all_in(&folder.0);
        let (_server, broken) = program(&folder, b"no archive");
        assert!(broken.download_while(|_| true).is_err());
        fs::remove_file(folder.0.join("piper.part")).unwrap();
        assert_eq!(all_in(&folder.0), before);
    }

    #[test]
    fn without_a_swap_the_old_folder_comes_back_after_a_failure() {
        let folder = Folder::create();
        let (to, staging) = (folder.0.join("piper"), folder.0.join("staging"));
        let new = staging.join("piper");
        for (path, content) in [(&to, "old"), (&new, "new")] {
            fs::create_dir_all(path).unwrap();
            fs::write(path.join("version"), content).unwrap();
        }
        assert!(replace_in_two_steps(&staging.join("gone"), &to).is_err());
        assert_eq!(fs::read_to_string(to.join("version")).unwrap(), "old");
        replace_in_two_steps(&new, &to).unwrap();
        assert_eq!(fs::read_to_string(to.join("version")).unwrap(), "new");
        assert_eq!(fs::read_to_string(staging.join("old/version")).unwrap(), "old");
    }

    #[test]
    fn nobody_can_look_into_an_unfinished_folder() {
        use std::os::unix::fs::PermissionsExt;
        let folder = Folder::create();
        let (one, other) = (Staging::beside(&folder.0.join("piper")).unwrap(), Staging::beside(&folder.0.join("piper")).unwrap());
        assert_ne!(one.0, other.0);
        assert_eq!(fs::metadata(&one.0).unwrap().permissions().mode() & 0o777, 0o700);
        drop((one, other));
        assert_eq!(fs::read_dir(&folder.0).unwrap().count(), 0);
    }

    #[test]
    fn a_link_with_the_name_of_the_download_is_not_followed() {
        type Put = fn(&Path, &Path);
        let puts: [(&str, Put); 4] = [
            ("link", |mine, name| std::os::unix::fs::symlink(mine, name).unwrap()),
            // Whoever follows this one creates a file.
            ("link to nothing", |mine, name| std::os::unix::fs::symlink(mine.with_file_name("nothing"), name).unwrap()),
            ("second name", |mine, name| fs::hard_link(mine, name).unwrap()),
            ("pipe", |_, name| assert!(Command::new("mkfifo").arg(name).status().unwrap().success())),
        ];
        let content = vec![7; 300_000];
        for (name, put) in puts {
            let folder = Folder::create();
            let server = Server::start(vec![("voice.onnx", content.clone())]);
            let part = server.serve(part(&folder), "voice.onnx", &content);
            let (mine, unfinished) = (folder.0.join("diary"), part.path.with_extension("part"));
            fs::write(&mine, "mine").unwrap();
            fs::create_dir(folder.0.join("models")).unwrap();
            put(&mine, &unfinished);
            let problem = part.download_while(|_| true).unwrap_err();
            assert!(problem.contains("is in the way"), "{name}: {problem}");
            assert!(fs::read_to_string(&mine).unwrap() == "mine" && !folder.0.join("nothing").exists(), "{name}");
            assert!(!part.path.exists() && fs::symlink_metadata(&unfinished).is_ok() && server.asked().is_empty(), "{name}");
        }
        // The same goes for the final name.
        let folder = Folder::create();
        let server = Server::start(vec![("voice.onnx", content.clone())]);
        let part = server.serve(part(&folder), "voice.onnx", &content);
        fs::create_dir(folder.0.join("models")).unwrap();
        std::os::unix::fs::symlink(folder.0.join("nothing"), &part.path).unwrap();
        assert!(part.download_while(|_| true).unwrap_err().contains("is in the way"));
        assert!(fs::symlink_metadata(&part.path).unwrap().is_symlink() && !folder.0.join("nothing").exists());
    }

    #[test]
    fn overwriting_an_already_hashed_chunk_invalidates_the_download() {
        let folder = Folder::create();
        let data = vec![3; CHUNK * 2];
        let server = Server::start(vec![("model", data.clone())]);
        let part = server.serve(part(&folder), "model", &data);
        let unfinished = part.path.with_extension("part");
        let result = part.download_while(|done| {
            if done > 0 {
                // Use the same inode and size. Let even a coarse filesystem clock advance.
                thread::sleep(Duration::from_millis(20));
                OpenOptions::new().write(true).open(&unfinished).unwrap().write_all(b"!").unwrap();
            }
            true
        });
        assert!(result.unwrap_err().contains("damaged"));
        assert!(!part.path.exists() && !unfinished.exists());
    }

    #[test]
    fn what_was_not_checked_is_not_published() {
        let (folder, content) = (Folder::create(), vec![7; 300_000]);
        let server = Server::start(vec![("voice.onnx", content.clone())]);
        let part = server.serve(part(&folder), "voice.onnx", &content);
        let unfinished = part.path.with_extension("part");
        // Another file takes the name while the right one is still being written.
        let swap = |_| {
            let _ = fs::remove_file(&unfinished);
            fs::write(&unfinished, "something else").unwrap();
            true
        };
        assert!(part.download_while(swap).unwrap_err().contains("took the place"));
        assert!(!part.path.exists() && fs::read_to_string(&unfinished).unwrap() == "something else");
    }

    #[test]
    fn two_downloads_never_write_into_the_same_file() {
        let (folder, content) = (Folder::create(), (0..3_000_000_u32).map(|n| n as u8).collect::<Vec<u8>>());
        let server = Server::start(vec![("voice.onnx", content.clone())]);
        let part = server.serve(part(&folder), "voice.onnx", &content);
        server.is_slow.store(true, Ordering::Relaxed);
        let start = |go_on: &Arc<AtomicBool>| {
            let (part, go_on) = (part.clone(), go_on.clone());
            thread::spawn(move || part.download(&go_on, |_| {}))
        };
        let (first, second) = (Arc::new(AtomicBool::new(true)), Arc::new(AtomicBool::new(true)));
        let old = start(&first);
        let len = || fs::metadata(part.path.with_extension("part")).map_or(0, |meta| meta.len());
        while len() < 1_500_000 {
            thread::sleep(Duration::from_millis(5));
        }
        let new = start(&second);
        thread::sleep(Duration::from_millis(100));
        // The second one waits, and does not even ask the server yet.
        assert_eq!((server.asked().len(), len()), (1, 1_500_000));
        first.store(false, Ordering::Relaxed);
        assert_eq!(old.join().unwrap(), Err("The download is paused".into()));
        server.is_slow.store(false, Ordering::Relaxed);
        assert_eq!(new.join().unwrap(), Ok(()));
        assert_eq!(server.asked(), [("voice.onnx".into(), 1_500_000)]);
        assert!(fs::read(&part.path).unwrap() == content);
    }

    #[test]
    fn a_stopped_download_does_not_wait_for_the_server() {
        // One says nothing at all, the other one stops in the middle of the file.
        let silent = TcpListener::bind("127.0.0.1:0").unwrap();
        let content = vec![7; 300_000];
        let server = Server::start(vec![("voice.onnx", content.clone())]);
        server.is_slow.store(true, Ordering::Relaxed);
        for is_silent in [true, false] {
            let folder = Folder::create();
            let mut part = server.serve(part(&folder), "voice.onnx", &content);
            if is_silent {
                part.url = format!("http://{}/voice.onnx", silent.local_addr().unwrap());
            }
            let go_on = Arc::new(AtomicBool::new(true));
            let (stop, path) = (go_on.clone(), part.path.clone());
            let download = thread::spawn(move || part.download(&go_on, |_| {}));
            thread::sleep(Duration::from_millis(200));
            assert!(!download.is_finished());
            let start = Instant::now();
            stop.store(false, Ordering::Relaxed);
            assert_eq!(download.join().unwrap(), Err("The download is paused".into()));
            assert!(start.elapsed() < Duration::from_secs(1), "{:?}", start.elapsed());
            assert!(!path.exists());
        }
        server.is_slow.store(false, Ordering::Relaxed);
    }

    #[test]
    fn a_stop_after_the_last_byte_still_counts() {
        // The file is complete, and the stop comes with the answer that says so.
        let content = archive("true");
        for is_archive in [false, true] {
            let folder = Folder::create();
            let listener = TcpListener::bind("127.0.0.1:0").unwrap();
            let url = format!("http://{}/file", listener.local_addr().unwrap());
            let part = Part { url, sha256: sha256(&content), path: folder.0.join("piper"), is_archive, ..part(&folder) };
            let unfinished = part.path.with_extension("part");
            fs::write(&unfinished, &content).unwrap();
            let go_on = Arc::new(AtomicBool::new(true));
            let stop = go_on.clone();
            thread::spawn(move || {
                let mut stream = listener.accept().unwrap().0;
                let _ = BufReader::new(stream.try_clone().unwrap()).lines().find(|line| line.as_ref().is_ok_and(String::is_empty));
                stop.store(false, Ordering::Relaxed);
                stream.write_all(b"HTTP/1.1 416 Range Not Satisfiable\r\nContent-Length: 0\r\n\r\n").unwrap();
            });
            assert_eq!(part.download(&go_on, |_| {}), Err("The download is paused".into()));
            assert!(!part.path.exists() && fs::read_dir(&folder.0).unwrap().count() == 1);
            // Also in every step after that
            let mut file = File::open(&unfinished).unwrap();
            assert!(super::sha256(&mut file, &go_on).is_err());
            assert!(unpack(&file, &part.path, &go_on, || Ok(())).is_err() && !part.path.exists());
            assert_eq!(fs::read_dir(&folder.0).unwrap().count(), 1);
        }
        // Nothing was wrong with it.
        let folder = Folder::create();
        let path = folder.0.join("archive");
        fs::write(&path, &content).unwrap();
        let go_on = AtomicBool::new(true);
        // The stop arrives when everything is unpacked, right before the folder gets its name.
        let last_moment = || {
            go_on.store(false, Ordering::Relaxed);
            Ok(())
        };
        assert!(unpack(&File::open(&path).unwrap(), &folder.0.join("piper"), &go_on, last_moment).is_err());
        assert_eq!(fs::read_dir(&folder.0).unwrap().count(), 1);
        go_on.store(true, Ordering::Relaxed);
        unpack(&File::open(&path).unwrap(), &folder.0.join("piper"), &go_on, || Ok(())).unwrap();
        assert!(is_own(&folder.0.join("piper")));
    }

    #[test]
    fn a_program_that_hangs_ends_with_the_download() {
        let folder = Folder::create();
        let go_on = Arc::new(AtomicBool::new(true));
        let stop = go_on.clone();
        let pid = folder.0.join("pid");
        let written = pid.clone();
        thread::spawn(move || {
            while fs::read_to_string(&written).unwrap_or_default().is_empty() {
                thread::sleep(Duration::from_millis(5));
            }
            stop.store(false, Ordering::Relaxed);
        });
        let start = Instant::now();
        assert!(run(Command::new("sh").args(["-c", "echo $$ > \"$0\"; exec sleep 60"]).arg(&pid), &go_on).is_err());
        assert!(start.elapsed() < Duration::from_secs(5));
        assert!(!Path::new(&format!("/proc/{}", fs::read_to_string(&pid).unwrap().trim())).exists());
        // A list that is too long is not cut off without a word.
        go_on.store(true, Ordering::Relaxed);
        assert!(run(Command::new("sh").args(["-c", "yes | head -c 2000000"]), &go_on).unwrap_err().to_string().contains("too much"));
    }

    /// The real archive, if it is already on this computer: STOOP_PIPER_ARCHIVE=piper.tar.gz cargo test -- --ignored
    #[test]
    #[ignore = "needs the archive of Piper in STOOP_PIPER_ARCHIVE"]
    fn the_real_archive_is_harmless() {
        let folder = Folder::create();
        let to = folder.0.join("piper");
        let archive = File::open(env::var_os("STOOP_PIPER_ARCHIVE").unwrap()).unwrap();
        unpack(&archive, &to, &AtomicBool::new(true), || Ok(())).unwrap();
        assert!(is_own(&to) && to.join("libonnxruntime.so").exists());
        assert!(Command::new(to.join("piper")).arg("--help").output().unwrap().status.success());
    }

    /// STOOP_MODELS=$(mktemp -d) cargo test -p stoop-ui -- --ignored
    #[test]
    #[ignore = "downloads 1 MB and needs STOOP_MODELS"]
    fn downloads_resumes_and_checks() {
        assert!(env::var_os("STOOP_MODELS").is_some() && !VAD.exists());
        let part = VAD.path().with_extension("part");
        assert_eq!(VAD.part().download_while(|done| done == 0), Err("The download is paused".into()));
        let paused = fs::metadata(&part).unwrap().len();
        let mut first = None;
        VAD.part().download_while(|done| *first.get_or_insert(done) == paused).unwrap();
        assert!(0 < paused && paused < VAD.bytes && VAD.exists() && !part.exists());
        // A damaged file never gets its name.
        fs::remove_file(VAD.path()).unwrap();
        fs::write(&part, vec![0; VAD.bytes as usize]).unwrap();
        assert!(VAD.part().download_while(|_| true).unwrap_err().contains("damaged"));
        assert!(!VAD.exists() && !part.exists());
    }
}
````
## 3. Instant Commands Table
Quellen: `agent/src/instant.ts`, `agent/test/instant.test.ts`
### 3.1 `COMMANDS`-Block verbatim
````typescript
const COMMANDS: Entry[] = [
  [scroll("down"), "Nach unten gescrollt.", "Scrolled down.", { de: ["runter", "weiter runter"], en: [] }],
  [scroll("up"), "Nach oben gescrollt.", "Scrolled up.", { de: ["hoch", "weiter hoch"], en: [] }],
  [scroll("down", PAGE), "Eine Seite nach unten.", "One page down.", { de: ["seite runter", "seite nach unten", "eine seite runter", "eine seite nach unten"], en: ["page down", "one page down"] }],
  [scroll("up", PAGE), "Eine Seite nach oben.", "One page up.", { de: ["seite hoch", "seite nach oben", "eine seite hoch", "eine seite nach oben"], en: ["page up", "one page up"] }],
  // Ctrl+Tab goes through the last used tabs in some browsers, this one always through their order.
  [key("ctrl+PageDown"), "Nächster Tab.", "Next tab.", { de: ["nächster tab", "nächsten tab", "zum nächsten tab"], en: ["next tab", "go to the next tab"] }],
  [key("ctrl+PageUp"), "Vorheriger Tab.", "Previous tab.", { de: ["vorheriger tab", "vorherigen tab", "voriger tab", "zum vorherigen tab"], en: ["previous tab", "go to the previous tab"] }],
  [key("ctrl+t"), "Neuer Tab.", "New tab.", { de: ["neuer tab", "neuen tab", "neuen tab öffnen", "öffne einen neuen tab"], en: ["new tab", "open a new tab"] }],
  // In a terminal Ctrl+R would search the history.
  [key("F5"), "Neu geladen.", "Reloaded.", { de: ["neu laden", "seite neu laden", "lade neu", "lade die seite neu", "aktualisieren"], en: ["reload", "refresh", "reload the page", "refresh the page"] }],
  [key("alt+Left"), "Zurück.", "Went back.", { de: ["zurück", "geh zurück", "gehe zurück", "seite zurück"], en: ["back", "go back"] }],
  [key("alt+Right"), "Vorwärts.", "Went forward.", { de: ["vorwärts", "geh vorwärts", "gehe vorwärts", "seite vor"], en: ["forward", "go forward"] }],
  [key("ctrl+f"), "Suche geöffnet.", "Opened the search.", { de: ["suchen", "suche öffnen"], en: ["find", "open search"] }],
  [key("ctrl+z"), "Rückgängig gemacht.", "Undone.", { de: ["rückgängig", "rückgängig machen", "mach das rückgängig"], en: ["undo", "undo that"] }],
  [key("ctrl+shift+z"), "Wiederholt.", "Redone.", { de: ["wiederholen", "wiederherstellen"], en: ["redo", "redo that"] }],
  [key("ctrl+plus"), "Vergrößert.", "Zoomed in.", { de: ["zoom rein", "rein zoomen", "reinzoomen", "zoome rein"], en: ["zoom in"] }],
  [key("ctrl+minus"), "Verkleinert.", "Zoomed out.", { de: ["zoom raus", "raus zoomen", "rauszoomen", "zoome raus"], en: ["zoom out"] }],
  [key("ctrl+0"), "Zoom zurückgesetzt.", "Zoom reset.", { de: ["zoom zurücksetzen"], en: ["zoom reset", "reset zoom", "reset the zoom"] }],
  // Ctrl+C would end the program that runs in a terminal. This copies there too.
  [key("ctrl+Insert"), "Kopiert.", "Copied.", { de: ["kopieren", "kopiere das", "kopier das"], en: ["copy", "copy that"] }],
  [key("ctrl+v"), "Eingefügt.", "Pasted.", { de: ["einfügen"], en: ["paste", "paste it"] }],
  [key("ctrl+a"), "Alles ausgewählt.", "Selected everything.", { de: ["alles auswählen", "alles markieren", "markiere alles", "wähle alles aus"], en: ["select all", "select everything"] }],
  [key("Escape"), "Escape gedrückt.", "Pressed Escape.", { de: [], en: ["escape", "esc"] }],
  [key("Enter"), "Enter gedrückt.", "Pressed Enter.", { de: ["eingabetaste"], en: ["enter"] }],
  [key("space"), "Leertaste gedrückt.", "Pressed Space.", { de: ["leertaste"], en: ["space"] }],
];
````
### 3.2 `pressed()`-Block verbatim (Modifier-/Key-Aliase)
````typescript
  return TABLE.get(text) ?? pressed(text);
}

/** "press ctrl+l", "drücke die Taste F5" or only "Strg+F". */
function pressed(text: string): Instant | null {
````
### 3.3 Grep: `LEAVES`, `Scope`, `all`/`scroll`, Höflichkeits-Präfixe/Suffixe, kanonische Modifier-Reihenfolge
````text
6: export type Action = { action: "scroll"; direction: "up" | "down" | "left" | "right"; amount: number } | { action: "key"; keys: string };
13: const scroll = (direction: "up" | "down" | "left" | "right", amount = HALF_PAGE): Action => ({ action: "scroll", direction, amount });
29:   // Ctrl+Tab goes through the last used tabs in some browsers, this one always through their order.
60:     for (const verb of ["scroll", "scrolle", "scrollen"]) {
75: const MODIFIERS: Record<string, string> = {
90: const LEAVES = /^(ctrl\+alt\+.*|super\+l)$/;
92: /** Which commands run at once, without the model. "scroll" is for a terminal: it has the focus, so keys would end up
94: export type Scope = "all" | "scroll";
97: export function at_once(task: string, scope: Scope = "all"): Instant | null {
99:   return command && (scope === "all" || command.action.action === "scroll") ? command : null;
105:     // How it is addressed, politeness and the full stop of a dictation change nothing.
106:     .replace(/^(hey |ok |okay )?stoop[,:.!]? /, "").replace(/^(bitte|please),? /, "").replace(/,? (bitte|please)[.!]?$/, "").replace(/ ?[.!]$/, "");
116:   if (!keys || !named && !keys.includes("+") || /^.$/.test(keys) || LEAVES.test(keys)) return null;
120: const modifier = (name: string) => (Object.hasOwn(MODIFIERS, name) ? MODIFIERS[name] : undefined);
125:   const last = parts.pop()!, modifiers = parts.map(modifier);
127:   if (!name || modifiers.some((one, i) => !one || modifiers.indexOf(one) !== i)) return null;
128:   // Always in the same order, so that the rules above recognize it.
129:   return [...["ctrl", "alt", "shift", "super"].filter((one) => modifiers.includes(one)), name].join("+");
````
### 3.4 Verbatim: `instant.ts`
````typescript
// Commands that need no model: "scroll down", "neuer Tab", "press ctrl+l". The whole text has to be such a command.
// Anything else, anything longer and anything unclear is a task for the model.
// What comes out here are ordinary actions. They go through the same rules, approvals and guard as those of a model.

/** Actions as the model would send them. A `scroll` has no place yet, it goes to the middle of the screen. */
export type Action = { action: "scroll"; direction: "up" | "down" | "left" | "right"; amount: number } | { action: "key"; keys: string };
/** `said` is the result for the user, in the language of the command. */
export type Instant = { action: Action; said: string };

type Entry = [action: Action, german: string, english: string, commands: { de: string[]; en: string[] }];

const HALF_PAGE = 5, PAGE = 10, BIT = 2;
const scroll = (direction: "up" | "down" | "left" | "right", amount = HALF_PAGE): Action => ({ action: "scroll", direction, amount });
const key = (keys: string): Action => ({ action: "key", keys });

/** For "scroll …", with every form of the direction. */
const WAYS: [direction: "up" | "down" | "left" | "right", german: string, english: string, words: { de: string[]; en: string[] }][] = [
  ["down", "Nach unten gescrollt.", "Scrolled down.", { de: ["runter", "nach unten", "herunter", "tiefer", "weiter runter", "weiter nach unten"], en: ["down", "further down"] }],
  ["up", "Nach oben gescrollt.", "Scrolled up.", { de: ["hoch", "nach oben", "rauf", "höher", "weiter hoch", "weiter nach oben"], en: ["up", "further up"] }],
  ["left", "Nach links gescrollt.", "Scrolled left.", { de: ["links", "nach links"], en: ["left", "to the left"] }],
  ["right", "Nach rechts gescrollt.", "Scrolled right.", { de: ["rechts", "nach rechts"], en: ["right", "to the right"] }],
];

const COMMANDS: Entry[] = [
  [scroll("down"), "Nach unten gescrollt.", "Scrolled down.", { de: ["runter", "weiter runter"], en: [] }],
  [scroll("up"), "Nach oben gescrollt.", "Scrolled up.", { de: ["hoch", "weiter hoch"], en: [] }],
  [scroll("down", PAGE), "Eine Seite nach unten.", "One page down.", { de: ["seite runter", "seite nach unten", "eine seite runter", "eine seite nach unten"], en: ["page down", "one page down"] }],
  [scroll("up", PAGE), "Eine Seite nach oben.", "One page up.", { de: ["seite hoch", "seite nach oben", "eine seite hoch", "eine seite nach oben"], en: ["page up", "one page up"] }],
  // Ctrl+Tab goes through the last used tabs in some browsers, this one always through their order.
  [key("ctrl+PageDown"), "Nächster Tab.", "Next tab.", { de: ["nächster tab", "nächsten tab", "zum nächsten tab"], en: ["next tab", "go to the next tab"] }],
  [key("ctrl+PageUp"), "Vorheriger Tab.", "Previous tab.", { de: ["vorheriger tab", "vorherigen tab", "voriger tab", "zum vorherigen tab"], en: ["previous tab", "go to the previous tab"] }],
  [key("ctrl+t"), "Neuer Tab.", "New tab.", { de: ["neuer tab", "neuen tab", "neuen tab öffnen", "öffne einen neuen tab"], en: ["new tab", "open a new tab"] }],
  // In a terminal Ctrl+R would search the history.
  [key("F5"), "Neu geladen.", "Reloaded.", { de: ["neu laden", "seite neu laden", "lade neu", "lade die seite neu", "aktualisieren"], en: ["reload", "refresh", "reload the page", "refresh the page"] }],
  [key("alt+Left"), "Zurück.", "Went back.", { de: ["zurück", "geh zurück", "gehe zurück", "seite zurück"], en: ["back", "go back"] }],
  [key("alt+Right"), "Vorwärts.", "Went forward.", { de: ["vorwärts", "geh vorwärts", "gehe vorwärts", "seite vor"], en: ["forward", "go forward"] }],
  [key("ctrl+f"), "Suche geöffnet.", "Opened the search.", { de: ["suchen", "suche öffnen"], en: ["find", "open search"] }],
  [key("ctrl+z"), "Rückgängig gemacht.", "Undone.", { de: ["rückgängig", "rückgängig machen", "mach das rückgängig"], en: ["undo", "undo that"] }],
  [key("ctrl+shift+z"), "Wiederholt.", "Redone.", { de: ["wiederholen", "wiederherstellen"], en: ["redo", "redo that"] }],
  [key("ctrl+plus"), "Vergrößert.", "Zoomed in.", { de: ["zoom rein", "rein zoomen", "reinzoomen", "zoome rein"], en: ["zoom in"] }],
  [key("ctrl+minus"), "Verkleinert.", "Zoomed out.", { de: ["zoom raus", "raus zoomen", "rauszoomen", "zoome raus"], en: ["zoom out"] }],
  [key("ctrl+0"), "Zoom zurückgesetzt.", "Zoom reset.", { de: ["zoom zurücksetzen"], en: ["zoom reset", "reset zoom", "reset the zoom"] }],
  // Ctrl+C would end the program that runs in a terminal. This copies there too.
  [key("ctrl+Insert"), "Kopiert.", "Copied.", { de: ["kopieren", "kopiere das", "kopier das"], en: ["copy", "copy that"] }],
  [key("ctrl+v"), "Eingefügt.", "Pasted.", { de: ["einfügen"], en: ["paste", "paste it"] }],
  [key("ctrl+a"), "Alles ausgewählt.", "Selected everything.", { de: ["alles auswählen", "alles markieren", "markiere alles", "wähle alles aus"], en: ["select all", "select everything"] }],
  [key("Escape"), "Escape gedrückt.", "Pressed Escape.", { de: [], en: ["escape", "esc"] }],
  [key("Enter"), "Enter gedrückt.", "Pressed Enter.", { de: ["eingabetaste"], en: ["enter"] }],
  [key("space"), "Leertaste gedrückt.", "Pressed Space.", { de: ["leertaste"], en: ["space"] }],
];

const TABLE = new Map<string, Instant>();
const add = (command: string, action: Action, said: string) => TABLE.set(command, { action, said });
for (const [action, german, english, { de, en }] of COMMANDS) {
  for (const command of de) add(command, action, german);
  for (const command of en) add(command, action, english);
}
for (const [direction, german, english, { de, en }] of WAYS) {
  for (const way of de) {
    for (const verb of ["scroll", "scrolle", "scrollen"]) {
      add(`${verb} ${way}`, scroll(direction), german);
      for (const bit of ["etwas", "ein bisschen", "ein wenig", "ein stück"]) add(`${verb} ${bit} ${way}`, scroll(direction, BIT), german);
    }
    add(`${way} scrollen`, scroll(direction), german);
  }
  for (const way of en) {
    add(`scroll ${way}`, scroll(direction), english);
    for (const bit of ["a bit", "a little", "a little bit"]) {
      add(`scroll ${way} ${bit}`, scroll(direction, BIT), english);
      add(`scroll ${bit} ${way}`, scroll(direction, BIT), english);
    }
  }
}

const MODIFIERS: Record<string, string> = {
  ctrl: "ctrl", control: "ctrl", strg: "ctrl", steuerung: "ctrl", alt: "alt", shift: "shift", umschalt: "shift", umschalttaste: "shift", super: "super", windows: "super",
};
/** Keys as they are said, and as stoopd knows them. */
const KEYS: Record<string, string> = {
  enter: "Enter", return: "Enter", eingabe: "Enter", eingabetaste: "Enter", escape: "Escape", esc: "Escape", tab: "Tab", tabulator: "Tab",
  space: "space", leertaste: "space", leerzeichen: "space", backspace: "BackSpace", rücktaste: "BackSpace", delete: "Delete", entf: "Delete", entfernen: "Delete",
  home: "Home", pos1: "Home", end: "End", ende: "End", insert: "Insert", einfg: "Insert",
  "page up": "PageUp", pageup: "PageUp", "bild hoch": "PageUp", "bild auf": "PageUp", "page down": "PageDown", pagedown: "PageDown", "bild runter": "PageDown", "bild ab": "PageDown",
  up: "Up", "arrow up": "Up", "up arrow": "Up", "pfeil hoch": "Up", "pfeil nach oben": "Up", down: "Down", "arrow down": "Down", "down arrow": "Down", "pfeil runter": "Down", "pfeil nach unten": "Down",
  left: "Left", "arrow left": "Left", "left arrow": "Left", "pfeil links": "Left", "pfeil nach links": "Left", right: "Right", "arrow right": "Right", "right arrow": "Right", "pfeil rechts": "Right", "pfeil nach rechts": "Right",
  plus: "plus", minus: "minus", ...Object.fromEntries(Array.from({ length: 12 }, (_, i) => [`f${i + 1}`, `F${i + 1}`])),
};

/** They leave the desktop session or lock it, so the model and the user should think twice. */
const LEAVES = /^(ctrl\+alt\+.*|super\+l)$/;

/** Which commands run at once, without the model. "scroll" is for a terminal: it has the focus, so keys would end up
 * there. */
export type Scope = "all" | "scroll";

/** The command that a task consists of, if it may run at once. Such a task needs no provider, no key and no consent. */
export function at_once(task: string, scope: Scope = "all"): Instant | null {
  const command = instant(task);
  return command && (scope === "all" || command.action.action === "scroll") ? command : null;
}

/** Returns `null` if the text is anything but exactly one such command. */
export function instant(task: string): Instant | null {
  const text = task.normalize("NFC").toLowerCase().replace(/\s+/g, " ").trim()
    // How it is addressed, politeness and the full stop of a dictation change nothing.
    .replace(/^(hey |ok |okay )?stoop[,:.!]? /, "").replace(/^(bitte|please),? /, "").replace(/,? (bitte|please)[.!]?$/, "").replace(/ ?[.!]$/, "");
  return TABLE.get(text) ?? pressed(text);
}

/** "press ctrl+l", "drücke die Taste F5" or only "Strg+F". */
function pressed(text: string): Instant | null {
  const german = text.match(/^drück(?:e|en)? (?:(?:auf )?(?:die )?(?:taste )?)(.+)$/), english = text.match(/^(?:press|hit) (?:the )?(.+?)(?: key)?$/);
  const named = german?.[1] ?? english?.[1];
  const keys = chord(named ?? text);
  // Without "press" only a shortcut is clear. A letter alone may be the beginning of a longer sentence.
  if (!keys || !named && !keys.includes("+") || /^.$/.test(keys) || LEAVES.test(keys)) return null;
  return { action: key(keys), said: german || !named && /strg|steuerung|umschalt/.test(text) ? `${keys} gedrückt.` : `Pressed ${keys}.` };
}

const modifier = (name: string) => (Object.hasOwn(MODIFIERS, name) ? MODIFIERS[name] : undefined);

function chord(text: string): string | null {
  // "ctrl++" is the plus key.
  const parts = text.replace(/\+ ?\+$/, "+plus").split(/ ?\+ ?| plus (?=.)/).map((part) => part.trim());
  const last = parts.pop()!, modifiers = parts.map(modifier);
  const name = Object.hasOwn(KEYS, last) ? KEYS[last] : /^[a-z0-9]$/.test(last) ? last : !parts.length && modifier(last) === "super" ? "super" : undefined;
  if (!name || modifiers.some((one, i) => !one || modifiers.indexOf(one) !== i)) return null;
  // Always in the same order, so that the rules above recognize it.
  return [...["ctrl", "alt", "shift", "super"].filter((one) => modifiers.includes(one)), name].join("+");
}
````
### 3.5 Verbatim: `instant.test.ts` (alle Unit-Testvektoren; fehlt die Datei, steht hier der Grep-Stand)
````typescript
import assert from "node:assert/strict";
import { suite, test } from "node:test";
import { setTimeout as sleep } from "node:timers/promises";
import { BLOCKED, KILLED } from "../src/daemon.ts";
import { at_once, instant } from "../src/instant.ts";
import { Pause, run, type Options, type Phase, type StepLog } from "../src/loop.ts";
import type { Provider } from "../src/provider.ts";
import { daemon, fail, reply, script, type Handler } from "./fake.ts";

const short = (text: string) => {
  const action = instant(text)?.action;
  return action && (action.action === "scroll" ? `${action.direction} ${action.amount}` : action.keys);
};

suite("erkennt", () => {
  for (const [what, texts] of Object.entries({
    "down 5": ["scroll runter", "Scroll runter.", "scrolle nach unten", "runter", "scroll tiefer", "scroll down", "Scroll down!", "  scroll   DOWN ", "Stoop, scroll runter", "bitte scroll runter", "scroll down please", "nach unten scrollen", "weiter runter"],
    "up 5": ["scroll hoch", "hoch", "scrolle nach oben", "scroll up"],
    "left 5": ["scroll links", "scroll nach links", "scroll left"],
    "right 5": ["scroll rechts", "scroll nach rechts", "scroll right"],
    "down 2": ["scroll etwas runter", "scrolle ein bisschen nach unten", "scroll down a bit", "scroll a little down"],
    "down 10": ["Seite runter", "page down", "eine Seite nach unten"],
    "up 10": ["Seite hoch", "page up"],
    "ctrl+PageDown": ["nächster Tab", "Nächster Tab.", "next tab"],
    "ctrl+PageUp": ["vorheriger Tab", "previous tab"],
    "ctrl+t": ["neuer Tab", "new tab", "Öffne einen neuen Tab"],
    F5: ["neu laden", "reload", "refresh", "press F5", "drücke F5", "drück auf die Taste F5"],
    "alt+Left": ["zurück", "back", "go back"],
    "alt+Right": ["vorwärts", "forward"],
    "ctrl+f": ["Strg+F", "strg + f", "Ctrl+F", "suchen", "find", "press ctrl+f", "drücke Strg plus F", "Steuerung+F"],
    "ctrl+z": ["rückgängig", "undo"],
    "ctrl+shift+z": ["wiederholen", "redo", "shift+ctrl+z"],
    "ctrl+plus": ["zoom rein", "zoom in", "ctrl++", "drücke Strg+Plus"],
    "ctrl+minus": ["zoom raus", "zoom out"],
    "ctrl+0": ["zoom reset", "Zoom zurücksetzen"],
    "ctrl+Insert": ["kopieren", "copy"],
    "ctrl+v": ["einfügen", "paste"],
    "ctrl+a": ["alles auswählen", "select all"],
    Escape: ["escape", "press Escape", "drücke Esc"],
    Enter: ["enter", "press enter", "drücke die Eingabetaste", "hit return"],
    space: ["space", "Leertaste", "press the space key"],
    Down: ["drücke Pfeil runter", "press down arrow"],
    PageDown: ["press page down", "drücke Bild runter"],
    super: ["press super"],
    Delete: ["press delete", "drücke Entf"],
  })) test(what, () => { for (const text of texts) assert.equal(short(text), what, text); });
  // The same letters, but written with separate accents, as some programs do.
  test("Umlaute aus zwei Zeichen", () => assert.equal(short("rückgängig".normalize("NFD")), "ctrl+z"));
});

test("alles andere bleibt eine Aufgabe für das Modell", () => {
  for (const text of [
    "", " ", ".", "scroll", "scroll runter und klick auf Einstellungen", "scroll down and click Settings", "scroll runter, dann hoch", "scroll runter bis zum Impressum",
    "scroll down to the comments", "scroll 3 mal runter", "scroll ganz nach unten", "scroll nicht runter", "don't scroll down", "suche nach Wetter", "suchen nach Wetter", "find the invoice",
    "find Anna", "neuer Tab mit Wikipedia", "open a new tab with Wikipedia", "nächster Tab bitte schließen", "zurück zur Startseite", "back to the inbox", "kopieren und einfügen", "copy the link",
    "kopiere die Datei", "wiederholen Sie das", "drücke auf Speichern", "drücke den Button OK", "press the button", "press Save", "press a", "press 5", "a", "shift", "ctrl", "press ctrl", "press shift",
    "press ctrl+", "press +", "press ctrl+ctrl+a", "press ctrl+a+b", "press foo+a", "press ctrl+foo", "press enter twice", "press enter and wait", "press constructor", "constructor+F5", "toString", "__proto__",
    "drücke Strg+Alt+Entf", "press ctrl+alt+F3", "press super+l", "stop", "stopp", "pause", "ja", "yes", "runterfahren", "hochladen", "zoom in on the map", "Leertaste drücken und halten", "enter my name",
    "Escape the building", "undo the last commit", "reload nginx", "rm -rf /", "press rm -rf /", "drücke\nEnter\nrm -rf /", "Task: scroll down",
  ]) assert.equal(instant(text), null, text);
});

/** A model that must not be asked, not even for a connection. */
const nobody: Provider = {
  host: "api.example.com", next: () => assert.fail("fragt das Modell"), preconnect: () => assert.fail("verbindet sich"), wait: () => assert.fail("fragt nach einem Platz"),
};
const screen = { "session.start": () => ({ width: 1600, height: 900 }) };

function start(from: Awaited<ReturnType<typeof daemon>>, task: string, more: Partial<Options> = {}) {
  const log: StepLog[] = [], phases: Phase[] = [];
  const outcome = run({
    task, daemon: from.daemon, provider: nobody, signal: new AbortController().signal, report: (step) => log.push(step), phase: (phase) => phases.push(phase),
    consent: () => assert.fail("fragt nach Zustimmung, obwohl nichts verschickt wird"), ...more,
  });
  return { outcome, log, phases };
}

test("läuft ohne Modell, ohne Bild und ohne Zustimmung", async (t) => {
  const fake = await daemon(t, screen);
  const { outcome, log, phases } = start(fake, "Scroll runter");
  assert.deepEqual(await outcome, { done: true, text: "Nach unten gescrollt." });
  assert.deepEqual(fake.calls, [
    { method: "session.start", params: {} }, { method: "input.pointer", params: { action: "scroll", x: 800, y: 450, dx: 0, dy: 5 } }, { method: "session.stop", params: {} },
  ]);
  assert.deepEqual([phases, log.map(({ actions, model_ms }) => [actions, model_ms])], [["looking", "acting"], [[[{ label: "Scroll down 5x", result: "Done." }], 0]]]);
  const keys = await daemon(t, screen);
  assert.deepEqual(await start(keys, "new tab").outcome, { done: true, text: "New tab." });
  assert.deepEqual(keys.calls[1], { method: "input.key", params: { keys: "ctrl+t" } });
});

suite("nur eine harmlose Taste läuft in einer Sitzung ohne Bild", () => {
  const only_input = { capture: false, input: true };
  /** Like stoopd: without a picture it does not know how big the screen is, and it cannot ask. */
  const strict = (): Record<string, Handler> => {
    let captures = true;
    return {
      "session.start": ({ capture = true }) => ((captures = capture) ? { width: 1600, height: 900, monitors: [] } : { width: null, height: null, monitors: [] }),
      "safety.confirm": () => (captures ? { allowed: true, changed: false } : fail(-32005, "Approvals need a session with capture and input")),
    };
  };
  const sessions = (fake: Awaited<ReturnType<typeof daemon>>) => fake.calls.filter(({ method }) => method === "session.start").map(({ params }) => params);

  test("ohne Rückfrage", async (t) => {
    for (const [task, access] of [["new tab", "safe"], ["press ctrl+l", "safe"], ["enter", "safe"], ["einfügen", "safe"], ["press super", "safe"], ["press ctrl+q", "full"], ["press delete", "full"]] as const) {
      const fake = await daemon(t, strict());
      assert.equal((await start(fake, task, { access }).outcome).done, true, task);
      assert.deepEqual(fake.calls.map(({ method, params }) => [method, method === "session.start" ? params : undefined]), [["session.start", only_input], ["input.key", undefined], ["session.stop", undefined]], task);
    }
  });

  test("auch nach einer Pause", async (t) => {
    // Paused before it starts, and right before the key.
    for (const early of [true, false]) {
      const pause = new Pause(), fake = await daemon(t, strict());
      let first = true;
      if (early) pause.begin();
      const { outcome } = start(fake, "press ctrl+l", { pause, phase: (phase) => {
        if (phase === "acting" && !early && first) (first = false, pause.begin());
        if (phase === "paused") setTimeout(() => pause.end(), 20);
      } });
      assert.equal((await outcome).done, true);
      assert.deepEqual([sessions(fake), fake.inputs()], [[only_input, only_input], ["input.key"]]);
    }
  });

  test("eine riskante behält Bild und Rückfrage, auch nach einer Pause", async (t) => {
    for (const [task, access] of [["press alt+f4", "safe"], ["press Delete", "safe"], ["press ctrl+q", "safe"], ["press ctrl+enter", "safe"], ["press shift+delete", "full"]] as const) {
      const fake = await daemon(t, strict());
      assert.equal((await start(fake, task, { access }).outcome).done, true, task);
      assert.deepEqual([sessions(fake), fake.calls.map(({ method }) => method)], [[{}], ["session.start", "safety.confirm", "input.key", "session.stop"]], task);
    }
    const pause = new Pause(), paused = await daemon(t, strict());
    pause.begin();
    assert.equal((await start(paused, "press Delete", { pause, phase: (phase) => { if (phase === "paused") setTimeout(() => pause.end(), 20); } }).outcome).done, true);
    assert.deepEqual([sessions(paused), paused.inputs()], [[{}, {}], ["input.key"]]);
  });

  test("Scrollen braucht die Größe des Bildschirms", async (t) => {
    const fake = await daemon(t, strict());
    assert.equal((await start(fake, "scroll down").outcome).done, true);
    assert.deepEqual([sessions(fake), fake.calls[1].params], [[{}], { action: "scroll", x: 800, y: 450, dx: 0, dy: 5 }]);
  });

  test("ein gewählter Bildschirm oder ein Fenster gilt weiter", async (t) => {
    for (const more of [{ monitor: 2 }, { monitor: "all" }, { window: true }] as Partial<Options>[]) {
      for (const task of ["press ctrl+l", "press Delete", "scroll down"]) {
        const fake = await daemon(t, strict());
        assert.equal((await start(fake, task, more).outcome).done, true);
        assert.deepEqual(sessions(fake), [more], task);
      }
    }
  });

  test("eine Aufgabe für das Modell bekommt immer Bilder", async (t) => {
    const fake = await daemon(t, strict()), model = script(reply("a", ["key", { keys: "Tab", critical: false }]), reply("fertig"));
    assert.equal((await start(fake, "Öffne den Rechner", { provider: model.provider, consent: () => {} }).outcome).done, true);
    assert.deepEqual(sessions(fake), [{}]);
  });
});

test("dauert vom Befehl bis zur Eingabe unter 100 ms", async (t) => {
  const fake = await daemon(t, screen), times: number[] = [];
  for (let i = 0; i < 20; i++) {
    const begin = performance.now();
    assert.equal((await start(fake, "scroll down").outcome).done, true);
    times.push(performance.now() - begin);
  }
  const median = times.toSorted((a, b) => a - b)[10];
  t.diagnostic(`Median ${median.toFixed(1)} ms gegen den nachgebauten Daemon`);
  assert.ok(median < 100, `${median} ms`);
});

test("es gelten dieselben Rückfragen wie für ein Modell", async (t) => {
  for (const [task, access, asks] of [["press delete", "safe", true], ["press ctrl+q", "safe", true], ["press alt+F4", "safe", true], ["press ctrl+enter", "safe", true], ["press shift+delete", "full", true], ["press ctrl+q", "full", false], ["enter", "safe", false]] as const) {
    for (const allowed of [true, false]) {
      const fake = await daemon(t, { ...screen, "safety.confirm": () => ({ allowed, changed: false }) });
      const { outcome } = start(fake, task, { access });
      const ran = allowed || !asks;
      assert.equal((await outcome).done, ran, task);
      assert.deepEqual(fake.calls.map(({ method }) => method), ["session.start", ...(asks ? ["safety.confirm"] : []), ...(ran ? ["input.key"] : []), "session.stop"], task);
    }
  }
});

suite("eine Pause, während ein Sofortbefehl fragt", () => {
  const methods = (fake: Awaited<ReturnType<typeof daemon>>) => fake.calls.map(({ method }) => method);

  test("hält die Eingabe zurück, und das alte Ja gilt danach nicht mehr", async (t) => {
    for (const again of [true, false]) {
      const pause = new Pause(), answers = [true, again];
      const fake = await daemon(t, { ...screen, "safety.confirm": () => {
        if (answers.length === 2) pause.begin();
        return { allowed: answers.shift(), changed: false };
      } });
      const { outcome, phases, log } = start(fake, "press delete", { pause, provider: undefined });
      await sleep(60);
      // The desktop belongs to the user now.
      assert.deepEqual([methods(fake), phases.at(-1), log.length], [["session.start", "safety.confirm", "session.stop"], "paused", 0]);
      pause.end();
      assert.deepEqual(await outcome, again ? { done: true, text: "Pressed Delete." } : { done: false, text: "Not done, because you declined." });
      assert.deepEqual(methods(fake).slice(3), ["session.start", "safety.confirm", ...(again ? ["input.key"] : []), "session.stop"]);
      assert.deepEqual([answers, log.length], [[], 1]);
    }
  });

  test("fällt auch auf, wenn sie bei der Antwort schon vorbei ist", async (t) => {
    const pause = new Pause(), before: number[] = [];
    const fake = await daemon(t, { ...screen, "safety.confirm": () => {
      before.push(fake.inputs().length);
      if (before.length === 1) (pause.begin(), pause.end());
      return { allowed: true, changed: false };
    } });
    assert.equal((await start(fake, "press delete", { pause }).outcome).done, true);
    assert.deepEqual([before, fake.inputs()], [[0, 0], ["input.key"]]);
  });

  test("ändert nichts an einem Nein", async (t) => {
    const pause = new Pause(), fake = await daemon(t, { ...screen, "safety.confirm": () => (pause.begin(), { allowed: false, changed: false }) });
    assert.deepEqual(await start(fake, "press delete", { pause }).outcome, { done: false, text: "Not done, because you declined." });
    assert.deepEqual(methods(fake), ["session.start", "safety.confirm", "session.stop"]);
  });

  test("zählt auch noch direkt vor der Eingabe, und ein Abbruch beendet sie", async (t) => {
    for (const cancels of [false, true]) {
      const pause = new Pause(), stop = new AbortController(), fake = await daemon(t, screen);
      let first = true;
      const { outcome } = start(fake, "enter", { pause, signal: stop.signal, phase: (phase) => {
        if (phase === "acting" && first) (first = false, pause.begin());
      } });
      outcome.catch(() => {});
      await sleep(40);
      assert.deepEqual(methods(fake), ["session.start", "session.stop"]);
      if (cancels) stop.abort(new Error("cancelled"));
      else pause.end();
      if (cancels) await assert.rejects(outcome);
      else assert.equal((await outcome).done, true);
      assert.deepEqual(fake.inputs(), cancels ? [] : ["input.key"]);
    }
  });
});

test("Schutz und Not-Aus des Daemons gelten auch hier, und das Modell springt nicht ein", async (t) => {
  const refuse = (code: number, message: string): Record<string, Handler> => ({ ...screen, "input.key": () => fail(code, message) });
  const blocked = await daemon(t, refuse(BLOCKED, "Blocked by the hard guard"));
  assert.deepEqual(await start(blocked, "einfügen").outcome, { done: false, text: "Blocked by the hard guard" });
  await assert.rejects(start(await daemon(t, refuse(KILLED, "locked")), "enter").outcome, { code: KILLED });
  const broken = await daemon(t, refuse(-32005, "no keyboard"));
  assert.deepEqual(await start(broken, "enter").outcome, { done: false, text: "Failed: no keyboard" });
  for (const fake of [blocked, broken]) assert.equal(fake.calls.at(-1)!.method, "session.stop");
});

test("im Terminal läuft nur das Scrollen so, denn Tasten träfen das Terminal selbst", async (t) => {
  const fake = await daemon(t, screen), model = script(reply("fertig"));
  assert.equal((await start(fake, "scroll down", { instant: "scroll" }).outcome).done, true);
  assert.deepEqual(await start(fake, "copy", { instant: "scroll", provider: model.provider, consent: () => {} }).outcome, { done: true, text: "fertig" });
  assert.equal(model.seen.length, 1);
});

test("braucht keinen Anbieter, und ohne einen läuft auch nichts anderes", async (t) => {
  const fake = await daemon(t, screen);
  assert.deepEqual(await start(fake, "Scroll runter", { provider: undefined }).outcome, { done: true, text: "Nach unten gescrollt." });
  assert.deepEqual(await start(fake, "press ctrl+t", { provider: undefined }).outcome, { done: true, text: "Pressed ctrl+t." });
  // Whatever belongs to the model stops before a session, a picture or the question for consent.
  const quiet = await daemon(t, screen);
  for (const [task, scope] of [["Öffne den Rechner", "all"], ["copy", "scroll"]] as const) {
    assert.equal(at_once(task, scope), null);
    await assert.rejects(start(quiet, task, { provider: undefined, instant: scope }).outcome, /needs a model provider/);
  }
  assert.deepEqual(quiet.calls, []);
  assert.ok(at_once("copy") && at_once("scroll down", "scroll"));
});

test("Rückfragen, Schutz, Not-Aus und Abbruch gelten auch ohne Anbieter", async (t) => {
  for (const allowed of [true, false]) {
    const fake = await daemon(t, { ...screen, "safety.confirm": () => ({ allowed, changed: false }) });
    assert.equal((await start(fake, "press delete", { provider: undefined }).outcome).done, allowed);
    assert.deepEqual(fake.calls.map(({ method }) => method), ["session.start", "safety.confirm", ...(allowed ? ["input.key"] : []), "session.stop"]);
  }
  const blocked = await daemon(t, { ...screen, "input.key": () => fail(BLOCKED, "Blocked by the hard guard") });
  assert.deepEqual(await start(blocked, "einfügen", { provider: undefined }).outcome, { done: false, text: "Blocked by the hard guard" });
  await assert.rejects(start(await daemon(t, { ...screen, "session.start": () => fail(KILLED, "locked") }), "enter", { provider: undefined }).outcome, { code: KILLED });
  const stop = new AbortController(), cancelled = await daemon(t, screen);
  stop.abort(new Error("cancelled"));
  await assert.rejects(start(cancelled, "enter", { provider: undefined, signal: stop.signal }).outcome, /cancelled/);
  assert.deepEqual(cancelled.calls, []);
});

test("wartet, bis das Fenster zur Seite gegangen ist, und achtet auf Pause und Abbruch", async (t) => {
  const fake = await daemon(t, screen), begin = performance.now();
  await start(fake, "enter", { settle_ms: 80 }).outcome;
  assert.ok(performance.now() - begin >= 79);

  const pause = new Pause(), held = await daemon(t, screen);
  pause.begin();
  const { outcome } = start(held, "enter", { pause });
  await sleep(40);
  assert.deepEqual(held.calls.map(({ method }) => method), ["session.start", "session.stop"]);
  pause.end();
  assert.equal((await outcome).done, true);
  assert.deepEqual(held.calls.map(({ method }) => method).slice(2), ["session.start", "input.key", "session.stop"]);

  const stop = new AbortController(), cancelled = await daemon(t, screen);
  const late = start(cancelled, "enter", { settle_ms: 1000, signal: stop.signal }).outcome;
  setTimeout(() => stop.abort(new Error("cancelled")), 20);
  await assert.rejects(late);
  assert.deepEqual(cancelled.inputs(), []);
});
````
## 4. MCP 6-Tool & CLI Surface Table
Quellen: `agent/src/mcp.ts`, `cli.ts`, `control.ts`, `mcp-jobs.ts`, Tests `agent/test/{mcp,cli,control}.test.ts`
### 4.1 MCP-Tool-Namen (Grep `name:` in `mcp.ts`)
````text
11: const byJob = { ...empty, properties: { job_id: { ...nonempty, description: "Exact ID returned by stoop_run_task." } } };
14:     name: "stoop_run_task",
15:     description: "Control the GNOME desktop. One task at a time. Model tasks send screenshots to the selected provider after human consent. Instant commands need no key or screenshot. Human approvals and the hard guard remain in force. Never supply secrets.",
19:         task: { ...nonempty, description: "A desktop task or instant command, e.g. scroll down." },
20:         access: { type: "string", enum: ["safe", "full"], default: "safe", description: "Safe asks before critical actions. Full reduces prompts, including for some shortcuts." },
21:         provider: { type: "string", enum: PROVIDERS, description: "Override the configured provider for this task." },
22:         turbo: { type: "boolean", description: "Use Gemini when true. Do not combine true with provider." },
23:         monitor: { oneOf: [{ type: "integer", minimum: 1, maximum: 99 }, { type: "string", const: "all" }], description: "Monitor from the left, or all monitors." },
24:         window: { type: "boolean", default: false, description: "Require a single shared window. Keys still go to the focused window." },
25:         wait: { type: "boolean", default: true, description: "Wait for the result, or return a job_id for polling and cancellation." },
33:   { name: "stoop_task_status", description: "Read the current or last task, steps and outcome without screenshots. An ID must match.", inputSchema: byJob },
34:   { name: "stoop_cancel_task", description: "Cancel the running task and release input and capture without locking stoopd. An ID must match.", inputSchema: byJob },
35:   { name: "stoop_kill", description: "Emergency stop for all stoopd input, including other clients. Locks stoopd. Only a human can unlock in the terminal or control center.", inputSchema: empty },
36:   { name: "stoop_status", description: "Read stoopd state and this server's current or last task without starting a session.", inputSchema: empty },
37:   { name: "stoop_providers", description: "Read providers, active selection, key presence and screenshot consent. Never returns credentials or connects to a provider.", inputSchema: empty },
93:         return success(id, { protocolVersion: negotiated, capabilities: { tools: {} }, serverInfo: { name: "stoop", version: version() } });
````
Geparste `name:`-Werte in `mcp.ts`: `['stoop_run_task', 'stoop_task_status', 'stoop_cancel_task', 'stoop_kill', 'stoop_status', 'stoop_providers', 'stoop']`
### 4.2 `unlock`-Prüfung im MCP-Katalog

**Bestätigt: KEIN `unlock`-Tool im MCP-Katalog.** Die 6 Tools sind `stoop_run_task`, `stoop_task_status`, `stoop_cancel_task`, `stoop_kill`, `stoop_status`, `stoop_providers` (der siebte `name: "stoop"`-Wert ist der Servername, kein Tool). Einziger `unlock`-Treffer in `mcp.ts` ist der Beschreibungstext von `stoop_kill` (Zeile 35) — kein Tool-Eintrag:

````text
  { name: "stoop_kill", description: "Emergency stop for all stoopd input, including other clients. Locks stoopd. Only a human can unlock in the terminal or control center.", inputSchema: empty },
````

`unlock`-Grep über `cli.ts`/`control.ts`/`mcp-jobs.ts`:

````text
7: const COMMANDS = ["demo", "doctor", "status", "providers", "unlock", "kill", "mcp"] as const;
36:   unlock                lift that lock again, asks in the terminal
1: // `stoop status`, `stoop unlock` and `stoop kill`: talking to a stoopd that is already running. None of them starts one.
27:   const text = state === "killed" ? `killed (${killed_by}). Run "stoop unlock" to lift the lock.` : state === "not running" ? `${state}. It starts by itself with the next task.` : state;
32: export async function unlock(agrees?: (question: string) => Promise<boolean>, path = socket()): Promise<Said> {
38:     if (!agrees) return { text: `stoopd is locked by the kill switch (${killed_by}). Run "stoop unlock" in a terminal, a human has to confirm it.`, code: 1 };
39:     if (!await agrees(`The kill switch was used (${killed_by}) and stoopd is locked. Unlock it?`)) return { text: "Still locked.", code: 1 };
41:     return { text: "Unlocked. The next task may start.", code: 0 };
63:       return { text: "Kill switch: all input has stopped and stoopd is locked. \"stoop unlock\" lifts the lock.", code: 0 };
132:           job.error = "Kill switch activated. Only a human can unlock stoopd.";
````

### 4.3 CLI: `HELP`-Text (Block + Grep) / Flags / `--yes` / Exit-Codes
`HELP` verbatim:
````text
stoop: a computer-use agent for GNOME Wayland

Usage: stoop [options] "Open the calculator"
       stoop <command>

Commands:
  demo                  watch a dry run: no key, no network, no mouse, no screenshot
  doctor [--json]       check this computer: GNOME, portal, PipeWire, stoopd, keys
  status [--json]       is stoopd ready, busy, killed or not running?
  providers [--json]    model providers, which one is active, what is missing
  mcp [--yes]           local MCP server on stdio. --yes permits provider screenshots only
  kill                  kill switch: stop all input at once and lock stoopd
  unlock                lift that lock again, asks in the terminal

Options for a task:
  --turbo               the fastest model (Gemini 3.5 Flash-Lite)
  --provider <name>     deepseek, gemini or custom, for this task only
  --access <mode>       safe (default) asks before anything critical,
                        full only before deleting, paying and risky commands
  --monitor <n|all>     share monitor 1, 2 ... from left to right, or all of them.
                        Without it, the one you pick in GNOME's dialog
  --window              share one window only. If GNOME gives anything else,
                        nothing starts. Keys still go to the focused window
  --yes                 agree that screenshots go to the model provider
                        (asked once per provider). Never answers an approval prompt
  --                    everything after it is the task

  -h, --help            show this help
  -V, --version         show the version

Examples:
  stoop doctor
  stoop --demo
  stoop "Turn on dark mode"
  stoop --provider gemini --access full "Sort my downloads by date"

Safety: every step sends a screenshot to the model provider, so close what it
should not see. Ctrl+C, "stoop kill" or the GNOME sharing icon stop everything.
Catastrophic commands are blocked by stoopd, whatever you allow.

Your keys belong in ~/.config/stoop/.env. More: https://github.com/kingpinisroot/stoop
````
````text
24: export const HELP = `stoop: a computer-use agent for GNOME Wayland
34:   mcp [--yes]           local MCP server on stdio. --yes permits provider screenshots only
47:   --yes                 agree that screenshots go to the model provider
73: export function parse(argv: string[]): Command {
77:   for (let i = 0; i < argv.length; i++) {
78:     const word = argv[i];
89:       const text = attached ?? argv[++i];
97:       const text = attached ?? argv[++i] ?? "";
107:     else if (name === "--yes") found.yes = true;
117:     const extra = [...given].find((name) => name !== "--demo" && !(name === "--json" && reports) && !(name === "--yes" && command === "mcp"));
````
`--yes`-Grep über `mcp.ts`/`control.ts`/`mcp-jobs.ts`:
````text
(no matches)
(no matches)
62: const HOW = "Agree in the control center or start stoop mcp with --yes.";
````
Exit-Code-Grep:
````text
(no matches)
(no matches)
7: /** What is said in the terminal, and the exit code. */
````
### 4.4 Verbatim: `mcp.ts`
````typescript
// MCP over stdio. Each line stands alone, so cancellation can overtake a waiting call.
import { createInterface } from "node:readline";
import { PROVIDERS, version } from "./cli.ts";
import type { Consents } from "./consent.ts";
import { jobs, toolFailure } from "./mcp-jobs.ts";
import type { Providers } from "./providers.ts";

const VERSIONS = ["2025-11-25", "2025-06-18", "2025-03-26", "2024-11-05"];
const empty = { type: "object", properties: {}, additionalProperties: false };
const nonempty = { type: "string", minLength: 1, pattern: "\\S" };
const byJob = { ...empty, properties: { job_id: { ...nonempty, description: "Exact ID returned by stoop_run_task." } } };
const tools = [
  {
    name: "stoop_run_task",
    description: "Control the GNOME desktop. One task at a time. Model tasks send screenshots to the selected provider after human consent. Instant commands need no key or screenshot. Human approvals and the hard guard remain in force. Never supply secrets.",
    inputSchema: {
      ...empty, required: ["task"],
      properties: {
        task: { ...nonempty, description: "A desktop task or instant command, e.g. scroll down." },
        access: { type: "string", enum: ["safe", "full"], default: "safe", description: "Safe asks before critical actions. Full reduces prompts, including for some shortcuts." },
        provider: { type: "string", enum: PROVIDERS, description: "Override the configured provider for this task." },
        turbo: { type: "boolean", description: "Use Gemini when true. Do not combine true with provider." },
        monitor: { oneOf: [{ type: "integer", minimum: 1, maximum: 99 }, { type: "string", const: "all" }], description: "Monitor from the left, or all monitors." },
        window: { type: "boolean", default: false, description: "Require a single shared window. Keys still go to the focused window." },
        wait: { type: "boolean", default: true, description: "Wait for the result, or return a job_id for polling and cancellation." },
      },
      not: { anyOf: [
        { required: ["monitor", "window"], properties: { window: { const: true } } },
        { required: ["provider", "turbo"], properties: { turbo: { const: true } } },
      ] },
    },
  },
  { name: "stoop_task_status", description: "Read the current or last task, steps and outcome without screenshots. An ID must match.", inputSchema: byJob },
  { name: "stoop_cancel_task", description: "Cancel the running task and release input and capture without locking stoopd. An ID must match.", inputSchema: byJob },
  { name: "stoop_kill", description: "Emergency stop for all stoopd input, including other clients. Locks stoopd. Only a human can unlock in the terminal or control center.", inputSchema: empty },
  { name: "stoop_status", description: "Read stoopd state and this server's current or last task without starting a session.", inputSchema: empty },
  { name: "stoop_providers", description: "Read providers, active selection, key presence and screenshot consent. Never returns credentials or connects to a provider.", inputSchema: empty },
];

type Fields = Record<string, unknown>;
type Id = string | number;
const object = (value: unknown): value is Fields => typeof value === "object" && !!value && !Array.isArray(value);
const string = (value: unknown): value is string => typeof value === "string" && !!value.trim();
const identifier = (value: unknown): value is Id => typeof value === "string" || Number.isSafeInteger(value);
const error = (id: Id | null, code: number, message: string) => ({ jsonrpc: "2.0", id, error: { code, message } });
const success = (id: Id, result: object) => ({ jsonrpc: "2.0", id, result });

function call(server: ReturnType<typeof jobs>, id: Id, { name, arguments: args = {} }: Fields) {
  const tool = tools.find((tool) => tool.name === name);
  if (!tool || !object(args) || Object.keys(args).some((key) => !Object.hasOwn(tool.inputSchema.properties, key))) return;
  const { task, access, provider, monitor, window, turbo, wait, job_id } = args;
  if (job_id !== undefined && !string(job_id)) return;
  switch (name) {
    case "stoop_run_task":
      if (!string(task) || access !== undefined && access !== "safe" && access !== "full"
        || provider !== undefined && (!string(provider) || !PROVIDERS.includes(provider))
        || monitor !== undefined && monitor !== "all" && (typeof monitor !== "number" || !Number.isInteger(monitor) || monitor < 1 || monitor > 99)
        || turbo !== undefined && typeof turbo !== "boolean" || window !== undefined && typeof window !== "boolean"
        || wait !== undefined && typeof wait !== "boolean" || window && monitor !== undefined || turbo && provider) return;
      return server.start({ task: task.trim(), access, provider, monitor, window, turbo, wait }, id);
    case "stoop_task_status": return server.status(job_id);
    case "stoop_cancel_task": return server.cancel(job_id);
    case "stoop_kill": return server.kill();
    case "stoop_status": return server.daemon();
    case "stoop_providers": return server.providers();
  }
}

export function protocol(server: ReturnType<typeof jobs>) {
  let negotiated: string | undefined, ready = false;
  async function handle(message: unknown) {
    if (!object(message) || message.jsonrpc !== "2.0" || !string(message.method)
      || "result" in message || "error" in message) return error(null, -32600, "Invalid Request");
    const { method, id, params = {} } = message;
    if (id === undefined) {
      // Notifications never execute tools, even if they look like tools/call.
      if (object(params)) {
        if (method === "notifications/initialized" && negotiated) ready = true;
        if (method === "notifications/cancelled") server.cancelRequest(params.requestId);
      }
      return;
    }
    if (!identifier(id)) return error(null, -32600, "Invalid Request");
    const invalid = error(id, -32602, "Invalid params");
    if (!object(params) || "_meta" in params && !object(params._meta)) return invalid;
    switch (method) {
      case "initialize": {
        const { protocolVersion, capabilities, clientInfo } = params;
        if (!string(protocolVersion) || !object(capabilities) || !object(clientInfo)
          || !string(clientInfo.name) || typeof clientInfo.version !== "string") return invalid;
        if (negotiated) return error(id, -32600, "Already initialized");
        negotiated = VERSIONS.includes(protocolVersion) ? protocolVersion : VERSIONS[0];
        return success(id, { protocolVersion: negotiated, capabilities: { tools: {} }, serverInfo: { name: "stoop", version: version() } });
      }
      case "ping": return success(id, {});
      case "tools/list":
      case "tools/call": {
        if (!ready) return error(id, -32600, "Initialize the MCP session first");
        if (method === "tools/list") return params.cursor === undefined ? success(id, { tools }) : invalid;
        try {
          const result = await call(server, id, params);
          return result ? success(id, result) : invalid;
        } catch {
          return success(id, toolFailure());
        }
      }
      default: return error(id, -32601, "Method not found");
    }
  }

  return async (line: string) => {
    let message: unknown;
    try {
      message = JSON.parse(line);
    } catch {
      return error(null, -32700, "Parse error");
    }
    // Only the March 2025 revision requires JSON-RPC batches.
    if (negotiated === "2025-03-26" && Array.isArray(message) && message.length) {
      const replies = (await Promise.all(message.map(handle))).filter(Boolean);
      return replies.length ? replies : undefined;
    }
    return handle(message);
  };
}

export async function mcp(providers: Providers, consents: Consents, yes: boolean): Promise<number> {
  const server = jobs(providers, consents, yes), receive = protocol(server);
  const lines = createInterface({ input: process.stdin, crlfDelay: Infinity });
  const pending = new Set<Promise<void>>();
  const signals = ["SIGINT", "SIGTERM", "SIGHUP"] as const;
  const stop = () => lines.close();
  const closed = new Promise<void>((resolve) => lines.once("close", resolve));
  for (const signal of signals) process.on(signal, stop);
  process.stdout.on("error", stop);
  lines.on("error", stop);
  lines.on("line", (line) => {
    const work = receive(line).then((reply) => {
      if (reply && process.stdout.writable) process.stdout.write(JSON.stringify(reply) + "\n");
    }).catch(stop).finally(() => pending.delete(work));
    pending.add(work);
  });
  await closed;
  process.stdin.destroy();
  await server.close();
  await Promise.all(pending);
  for (const signal of signals) process.off(signal, stop);
  return 0;
}
````
### 4.5 Verbatim: `cli.ts`
````typescript
// The command line of `stoop`: what is an option, what is a command and what is the task.
import { readFileSync } from "node:fs";
import { join } from "node:path";
import type { Access } from "./tools.ts";

export const PROVIDERS = ["deepseek", "gemini", "custom"];
const COMMANDS = ["demo", "doctor", "status", "providers", "unlock", "kill", "mcp"] as const;

export type Command = {
  name: "help" | "version" | "run" | (typeof COMMANDS)[number];
  /** Machine-readable output, for the commands that only report something */
  json: boolean;
  task: string;
  turbo: boolean;
  provider?: string;
  access: Access;
  /** Counted from 1, from left to right */
  monitor?: number | "all";
  window: boolean;
  /** Agrees that screenshots go to the provider. It never answers an approval prompt. */
  yes: boolean;
};

export const HELP = `stoop: a computer-use agent for GNOME Wayland

Usage: stoop [options] "Open the calculator"
       stoop <command>

Commands:
  demo                  watch a dry run: no key, no network, no mouse, no screenshot
  doctor [--json]       check this computer: GNOME, portal, PipeWire, stoopd, keys
  status [--json]       is stoopd ready, busy, killed or not running?
  providers [--json]    model providers, which one is active, what is missing
  mcp [--yes]           local MCP server on stdio. --yes permits provider screenshots only
  kill                  kill switch: stop all input at once and lock stoopd
  unlock                lift that lock again, asks in the terminal

Options for a task:
  --turbo               the fastest model (Gemini 3.5 Flash-Lite)
  --provider <name>     deepseek, gemini or custom, for this task only
  --access <mode>       safe (default) asks before anything critical,
                        full only before deleting, paying and risky commands
  --monitor <n|all>     share monitor 1, 2 ... from left to right, or all of them.
                        Without it, the one you pick in GNOME's dialog
  --window              share one window only. If GNOME gives anything else,
                        nothing starts. Keys still go to the focused window
  --yes                 agree that screenshots go to the model provider
                        (asked once per provider). Never answers an approval prompt
  --                    everything after it is the task

  -h, --help            show this help
  -V, --version         show the version

Examples:
  stoop doctor
  stoop --demo
  stoop "Turn on dark mode"
  stoop --provider gemini --access full "Sort my downloads by date"

Safety: every step sends a screenshot to the model provider, so close what it
should not see. Ctrl+C, "stoop kill" or the GNOME sharing icon stop everything.
Catastrophic commands are blocked by stoopd, whatever you allow.

Your keys belong in ~/.config/stoop/.env. More: https://github.com/kingpinisroot/stoop`;

/** Something on the command line that makes no sense. */
export class Usage extends Error {
  constructor(message: string) {
    super(`${message}\nRun "stoop --help" for all options.`);
  }
}

export function parse(argv: string[]): Command {
  const found: Command = { name: "run", json: false, task: "", turbo: false, access: "safe", window: false, yes: false };
  const words: string[] = [], given = new Set<string>();
  let command: string | undefined, is_literal = false;
  for (let i = 0; i < argv.length; i++) {
    const word = argv[i];
    if (is_literal || !is_option(word)) {
      words.push(word);
      continue;
    }
    if (word === "--") {
      is_literal = true;
      continue;
    }
    const [name, ...rest] = word.split("="), attached = rest.length ? rest.join("=") : undefined;
    const value = (allowed: string[]) => {
      const text = attached ?? argv[++i];
      if (text === undefined || !allowed.includes(text)) throw new Usage(`${name} needs one of: ${allowed.join(", ")}.`);
      return text;
    };
    given.add(name);
    if (name === "--provider") found.provider = value(PROVIDERS);
    else if (name === "--access") found.access = value(["safe", "full"]) as Access;
    else if (name === "--monitor") {
      const text = attached ?? argv[++i] ?? "";
      if (!/^([1-9]\d?|all)$/.test(text)) throw new Usage("--monitor needs a number from 1, or all.");
      found.monitor = text === "all" ? text : Number(text);
    } else if (attached !== undefined) throw new Usage(`Unknown option ${word}.`);
    else if (name === "--help" || name === "-h") return { ...found, name: "help" };
    else if (name === "--version" || name === "-V") return { ...found, name: "version" };
    else if (name === "--demo") command = "demo";
    else if (name === "--json") found.json = true;
    else if (name === "--turbo") found.turbo = true;
    else if (name === "--window") found.window = true;
    else if (name === "--yes") found.yes = true;
    else throw new Usage(`Unknown option ${word}. If it belongs to the task, write -- in front of the task.`);
  }
  // Only a word of its own is a command. "kill the terminal" in quotes is a task.
  if (!is_literal && !command && (COMMANDS as readonly string[]).includes(words[0])) command = words.shift();
  if (command) {
    if (words.length) throw new Usage(`"stoop ${command}" takes no task. If you meant one, put it in quotes: stoop "${[command, ...words].join(" ")}"`);
    // In an emergency nobody should have to fight with options.
    if (command === "kill") return { ...found, name: command };
    const reports = ["doctor", "status", "providers"].includes(command);
    const extra = [...given].find((name) => name !== "--demo" && !(name === "--json" && reports) && !(name === "--yes" && command === "mcp"));
    if (extra) throw new Usage(`"stoop ${command}" does not know ${extra}.`);
    return { ...found, name: command as Command["name"] };
  }
  found.task = words.join(" ").trim();
  if (!found.task) throw new Usage("Tell stoop what to do, for example: stoop \"Open the calculator\"");
  if (found.json) throw new Usage("--json must come first and alone. Then the task arrives on stdin, see the README.");
  if (found.turbo && found.provider) throw new Usage("--turbo is Gemini already. Use either --turbo or --provider.");
  if (found.window && found.monitor !== undefined) throw new Usage("Use either --window or --monitor.");
  return found;
}

/** A minus sign in front of a number belongs to the task. */
const is_option = (word: string) => /^-[^\d\s]/.test(word) && !/\s/.test(word.split("=")[0]);

/** From package.json, which is one folder higher in the source than in what is installed. */
export function version(): string {
  const root = join(import.meta.dirname, import.meta.filename.endsWith(".ts") ? "../.." : "..");
  return JSON.parse(readFileSync(join(root, "package.json"), "utf8")).version;
}
````
### 4.6 Verbatim: `control.ts`
````typescript
// `stoop status`, `stoop unlock` and `stoop kill`: talking to a stoopd that is already running. None of them starts one.
import { readFileSync, readdirSync, statSync } from "node:fs";
import { join } from "node:path";
import { setTimeout as sleep } from "node:timers/promises";
import { Daemon, socket, type Status } from "./daemon.ts";

/** What is said in the terminal, and the exit code. */
export type Said = { text: string; code: number };
export type Report = { state: "ready" | "busy" | "killed" | "not running"; killed_by: string | null; version: string | null };

/** The kill switch has to work even if the daemon hangs, so nothing waits longer than this for an answer. */
const PATIENCE = 1000;

export async function report(path = socket()): Promise<Report> {
  const daemon = await Daemon.connect(path).catch(() => null);
  if (!daemon) return { state: "not running", killed_by: null, version: null };
  try {
    const { state, killed_by, version } = await within(daemon.call<Status & { version?: string }>("daemon.hello"));
    return { state: state === "killed" ? "killed" : state === "idle" ? "ready" : "busy", killed_by, version: version ?? null };
  } finally {
    daemon.close();
  }
}

export async function status(json: boolean, path?: string): Promise<Said> {
  const found = await report(path), { state, killed_by } = found;
  const text = state === "killed" ? `killed (${killed_by}). Run "stoop unlock" to lift the lock.` : state === "not running" ? `${state}. It starts by itself with the next task.` : state;
  return { text: json ? JSON.stringify(found) : text, code: state === "ready" || state === "busy" ? 0 : 1 };
}

/** `agrees` asks a human. Without one, the lock stays. */
export async function unlock(agrees?: (question: string) => Promise<boolean>, path = socket()): Promise<Said> {
  const daemon = await Daemon.connect(path).catch(() => null);
  if (!daemon) return { text: "stoopd is not running, so there is no lock.", code: 0 };
  try {
    const { state, killed_by } = await within(daemon.call<Status>("daemon.hello"));
    if (state !== "killed") return { text: "stoopd is not locked.", code: 0 };
    if (!agrees) return { text: `stoopd is locked by the kill switch (${killed_by}). Run "stoop unlock" in a terminal, a human has to confirm it.`, code: 1 };
    if (!await agrees(`The kill switch was used (${killed_by}) and stoopd is locked. Unlock it?`)) return { text: "Still locked.", code: 1 };
    await within(daemon.call("daemon.reset"));
    return { text: "Unlocked. The next task may start.", code: 0 };
  } finally {
    daemon.close();
  }
}

/** A separate connection can interrupt even a pending approval on the task socket. */
export async function cancel(path = socket()) {
  const daemon = await Daemon.connect(path);
  try {
    await within(daemon.call("safety.cancel"));
  } finally {
    daemon.close();
  }
}

/** Asks the daemon to stop. If it does not answer, its signal does the same without the socket. */
export async function kill(path = socket(), processes = "/proc"): Promise<Said> {
  const daemon = await Daemon.connect(path).catch(() => null);
  if (daemon) {
    try {
      await within(daemon.call("safety.kill"));
      return { text: "Kill switch: all input has stopped and stoopd is locked. \"stoop unlock\" lifts the lock.", code: 0 };
    } catch {
      // It hangs or the connection broke. The signal is left.
    } finally {
      daemon.close();
    }
  }
  const pids = daemons(processes);
  for (const pid of pids) process.kill(pid, "SIGUSR1");
  if (pids.length) return { text: `Kill switch: stoopd did not answer, so it got the signal SIGUSR1 (process ${pids.join(", ")}).`, code: 0 };
  return { text: "stoopd is not running, so nothing can act on the desktop.", code: 0 };
}

/** Every stoopd of this user and this desktop session. */
function daemons(processes: string): number[] {
  return readdirSync(processes).filter((name) => /^\d+$/.test(name)).filter((pid) => {
    try {
      const folder = join(processes, pid);
      if (statSync(folder).uid !== process.getuid!() || readFileSync(join(folder, "comm"), "utf8").trim() !== "stoopd") return false;
      // Another desktop session of the same user has its own daemon, and its own kill switch.
      const runtime = readFileSync(join(folder, "environ"), "utf8").split("\0").find((entry) => entry.startsWith("XDG_RUNTIME_DIR="));
      return !runtime || runtime === `XDG_RUNTIME_DIR=${process.env.XDG_RUNTIME_DIR}`;
    } catch {
      return false; // It just ended.
    }
  }).map(Number);
}

async function within<T>(answer: Promise<T>): Promise<T> {
  const late = new AbortController();
  try {
    return await Promise.race([answer, sleep(PATIENCE, undefined, { signal: late.signal }).then(() => { throw new Error("stoopd does not answer"); })]);
  } finally {
    late.abort();
  }
}
````
### 4.7 Verbatim: `mcp-jobs.ts`
````typescript
// One desktop at a time. Only the current or most recent task lives in memory.
import { randomUUID } from "node:crypto";
import { mkdirSync } from "node:fs";
import { join } from "node:path";
import { check, ConsentNeeded, recipient, type Consents, type Recipient } from "./consent.ts";
import { cancel, kill, report } from "./control.ts";
import { BLOCKED, BUSY, CANCELLED, KILLED, openDaemon, RpcError, type Daemon } from "./daemon.ts";
import { at_once } from "./instant.ts";
import { run, type Outcome, type Phase, type StepLog } from "./loop.ts";
import { STATE, type Providers } from "./providers.ts";
import type { Access } from "./tools.ts";

type Task = {
  task: string; access?: Access; provider?: string; turbo?: boolean;
  monitor?: number | "all"; window?: boolean; wait?: boolean;
};

type State = "running" | "done" | "stopped" | "cancelled" | "killed" | "error";
type Job = {
  job_id: string; state: State; phase: Phase | "starting" | null;
  task: string; access: Access; provider: string;
  steps: Pick<StepLog, "step" | "actions" | "total_ms" | "tokens">[];
  total_ms: number; tokens: StepLog["tokens"];
  outcome: Outcome | null; error: string | null; consent_required?: Recipient;
};
type Active = {
  job: Job; stop: AbortController; daemon?: Daemon;
  finished: Promise<void>; stopping?: Promise<boolean>; killed?: boolean; waiting?: string | number;
};

function result(structuredContent: object, isError = false) {
  // Snapshot before another call in the same batch can change the job.
  const text = JSON.stringify(structuredContent);
  return { content: [{ type: "text", text }], structuredContent: JSON.parse(text), isError };
}
const failed = (error: string) => result({ error }, true);

// Never forward HTTP error bodies or arbitrary exception messages. A provider can
// echo its Authorization header even in a successful response.
function redact(text: string) {
  for (const key of [process.env.DEEPSEEK_API_KEY, process.env.GEMINI_API_KEY, process.env.STOOP_CUSTOM_KEY]) {
    if (key?.trim()) text = text.replaceAll(key.trim(), "[redacted]");
  }
  return text.replace(/data:image\/[^;\s]+;base64,[a-z0-9+/=]+/gi, "[image]");
}

function record(job: Job, { step, actions, total_ms, tokens }: StepLog) {
  const counts = { input: 0, cached: 0, output: 0 };
  for (const name of ["input", "cached", "output"] as const) {
    if (Number.isSafeInteger(tokens[name]) && tokens[name] >= 0) counts[name] = tokens[name];
    job.tokens[name] += counts[name];
  }
  job.steps.push({
    step, total_ms, tokens: counts,
    actions: actions.map(({ label, result }) => ({
      label: label.startsWith("Type into ") ? "Type text" : redact(label).slice(0, 160),
      result: redact(result).slice(0, 200),
    })),
  });
}

const HOW = "Agree in the control center or start stoop mcp with --yes.";

export function jobs(providers: Providers, consents: Consents, yes: boolean) {
  const lifetime = new AbortController();
  let active: Active | undefined, last: Job | undefined, killing: ReturnType<typeof kill> | undefined;

  async function start({ task, access = "safe", provider: wanted, turbo, window, monitor, wait = true }: Task, request: string | number) {
    if (active) return result({ error: "Another task is running.", job_id: active.job.job_id }, true);
    if (killing) return failed("The kill switch is being activated.");
    const job: Job = {
      job_id: randomUUID(), state: "running", phase: "starting", task, access, provider: "instant",
      steps: [], total_ms: 0, tokens: { input: 0, cached: 0, output: 0 }, outcome: null, error: null,
    };
    last = job;
    const current: Active = { job, stop: new AbortController(), finished: Promise.resolve(), waiting: wait ? request : undefined };
    active = current;
    current.finished = perform();
    if (!wait && job.state === "running") return result({ job_id: job.job_id, state: job.state });
    await current.finished;
    return result(job, job.state !== "done");

    async function perform() {
      const start = performance.now(), { signal } = current.stop;
      let opened: Awaited<ReturnType<typeof openDaemon>> | undefined;
      try {
        const profile = turbo === undefined ? undefined : turbo ? "turbo" : "";
        const instant = at_once(task);
        if (!instant) job.provider = wanted ?? (turbo ? "gemini" : "default");
        const selected = instant ? undefined : providers.get(profile, wanted);
        if (selected) {
          job.provider = selected.choice;
          // Even a background start must report missing consent to its caller.
          const to = recipient(selected.choice, selected.provider);
          if (to && !yes && !consents.has(to)) throw new ConsentNeeded(to, HOW);
        }
        job.task = redact(task);
        mkdirSync(STATE, { recursive: true, mode: 0o700 });
        opened = await openDaemon(join(STATE, "stoopd.log"), lifetime.signal);
        signal.throwIfAborted();
        current.daemon = opened.daemon;
        const outcome = await run({
          task, access, monitor, window, signal, daemon: opened.daemon, provider: selected?.provider,
          consent: (provider) => check(consents, recipient(job.provider, provider), HOW, () => yes),
          phase: (phase) => job.phase = phase,
          report: (step) => record(job, step),
        });
        if (signal.aborted) return;
        job.outcome = { done: outcome.done, text: redact(outcome.text) };
        job.state = outcome.done ? "done" : "stopped";
      } catch (error) {
        const code = error instanceof RpcError ? error.code : undefined;
        if (code === KILLED) current.killed = true;
        if (current.killed || signal.aborted) return;
        job.state = code === CANCELLED ? "cancelled" : "error";
        if (error instanceof ConsentNeeded) {
          job.consent_required = { provider: error.recipient.provider, host: redact(error.recipient.host) };
          job.error = redact(error.message);
        } else if (code === BUSY) job.error = "stoopd is busy.";
        else if (code === BLOCKED) job.error = "Blocked by the hard guard.";
        else if (!opened) {
          const missing = error instanceof Error && /^(DEEPSEEK|GEMINI)_API_KEY is missing\./.exec(error.message);
          if (missing) {
            job.provider = missing[1].toLowerCase();
            job.error = `No API key configured for ${job.provider}.`;
          } else job.error = "Cannot start. Check stoop_providers and stoop_status.";
        } else job.error = "Task failed. Check the provider and stoopd.";
      } finally {
        if (current.stopping) await current.stopping;
        if (current.killed) {
          job.state = "killed";
          job.error = "Kill switch activated. Only a human can unlock stoopd.";
        } else if (signal.aborted || job.state === "cancelled") {
          job.state = "cancelled";
          job.error = "Cancelled.";
        }
        job.task = redact(task);
        job.total_ms = Math.round(performance.now() - start);
        job.phase = null;
        opened?.close();
        providers.close();
        active = undefined;
      }
    }
  }

  // Interrupt a stuck session.start, safety.confirm or session.stop as well as a model request.
  function interrupt(current: Active, emergency = false) {
    if (emergency) current.killed = true;
    current.stop.abort();
    current.stopping ??= (async () => {
      try {
        if (killing) await killing;
        else if (current.daemon) await cancel();
        return true;
      } catch {
        return false;
      } finally {
        current.daemon?.close();
      }
    })();
    return current.stopping;
  }

  return {
    start,
    cancelRequest(id: unknown) {
      if (active && active.waiting !== undefined && active.waiting === id) void interrupt(active);
    },
    status(id?: string) {
      if (!last || id !== undefined && last.job_id !== id) return failed("No matching task.");
      return result(last);
    },
    async cancel(id?: string) {
      const current = active;
      if (!current || id !== undefined && current.job.job_id !== id) return failed("No matching running task.");
      const confirmed = await interrupt(current);
      await current.finished;
      return confirmed ? result(current.job) : failed("Task interrupted, but stoopd did not confirm cancellation. Use stoop_kill.");
    },
    async kill() {
      const current = active;
      killing ??= kill().finally(() => killing = undefined);
      if (current) void interrupt(current, true);
      const answer = await killing;
      await current?.finished;
      return result({ message: answer.text, job: current?.job ?? null });
    },
    async daemon() {
      const { state } = await report();
      return result({ state, job: last ?? null });
    },
    providers() {
      const found = providers.describe(consents).map(({ name, active, key, consent, host }) =>
        ({ name, active, key, consent, host: host && redact(host) }));
      return result({ providers: found, active: found.find(({ active }) => active)?.name ?? null });
    },
    async close() {
      const current = active;
      if (current) {
        void interrupt(current);
        if (!current.daemon) lifetime.abort();
        await current.finished;
      }
      lifetime.abort();
      providers.close();
    },
  };
}

export const toolFailure = () => failed("Operation failed. Check stoopd and the provider configuration.");
````
### 4.8 Verbatim: `agent/test/mcp.test.ts`
````typescript
import assert from "node:assert/strict";
import { spawn } from "node:child_process";
import { once } from "node:events";
import { existsSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, rmSync } from "node:fs";
import { createServer as http, type ServerResponse } from "node:http";
import { createServer, type Socket } from "node:net";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { createInterface } from "node:readline";
import { test, type TestContext } from "node:test";
import { setTimeout as sleep } from "node:timers/promises";
import { version } from "../src/cli.ts";
import { Consents } from "../src/consent.ts";
import { BLOCKED, KILLED } from "../src/daemon.ts";
import { jobs } from "../src/mcp-jobs.ts";
import { protocol } from "../src/mcp.ts";
import { Providers } from "../src/providers.ts";

const hello = (protocolVersion = "2025-03-26") => ({ protocolVersion, capabilities: {}, clientInfo: { name: "test", version: "1" } });
const request = (id: number | string | undefined, method: string, params?: object) => ({ jsonrpc: "2.0", id, method, params });
const scratch = (t: TestContext) => {
  const dir = mkdtempSync(join(tmpdir(), "stoop-mcp-"));
  t.after(() => rmSync(dir, { recursive: true, force: true }));
  return dir;
};

test("protocol negotiation, notifications, batches and JSON-RPC error codes", async (t) => {
  const dir = scratch(t);
  const server = jobs(new Providers(join(dir, ".env")), new Consents(join(dir, "consent")), false);
  t.after(() => server.close());
  for (const wanted of ["2024-11-05", "2025-03-26", "2025-06-18", "2025-11-25", "unknown"]) {
    const receive = protocol(server);
    const send = async (value: unknown): Promise<any> => receive(JSON.stringify(value));
    assert.deepEqual(await receive("{"), { jsonrpc: "2.0", id: null, error: { code: -32700, message: "Parse error" } });
    for (const invalid of [null, [], 1, {}, { id: 1, method: "ping" }, { ...request(1, "ping"), id: null }, request(1.5, "ping")]) {
      assert.equal((await send(invalid)).error.code, -32600);
    }
    assert.equal((await send(request(0, "initialize", {}))).error.code, -32602);
    assert.deepEqual((await send(request("init", "initialize", hello(wanted)))).result, {
      capabilities: { tools: {} }, protocolVersion: wanted === "unknown" ? "2025-11-25" : wanted, serverInfo: { name: "stoop", version: version() },
    });
    assert.equal((await send(request(1, "tools/list"))).error.code, -32600);
    assert.equal(await send(request(undefined, "notifications/initialized")), undefined);
    assert.equal(await send(request(undefined, "tools/call", { name: "stoop_run_task", arguments: { task: "scroll down" } })), undefined);
    assert.equal((await send(request(2, "unknown"))).error.code, -32601);
    assert.deepEqual(await send(request(3, "ping")), { jsonrpc: "2.0", id: 3, result: {} });
    if (wanted === "2025-03-26") {
      assert.deepEqual(await send([request(undefined, "notice"), request(4, "ping")]), [{ jsonrpc: "2.0", id: 4, result: {} }]);
    }
    assert.equal((await send(request(5, "tools/call", { name: "stoop_task_status" }))).result.isError, true);
  }
  assert.deepEqual(readdirSync(dir), []);
});

const SECRET = "fake-api-key-DONT-LEAK-123456";
const SCREEN = "VEhJU19JU19BX1NDUkVFTg==";
async function until(condition: () => boolean) {
  for (let i = 0; i < 500 && !condition(); i++) await sleep(5);
  assert.ok(condition(), "Timed out waiting for the fake peer.");
}

type Options = { yes?: boolean; env?: NodeJS.ProcessEnv; answers?: Record<string, object | null>; offline?: boolean };

/** A real stdio client and Unix socket. A null answer leaves that RPC pending until disconnect. */
async function client(t: TestContext, { yes, env, answers = {}, offline }: Options = {}) {
  const dir = scratch(t), calls: string[] = [], sessions: object[] = [], sockets = new Set<Socket>();
  let locked = false;
  const defaults: Record<string, object> = {
    "session.start": { width: 1600, height: 900 },
    "capture.screenshot": { mime: "image/png", data: SCREEN, width: 1600, height: 900, image_width: 800, image_height: 450, capture_ms: 4, encode_ms: 1 },
  };
  if (!offline) {
    mkdirSync(join(dir, "stoopd"));
    const daemon = createServer((socket) => {
      sockets.add(socket);
      socket.on("close", () => sockets.delete(socket));
      createInterface({ input: socket }).on("line", (line) => {
        const { method, params, id } = JSON.parse(line);
        calls.push(method);
        if (method === "session.start") sessions.push(params);
        if (method === "safety.kill") locked = true;
        const answer = method === "daemon.hello" ? { state: locked ? "killed" : "idle", killed_by: null }
          : locked && method === "session.start" ? { code: KILLED, message: "locked" }
          : method in answers ? answers[method] : defaults[method] ?? {};
        if (answer === null) return;
        const body = "code" in answer ? { error: answer } : { result: answer };
        socket.write(JSON.stringify({ jsonrpc: "2.0", id, ...body }) + "\n");
      });
    }).listen(join(dir, "stoopd/daemon.sock"));
    await once(daemon, "listening");
    t.after(() => {
      sockets.forEach((socket) => socket.destroy());
      daemon.close();
    });
  }
  const child = spawn(process.execPath, [join(import.meta.dirname, "../src/main.ts"), "mcp", ...(yes ? ["--yes"] : [])], {
    env: { HOME: dir, XDG_CONFIG_HOME: dir, XDG_STATE_HOME: dir, XDG_RUNTIME_DIR: dir, ...env },
    stdio: "pipe",
  });
  const exit = once(child, "close");
  t.after(async () => {
    if (child.exitCode === null && !child.signalCode) child.kill("SIGKILL");
    await exit;
  });
  let id = 0, errors = "";
  child.stderr.setEncoding("utf8").on("data", (chunk) => errors += chunk);
  const pending = new Map<number, (reply: any) => void>();
  createInterface({ input: child.stdout }).on("line", (line) => {
    assert.ok(!line.includes(SECRET) && !line.includes(SCREEN));
    const reply = JSON.parse(line);
    assert.equal(reply.jsonrpc, "2.0");
    assert.ok(pending.has(reply.id), "Unsolicited output on stdout");
    pending.get(reply.id)!(reply);
    pending.delete(reply.id);
  });
  const rpc = (method: string, params?: object) => new Promise<any>((resolve) => {
    pending.set(++id, resolve);
    child.stdin.write(JSON.stringify(request(id, method, params)) + "\n");
  });
  const notify = (method: string, params?: object) => child.stdin.write(JSON.stringify(request(undefined, method, params)) + "\n");
  const tool = async (name: string, args: object = {}, isError = false) => {
    const { result, error } = await rpc("tools/call", { name, arguments: args });
    assert.equal(error, undefined);
    assert.equal(result.isError, isError, JSON.stringify(result));
    assert.deepEqual(result.content, [{ type: "text", text: JSON.stringify(result.structuredContent) }]);
    return result.structuredContent;
  };
  const end = async (signal?: NodeJS.Signals) => {
    if (signal) child.kill(signal);
    else child.stdin.end();
    assert.deepEqual(await exit, [0, null]);
    assert.equal(errors, "");
    assert.equal(pending.size, 0);
    await until(() => !sockets.size);
    if (existsSync(join(dir, "stoop"))) assert.ok(!readdirSync(join(dir, "stoop")).some((file) => file.endsWith(".jsonl")));
  };
  assert.equal((await rpc("initialize", hello())).result.serverInfo.name, "stoop");
  notify("notifications/initialized");
  assert.deepEqual((await rpc("ping")).result, {});
  return { dir, rpc, tool, end, calls, sessions, notify, id: () => id };
}

test("stdio catalog and strict validation reject unsafe options, notifications and unlock", { timeout: 10000 }, async (t) => {
  const c = await client(t, { offline: true });
  const { tools } = (await c.rpc("tools/list")).result;
  assert.deepEqual(tools.map((tool: any) => tool.name).sort(), ["stoop_cancel_task", "stoop_kill", "stoop_providers", "stoop_run_task", "stoop_status", "stoop_task_status"]);
  assert.ok(tools.every((tool: any) => tool.inputSchema.additionalProperties === false && tool.description));
  const run = tools.find((tool: any) => tool.name === "stoop_run_task").inputSchema;
  assert.deepEqual([run.required, run.properties.access.default, run.properties.wait.default], [["task"], "safe", true]);
  const invalid = async (name: string, args: unknown) => assert.equal((await c.rpc("tools/call", { name, arguments: args })).error.code, -32602);
  for (const args of [null, [], {}, { task: "   " }, { task: 1 }]) await invalid("stoop_run_task", args);
  for (const bad of [{ access: "root" }, { provider: "unknown" }, { turbo: true, provider: "custom" }, { turbo: 1 }, { yes: true }, { consent: true },
    { window: true, monitor: "all" }, { window: "yes" }, { wait: null }, ...[0, -1, 1.5, "1", false, 100].map((monitor) => ({ monitor }))]) {
    await invalid("stoop_run_task", { task: "test", ...bad });
  }
  for (const name of ["stoop_task_status", "stoop_cancel_task"]) {
    await invalid(name, { job_id: " " });
    await invalid(name, { job_id: 1 });
  }
  for (const name of ["stoop_providers", "stoop_status", "stoop_kill"]) await invalid(name, { unknown: true });
  await invalid("stoop_unlock", {});
  assert.deepEqual(await c.tool("stoop_status"), { state: "not running", job: null });
  await c.end();
});

test("keyless instant commands, safety.confirm despite --yes, hard guard even with full access", { timeout: 10000 }, async (t) => {
  const c = await client(t, { yes: true, answers: {
    "safety.confirm": { allowed: false, changed: false },
    "input.key": { code: BLOCKED, message: "Blocked by the hard guard." },
  } });
  const missing = await c.tool("stoop_run_task", { task: "Open files", wait: false }, true);
  assert.deepEqual([missing.provider, missing.state], ["deepseek", "error"]);
  assert.match(missing.error, /No API key/);
  assert.deepEqual(c.calls, []);
  const job = await c.tool("stoop_run_task", { task: "scroll down", monitor: 2, wait: true });
  assert.deepEqual([job.access, job.state, job.provider, job.outcome.text], ["safe", "done", "instant", "Scrolled down."]);
  assert.deepEqual([job.steps[0].step, job.steps[0].actions, job.tokens], [1, [{ label: "Scroll down 5x", result: "Done." }], { input: 0, output: 0, cached: 0 }]);
  assert.ok(job.steps[0].total_ms >= 0 && job.total_ms >= job.steps[0].total_ms);
  assert.deepEqual(await c.tool("stoop_task_status", { job_id: job.job_id }), job);
  assert.deepEqual(await c.tool("stoop_status"), { state: "ready", job });
  const no = await c.tool("stoop_run_task", { task: "press delete", window: true }, true);
  assert.equal(no.state, "stopped");
  assert.match(no.outcome.text, /declined/);
  const guard = await c.tool("stoop_run_task", { task: "paste", access: "full", monitor: "all" }, true);
  assert.match(guard.outcome.text, /hard guard/);
  assert.equal(guard.state, "stopped");
  assert.deepEqual(c.sessions, [{ monitor: 2 }, { window: true }, { monitor: "all" }]);
  assert.deepEqual(c.calls, ["session.start", "input.pointer", "session.stop", "daemon.hello", "session.start", "safety.confirm", "session.stop", "session.start", "input.key", "session.stop"]);
  await c.tool("stoop_task_status", { job_id: job.job_id }, true);
  await c.tool("stoop_cancel_task", {}, true);
  assert.ok(!existsSync(join(c.dir, "stoop/consent.json")));
  await c.end();
});

test("remote consent fails before session or network, --yes records only the selected host", { timeout: 10000 }, async (t) => {
  // Disable preconnect. The locked daemon stops the run before a network request is possible.
  const env = { GEMINI_API_KEY: SECRET, NODE_USE_ENV_PROXY: "1" };
  const c = await client(t, { env });
  const recipient = { provider: "gemini", host: "generativelanguage.googleapis.com" };
  const denied = await c.tool("stoop_run_task", { task: "Read this", turbo: true, wait: false }, true);
  assert.deepEqual(denied.consent_required, recipient);
  assert.match(denied.error, /generativelanguage\.googleapis\.com.*gemini/);
  assert.deepEqual(await c.tool("stoop_task_status"), denied);
  assert.equal(denied.state, "error");
  assert.deepEqual(c.calls, []);
  const info = await c.tool("stoop_providers");
  assert.equal(info.active, "deepseek");
  assert.deepEqual(info.providers.map((p: any) => p.key), ["not set", "set", "not set"]);
  assert.equal(info.providers[1].consent, "not given");
  assert.equal((await c.tool("stoop_run_task", { task: "reload" })).provider, "instant");
  await c.end();
  const allowed = await client(t, { env, yes: true, answers: { "session.start": { code: KILLED, message: SECRET } } });
  assert.equal((await allowed.tool("stoop_run_task", { task: "Read this", provider: "gemini" }, true)).state, "killed");
  assert.deepEqual(allowed.calls, ["session.start"]);
  assert.equal((await allowed.tool("stoop_providers")).providers[1].consent, "given");
  const { allowed: grants } = JSON.parse(readFileSync(join(allowed.dir, "stoop/consent.json"), "utf8"));
  assert.deepEqual(grants, [{ ...recipient, at: grants[0].at }]);
  await allowed.end();
});

/** An OpenAI-compatible provider on loopback. The test decides when each request ends. */
async function model(t: TestContext) {
  const requests: string[] = [], responses: ServerResponse[] = [];
  const server = http(async (req, res) => {
    let body = "";
    for await (const chunk of req) body += chunk;
    requests.push(body);
    responses.push(res);
  }).listen(0, "127.0.0.1");
  await once(server, "listening");
  t.after(() => {
    server.closeAllConnections();
    server.close();
  });
  const { port } = server.address() as { port: number };
  const env = { STOOP_CUSTOM_URL: `http://127.0.0.1:${port}/v1`, STOOP_CUSTOM_MODEL: "test", STOOP_CUSTOM_KEY: SECRET, STOOP_PROVIDER: "custom" };
  const reply = async (index: number, content: string, click = false) => {
    await until(() => !!responses[index]);
    const args = { target: "Button", x: 10, y: 20, critical: false };
    const tool_calls = click ? [{ id: "c", function: { name: "click", arguments: JSON.stringify(args) } }] : undefined;
    const packet = {
      choices: [{ delta: { content, tool_calls }, finish_reason: click ? "tool_calls" : "stop" }],
      usage: { prompt_tokens: 10, prompt_cache_hit_tokens: 3, completion_tokens: 4 },
    };
    responses[index].end("data: " + JSON.stringify(packet) + "\n\ndata: [DONE]\n\n");
  };
  return { env, requests, responses, reply };
}

test("background job reports phases, rejects duplicate starts and returns compact results and token totals", { timeout: 10000 }, async (t) => {
  const m = await model(t), c = await client(t, { env: m.env });
  const start = await c.tool("stoop_run_task", { task: "What do you see?", wait: false });
  assert.equal(start.state, "running");
  const { job_id } = start;
  assert.ok(job_id);
  await until(() => m.requests.length === 1);
  assert.ok(m.requests[0].includes(SCREEN));
  const status = await c.tool("stoop_task_status", { job_id });
  assert.deepEqual([status.state, status.phase, status.task, status.provider], ["running", "thinking", "What do you see?", "custom"]);
  assert.equal((await c.tool("stoop_run_task", { task: "reload" }, true)).job_id, job_id);
  await c.tool("stoop_cancel_task", { job_id: "stale" }, true);
  assert.ok(!c.calls.includes("safety.cancel"));
  await m.reply(0, "One window.");
  let done = status;
  for (let i = 0; i < 100 && done.state === "running"; i++) {
    await sleep(5);
    done = await c.tool("stoop_task_status", { job_id });
  }
  assert.equal(done.state, "done");
  assert.deepEqual(done.outcome, { done: true, text: "One window." });
  assert.deepEqual(done.tokens, { input: 10, cached: 3, output: 4 });
  assert.deepEqual(done.steps, [{ step: 1, total_ms: done.steps[0].total_ms, tokens: done.tokens, actions: [] }]);
  assert.deepEqual(c.calls, ["session.start", "capture.screenshot", "session.stop"]);
  const bad = c.tool("stoop_run_task", { task: "Check model" }, true);
  await until(() => m.responses.length === 2);
  m.responses[1].writeHead(401).end("Bearer " + SECRET + " private-error-body");
  const error = await bad;
  assert.equal(error.state, "error");
  assert.doesNotMatch(JSON.stringify(error), /private-error-body|DONT-LEAK/);
  const echo = c.tool("stoop_run_task", { task: "What do you see?", wait: true });
  await m.reply(2, "Visible " + SECRET + " data:image/png;base64," + SCREEN);
  assert.match((await echo).outcome.text, /\[redacted\].*\[image\]/);
  await c.end();
});

test("synchronous model task uses the loop's strategy change and anti-loop stop", { timeout: 10000 }, async (t) => {
  const m = await model(t), c = await client(t, { env: m.env });
  const run = c.tool("stoop_run_task", { task: "Open the files", provider: "custom" }, true);
  for (let i = 0; i < 4; i++) await m.reply(i, "Trying", true);
  const job = await run;
  assert.match(m.requests[2], /Change your strategy now/);
  assert.match(job.outcome.text, /Gave up after 4 steps/);
  assert.equal(job.state, "stopped");
  assert.equal(job.steps.length, 4);
  assert.deepEqual(job.tokens, { input: 40, output: 16, cached: 12 });
  assert.equal(c.calls.filter((name) => name === "input.pointer").length, 4);
  await c.end();
});

test("cancel interrupts an outstanding approval, including a synchronous tools/call, and permits a fresh task", { timeout: 10000 }, async (t) => {
  const c = await client(t, { answers: { "safety.confirm": null } });
  const waiting = c.tool("stoop_run_task", { task: "press delete" }, true);
  await until(() => c.calls.includes("safety.confirm"));
  const { job_id, phase } = await c.tool("stoop_task_status");
  assert.equal(phase, "asking");
  const cancelled = await c.tool("stoop_cancel_task", { job_id });
  assert.deepEqual(await waiting, cancelled);
  assert.equal(cancelled.state, "cancelled");
  assert.deepEqual(c.calls, ["session.start", "safety.confirm", "safety.cancel"]);
  assert.equal((await c.tool("stoop_run_task", { task: "reload" })).state, "done");
  const again = c.tool("stoop_run_task", { task: "press delete" }, true);
  const requestId = c.id();
  await until(() => c.calls.at(-1) === "safety.confirm");
  c.notify("notifications/cancelled", { requestId });
  assert.equal((await again).state, "cancelled");
  assert.equal(c.calls.at(-1), "safety.cancel");
  await c.end();
});

test("background cancellation reports an unconfirmed release when the daemon refuses", { timeout: 10000 }, async (t) => {
  const c = await client(t, { answers: { "session.start": null, "safety.cancel": { code: -32601, message: SECRET } } });
  const { job_id } = await c.tool("stoop_run_task", { task: "reload", wait: false });
  await until(() => c.calls.includes("session.start"));
  const stopped = await c.tool("stoop_cancel_task", {}, true);
  assert.match(stopped.error, /did not confirm/);
  assert.equal((await c.tool("stoop_task_status", { job_id })).state, "cancelled");
  assert.deepEqual(c.calls, ["session.start", "safety.cancel"]);
  await c.end();
});

test("kill stops the model and locks subsequent jobs without reset", { timeout: 10000 }, async (t) => {
  const m = await model(t), c = await client(t, { env: m.env });
  const { job_id } = await c.tool("stoop_run_task", { task: "Read this", wait: false });
  await until(() => m.responses.length === 1);
  const stopped = await c.tool("stoop_kill");
  assert.deepEqual([stopped.job.job_id, stopped.job.state], [job_id, "killed"]);
  assert.ok(c.calls.includes("safety.kill"));
  assert.equal((await c.tool("stoop_status")).state, "killed");
  assert.equal((await c.tool("stoop_run_task", { task: "reload" }, true)).state, "killed");
  assert.ok(!c.calls.includes("daemon.reset") && !c.calls.includes("input.key"));
  await until(() => m.responses[0].destroyed);
  await c.end();
});

for (const signal of [undefined, "SIGINT", "SIGTERM", "SIGHUP"] as const) {
  test(`${signal ?? "EOF"} cancels the active job and closes daemon and provider sockets`, { timeout: 10000 }, async (t) => {
    const m = await model(t), c = await client(t, { env: m.env });
    await c.tool("stoop_run_task", { task: "Read this", wait: false });
    await until(() => m.responses.length === 1);
    await c.end(signal);
    assert.ok(c.calls.includes("safety.cancel"));
    assert.ok(!c.calls.includes("safety.kill"));
    await until(() => m.responses[0].destroyed);
  });
}
````
### 4.8 Verbatim: `agent/test/cli.test.ts`
````typescript
import assert from "node:assert/strict";
import { execFile } from "node:child_process";
import { existsSync, mkdirSync, mkdtempSync, readdirSync, readFileSync, rmSync } from "node:fs";
import { createServer } from "node:net";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { createInterface } from "node:readline";
import { test, type TestContext } from "node:test";
import { HELP, parse, Usage, version } from "../src/cli.ts";
import { KILLED } from "../src/daemon.ts";

const ROOT = join(import.meta.dirname, "../..");
const refused = (argv: string[], why: RegExp) => assert.throws(() => parse(argv), (error) => error instanceof Usage && why.test(error.message), argv.join(" "));

test("trennt Optionen, Befehle und Aufgabe", () => {
  const run = (...argv: string[]) => { const { name, task } = parse(argv); return [name, task]; };
  assert.deepEqual(run("Öffne", "den", "Rechner"), ["run", "Öffne den Rechner"]);
  // One word of its own is a command, in quotes it is a task.
  assert.deepEqual([run("kill"), run("kill the terminal")], [["kill", ""], ["run", "kill the terminal"]]);
  assert.deepEqual([run("--demo"), run("demo")], [["demo", ""], ["demo", ""]]);
  assert.deepEqual([run("--", "--demo"), run("--", "status"), run("--turbo", "--", "-x", "--help")], [["run", "--demo"], ["run", "status"], ["run", "-x --help"]]);
  assert.deepEqual([run("-V"), run("--version"), run("-h"), run("Aufgabe", "--help")].map(([name]) => name), ["version", "version", "help", "help"]);
  assert.deepEqual([run("Stelle", "auf", "-5", "Grad"), run("- Punkt eins")], [["run", "Stelle auf -5 Grad"], ["run", "- Punkt eins"]]);
});

test("liest die Optionen einer Aufgabe, an jeder Stelle und mit Gleichheitszeichen", () => {
  assert.deepEqual(parse(["--provider", "gemini", "x", "--access=full", "--yes"]), { name: "run", json: false, task: "x", turbo: false, provider: "gemini", access: "full", window: false, yes: true });
  assert.deepEqual([parse(["--monitor", "2", "x"]).monitor, parse(["x", "--monitor=all"]).monitor, parse(["x"]).monitor, parse(["--window", "x"]).window], [2, "all", undefined, true]);
  assert.deepEqual([parse(["x"]).access, parse(["x"]).yes, parse(["--turbo", "x"]).turbo], ["safe", false, true]);
});

test("weist zurück, was nicht eindeutig ist", () => {
  refused([], /Tell stoop what to do/);
  refused(["--", " "], /Tell stoop what to do/);
  refused(["--tubro", "x"], /Unknown option --tubro.*--help/s);
  refused(["--provider"], /needs one of: deepseek, gemini, custom/);
  refused(["--provider", "openai", "x"], /needs one of/);
  refused(["--access=root", "x"], /safe, full/);
  refused(["--yes=1", "x"], /Unknown option/);
  for (const wrong of ["0", "-1", "1.5", "both", ""]) refused([`--monitor=${wrong}`, "x"], /number from 1, or all/);
  refused(["x", "--monitor"], /number from 1, or all/);
  refused(["--monitor", "1", "--window", "x"], /either/);
  refused(["--window=Files", "x"], /Unknown option/);
  refused(["--turbo", "--provider", "deepseek", "x"], /either/);
  refused(["x", "--json"], /first and alone/);
  refused(["status", "bar"], /in quotes: stoop "status bar"/);
  refused(["status", "--turbo"], /does not know --turbo/);
  refused(["unlock", "--yes"], /does not know --yes/);
  assert.equal(parse(["kill", "--yes", "--json"]).name, "kill");
  assert.deepEqual(["doctor", "status", "providers"].map((name) => parse([name, "--json"]).json), [true, true, true]);
});

/** The real program with nothing but a folder of its own. */
function program(t: TestContext) {
  const dir = mkdtempSync(join(tmpdir(), "stoop-cli-"));
  t.after(() => rmSync(dir, { recursive: true }));
  const env = { PATH: process.env.PATH, HOME: dir, XDG_RUNTIME_DIR: dir, XDG_CONFIG_HOME: dir, XDG_STATE_HOME: dir, XDG_DATA_HOME: dir };
  const feed = (input: string, more: NodeJS.ProcessEnv, ...argv: string[]) => new Promise<{ code: number; out: string; err: string }>((resolve) => {
    const child = execFile(process.execPath, [join(ROOT, "agent/src/main.ts"), ...argv], { env: { ...env, ...more }, timeout: 20_000 }, (error, out, err) => resolve({ code: error ? Number(error.code ?? 1) : 0, out, err }));
    // For --json the end of the input would mean "cancel".
    if (input) child.stdin!.write(input);
    else child.stdin!.end();
  });
  return { dir, env, feed, start: (...argv: string[]) => feed("", {}, ...argv) };
}

/** A made-up daemon where the program looks for it, so that the real one never starts. */
async function stoopd(t: TestContext, dir: string, answers: Record<string, object> = {}) {
  const calls: string[] = [];
  mkdirSync(join(dir, "stoopd"));
  const server = createServer((socket) => {
    createInterface({ input: socket }).on("line", (line) => {
      const { id, method } = JSON.parse(line);
      calls.push(method);
      const answer = answers[method] ?? (method === "daemon.hello" ? { state: "idle", killed_by: null } : method === "session.start" ? { width: 1600, height: 900 } : {});
      socket.write(`${JSON.stringify({ jsonrpc: "2.0", id, ...("code" in answer ? { error: answer } : { result: answer }) })}\n`);
    });
  });
  await new Promise<void>((resolve) => server.listen(join(dir, "stoopd/daemon.sock"), resolve));
  t.after(() => server.close());
  return calls;
}

const entries = (dir: string) => readdirSync(join(dir, "stoop")).filter((name) => name.startsWith("agent-")).sort()
  .map((name) => readFileSync(join(dir, "stoop", name), "utf8").trim().split("\n").map((line) => JSON.parse(line)));

test("als Programm: Hilfe, Version und Vorführung brauchen nichts und schreiben nichts", async (t) => {
  const { dir, start } = program(t);
  const [help, short, about, demo, wrong, nothing] = await Promise.all([start("--help"), start("-h"), start("--version"), start("--demo"), start("--nope"), start()]);
  assert.deepEqual([help, short], [{ code: 0, out: `${HELP}\n`, err: "" }, help]);
  assert.deepEqual(about, { code: 0, out: `stoop ${JSON.parse(readFileSync(join(ROOT, "package.json"), "utf8")).version}\n`, err: "" });
  assert.equal(about.out, `stoop ${version()}\n`);
  assert.deepEqual([demo.code, demo.err], [0, ""]);
  assert.deepEqual([wrong.code, wrong.out, nothing.code], [1, "", 1]);
  assert.deepEqual(readdirSync(dir), []);
});

test("als Programm: Zustand, Anbieter und Not-Aus ohne Daemon", async (t) => {
  const { dir, start } = program(t);
  const [status, json, unlock, providers, doctor] = await Promise.all([start("status"), start("status", "--json"), start("unlock"), start("providers", "--json"), start("doctor", "--json")]);
  assert.match(status.out, /^not running/);
  assert.deepEqual([status.code, json.code, JSON.parse(json.out)], [1, 1, { state: "not running", killed_by: null, version: null }]);
  assert.deepEqual([unlock.code, unlock.out], [0, "stoopd is not running, so there is no lock.\n"]);
  assert.deepEqual(JSON.parse(providers.out).providers.map((found: { name: string; active: boolean }) => [found.name, found.active]), [["deepseek", true], ["gemini", false], ["custom", false]]);
  const { ready, checks } = JSON.parse(doctor.out);
  assert.deepEqual([ready, doctor.code], [false, 1]);
  assert.deepEqual(checks.find(({ name }: { name: string }) => name === "Node.js").result, "ok");
  assert.ok(!existsSync(join(dir, "stoop")));
});

test("eine Aufgabe ohne Terminal und ohne --yes schickt nichts los", async (t) => {
  const { start } = program(t);
  // Without a key it ends even earlier, before a daemon starts.
  const { code, err } = await start("--provider", "gemini", "x");
  assert.equal(code, 1);
  assert.match(err, /GEMINI_API_KEY is missing/);
});

test("Sofortbefehle laufen ohne jeden Schlüssel: direkt, mit --json und mit --worker", async (t) => {
  const { dir, env, start, feed } = program(t), calls = await stoopd(t, dir);
  const ran = ["session.start", "input.pointer", "session.stop"];
  const plain = await start("scroll down");
  assert.deepEqual([plain.code, plain.err, calls.splice(0)], [0, "", ["daemon.hello", ...ran]]);
  assert.match(plain.out, /This needs no model\..*Scroll down 5x.*\nDone: Scrolled down\.\nLog: /s);
  assert.equal((await start("--provider", "gemini", "--access", "full", "scroll down")).code, 0);
  assert.deepEqual(calls.splice(0), ["daemon.hello", ...ran]);

  const events = (out: string) => out.trim().split("\n").map((line) => JSON.parse(line)).filter(({ type }) => type !== "step" && type !== "phase");
  const json = await feed('{"task":"Scroll runter","turbo":true}\n', {}, "--json");
  assert.deepEqual([json.code, json.err, events(json.out), calls.splice(0)], [0, "", [{ type: "end", result: "done", text: "Nach unten gescrollt." }], ran]);

  const worker = await new Promise<{ out: string; err: string }>((resolve) => {
    const child = execFile(process.execPath, [join(ROOT, "agent/src/main.ts"), "--worker"], { env, timeout: 20_000 }, (_, out, err) => resolve({ out, err }));
    const tasks = ["neuer Tab", "Öffne den Rechner", "scroll up"], next = () => (tasks.length ? child.stdin!.write(`${JSON.stringify({ task: tasks.shift() })}\n`) : child.stdin!.end());
    createInterface({ input: child.stdout! }).on("line", (line) => { if (JSON.parse(line).type === "end") next(); });
    next();
  });
  assert.equal(worker.err, "");
  const [tab, open, up] = events(worker.out);
  assert.deepEqual([tab, up], [{ type: "end", result: "done", text: "Neuer Tab." }, { type: "end", result: "done", text: "Scrolled up." }]);
  assert.deepEqual([open.result, /^DEEPSEEK_API_KEY is missing\. Add it to .*\.env\.$/.test(open.text)], ["error", true]);
  assert.deepEqual(calls, ["session.start", "input.key", "session.stop", ...ran]);

  const logs = entries(dir);
  assert.deepEqual(logs.map((log) => [log[0].provider, log.length, log.at(-1).done]), Array(5).fill(["instant", 3, true]));
  assert.ok(!existsSync(join(dir, "stoop/consent.json")));
});

test("ein Sofortbefehl fragt den Anbieter auch dann nicht, wenn einer eingerichtet ist", async (t) => {
  const { dir, feed } = program(t), calls = await stoopd(t, dir);
  let connections = 0;
  const server = createServer((socket) => (connections++, socket.destroy())).listen(0, "127.0.0.1");
  await new Promise((resolve) => server.once("listening", resolve));
  t.after(() => server.close());
  const env = { STOOP_PROVIDER: "custom", STOOP_CUSTOM_URL: `http://127.0.0.1:${(server.address() as { port: number }).port}/v1`, STOOP_CUSTOM_MODEL: "x" };
  assert.equal((await feed("", env, "scroll down")).code, 0);
  assert.equal(connections, 0);
  // The same setup does connect as soon as the model is needed.
  assert.notEqual((await feed("", env, "Öffne den Rechner")).code, 0);
  assert.ok(connections > 0 && calls.includes("capture.screenshot"));
});

test("ohne Schlüssel bleiben Rückfrage, Schutz und Not-Aus in Kraft", async (t) => {
  const declined = program(t), blocked = program(t), killed = program(t);
  const asked = await stoopd(t, declined.dir, { "safety.confirm": { allowed: false, changed: false } });
  const no = await declined.start("press delete");
  assert.deepEqual([no.code, asked], [1, ["daemon.hello", "session.start", "safety.confirm", "session.stop"]]);
  assert.match(no.out, /Stopped: Not done, because you declined\./);
  await stoopd(t, blocked.dir, { "input.key": { code: -32009, message: "Blocked by the hard guard." } });
  assert.match((await blocked.start("paste")).out, /Stopped: Blocked by the hard guard\./);
  const locked = await stoopd(t, killed.dir, { "daemon.hello": { state: "killed", killed_by: "stoop kill" }, "session.start": { code: KILLED, message: "locked" } });
  const { code, err } = await killed.start("scroll down");
  assert.deepEqual([code, locked], [1, ["daemon.hello"]]);
  assert.match(err, /kill switch was used \(stoop kill\).*stoop unlock/);
  assert.deepEqual(JSON.parse((await killed.feed('{"task":"scroll down"}\n', {}, "--json")).out.trim().split("\n").at(-1)!), { type: "end", result: "killed", text: "locked" });
});

test("alles andere meldet ohne Schlüssel dasselbe wie bisher, bevor etwas geschieht", async (t) => {
  const { dir, start, feed } = program(t), calls = await stoopd(t, dir), env = join(dir, "stoop/.env");
  assert.deepEqual(await start("Öffne den Rechner"), { code: 1, out: "", err: `DEEPSEEK_API_KEY is missing. Add it to ${env}.\n` });
  assert.deepEqual(await start("--turbo", "scroll down to the comments"), { code: 1, out: "", err: `GEMINI_API_KEY is missing. Add it to ${env}.\n` });
  assert.match((await start("--provider", "openai", "scroll down")).err, /--provider needs one of: deepseek, gemini, custom/);
  assert.match((await feed("", { STOOP_PROVIDER: "openai" }, "Öffne den Rechner")).err, /Unknown provider openai\. Available/);
  const json = await feed('{"task":"Öffne den Rechner"}\n', {}, "--json");
  assert.deepEqual([json.code, JSON.parse(json.out)], [1, { type: "end", result: "error", text: `DEEPSEEK_API_KEY is missing. Add it to ${env}.` }]);
  assert.deepEqual([calls, existsSync(join(dir, "stoop"))], [[], false]);
});

test("mcp accepts only screenshot consent, never task options or approvals", () => {
  assert.match(HELP, /mcp \[--yes\].*screenshots only/);
  assert.equal(parse(["mcp"]).name, "mcp");
  assert.equal(parse(["mcp"]).yes, false);
  assert.equal(parse(["mcp", "--yes"]).yes, true);
  assert.equal(parse(["--", "mcp"]).task, "mcp");
  refused(["mcp", "task"], /takes no task/);
  for (const option of ["--json", "--window", "--access=full", "--monitor=1", "--provider=custom", "--turbo"]) {
    refused(["mcp", option], /does not know/);
  }
  refused(["mcp", "--yes=true"], /Unknown option/);
});
````
### 4.8 Verbatim: `agent/test/control.test.ts`
````typescript
import assert from "node:assert/strict";
import { spawn } from "node:child_process";
import { once } from "node:events";
import { mkdirSync, mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { createServer } from "node:net";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { createInterface } from "node:readline";
import { test, type TestContext } from "node:test";
import { kill, status, unlock } from "../src/control.ts";

type Answer = (method: string) => object | undefined;

/** A daemon that answers with `answer`, or stays silent when it returns nothing. */
async function daemon(t: TestContext, answer: Answer) {
  const dir = mkdtempSync(join(tmpdir(), "stoop-control-")), path = join(dir, "s"), calls: string[] = [];
  const server = createServer((socket) => {
    t.after(() => socket.destroy());
    createInterface({ input: socket }).on("line", (line) => {
      const { id, method } = JSON.parse(line), result = answer(method);
      calls.push(method);
      if (result) socket.write(`${JSON.stringify({ jsonrpc: "2.0", id, result })}\n`);
    });
  }).listen(path);
  await once(server, "listening");
  t.after(() => (server.close(), rmSync(dir, { recursive: true })));
  return { dir, path, calls };
}

test("nennt den Zustand des Daemons, für Menschen und für Programme", async (t) => {
  for (const [state, killed_by, text, code] of [["idle", null, /^ready$/, 0], ["busy", null, /^busy$/, 0], ["active", null, /^busy$/, 0], ["killed", "Super+Escape", /^killed \(Super\+Escape\).*stoop unlock/, 1]] as const) {
    const { path } = await daemon(t, () => ({ state, killed_by, version: "1.2.3" }));
    const said = await status(false, path);
    assert.match(said.text, text);
    assert.equal(said.code, code);
    assert.equal(JSON.parse((await status(true, path)).text).version, "1.2.3");
  }
  assert.deepEqual(JSON.parse((await status(true, "/nirgendwo")).text), { state: "not running", killed_by: null, version: null });
});

test("hebt die Sperre nur auf, wenn ein Mensch zustimmt", async (t) => {
  const locked = await daemon(t, () => ({ state: "killed", killed_by: "Ctrl+C" }));
  assert.equal((await unlock(undefined, locked.path)).code, 1);
  assert.equal((await unlock(async () => false, locked.path)).text, "Still locked.");
  assert.ok(!locked.calls.includes("daemon.reset"));
  let question = "";
  assert.equal((await unlock(async (text) => (question = text, true), locked.path)).code, 0);
  assert.match(question, /Ctrl\+C/);
  assert.equal(locked.calls.at(-1), "daemon.reset");
  const free = await daemon(t, () => ({ state: "idle", killed_by: null }));
  assert.equal((await unlock(() => assert.fail("fragt ohne Grund"), free.path)).code, 0);
});

test("der Not-Aus geht über den Socket, und über das Signal, wenn der Daemon hängt", async (t) => {
  const well = await daemon(t, () => ({}));
  assert.match((await kill(well.path, "/nirgendwo")).text, /locked/);
  assert.deepEqual(well.calls, ["safety.kill"]);

  const hung = await daemon(t, () => undefined);
  // A made-up /proc: the process of this test stands for a stoopd that hangs.
  const child = spawn("sh", ["-c", "trap 'exit 42' USR1; echo ok; while :; do sleep 0.02; done"], { stdio: ["ignore", "pipe", "ignore"] });
  await once(child.stdout, "data");
  const process_of = (pid: number, name: string, runtime: string) => {
    mkdirSync(join(hung.dir, `${pid}`));
    writeFileSync(join(hung.dir, `${pid}/comm`), `${name}\n`);
    writeFileSync(join(hung.dir, `${pid}/environ`), `A=1\0XDG_RUNTIME_DIR=${runtime}\0`);
  };
  const { XDG_RUNTIME_DIR = "" } = process.env;
  process_of(child.pid!, "stoopd", XDG_RUNTIME_DIR);
  // Neither another program nor the daemon of another session: if they got the signal, this test would end here.
  process_of(process.pid, "stoopd", "/run/user/other");
  process_of(process.ppid, "node", XDG_RUNTIME_DIR);
  assert.match((await kill(hung.path, hung.dir)).text, new RegExp(`SIGUSR1 \\(process ${child.pid}\\)`));
  assert.deepEqual(await once(child, "exit"), [42, null]);
  assert.match((await kill("/nirgendwo", well.dir)).text, /not running/);
});
````
## 5. Blood `0.0.26` Signatures & Read-Only Spike Probes (§4b.1, §4b.4, §4b.7)
Toolchain: `blood 0.0.26 (#9278c48e, store vintage #33f2e756)`. Signatur-Dateien: `pkg.sig` (19817 Zeilen), `std.sig` (7181 Zeilen). Alle Angaben mit Zeilennummer (`grep -n`-Äquivalent).
### 5.1 Host-Probe §4b.1: `pw-record --list-containers` (exakte Ausgabe)
````text
exit=0
Supported containers and extensions:
    aiff: AIFF (Apple/SGI)
    au: AU (Sun/NeXT)
    avr: AVR (Audio Visual Research)
    caf: CAF (Apple Core Audio File)
    flac: FLAC (Free Lossless Audio Codec)
    htk: HTK (HMM Tool Kit)
    iff: IFF (Amiga IFF/SVX8/SV16)
    mat: MAT4 (GNU Octave 2.0 / Matlab 4.2)
    mat: MAT5 (GNU Octave 2.1 / Matlab 5.0)
    mpc: MPC (Akai MPC 2k)
    m1a: MPEG-1/2 Audio
    oga: OGG (OGG Container format)
    paf: PAF (Ensoniq PARIS)
    pvf: PVF (Portable Voice Format)
    raw: RAW (header-less)
    rf64: RF64 (RIFF 64)
    sd2: SD2 (Sound Designer II)
    sds: SDS (Midi Sample Dump Standard)
    sf: SF (Berkeley/IRCAM/CARL)
    voc: VOC (Creative Labs)
    w64: W64 (SoundFoundry WAVE 64)
    wav: WAV (Microsoft)
    wav: WAV (NIST Sphere)
    wav: WAVEX (Microsoft)
    wve: WVE (Psion Series 3)
    xi: XI (FastTracker 2)
````
### 5.2 `mcp.*`
#### `std.sig` — 0 Treffer
````text
(no matches)
````
#### `pkg.sig` — 120 Treffer
````text
8651: enum mcp.ChangePolicy { Fixed Notify }
8652: enum mcp.LoggingPolicy { Disabled Enabled { initial: LogLevel } }
8653: enum mcp.Resource.Source { Disabled Static { items: Vec<Resource> } Dynamic }
8654: enum mcp.Prompt.Source { Disabled Static { items: Vec<Prompt> } Dynamic }
8655: struct mcp.Catalog.Spec { tools: Vec<Tool> = [], resources: Resource.Source = .Disabled, resource_templates: Vec<Resource.Template> = [], prompts: Prompt.Source = .Disabled }
8656: struct mcp.Catalog { .. }
8657: fn mcp.Catalog.new(move spec: Catalog.Spec = Catalog.Spec {}) -> Catalog fails { Error }
8658: fn mcp.Catalog.tools(c: Catalog) -> [Tool] from { c }
8659: const mcp.ERROR_RESOURCE_NOT_FOUND: i32 = -32002
8660: const mcp.ERROR_UNSUPPORTED_PROTOCOL_VERSION: i32 = -32022
8661: const mcp.DEFAULT_MAX_MESSAGE_BYTES: u64 = 4_194_304
8662: const mcp.DEFAULT_MAX_IN_FLIGHT: u64 = 64
8663: enum mcp.Error.Kind { InvalidSchema InvalidJsonObject EmptyName DuplicateTool DuplicateResource DuplicateTemplate DuplicatePrompt InvalidConfig }
8664: struct mcp.Error { kind: Error.Kind, message: str }
8665: fn mcp.resource_not_found(uri: str) -> jsonrpc.RpcError
8666: fn mcp.unsupported_protocol_version(requested: str) -> jsonrpc.RpcError
8667: enum mcp.LineFramer.Step { Line { consumed: u64 } TooLong { consumed: u64 } NeedMore }
8668: enum mcp.LineFramer.End { Line TooLong Empty }
8669: struct mcp.LineFramer { .. }
8670: fn mcp.LineFramer.new(max_line_bytes: u64) -> LineFramer fails { Error }
8671: fn mcp.LineFramer.max_line_bytes(f: LineFramer) -> u64
8672: fn mcp.LineFramer.feed(mut f: LineFramer, chunk: [u8], mut out: std.bytes.Bytes,) -> LineFramer.Step
8673: fn mcp.LineFramer.finish_into(mut f: LineFramer, mut out: std.bytes.Bytes) -> LineFramer.End
8674: struct mcp.JsonObject { .. }
8675: fn mcp.JsonObject.parse(raw: str) -> JsonObject fails { Error }
8676: fn mcp.JsonObject.from_value(value: std.json.Value) -> JsonObject fails { Error }
8677: fn mcp.JsonObject.from_typed<T: std.Json>(value: T) -> JsonObject fails { Error }
8678: fn mcp.JsonObject.as_bytes(o: JsonObject) -> [u8] from { o }
8679: fn mcp.JsonObject.as_str(o: JsonObject) -> view str from { o }
8680: struct mcp.Schema { .. }
8681: fn mcp.Schema.empty_object() -> Schema
8682: fn mcp.Schema.parse(raw: str) -> Schema fails { Error }
8683: fn mcp.Schema.from_value(value: std.json.Value) -> Schema fails { Error }
8684: fn mcp.Schema.as_bytes(s: Schema) -> [u8] from { s }
8685: fn mcp.Schema.as_str(s: Schema) -> view str from { s }
8686: struct mcp.CallId { .. }
8687: enum mcp.Phase { Uninitialized Initializing { version: Version, client: Implementation } Ready { version: Version, client: Implementation } }
8688: struct mcp.Session.Config { server: Implementation, instructions: Option<str> = .None, max_message_bytes: u64 = DEFAULT_MAX_MESSAGE_BYTES, max_in_flight: u64 = DEFAULT_MAX_IN_FLIGHT, tool_changes: ChangePolicy = .Fixed, resource_changes: ChangePolicy = .Fixed, prompt_changes: ChangePolicy = .Fixed, logging: LoggingPolicy = .Disabled, cache: CachePolicy = CachePolicy {} }
8689: fn mcp.Session.Config.new(move name: str, move version: str) -> Session.Config
8690: struct mcp.Tool.Call { id: CallId, name: str, arguments_raw: str, meta: RequestMetadata }
8691: fn mcp.Tool.Call.decode<T: std.Json>(call: Tool.Call) -> T fails { std.json.Bad }
8692: struct mcp.Resource.Read { id: CallId, uri: str, meta: RequestMetadata }
8693: struct mcp.ListRequest { id: CallId, cursor: Option<str>, meta: RequestMetadata }
8694: struct mcp.Prompt.Get { id: CallId, name: str, arguments: Vec<(str, str)>, meta: RequestMetadata }
8695: enum mcp.Event { Initialized { version: Version, client: Implementation } CallTool { call: Tool.Call } ListResources { request: ListRequest } ReadResource { request: Resource.Read } ListPrompts { request: ListRequest } GetPrompt { request: Prompt.Get } Cancelled { call: Option<CallId>, request_id: jsonrpc.Id, reason: Option<str> } LogLevelChanged { level: LogLevel } }
8696: enum mcp.Outbound.Kind { ImmediateReply Reply { call: CallId } CallNotification { call: CallId } Notification }
8697: struct mcp.Outbound { kind: Outbound.Kind, bytes: std.bytes.Bytes }
8698: enum mcp.ReplyStatus { Queued Cancelled Unknown }
8699: enum mcp.ListKind { Tools Resources Prompts }
8700: struct mcp.Session { .. }
8701: fn mcp.Session.new(move config: Session.Config, move catalog: Catalog) -> Session fails { Error }
8702: fn mcp.Session.max_message_bytes(s: Session) -> u64
8703: fn mcp.Session.phase(s: Session) -> view Phase from { s }
8704: fn mcp.Session.in_flight_len(s: Session) -> u64
8705: fn mcp.Session.log_level(s: Session) -> Option<LogLevel>
8706: fn mcp.Session.feed(mut s: Session, message: [u8]) -> Option<Event>
8707: fn mcp.Session.reject_oversized(mut s: Session)
8708: fn mcp.Session.notify_list_changed(mut s: Session, kind: ListKind) -> bool
8709: fn mcp.Session.set_catalog(mut s: Session, move catalog: Catalog)
8710: fn mcp.Session.reply_tool(mut s: Session, id: CallId, move result: Tool.Result) -> ReplyStatus
8711: fn mcp.Session.reply_resources(mut s: Session, id: CallId, move page: Page<Resource>,) -> ReplyStatus
8712: fn mcp.Session.reply_resource_contents(mut s: Session, id: CallId, move contents: Vec<Resource.Contents>,) -> ReplyStatus
8713: fn mcp.Session.reply_prompts(mut s: Session, id: CallId, move page: Page<Prompt>) -> ReplyStatus
8714: fn mcp.Session.reply_prompt(mut s: Session, id: CallId, move result: Prompt.Result) -> ReplyStatus
8715: fn mcp.Session.reply_error(mut s: Session, id: CallId, move error: jsonrpc.RpcError,) -> ReplyStatus
8716: fn mcp.Session.notify_progress(mut s: Session, call: CallId, progress: Progress) -> bool
8717: fn mcp.Session.log<T: std.Json>(mut s: Session, level: LogLevel, logger: Option<str>, data: T,) -> bool
8718: fn mcp.Session.log_call<T: std.Json>(mut s: Session, call: CallId, level: LogLevel, logger: Option<str>, data: T,) -> bool
8719: fn mcp.Session.has_outbound(s: Session) -> bool
8720: fn mcp.Session.take_outbound(mut s: Session) -> Vec<Outbound>
8721: const mcp.stdio.DEFAULT_READ_CHUNK_BYTES: u64 = 65_536
8722: struct mcp.stdio.Config { read_chunk_bytes: u64 = DEFAULT_READ_CHUNK_BYTES }
8723: enum mcp.stdio.Error.Kind { Io EmbeddedNewline InvalidConfig }
8724: struct mcp.stdio.Error { kind: Error.Kind, message: str }
8725: enum mcp.stdio.StopReason { Running Eof BrokenPipe }
8726: struct mcp.stdio.Runner { .. }
8727: fn mcp.stdio.Runner.new(config: Config = Config {}) -> Runner
8728: fn mcp.stdio.Runner.stop_reason(r: Runner) -> StopReason
8729: fn mcp.stdio.Runner.flush(mut r: Runner, mut session: mcp.Session,) -> bool needs { std.sys.Stdio } fails { Error }
8730: fn mcp.stdio.Runner.next(mut r: Runner, mut session: mcp.Session,) -> Option<mcp.Event> needs { std.sys.Stdio } fails { Error }
8731: struct mcp.Tool.Annotations { title: Option<str> = .None, read_only_hint: Option<bool> = .None, destructive_hint: Option<bool> = .None, idempotent_hint: Option<bool> = .None, open_world_hint: Option<bool> = .None }
8732: struct mcp.Tool { name: str, title: Option<str> = .None, description: Option<str> = .None, input_schema: Schema, output_schema: Option<Schema> = .None, annotations: Option<Tool.Annotations> = .None }
8733: fn mcp.Tool.new(move name: str, move description: str, move input_schema: Schema) -> Tool
8734: fn mcp.Tool.with_output_schema(move t: Tool, move schema: Schema) -> Tool
8735: fn mcp.Tool.with_annotations(move t: Tool, move annotations: Tool.Annotations) -> Tool
8736: fn mcp.Tool.with_title(move t: Tool, move title: str) -> Tool
8737: enum mcp.Resource.Contents { Text { uri: str, mime_type: Option<str> = .None, text: str } Blob { uri: str, mime_type: Option<str> = .None, blob_base64: str } }
8738: enum mcp.Content { Text { text: str } Image { data_base64: str, mime_type: str } Audio { data_base64: str, mime_type: str } Resource { resource: Resource.Contents } ResourceLink { uri: str name: str description: Option<str> = .None mime_type: Option<str> = .None } }
8739: enum mcp.Tool.Status { Ok Error }
8740: struct mcp.Tool.Result { content: Vec<Content>, structured: Option<JsonObject> = .None, status: Tool.Status = .Ok }
8741: fn mcp.Tool.Result.text(move text: str) -> Tool.Result
8742: fn mcp.Tool.Result.error(move message: str) -> Tool.Result
8743: fn mcp.Tool.Result.structured<T: std.Json>(value: T) -> Tool.Result fails { Error }
8744: fn mcp.Tool.Result.is_error(r: Tool.Result) -> bool
8745: struct mcp.Resource { uri: str, name: str, title: Option<str> = .None, description: Option<str> = .None, mime_type: Option<str> = .None, size: Option<u64> = .None }
8746: struct mcp.Resource.Template { uri_template: str, name: str, title: Option<str> = .None, description: Option<str> = .None, mime_type: Option<str> = .None }
8747: enum mcp.Role { User Assistant }
8748: fn mcp.Role.to_str(role: Role) -> str
8749: struct mcp.Prompt.Argument { name: str, description: Option<str> = .None, required: Option<bool> = .None }
8750: struct mcp.Prompt { name: str, title: Option<str> = .None, description: Option<str> = .None, arguments: Vec<Prompt.Argument> = [] }
8751: struct mcp.Prompt.Message { role: Role, content: Content }
8752: struct mcp.Prompt.Result { description: Option<str> = .None, messages: Vec<Prompt.Message> }
8753: struct mcp.Page<T> { items: Vec<T>, next_cursor: Option<str> = .None }
8754: enum mcp.LogLevel { Debug Info Notice Warning Error Critical Alert Emergency }
8755: enum mcp.Progress.Token { Int { value: i64 } Str { value: str } }
8756: fn mcp.LogLevel.to_str(level: LogLevel) -> str
8757: fn mcp.LogLevel.parse(raw: str) -> Option<LogLevel>
8758: struct mcp.Progress { progress: f64, total: Option<f64> = .None, message: Option<str> = .None }
8759: enum mcp.CachePolicy.Scope { Private Public }
8760: fn mcp.CachePolicy.Scope.to_str(scope: CachePolicy.Scope) -> str
8761: struct mcp.CachePolicy { ttl: Option<std.time.Duration> = .None, scope: CachePolicy.Scope = .Private }
8762: struct mcp.RequestMetadata { progress_token: Option<Progress.Token> = .None, protocol_version: Option<Version> = .None, client_info: Option<Implementation> = .None, log_level: Option<LogLevel> = .None }
8763: enum mcp.Version { V2025_06_18 V2025_11_25 V2026_07_28 }
8764: enum mcp.Version.Era { Handshake Modern }
8765: fn mcp.Version.to_str(v: Version) -> str
8766: fn mcp.Version.parse(raw: str) -> Option<Version>
8767: fn mcp.Version.era(v: Version) -> Version.Era
8768: fn mcp.Version.latest() -> Version
8769: fn mcp.Version.latest_handshake() -> Version
8770: struct mcp.Implementation { name: str, version: str, title: Option<str> = .None }
````
### 5.2 `mcp.stdio.*`
#### `std.sig` — 0 Treffer
````text
(no matches)
````
#### `pkg.sig` — 10 Treffer
````text
8721: const mcp.stdio.DEFAULT_READ_CHUNK_BYTES: u64 = 65_536
8722: struct mcp.stdio.Config { read_chunk_bytes: u64 = DEFAULT_READ_CHUNK_BYTES }
8723: enum mcp.stdio.Error.Kind { Io EmbeddedNewline InvalidConfig }
8724: struct mcp.stdio.Error { kind: Error.Kind, message: str }
8725: enum mcp.stdio.StopReason { Running Eof BrokenPipe }
8726: struct mcp.stdio.Runner { .. }
8727: fn mcp.stdio.Runner.new(config: Config = Config {}) -> Runner
8728: fn mcp.stdio.Runner.stop_reason(r: Runner) -> StopReason
8729: fn mcp.stdio.Runner.flush(mut r: Runner, mut session: mcp.Session,) -> bool needs { std.sys.Stdio } fails { Error }
8730: fn mcp.stdio.Runner.next(mut r: Runner, mut session: mcp.Session,) -> Option<mcp.Event> needs { std.sys.Stdio } fails { Error }
````
### 5.2 `audio.*`
#### `std.sig` — 0 Treffer
````text
(no matches)
````
#### `pkg.sig` — 801 Treffer
````text
1: # Every public definition in the first-party packages under pkg/ (abi, ansi, audio, audio.sfx, binfmt,
525: const audio.SR: u32 = 48000u32
526: const audio.SR_F32: f32 = 48000.0
527: const audio.SR_F64: f64 = 48000.0
528: const audio.QUANTUM: u64 = 64
529: struct audio.Error { detail: str }
530: struct audio.Buffer { sample_rate: u32, samples: Vec<f32> }
531: struct audio.WavClip { sample_rate: u32, source_channels: u16, bits_per_sample: u16, samples: Vec<f32> }
532: fn audio.Buffer.silent(sample_rate: u32, frames: u64) -> Buffer
533: fn audio.Buffer.frames(buf: Buffer) -> u64
534: fn audio.Buffer.all_finite(buf: Buffer) -> bool
535: fn audio.ns_to_frame(ns: u64, sr: u32) -> u64
536: fn audio.frame_to_ns(frame: u64, sr: u32) -> u64
537: fn audio.ms_to_ns(ms: f64) -> u64
538: fn audio.db_to_lin(db: f32) -> f32
539: fn audio.lin_to_db(amp: f64) -> f32
540: fn audio.equal_power_pan(pan: f32) -> (f32, f32)
541: fn audio.Buffer.onset_frame(clip: Buffer) -> u64
542: fn audio.Buffer.onset_ns(clip: Buffer) -> u64
543: fn audio.decode_wav(data: [u8]) -> Buffer fails { Error }
544: fn audio.decode_wav_mono(data: [u8]) -> WavClip fails { Error }
545: fn audio.encode_wav_i16(buf: Buffer) -> Vec<u8> fails { Error }
546: fn audio.encode_wav_i24(buf: Buffer) -> Vec<u8> fails { Error }
547: fn audio.encode_wav_f32(buf: Buffer) -> Vec<u8> fails { Error }
548: fn audio.encode_wav_mono_i16(samples: [f32], sample_rate: u32) -> Vec<u8> fails { Error }
549: fn audio.encode_wav_mono_i24(samples: [f32], sample_rate: u32) -> Vec<u8> fails { Error }
550: fn audio.encode_wav_mono_f32(samples: [f32], sample_rate: u32) -> Vec<u8> fails { Error }
551: fn audio.encode_wav_pcm16(samples: [i16], sample_rate: u32, channels: u16) -> Vec<u8> fails { Error }
552: const audio.DENORM_BIAS: f32 = 1.0e-18
553: const audio.PI_F32: f32 = 3.14159265
554: const audio.TAU_F32: f32 = 6.28318531
555: const audio.SQRT2_F32: f32 = 1.41421356
556: fn audio.clamp_f32(x: f32, lo: f32, hi: f32) -> f32
557: fn audio.clamp_f64(x: f64, lo: f64, hi: f64) -> f64
558: fn audio.denorm_guard(x: f32) -> f32
559: fn audio.denorm_bias4() -> simd<f32, 4>
560: fn audio.wrap01(u: f32) -> f32
561: fn audio.wrap01_x4(u: simd<f32, 4>) -> simd<f32, 4>
562: fn audio.hermite4(ym1: f32, y0: f32, y1: f32, y2: f32, t: f32) -> f32
563: fn audio.hermite_tap(ring: [f32], base: u64, cap: u64, head: u64, delay_f: f32) -> f32
564: fn audio.fast_sin01(phase01: f32) -> f32
565: fn audio.fast_sin01_x4(phase01: simd<f32, 4>) -> simd<f32, 4>
566: fn audio.tanh7(x: f32) -> f32
567: fn audio.tanh7_x4(x: simd<f32, 4>) -> simd<f32, 4>
568: fn audio.fast_exp2(x: f32) -> f32
569: fn audio.fast_exp(x: f32) -> f32
570: const audio.LN_100_F32: f32 = 4.6051702
571: fn audio.settle_s_to_tau_ms(settle_s: f32) -> f32
572: fn audio.tau_ms_to_settle_s(tau_ms: f32) -> f32
573: fn audio.tau_ms_coeff(tau_ms: f32, sr_hz: f32) -> f32
574: fn audio.hash_event_seed(base_seed: u64, track_id: u32, event_idx: u32) -> u64
575: fn audio.rng_u01(mut state: u64) -> f32
576: fn audio.rng_bipolar(mut state: u64) -> f32
577: fn audio.fmt_fixed(x: f32, decimals: u32) -> str
578: fn audio.fft_radix2_shape_ok(n: u64, re_len: u64, im_len: u64) -> bool
579: fn audio.fft_radix2_inplace(mut re: Vec<f32>, mut im: Vec<f32>, n: u64)
580: fn audio.ifft_radix2_inplace(mut re: Vec<f32>, mut im: Vec<f32>, n: u64)
581: fn audio.fft_radix2_inplace_checked(mut re: Vec<f32>, mut im: Vec<f32>, n: u64) fails { Error }
582: fn audio.ifft_radix2_inplace_checked(mut re: Vec<f32>, mut im: Vec<f32>, n: u64) fails { Error }
583: fn audio.hann_window(n: u64) -> Vec<f32>
584: enum audio.SyncAnchor { Onset Peak }
585: struct audio.SyncStart { wait_ms: f32, skip_ms: f32 }
586: fn audio.Buffer.sync_frame(clip: Buffer, anchor: SyncAnchor) -> Option<u64>
587: fn audio.measure_transient_offset_s(clip: Buffer, anchor: SyncAnchor) -> Option<f32>
588: fn audio.schedule_delay_ms(beat_in_ms: f32, offset_s: f32) -> SyncStart
589: struct audio.BeatGrid { bpm: f64, beats_per_bar: u32 = 4u32, steps_per_beat: u32 = 4u32 }
590: fn audio.BeatGrid.new(bpm: f64) -> BeatGrid
591: fn audio.BeatGrid.beat_s(g: BeatGrid) -> f64
592: fn audio.BeatGrid.beat_ns(g: BeatGrid) -> u64
593: fn audio.BeatGrid.steps_per_bar(g: BeatGrid) -> u32
594: fn audio.BeatGrid.step_ns(g: BeatGrid) -> u64
595: fn audio.BeatGrid.bar_ns(g: BeatGrid) -> u64
596: fn audio.BeatGrid.bars_ns(g: BeatGrid, bars: u32) -> u64
597: fn audio.BeatGrid.bar_beat_ns(g: BeatGrid, bar_1based: u32, beat_1based: f64) -> u64
598: fn audio.BeatGrid.bar_step_ns(g: BeatGrid, bar_1based: u32, step_0based: u32) -> u64
599: struct audio.Groove { grid: BeatGrid, swing_pct: f32 = 50.0, humanize_ms: f32 = 0.0, seed: u64 = 0x5004_D501u64 }
600: fn audio.Groove.straight(bpm: f64) -> Groove
601: fn audio.Groove.mpc(bpm: f64, swing_pct: f32) -> Groove
602: fn audio.Groove.with_humanize_ms(g: Groove, ms: f32) -> Groove
603: fn audio.Groove.with_seed(g: Groove, seed: u64) -> Groove
604: fn audio.Groove.swung_step_ns(g: Groove, global_step: u64) -> u64
605: fn audio.Groove.step_time_ns(g: Groove, global_step: u32, track_id: u32) -> u64
606: enum audio.ScaleKind { Minor Major Dorian Pentatonic Phrygian Locrian HarmonicMinor Diminished }
607: struct audio.Key { root_pc: u8, scale: ScaleKind }
608: fn audio.Key.minor(root_pc: u8) -> Key
609: fn audio.Key.major(root_pc: u8) -> Key
610: fn audio.Key.pentatonic(root_pc: u8) -> Key
611: fn audio.Key.phrygian(root_pc: u8) -> Key
612: fn audio.Key.locrian(root_pc: u8) -> Key
613: fn audio.Key.harmonic_minor(root_pc: u8) -> Key
614: fn audio.Key.diminished(root_pc: u8) -> Key
615: fn audio.Key.d_minor() -> Key
616: fn audio.Key.d_phrygian() -> Key
617: fn audio.midi_to_hz(note: f32) -> f32
618: fn audio.Key.degree_midi(key: Key, degree_1based: i32, octave: i32) -> u8
619: struct audio.Chord { notes: [u8; 4], .. }
620: fn audio.Chord.count(chord: Chord) -> u8
621: fn audio.Chord.open_studio(key: Key, degree_1based: i32, octave: i32) -> Chord
622: fn audio.Chord.from_intervals(root: u8, a: i32, b: i32, c: i32, count: u8) -> Chord
623: fn audio.Chord.minor_second_rub(root: u8) -> Chord
624: fn audio.Chord.tritone(root: u8) -> Chord
625: fn audio.Chord.eerie_cluster(root: u8) -> Chord
626: fn audio.cluster_detune_cents(i: u64, spread_cents: f32) -> f32
627: fn audio.resampled_frames(frames: u64, input_sr: u32, output_sr: u32) -> u64
628: struct audio.PolyphaseResampler { radius: u64 = 0, phases: u64 = 0, input_sr: u32 = 0u32, output_sr: u32 = 0u32, weights: Vec<f32> }
629: fn audio.PolyphaseResampler.new(input_sr: u32, output_sr: u32) -> PolyphaseResampler
630: fn audio.PolyphaseResampler.sample_stereo(f: PolyphaseResampler, data: [f32], first: u64, end: u64, out_idx: u64,) -> (f32, f32)
631: struct audio.ResampleCounts { consumed: u64, written: u64 }
632: struct audio.MonoResampler { .. }
633: fn audio.MonoResampler.new(input_sr: u32, output_sr: u32) -> MonoResampler
634: fn audio.MonoResampler.is_active(r: MonoResampler) -> bool
635: fn audio.MonoResampler.input_rate(r: MonoResampler) -> u32
636: fn audio.MonoResampler.output_rate(r: MonoResampler) -> u32
637: fn audio.MonoResampler.latency_samples(r: MonoResampler) -> u64
638: fn audio.MonoResampler.reset(mut r: MonoResampler)
639: fn audio.MonoResampler.process(mut r: MonoResampler, input: [f32], mut output: [f32]) -> ResampleCounts
640: fn audio.MonoResampler.flush(mut r: MonoResampler, mut output: [f32]) -> u64
641: fn audio.mix_resampled(mut samples: Vec<f32>, dst_sr: u32, src: Buffer, dst_start_ns: u64, src_in_f: u64, src_out_f: u64, gain_db: f32, fade_in_ms: f32, fade_out_ms: f32,)
642: fn audio.sinc_stereo_bandlimited(samples: [f32], src_frames: u64, sf: f64, step: f64) -> (f32, f32)
643: struct audio.Ring { buf: Vec<f32>, mask: u64, head: u64, count: u64, dropped: u64 }
644: fn audio.Ring.new(min_cap: u64) -> Ring
645: fn audio.Ring.capacity(r: Ring) -> u64
646: fn audio.Ring.len(r: Ring) -> u64
647: fn audio.Ring.available(r: Ring) -> u64
648: fn audio.Ring.is_empty(r: Ring) -> bool
649: fn audio.Ring.clear(mut r: Ring)
650: fn audio.Ring.push_bounded(mut r: Ring, samples: [f32]) -> u64
651: fn audio.Ring.push_overwrite(mut r: Ring, samples: [f32])
652: fn audio.Ring.drain_into(mut r: Ring, mut out: [f32]) -> u64
653: fn audio.Ring.snapshot_tail(r: Ring, want: u64, mut out: [f32]) -> u64
654: enum audio.AutoParam { ReeseCutoff ReeseResonance ReeseGrit ReeseMix ReverbSend PitchBend BassRelease DuckDepth GlassGain }
655: const audio.AUTO_LANES: u64 = 9
656: enum audio.AutoCurve { Linear Exp EaseIn EaseOut Step }
657: struct audio.AutoRamp { active: bool = false, from: f32 = 0.0, to: f32 = 0.0, pos: u64 = 0, total: u64 = 1, curve: AutoCurve = AutoCurve.Linear, lag: u64 = 0 }
658: struct audio.AutoLanes { ramps: [AutoRamp; 9] = [AutoRamp {}; 9], values: [f32; 9] = [0.0; 9], touched: [bool; 9] = [false; 9] }
659: fn audio.AutoLanes.new() -> AutoLanes
660: fn audio.AutoLanes.start(mut a: AutoLanes, p: AutoParam, from: f32, to: f32, dur_frames: u64, curve: AutoCurve, from_current: bool)
661: fn audio.AutoLanes.start_lagged(mut a: AutoLanes, p: AutoParam, from: f32, to: f32, dur_frames: u64, curve: AutoCurve, from_current: bool, lag: u64)
662: fn audio.AutoLanes.advance(mut a: AutoLanes, frames: u64)
663: fn audio.AutoLanes.value_or(a: AutoLanes, p: AutoParam, fallback: f32) -> f32
664: fn audio.AutoLanes.reset(mut a: AutoLanes)
665: const audio.FM_POOL_MAX: u64 = 24
666: const audio.MODAL_POOL_MAX: u64 = 12
667: const audio.VOCAL_POOL_MAX: u64 = 16
668: const audio.PLUCK_POOL_MAX: u64 = 16
669: const audio.CHIP_POOL_MAX: u64 = 16
670: const audio.DRUM_DEFAULTS: [f32; 4] = [0.70, 0.78, 0.16, 0.35]
671: struct audio.StudioControls { drum: [f32; 4] = DRUM_DEFAULTS, drum_target: [f32; 4] = DRUM_DEFAULTS, sub_warm: f32 = 0.68, sub_grit: f32 = 0.24, sub_bright: f32 = 0.55, fm_rev_send: f32 = 0.44, fm_dly_send: f32 = 0.32, modal_rev_send: f32 = 0.22, reese_rev_send: f32 = 0.10, send_mul: f32 = 1.0, glass_mul: f32 = 1.0 }
672: struct audio.Studio { sub_gain: f32, fm_gain: f32, vocal_gain: f32, pluck_gain: f32, chip_gain: f32, reese_gain: f32, grit_fx: GritFx, .. }
673: fn audio.Studio.new(pump_db: f32, bpm: f64) -> Studio
674: fn audio.Studio.set_space(mut st: Studio, t60_s: f32, predelay_ms: f32, damp: f32, size: f32)
675: fn audio.Studio.set_grit(mut st: Studio, bits: f32, downsample: f32, drive: f32, chorus_mix: f32)
676: fn audio.Studio.set_mono_below(mut st: Studio, hz: f32)
677: fn audio.Studio.rewind(mut st: Studio)
678: fn audio.Studio.set_events(mut st: Studio, move evs: Vec<ScheduledEvent>)
679: struct audio.SidechainDucker { gain: f32 = 1.0, min_gain: f32 = 0.53, cur_min: f32 = 0.53, hold_rem: u32 = 0u32, ducking: bool = false, att_c: f32 = 0.024, rel_c: f32 = 0.00032 }
680: fn audio.SidechainDucker.new(pump_db: f32) -> SidechainDucker
681: fn audio.duck_depth_db(pump_db: f32) -> f32
682: fn audio.SidechainDucker.set_pump_db(mut d: SidechainDucker, pump_db: f32)
683: fn audio.SidechainDucker.trigger_kick(mut d: SidechainDucker, vel: f32)
684: fn audio.SidechainDucker.step(mut d: SidechainDucker, l: f32, r: f32) -> (f32, f32)
685: struct audio.TransientShaper { fast_env: f32 = 0.0, slow_env: f32 = 0.0 }
686: fn audio.TransientShaper.new() -> TransientShaper
687: fn audio.TransientShaper.step(mut ts: TransientShaper, l: f32, r: f32, punch: f32, tight: f32) -> (f32, f32)
688: struct audio.GlueCompressor { sc_hp_l: CytomicSvf = CytomicSvf {}, sc_hp_r: CytomicSvf = CytomicSvf {}, env_lin: f32 = 0.0, thresh_db: f32 = -12.0, ratio: f32 = 4.0, makeup_lin: f32 = 1.18, mix: f32 = 0.72 }
689: fn audio.GlueCompressor.new(thresh_db: f32, ratio: f32, makeup_db: f32, mix: f32) -> GlueCompressor
690: fn audio.GlueCompressor.step(mut c: GlueCompressor, l: f32, r: f32) -> (f32, f32)
691: fn audio.GlueCompressor.gain_lin(c: GlueCompressor) -> f32
692: struct audio.KWeightBiquad { b0: f64, b1: f64, b2: f64, a1: f64, a2: f64, z1: f64 = 0.0, z2: f64 = 0.0 }
693: fn audio.KWeightBiquad.step(mut f: KWeightBiquad, x: f64) -> f64
694: fn audio.k_weight_stage1(sr: u32) -> KWeightBiquad
695: fn audio.k_weight_stage2(sr: u32) -> KWeightBiquad
696: struct audio.KWeightHopMeter { s1_l: KWeightBiquad, s2_l: KWeightBiquad, s1_r: KWeightBiquad, s2_r: KWeightBiquad, hop_len: u64, cur_sum: f64, cur_n: u64, hop_e: Vec<f64> }
697: fn audio.KWeightHopMeter.new(sr: u32, frames: u64) -> KWeightHopMeter
698: fn audio.KWeightHopMeter.frame(mut m: KWeightHopMeter, xl: f64, xr: f64) -> f64
699: fn audio.KWeightHopMeter.push(mut m: KWeightHopMeter, e: f64, frames: u64)
700: const audio.TP_FIR_P1: [f64; 12] = [-0.001222644522, 0.006816039766, -0.021591465532, 0.055688593945, -0.144771881999, 0.879320459384, 0.304509200873, -0.116300742968, 0.056051316162, -0.025776200864, 0.009960170894, -0.002682845139]
701: const audio.TP_FIR_P2: [f64; 12] = [-0.000877961502, 0.006791864312, -0.023533827844, 0.062718685021, -0.158411792641, 0.601494718666, 0.649321430256, -0.200498239555, 0.095047075585, -0.044799060729, 0.018304088323, -0.005556979892]
702: const audio.TP_FIR_P3: [f64; 12] = [0.0, 0.003248952176, -0.012621257018, 0.035163408029, -0.088115830511, 0.271476819982, 0.913892583989, -0.175934354797, 0.080460957033, -0.038569045286, 0.016517717384, -0.005519950981]
703: struct audio.LufsStats { integrated_lufs: f32, max_momentary_lufs: f32, lra_lu: f32, true_peak_dbtp: f32, clipped_samples: u64 }
704: fn audio.measure_lufs(samples: [f32], sr: u32) -> LufsStats
705: const audio.LIM_LA: u64 = 192
706: const audio.LIM_MASK: u64 = 255
707: const audio.LIM_MA: u64 = 90
708: const audio.DEC_FRAMES: u64 = 16
709: struct audio.LimiterSmooth { dq_idx: [u64; 256] = [0; 256], dq_val: [f64; 256] = [1.0; 256], dq_head: u64 = 0, dq_len: u64 = 0, g_env: f64 = 1.0, ma1: [f64; 90] = [1.0; 90], ma2: [f64; 90] = [1.0; 90], ma1_sum: f64 = 90.0, ma2_sum: f64 = 90.0, ma_pos: u64 = 0, seeded: bool = false }
710: fn audio.apply_true_peak_limiter(raw: [f32], mut dst: Vec<f32>, sr: u32, mul: f64, lim_ceil: f64)
711: fn audio.master_buffer_lufs(raw_buf: Buffer, target_lufs: f32, ceiling_dbtp: f32) -> Buffer
712: fn audio.master_loop(loop_buf: Buffer, target_lufs: f32, ceiling_dbtp: f32, preroll_ms: f32) -> Buffer
713: const audio.DEFAULT_EVENT_SEED: u64 = 0x5004_D501u64
714: enum audio.ScheduledEvent { Drum { frame: u64 pad_role: PadRole = PadRole.Kick vel: f32 = 0.8 pan: Option<f32> = .None pitch_st: f32 = 0.0 tight: f32 = 0.7 warm: f32 = 0.5 grit: f32 = 0.2 room: f32 = 0.2 punch: f32 = 0.6 bright: f32 = 0.5 seed: u64 = DEFAULT_EVENT_SEED } SubBass { frame: u64 dur_frames: u64 = 0 freq_hz: f32 = 55.0 vel: f32 = 0.8 glide_ms: f32 = 0.0 tight: f32 = 0.7 warm: f32 = 0.5 grit: f32 = 0.2 punch: f32 = 0.6 bright: f32 = 0.5 } FmPluck { frame: u64 fm_algo: FmAlgo = FmAlgo.TwoTwo freq_hz: f32 = 55.0 vel: f32 = 0.8 pan: f32 = 0.0 tight: f32 = 0.7 warm: f32 = 0.5 room: f32 = 0.2 bright: f32 = 0.5 attack_ms: f32 = 0.0 decay_mul: f32 = 1.0 detune_cents: f32 = 0.0 glide_st: f32 = 0.0 glide_ms: f32 = 0.0 } ModalHit { frame: u64 modal_mat: ModalMaterial = ModalMaterial.Glass freq_hz: f32 = 55.0 vel: f32 = 0.8 pan: f32 = 0.0 tight: f32 = 0.7 bright: f32 = 0.5 room: f32 = 0.2 seed: u64 = DEFAULT_EVENT_SEED } RiserStart { frame: u64 dur_frames: u64 = 0 vel: f32 = 0.8 bright: f32 = 0.5 seed: u64 = DEFAULT_EVENT_SEED } SidechainPulse { frame: u64 vel: f32 = 0.8 } Reese { frame: u64 dur_frames: u64 = 0 freq_hz: f32 = 55.0 vel: f32 = 0.8 glide_ms: f32 = 0.0 room: f32 = 0.2 reese: ReeseTone = ReeseTone {} attack_ms: f32 = 0.0 release_ms: f32 = 280.0 dive_oct: f32 = 0.0 } Automate { frame: u64 dur_frames: u64 = 0 param: AutoParam = AutoParam.ReeseCutoff from: Option<f32> = .None to: f32 = 0.0 curve: AutoCurve = AutoCurve.Linear } ReverseSwell { frame: u64 spec: SwellSpec = SwellSpec {} slot: Option<u32> = .None } CinemaBoom { frame: u64 freq_hz: f32 = 55.0 vel: f32 = 0.8 decay_ms: f32 = 650.0 punch: f32 = 0.6 grit: f32 = 0.2 room: f32 = 0.2 seed: u64 = DEFAULT_EVENT_SEED } Braam { frame: u64 dur_frames: u64 = 0 freq_hz: f32 = 55.0 vel: f32 = 0.8 swell_ms: f32 = 450.0 grit: f32 = 0.2 dissonant_st: f32 = 0.0 room: f32 = 0.2 } Vocal { frame: u64 dur_frames: u64 = 0 freq_hz: f32 = 55.0 vel: f32 = 0.8 pan: f32 = 0.0 vowel: Vowel = Vowel.A vowel_end: Vowel = Vowel.A morph: f32 = 1.0 attack_ms: f32 = 0.0 release_ms: f32 = 280.0 breath: f32 = 0.4 bright: f32 = 0.5 vib_cents: f32 = 12.0 vib_hz: f32 = 5.2 detune_cents: f32 = 0.0 glide_st: f32 = 0.0 glide_ms: f32 = 0.0 room: f32 = 0.2 seed: u64 = DEFAULT_EVENT_SEED } StringPluck { frame: u64 freq_hz: f32 = 55.0 vel: f32 = 0.8 pan: f32 = 0.0 damping: f32 = 0.28 pick_pos: f32 = 0.26 bright: f32 = 0.5 room: f32 = 0.2 seed: u64 = DEFAULT_EVENT_SEED } Chip { frame: u64 dur_frames: u64 = 0 wave: ChipWave = ChipWave.Pulse duty: ChipDuty = ChipDuty.Duty25 freq_hz: f32 = 55.0 vel: f32 = 0.8 pan: f32 = 0.0 arp_hz: f32 = 0.0 arp_st1: f32 = 0.0 arp_st2: f32 = 0.0 attack_ms: f32 = 0.0 decay_ms: f32 = 650.0 sustain: f32 = 1.0 release_ms: f32 = 280.0 glide_st: f32 = 0.0 glide_ms: f32 = 0.0 room: f32 = 0.2 seed: u64 = DEFAULT_EVENT_SEED } }
715: fn audio.ScheduledEvent.frame(ev: ScheduledEvent) -> u64
716: const audio.MONO_CROSSOVER_DEFAULT_HZ: f32 = 120.0
717: enum audio.SvfMode { LowPass BandPass HighPass Notch }
718: struct audio.CytomicSvf { ic1eq: f32 = 0.0, ic2eq: f32 = 0.0, g: f32 = 0.1, k: f32 = 1.4142, a1: f32 = 0.0, a2: f32 = 0.0, a3: f32 = 0.0 }
719: fn audio.CytomicSvf.new(cutoff_hz: f32, q: f32) -> CytomicSvf
720: fn audio.CytomicSvf.new_at_sr(cutoff_hz: f32, q: f32, sr_hz: f32) -> CytomicSvf
721: fn audio.CytomicSvf.set_params(mut f: CytomicSvf, cutoff_hz: f32, q: f32)
722: fn audio.CytomicSvf.set_params_at_sr(mut f: CytomicSvf, cutoff_hz: f32, q: f32, sr_hz: f32)
723: fn audio.CytomicSvf.flush_denorm(mut f: CytomicSvf)
724: fn audio.CytomicSvf.step_lp_hp(mut f: CytomicSvf, v0: f32) -> (f32, f32)
725: fn audio.CytomicSvf.step(mut f: CytomicSvf, mode: SvfMode, v0: f32) -> f32
726: struct audio.LadderFilter { s0: f32 = 0.0, s1: f32 = 0.0, s2: f32 = 0.0, s3: f32 = 0.0, g: f32 = 0.1, res_k: f32 = 0.0, drive: f32 = 1.0, g_step: f32 = 0.0, res_step: f32 = 0.0, g_target: f32 = 0.1, res_target: f32 = 0.0, ramp_left: u32 = 0u32 }
727: fn audio.LadderFilter.new(cutoff_hz: f32, resonance: f32, drive: f32) -> LadderFilter
728: fn audio.LadderFilter.new_at_sr(cutoff_hz: f32, resonance: f32, drive: f32, sr_hz: f32) -> LadderFilter
729: fn audio.LadderFilter.set_params(mut lf: LadderFilter, cutoff_hz: f32, resonance: f32, drive: f32)
730: fn audio.LadderFilter.set_params_at_sr(mut lf: LadderFilter, cutoff_hz: f32, resonance: f32, drive: f32, sr_hz: f32)
731: fn audio.LadderFilter.set_params_smooth(mut lf: LadderFilter, cutoff_hz: f32, resonance: f32, drive: f32, frames: u32)
732: fn audio.LadderFilter.set_params_smooth_at_sr(mut lf: LadderFilter, cutoff_hz: f32, resonance: f32, drive: f32, frames: u32, sr_hz: f32)
733: fn audio.LadderFilter.flush_denorm(mut lf: LadderFilter)
734: fn audio.LadderFilter.step(mut lf: LadderFilter, x: f32) -> f32
735: fn audio.LadderFilter.phase_at_sr(lf: LadderFilter, hz: f32, sr_hz: f32) -> f64
736: fn audio.LadderFilter.phase_at(lf: LadderFilter, hz: f32) -> f64
737: struct audio.Lr8Split { a1: CytomicSvf, lp_b1: CytomicSvf, lp_a2: CytomicSvf, lp_b2: CytomicSvf, hp_b1: CytomicSvf, hp_a2: CytomicSvf, hp_b2: CytomicSvf }
738: fn audio.Lr8Split.new(fc: f32) -> Lr8Split
739: fn audio.Lr8Split.step(mut s: Lr8Split, x: f32) -> (f32, f32)
740: fn audio.Lr8Split.reset_state(mut s: Lr8Split)
741: fn audio.Lr8Split.flush_denorm(mut s: Lr8Split)
742: struct audio.Hp4 { a: CytomicSvf = CytomicSvf {}, b: CytomicSvf = CytomicSvf {} }
743: fn audio.Hp4.new(cutoff_hz: f32) -> Hp4
744: fn audio.Hp4.new_at_sr(cutoff_hz: f32, sr_hz: f32) -> Hp4
745: fn audio.Hp4.set_cutoff_at_sr(mut h: Hp4, cutoff_hz: f32, sr_hz: f32)
746: fn audio.Hp4.step(mut h: Hp4, x: f32) -> f32
747: fn audio.Hp4.flush_denorm(mut h: Hp4)
748: struct audio.MidSideLowCut { mid: Hp4 = Hp4 {}, side: Hp4 = Hp4 {} }
749: fn audio.MidSideLowCut.new(mid_hz: f32, side_hz: f32) -> MidSideLowCut
750: fn audio.MidSideLowCut.new_at_sr(mid_hz: f32, side_hz: f32, sr_hz: f32) -> MidSideLowCut
751: fn audio.MidSideLowCut.set_cutoffs_at_sr(mut c: MidSideLowCut, mid_hz: f32, side_hz: f32, sr_hz: f32)
752: fn audio.MidSideLowCut.step(mut c: MidSideLowCut, l: f32, r: f32) -> (f32, f32)
753: fn audio.MidSideLowCut.flush_denorm(mut c: MidSideLowCut)
754: struct audio.MonoBassCrossover { mid: Lr8Split, side: Lr8Split, p_mid: f32 = 0.0, p_side: f32 = 0.0 }
755: fn audio.MonoBassCrossover.new(cutoff_hz: f32) -> MonoBassCrossover
756: fn audio.MonoBassCrossover.reset_state(mut xover: MonoBassCrossover)
757: fn audio.MonoBassCrossover.flush_denorm(mut xover: MonoBassCrossover)
758: fn audio.MonoBassCrossover.step(mut xover: MonoBassCrossover, l: f32, r: f32) -> (f32, f32)
759: struct audio.Ladder2x { core: LadderFilter = LadderFilter {}, up: HalfbandPoly = HalfbandPoly {}, dn: HalfbandPoly = HalfbandPoly {} }
760: fn audio.Ladder2x.new(cutoff_hz: f32, resonance: f32, drive: f32) -> Ladder2x
761: fn audio.Ladder2x.new_at_sr(cutoff_hz: f32, resonance: f32, drive: f32, sr_hz: f32) -> Ladder2x
762: fn audio.Ladder2x.set_params(mut f: Ladder2x, cutoff_hz: f32, resonance: f32, drive: f32)
763: fn audio.Ladder2x.set_params_at_sr(mut f: Ladder2x, cutoff_hz: f32, resonance: f32, drive: f32, sr_hz: f32)
764: fn audio.Ladder2x.set_params_smooth(mut f: Ladder2x, cutoff_hz: f32, resonance: f32, drive: f32, frames: u32)
765: fn audio.Ladder2x.set_params_smooth_at_sr(mut f: Ladder2x, cutoff_hz: f32, resonance: f32, drive: f32, frames: u32, sr_hz: f32)
766: fn audio.Ladder2x.flush_denorm(mut f: Ladder2x)
767: fn audio.Ladder2x.step(mut f: Ladder2x, x: f32) -> f32
768: const audio.CONVOLVER_DEFAULT_BLOCK: u64 = 1024
769: const audio.CONVOLVER_MIN_BLOCK: u64 = 256
770: const audio.CONVOLVER_MAX_BLOCK: u64 = 4096
771: const audio.CONVOLVER_MAX_IR_SAMPLES: u64 = 960_000
772: struct audio.Convolver { .. }
773: fn audio.Convolver.new(ir: [f32], block_size: u64) -> Convolver
774: fn audio.Convolver.block_size(c: Convolver) -> u64
775: fn audio.Convolver.ir_len(c: Convolver) -> u64
776: fn audio.Convolver.partitions(c: Convolver) -> u64
777: fn audio.Convolver.reset(mut c: Convolver)
778: fn audio.Convolver.process_block(mut c: Convolver, input: [f32], mut output: Vec<f32>)
779: fn audio.Convolver.process_buffer(mut c: Convolver, input: [f32], tail: bool) -> Buffer
780: struct audio.StereoConvolver { .. }
781: fn audio.StereoConvolver.from_mono(ir: [f32], block_size: u64) -> StereoConvolver
782: fn audio.StereoConvolver.from_stereo(ir_l: [f32], ir_r: [f32], block_size: u64) -> StereoConvolver
783: fn audio.StereoConvolver.from_true_stereo(ir_ll: [f32], ir_lr: [f32], ir_rl: [f32], ir_rr: [f32], block_size: u64,) -> StereoConvolver
784: fn audio.StereoConvolver.block_size(c: StereoConvolver) -> u64
785: fn audio.StereoConvolver.ir_len(c: StereoConvolver) -> u64
786: fn audio.StereoConvolver.reset(mut c: StereoConvolver)
787: fn audio.StereoConvolver.process_stereo(mut c: StereoConvolver, in_l: [f32], in_r: [f32], mut out_l: Vec<f32>, mut out_r: Vec<f32>,)
788: fn audio.StereoConvolver.process_buffer(mut c: StereoConvolver, in_l: [f32], in_r: [f32], tail: bool,) -> Buffer
789: struct audio.GritFx { .. }
790: fn audio.GritFx.new(bits: f32, downsample: f32, drive: f32, chorus_mix: f32) -> GritFx
791: fn audio.GritFx.default() -> GritFx
792: fn audio.GritFx.set_params(mut fx: GritFx, bits: f32, downsample: f32, drive: f32, chorus_mix: f32)
793: fn audio.GritFx.set_chorus(mut fx: GritFx, rate_hz: f32, depth_ms: f32, mix: f32)
794: fn audio.GritFx.reset(mut fx: GritFx)
795: fn audio.GritFx.step(mut fx: GritFx, l: f32, r: f32) -> (f32, f32)
796: fn audio.GritFx.process_buffer(mut fx: GritFx, mut buf: Buffer)
797: enum audio.EnsembleMode { Solina JunoI JunoII Custom }
798: struct audio.EnsembleChorus { .. }
799: fn audio.EnsembleChorus.new(mode: EnsembleMode, mix: f32) -> EnsembleChorus
800: fn audio.EnsembleChorus.new_at_sr(mode: EnsembleMode, mix: f32, sr_hz: f32) -> EnsembleChorus
801: fn audio.EnsembleChorus.set_mode(mut c: EnsembleChorus, mode: EnsembleMode)
802: fn audio.EnsembleChorus.set_params(mut c: EnsembleChorus, rate_hz: f32, depth: f32, mix: f32)
803: fn audio.EnsembleChorus.set_shimmer(mut c: EnsembleChorus, fast_rate_hz: f32, fast_depth_ms: f32, bbd_cutoff_hz: f32)
804: fn audio.EnsembleChorus.reset(mut c: EnsembleChorus)
805: fn audio.EnsembleChorus.step(mut c: EnsembleChorus, l_in: f32, r_in: f32) -> (f32, f32)
806: fn audio.EnsembleChorus.process_buffer(mut c: EnsembleChorus, mut buf: Buffer)
807: struct audio.TapeDrift { .. }
808: fn audio.TapeDrift.new(wow: f32, flutter: f32, seed: u64) -> TapeDrift
809: fn audio.TapeDrift.new_at_sr(wow: f32, flutter: f32, sr_hz: f32, seed: u64) -> TapeDrift
810: fn audio.TapeDrift.set_params(mut td: TapeDrift, wow: f32, flutter: f32, drift: f32, stereo: f32)
811: fn audio.TapeDrift.set_rates(mut td: TapeDrift, wow_hz: f32, flutter_hz: f32)
812: fn audio.TapeDrift.reset(mut td: TapeDrift)
813: fn audio.TapeDrift.step(mut td: TapeDrift, l_in: f32, r_in: f32) -> (f32, f32)
814: fn audio.TapeDrift.process_buffer(mut td: TapeDrift, mut buf: Buffer)
815: struct audio.AllpassStage { a: f32, x1: f32 = 0.0, y1: f32 = 0.0 }
816: fn audio.AllpassStage.step(mut st: AllpassStage, x: f32) -> f32
817: fn audio.AllpassStage.flush_denorm(mut st: AllpassStage)
818: struct audio.HalfbandPoly { b0_s0: AllpassStage = AllpassStage { a: 0.07986643 }, b0_s1: AllpassStage = AllpassStage { a: 0.54535365 }, b1_s0: AllpassStage = AllpassStage { a: 0.28382934 }, b1_s1: AllpassStage = AllpassStage { a: 0.83441189 }, b1_dly: f32 = 0.0 }
819: fn audio.HalfbandPoly.new() -> HalfbandPoly
820: fn audio.HalfbandPoly.flush_denorm(mut hb: HalfbandPoly)
821: fn audio.HalfbandPoly.upsample(mut hb: HalfbandPoly, x: f32) -> (f32, f32)
822: fn audio.HalfbandPoly.downsample(mut hb: HalfbandPoly, x0: f32, x1: f32) -> f32
823: struct audio.TapeSaturator { up_l: HalfbandPoly = HalfbandPoly {}, up_r: HalfbandPoly = HalfbandPoly {}, dn_l: HalfbandPoly = HalfbandPoly {}, dn_r: HalfbandPoly = HalfbandPoly {}, dc_x_l: f32 = 0.0, dc_y_l: f32 = 0.0, dc_x_r: f32 = 0.0, dc_y_r: f32 = 0.0, dc_r: f32 = 0.99869, .. }
824: fn audio.TapeSaturator.new() -> TapeSaturator
825: fn audio.TapeSaturator.set_sample_rate(mut sat: TapeSaturator, sr_hz: f32)
826: fn audio.oversample_chain_phase(hz: f32) -> f64
827: fn audio.cmul_f64(a: (f64, f64), b: (f64, f64)) -> (f64, f64)
828: fn audio.cdiv_f64(a: (f64, f64), b: (f64, f64)) -> (f64, f64)
829: fn audio.TapeSaturator.step(mut sat: TapeSaturator, l: f32, r: f32, grit: f32, warm: f32) -> (f32, f32)
830: struct audio.TapeSaturator4x { up1_l: HalfbandPoly = HalfbandPoly {}, up2_l: HalfbandPoly = HalfbandPoly {}, up1_r: HalfbandPoly = HalfbandPoly {}, up2_r: HalfbandPoly = HalfbandPoly {}, dn2_l: HalfbandPoly = HalfbandPoly {}, dn1_l: HalfbandPoly = HalfbandPoly {}, dn2_r: HalfbandPoly = HalfbandPoly {}, dn1_r: HalfbandPoly = HalfbandPoly {}, dc_x_l: f32 = 0.0, dc_y_l: f32 = 0.0, dc_x_r: f32 = 0.0, dc_y_r: f32 = 0.0, dc_r: f32 = 0.99869, .. }
831: fn audio.TapeSaturator4x.new() -> TapeSaturator4x
832: fn audio.TapeSaturator4x.set_sample_rate(mut sat: TapeSaturator4x, sr_hz: f32)
833: fn audio.TapeSaturator4x.step(mut sat: TapeSaturator4x, l: f32, r: f32, grit: f32, warm: f32) -> (f32, f32)
834: struct audio.HouseholderFdnReverb { ring: Vec<f32>, pre_ring: Vec<f32>, diff1_l: Vec<f32>, diff2_l: Vec<f32>, diff1_r: Vec<f32>, diff2_r: Vec<f32>, head: u64, pre_samples: u64, in_hp_l: CytomicSvf, in_hp_r: CytomicSvf, lp_a: simd<f32, 4>, lp_b: simd<f32, 4>, lf_a: simd<f32, 4>, lf_b: simd<f32, 4>, gain_a: simd<f32, 4>, gain_b: simd<f32, 4>, pole_a: simd<f32, 4>, pole_b: simd<f32, 4>, lf_diff_a: simd<f32, 4>, lf_diff_b: simd<f32, 4>, lf_pole: simd<f32, 4>, len_a: [f32; 4], len_b: [f32; 4], er_dly_l: [u64; 12], er_dly_r: [u64; 12], er_lp_l: f32, er_lp_r: f32, t60_s: f32, damp: f32, lf_ratio: f32, lf_xover_hz: f32, lf_active: bool, size: f32, early_level: f32, lfo_a: f32, lfo_b: f32, mod_depth: f32, mod_custom: bool }
835: fn audio.HouseholderFdnReverb.new(decay_t60_s: f32, predelay_ms: f32, damp: f32) -> HouseholderFdnReverb
836: fn audio.HouseholderFdnReverb.set_params(mut rev: HouseholderFdnReverb, decay_t60_s: f32, predelay_ms: f32, damp: f32)
837: fn audio.HouseholderFdnReverb.set_size(mut rev: HouseholderFdnReverb, size: f32)
838: fn audio.HouseholderFdnReverb.set_input_hpf_hz(mut rev: HouseholderFdnReverb, hz: f32)
839: fn audio.HouseholderFdnReverb.set_early_level(mut rev: HouseholderFdnReverb, level: f32)
840: fn audio.HouseholderFdnReverb.set_lf_damp(mut rev: HouseholderFdnReverb, lf_ratio: f32, crossover_hz: f32)
841: fn audio.HouseholderFdnReverb.set_mod_depth(mut rev: HouseholderFdnReverb, depth: f32)
842: fn audio.HouseholderFdnReverb.reset(mut rev: HouseholderFdnReverb)
843: fn audio.HouseholderFdnReverb.step(mut rev: HouseholderFdnReverb, send_l: f32, send_r: f32, inject_denorm: bool) -> (f32, f32)
844: struct audio.PingPongDelay { buf_l: Vec<f32>, buf_r: Vec<f32>, head: u64, delay_samples: u64, feedback: f32, bp_l: CytomicSvf, bp_r: CytomicSvf }
845: fn audio.PingPongDelay.new(delay_ms: f32, feedback: f32) -> PingPongDelay
846: fn audio.PingPongDelay.set_params(mut d: PingPongDelay, delay_ms: f32, feedback: f32)
847: fn audio.PingPongDelay.reset(mut d: PingPongDelay)
848: fn audio.PingPongDelay.step(mut d: PingPongDelay, send_l: f32, send_r: f32) -> (f32, f32)
849: const audio.STUDIO_STEM_COUNT: u64 = 14
850: fn audio.studio_stem_name(idx: u64) -> str
851: fn audio.Studio.render_block(mut st: Studio, clips: [Buffer], clip_onsets: [u64], start_frame: u64, want_frames: u64, mut out_lr: [f32],)
852: fn audio.Studio.render_block_stems(mut st: Studio, clips: [Buffer], clip_onsets: [u64], start_frame: u64, want_frames: u64, mut out_lr: [f32], mut out_stems: [f32], mut out_bus_gains: [f32],)
853: struct audio.ChunkMetrics { mean: f32, peak: f32, rms: f32, level_db: f32 }
854: fn audio.measure_chunk(samples: [f32]) -> ChunkMetrics
855: fn audio.level_db(samples: [f32]) -> f32
856: enum audio.OscShape { Sine Saw Pulse Tri }
857: fn audio.poly_blep(t: f32, dt: f32) -> f32
858: fn audio.poly_blep_x4(t: simd<f32, 4>, dt: simd<f32, 4>) -> simd<f32, 4>
859: struct audio.PolyBlepOsc { phase: f32 = 0.0, tri_state: f32 = 0.0 }
860: fn audio.PolyBlepOsc.new(init_phase: f32) -> PolyBlepOsc
861: fn audio.PolyBlepOsc.step(mut osc: PolyBlepOsc, shape: OscShape, freq_hz: f32, pw: f32) -> f32
862: struct audio.UnisonSupersaw { ph_a: simd<f32, 4>, ph_b: simd<f32, 4> }
863: fn audio.UnisonSupersaw.new(seed: u64) -> UnisonSupersaw
864: fn audio.UnisonSupersaw.step(mut u: UnisonSupersaw, freq_hz: f32, detune_cents: f32, width: f32) -> (f32, f32)
865: const audio.WARM_SUB_DEFAULT_REL_C: f32 = 0.000267028809
866: struct audio.WarmSubOsc { .. }
867: fn audio.WarmSubOsc.new() -> WarmSubOsc
868: fn audio.WarmSubOsc.set_tight(mut sub: WarmSubOsc, tight: f32)
869: fn audio.WarmSubOsc.trigger(mut sub: WarmSubOsc, target_hz_in: f32, vel: f32, dur_frames: u64, glide_ms: f32, punch: f32)
870: fn audio.WarmSubOsc.step(mut sub: WarmSubOsc, warm: f32) -> f32
871: fn audio.WarmSubOsc.current_hz(sub: WarmSubOsc) -> f32
872: enum audio.DeclickStrength { Gentle, Balanced, Strong }
873: fn audio.declick(mut pcm: [f32], sample_rate: u32, strength: DeclickStrength) -> Option<u64>
874: const audio.PAUSE_FRAME_SAMPLES: u64 = 320
875: struct audio.FrameLevel { quiet: bool, speech: bool }
876: struct audio.PauseThresholds { minimum_piece_ms: u32, pause_ms: u32, long_piece_ms: u32, long_piece_pause_ms: u32 }
877: fn audio.PauseThresholds.default() -> PauseThresholds
878: fn audio.PauseThresholds.dictation() -> PauseThresholds
879: fn audio.PauseThresholds.meeting() -> PauseThresholds
880: fn audio.pause_ms_to_samples(ms: u32) -> u64
881: struct audio.SpeechFrames { floor_db: f32, has_floor: u32 }
882: fn audio.SpeechFrames.new() -> SpeechFrames
883: fn audio.SpeechFrames.quiet_at(level: f32, floor: f32) -> bool
884: fn audio.SpeechFrames.measure(mut sf: SpeechFrames, frame: [f32]) -> (f32, f32)
885: fn audio.SpeechFrames.classify(mut sf: SpeechFrames, frame: [f32]) -> FrameLevel
886: fn audio.SpeechFrames.is_speech(mut sf: SpeechFrames, frame: [f32]) -> bool
887: struct audio.SpeechFramer { speech: SpeechFrames, frame: Vec<f32>, frame_len: u64, last_speech: bool }
888: fn audio.SpeechFramer.new() -> SpeechFramer
889: fn audio.SpeechFramer.reset(mut f: SpeechFramer)
890: fn audio.SpeechFramer.push(mut f: SpeechFramer, samples: [f32]) -> bool
891: struct audio.PauseSegmenter { thresholds: PauseThresholds, speech: SpeechFrames, frame: Vec<f32>, frame_len: u64, position: u64, piece_start: u64, silent_frames: u64, heard_speech: bool }
892: fn audio.PauseSegmenter.new(thresholds: PauseThresholds) -> PauseSegmenter
893: fn audio.PauseSegmenter.default() -> PauseSegmenter
894: fn audio.PauseSegmenter.for_dictation() -> PauseSegmenter
895: fn audio.PauseSegmenter.for_meeting() -> PauseSegmenter
896: fn audio.PauseSegmenter.set_piece_start(mut seg: PauseSegmenter, piece_start: u64)
897: fn audio.PauseSegmenter.push_cuts(mut seg: PauseSegmenter, samples: [f32], mut out_cuts: [u64]) -> u64
898: fn audio.PauseSegmenter.push(mut seg: PauseSegmenter, samples: [f32]) -> Option<u64>
899: struct audio.VadParams { threshold: f32, neg_threshold: f32, min_speech_ms: u32, min_silence_ms: u32, speech_pad_ms: u32, max_speech_ms: u32, min_silence_at_max_speech_ms: u32, use_max_possible_silence: u32 }
900: fn audio.VadParams.silero_default() -> VadParams
901: fn audio.vad_probs_to_segments(probs: [f32], n_samples: i64, frame_samples: i64, p: VadParams, mut out_starts: [i64], mut out_ends: [i64],) -> i64
902: struct audio.LiveVadEndpoint { threshold: f32, neg_threshold: f32, frame_ms: u32, in_speech: u32, saw_speech: u32, speech_ms: u32, silence_ms: u32 }
903: fn audio.LiveVadEndpoint.new(threshold: f32, neg_threshold: f32, frame_ms: u32) -> LiveVadEndpoint
904: fn audio.LiveVadEndpoint.step(mut ep: LiveVadEndpoint, prob: f32) -> u32
905: fn audio.LiveVadEndpoint.tail_settled(ep: LiveVadEndpoint, grace_ms: u32) -> bool
906: const audio.PV_FFT_N: u64 = 2048
907: const audio.PV_HOP: u64 = 512
908: struct audio.PitchReading { hz: f32, clarity: f32 }
909: struct audio.YinDetector { sample_rate: u32, window: u64, tau_min: u64, tau_max: u64, threshold: f32 = 0.15, cmndf: Vec<f32> }
910: fn audio.YinDetector.new(sample_rate: u32, min_hz: f32, max_hz: f32, window: u64) -> YinDetector
911: fn audio.YinDetector.span(d: YinDetector) -> u64
912: fn audio.YinDetector.detect(mut d: YinDetector, x: [f32]) -> Option<PitchReading>
913: fn audio.psola_marks(x: [f32], period: f32) -> Vec<u64>
914: fn audio.psola_shift(x: [f32], marks: [u64], period: f32, ratio: f32) -> Vec<f32>
915: fn audio.phase_vocoder_stretch(x: [f32], stretch: f32) -> Vec<f32>
916: fn audio.phase_vocoder_pitch_shift(x: [f32], semitones: f32) -> Vec<f32>
917: const audio.ANALOG_DEFAULT_VOICES: u64 = 16
918: const audio.ANALOG_MAX_VOICES: u64 = 32
919: struct audio.AnalogPolyVoice { active: bool, gate: bool, note_seq: u64, note_midi: f32, vel: f32, cur_oct: f32, target_oct: f32, glide_c: f32, osc1: [PolyBlepOsc; 8], osc2: [PolyBlepOsc; 8], sub: PolyBlepOsc, pink: PinkNoise, rng: u64, drift_s0: f32, drift_s1: f32, drift_s2: f32, pitch_tol_cents: f32, cutoff_tol_oct: f32, pan_base: f32, amp_env: AdsrEnv, mod_env: AdsrEnv, lfo1: AnalogLfo, lfo2: AnalogLfo, hpf_l: CytomicSvf, hpf_r: CytomicSvf, hpf_on: bool, lpf_l: Ladder2x, lpf_r: Ladder2x, ctl_rem: u32, last_l: f32, last_r: f32, steal_l: f32, steal_r: f32, steal_decay: f32, .. }
920: fn audio.AnalogPolyVoice.new(sr_hz: f32, seed: u64) -> AnalogPolyVoice
921: fn audio.new_analog_pool(count: u64, sr_hz: f32, seed: u64) -> Vec<AnalogPolyVoice>
922: fn audio.AnalogPolyVoice.trigger(mut v: AnalogPolyVoice, p: AnalogPatch, freq_hz: f32, vel: f32, seq: u64, start_oct: f32, use_glide: bool, mod_wheel: f32, sr: f32,)
923: fn audio.AnalogPolyVoice.step(mut v: AnalogPolyVoice, p: AnalogPatch, mod_wheel: f32, bend_st: f32, sr: f32) -> (f32, f32)
924: struct audio.AnalogPolySynth { patch: AnalogPatch, voices: Vec<AnalogPolyVoice>, max_voices: u64, sr: f32, seed: u64, seq: u64, mod_wheel: f32, pitch_bend_st: f32, last_note_oct: f32, has_last_note: bool }
925: fn audio.AnalogPolySynth.new(patch: AnalogPatch, seed: u64) -> AnalogPolySynth
926: fn audio.AnalogPolySynth.with_config(patch: AnalogPatch, max_voices: u64, sr_hz: f32, seed: u64) -> AnalogPolySynth
927: fn audio.AnalogPolySynth.set_patch(mut s: AnalogPolySynth, patch: AnalogPatch)
928: fn audio.AnalogPolySynth.set_sample_rate(mut s: AnalogPolySynth, sr_hz: f32)
929: fn audio.AnalogPolySynth.note_on(mut s: AnalogPolySynth, freq_hz: f32, vel: f32)
930: fn audio.AnalogPolySynth.note_on_midi(mut s: AnalogPolySynth, midi: f32, vel: f32)
931: fn audio.AnalogPolySynth.note_off(mut s: AnalogPolySynth, freq_hz: f32)
932: fn audio.AnalogPolySynth.note_off_midi(mut s: AnalogPolySynth, midi: f32)
933: fn audio.AnalogPolySynth.all_notes_off(mut s: AnalogPolySynth)
934: fn audio.AnalogPolySynth.reset(mut s: AnalogPolySynth)
935: fn audio.AnalogPolySynth.active_voices(s: AnalogPolySynth) -> u64
936: fn audio.AnalogPolySynth.set_mod_wheel(mut s: AnalogPolySynth, amount: f32)
937: fn audio.AnalogPolySynth.set_pitch_bend(mut s: AnalogPolySynth, semitones: f32)
938: fn audio.AnalogPolySynth.step_stereo(mut s: AnalogPolySynth) -> (f32, f32)
939: fn audio.AnalogPolySynth.render_stereo_add(mut s: AnalogPolySynth, mut out_lr: [f32], frames: u64)
940: enum audio.LfoShape { Sine Tri SampleHold }
941: struct audio.AnalogPatch { osc1_shape: OscShape = OscShape.Saw, osc1_level: f32 = 0.65, osc1_pw: f32 = 0.50, osc1_semi: f32 = 0.0, osc1_detune: f32 = 0.0, osc2_shape: OscShape = OscShape.Saw, osc2_level: f32 = 0.50, osc2_pw: f32 = 0.50, osc2_semi: f32 = 0.0, osc2_detune: f32 = 7.0, sub_oct: u8 = 1u8, sub_shape: OscShape = OscShape.Pulse, sub_level: f32 = 0.35, noise_level: f32 = 0.0, noise_pink: f32 = 0.60, unison: u8 = 1u8, unison_detune: f32 = 10.0, unison_spread: f32 = 0.65, hpf_cutoff_hz: f32 = 0.0, hpf_res: f32 = 0.0, hpf_env_oct: f32 = 0.0, lpf_cutoff_hz: f32 = 1200.0, lpf_res: f32 = 0.25, lpf_drive: f32 = 1.35, lpf_keytrack: f32 = 0.45, lpf_vel_oct: f32 = 1.0, lpf_env_oct: f32 = 2.0, amp_attack_ms: f32 = 8.0, amp_decay_ms: f32 = 240.0, amp_sustain: f32 = 0.78, amp_release_ms: f32 = 220.0, mod_attack_ms: f32 = 8.0, mod_decay_ms: f32 = 320.0, mod_sustain: f32 = 0.25, mod_release_ms: f32 = 240.0, mod_pitch_st: f32 = 0.0, lfo1_shape: LfoShape = LfoShape.Sine, lfo1_rate_hz: f32 = 5.0, lfo1_sync: bool = false, lfo1_delay_ms: f32 = 0.0, lfo1_pitch_cents: f32 = 0.0, lfo1_pwm: f32 = 0.0, lfo1_cutoff_oct: f32 = 0.0, lfo2_shape: LfoShape = LfoShape.Tri, lfo2_rate_hz: f32 = 0.65, lfo2_sync: bool = false, lfo2_pitch_cents: f32 = 0.0, lfo2_pwm: f32 = 0.0, lfo2_cutoff_oct: f32 = 0.0, mod_wheel_pitch_cents: f32 = 24.0, mod_wheel_cutoff_oct: f32 = 0.60, glide_ms: f32 = 0.0, drift: f32 = 0.35, drift_cents: f32 = 5.5, pan_spread: f32 = 0.30, vel_amp: f32 = 0.70, gain: f32 = 0.36 }
942: fn audio.AnalogPatch.default() -> AnalogPatch
943: fn audio.AnalogPatch.moog_lead_or_bass() -> AnalogPatch
944: fn audio.AnalogPatch.cs80_brass_pad() -> AnalogPatch
945: fn audio.AnalogPatch.juno_strings() -> AnalogPatch
946: fn audio.AnalogPatch.horror_drone() -> AnalogPatch
947: enum audio.AdsrStage { Idle Attack Decay Sustain Release }
948: struct audio.AdsrEnv { stage: AdsrStage = AdsrStage.Idle, value: f32 = 0.0, att_c: f32 = 0.01, dec_c: f32 = 0.001, sustain: f32 = 0.75, rel_c: f32 = 0.001 }
949: fn audio.AdsrEnv.set_rates(mut e: AdsrEnv, att_ms: f32, dec_ms: f32, sustain: f32, rel_ms: f32, sr: f32)
950: fn audio.AdsrEnv.gate_on(mut e: AdsrEnv, reset_zero: bool)
951: fn audio.AdsrEnv.gate_off(mut e: AdsrEnv)
952: fn audio.AdsrEnv.step(mut e: AdsrEnv) -> f32
953: struct audio.AnalogLfo { phase: f32 = 0.0, hold: f32 = 0.0, delay_env: f32 = 1.0, delay_inc: f32 = 0.0 }
954: fn audio.AnalogLfo.on_note(mut lfo: AnalogLfo, sync: bool, delay_ms: f32, sr: f32, mut rng: u64)
955: fn audio.AnalogLfo.step(mut lfo: AnalogLfo, shape: LfoShape, rate_hz: f32, sr: f32, mut rng: u64) -> f32
956: struct audio.PinkNoise { b0: f32 = 0.0, b1: f32 = 0.0, b2: f32 = 0.0 }
957: fn audio.PinkNoise.step(mut pn: PinkNoise, white: f32) -> f32
958: const audio.BRAAM_MIN_FRAMES: u64 = 128
959: struct audio.BraamHorn { active: bool = false, gate: bool = false, cur_oct: f32 = 5.6147, target_oct: f32 = 5.6147, glide_c: f32 = 0.004, sub_phase: f32 = 0.0, ph_a: simd<f32, 4> = std.simd.f32x4.from_array([0.0, 0.27, 0.53, 0.79]), ph_b: simd<f32, 4> = std.simd.f32x4.from_array([0.13, 0.64, 0.38, 0.91]), ratios_a: simd<f32, 4> = std.simd.f32x4.splat(1.0), ratios_b: simd<f32, 4> = std.simd.f32x4.splat(2.0), tension_mix: f32 = 0.0, rem_frames: u64 = 0, swell_pos: u64 = 0, swell_frames: u64 = 24000, swell_env: f32 = 0.0, lip_env: f32 = 0.0, lip_decay: f32 = 0.9988, amp_env: f32 = 0.0, att_c: f32 = 0.004, rel_c: f32 = 0.00095, breath_lfo: f32 = 0.0, vel: f32 = 0.9, grit: f32 = 0.55, room_send: f32 = 0.45, key_track: f32 = 0.35, bell_flare: f32 = 0.22, breath_amt: f32 = 0.10, rng: u64 = 0xB4AA_0001u64, breath_hp: CytomicSvf = CytomicSvf {}, breath_lp: CytomicSvf = CytomicSvf {}, flare_lp_l: f32 = 0.0, flare_lp_r: f32 = 0.0, steep_dn_l: HalfbandPoly = HalfbandPoly {}, steep_dn_r: HalfbandPoly = HalfbandPoly {}, ms_cut: MidSideLowCut = MidSideLowCut {}, lad_l: LadderFilter = LadderFilter {}, lad_r: LadderFilter = LadderFilter {}, sat: TapeSaturator = TapeSaturator {}, post_side: Hp4 = Hp4 {}, rev_lp_l: f32 = 0.0, rev_lp_r: f32 = 0.0 }
960: fn audio.BraamHorn.new() -> BraamHorn
961: fn audio.BraamHorn.set_character(mut br: BraamHorn, key_track: f32, bell_flare: f32, breath: f32)
962: fn audio.BraamHorn.reset(mut br: BraamHorn)
963: fn audio.BraamHorn.trigger(mut br: BraamHorn, freq_hz: f32, vel: f32, dur_frames: u64, swell_ms: f32, grit: f32, dissonant_st: f32, room: f32,)
964: fn audio.BraamHorn.update_quantum(mut br: BraamHorn)
965: fn audio.BraamHorn.step(mut br: BraamHorn) -> (f32, f32, f32, f32)
966: const audio.CHIP_MIN_FRAMES: u64 = 32
967: enum audio.ChipDuty { Duty12 Duty25 Duty50 Duty75 }
968: enum audio.ChipWave { Pulse Triangle Noise NoiseMetallic }
969: struct audio.ChipOsc { phase: f32 = 0.0, lfsr: u16 = 1u16, noise_acc: f32 = 0.0, noise_out: f32 = -1.0 }
970: fn audio.ChipOsc.new(seed: u64) -> ChipOsc
971: fn audio.ChipOsc.step_pulse(mut osc: ChipOsc, freq_hz: f32, duty: ChipDuty) -> f32
972: fn audio.ChipOsc.step_triangle(mut osc: ChipOsc, freq_hz: f32) -> f32
973: fn audio.ChipOsc.step_noise(mut osc: ChipOsc, freq_hz: f32, metallic: bool) -> f32
974: fn audio.ChipOsc.step(mut osc: ChipOsc, wave: ChipWave, freq_hz: f32, duty: ChipDuty) -> f32
975: struct audio.ChipVoice { .. }
976: fn audio.ChipVoice.new() -> ChipVoice
977: fn audio.ChipVoice.reset(mut v: ChipVoice)
978: fn audio.pick_chip_voice(voices: [ChipVoice]) -> u64
979: fn audio.ChipVoice.trigger(mut v: ChipVoice, wave: ChipWave, duty: ChipDuty, freq_hz: f32, dur_frames: u64, vel: f32, pan: f32, arp_hz: f32, st1: f32, st2: f32, attack_ms: f32, decay_ms: f32, sustain: f32, release_ms: f32, glide_st: f32, glide_ms: f32, room: f32, seed: u64,)
980: fn audio.ChipVoice.current_hz(v: ChipVoice) -> f32
981: fn audio.ChipVoice.step(mut v: ChipVoice) -> (f32, f32)
982: struct audio.SubPhaseLock { locked: bool = false, phase: f32 = 0.0, chain_cycles: f64 = 0.0 }
983: struct audio.CinemaDrumVoice { active: bool = false, age: u32 = 0u32, max_frames: u32 = 0u32, root_hz: f32 = 49.0, cur_hz: f64 = 340.0, r_stage1: f64 = 0.9973, r_stage2: f64 = 0.99945, r_stage3: f64 = 0.99978, mode_ph: simd<f32, 4> = std.simd.f32x4.splat(0.0), mode_env: simd<f32, 4> = std.simd.f32x4.splat(0.0), mode_decay: simd<f32, 4> = std.simd.f32x4.splat(0.999), mode_weights: simd<f32, 4> = std.simd.f32x4.splat(0.0), thud_env: f32 = 0.0, thud_decay: f32 = 0.998, crack_env: f32 = 0.0, crack_decay: f32 = 0.996, thud_gain: f32 = 0.0, crack_gain: f32 = 0.0, crack_lp_l: f32 = 0.0, crack_lp_r: f32 = 0.0, thud_svf: CytomicSvf = CytomicSvf {}, crack_svf_l: CytomicSvf = CytomicSvf {}, crack_svf_r: CytomicSvf = CytomicSvf {}, up: HalfbandPoly = HalfbandPoly {}, dn: HalfbandPoly = HalfbandPoly {}, dc_x: f32 = 0.0, dc_y: f32 = 0.0, last_out_l: f32 = 0.0, last_out_r: f32 = 0.0, vel_gain: f32 = 1.0, punch: f32 = 0.8, grit: f32 = 0.45, room_send: f32 = 0.35, rng_l: u64 = 0xC14E_A001u64, rng_r: u64 = 0xC14E_B002u64 }
984: struct audio.CinemaDrum { voices: [CinemaDrumVoice; 4] = [CinemaDrumVoice {}; 4], drained: bool = true, steal_l: f32 = 0.0, steal_r: f32 = 0.0, hall_lp_l: f32 = 0.0, hall_lp_r: f32 = 0.0 }
985: fn audio.CinemaDrum.new() -> CinemaDrum
986: fn audio.CinemaDrum.reset(mut drum: CinemaDrum)
987: fn audio.CinemaDrum.trigger(mut drum: CinemaDrum, root_hz: f32, vel: f32, decay_ms: f32, punch: f32, grit: f32, room: f32, seed: u64, lock: SubPhaseLock,)
988: fn audio.CinemaDrum.step(mut drum: CinemaDrum, inject_denorm: bool) -> (f32, f32, f32, f32)
989: enum audio.PadRole { Kick ClosedHat OpenHat Rim Clap FoleyFlip FoleyLock FoleySwitch FoleyRatchet FoleyTick FoleySlide FoleyWave FoleyThock FoleyShutter FoleySwoosh FoleyRoll }
990: fn audio.pad_role_index(role: PadRole) -> u64
991: enum audio.PadSynthKind { None AnalogKick MetallicHatClosed MetallicHatOpen TactileRim MicroClap ModalWood ModalMetal ModalGlass }
992: enum audio.ChokeGroup { Hats Kick }
993: struct audio.DrumPadConfig { clip_slot: Option<u64> = .None, clip_gain: f32 = 0.0, max_clip_ms: f32 = 450.0, synth_kind: PadSynthKind = PadSynthKind.None, synth_gain: f32 = 0.8, base_hz: f32 = 52.0, choke_group: Option<ChokeGroup> = .None, pan: f32 = 0.0, reverb_send: f32 = 0.12, delay_send: f32 = 0.0 }
994: fn audio.sinc8_stereo(samples: [f32], src_frames: u64, sf: f64) -> (f32, f32)
995: struct audio.DrumVoice { active: bool = false, pad_idx: u8 = 0u8, choke_group: Option<ChokeGroup> = .None, choking: bool = false, choke_gain: f32 = 1.0, age: u32 = 0u32, max_frames: u32 = 0u32, clip_slot: Option<u64> = .None, clip_pos: f64 = 0.0, clip_step: f64 = 1.0, clip_end: u64 = 0, clip_gain: f32 = 0.0, synth_kind: PadSynthKind = PadSynthKind.None, synth_gain: f32 = 0.0, phase: f32 = 0.0, base_hz: f32 = 52.0, amp_env: f32 = 0.0, amp_decay: f32 = 0.999, pitch_fast: f32 = 0.0, pitch_slow: f32 = 0.0, hat_rate: f32 = 0.0, hat_ph_a: simd<f32, 4> = std.simd.f32x4.splat(0.0), hat_ph_b: f32 = 0.0, hat_ph_c: f32 = 0.0, hat_lp: f32 = 0.0, svf: CytomicSvf = CytomicSvf {}, modal_slot: Option<u64> = .None, rng: u64 = 0x7777u64, pan_l: f32 = 1.0, pan_r: f32 = 1.0, rev_send: f32 = 0.1, dly_send: f32 = 0.0 }
996: const audio.DRUM_VOICES_MAX: u64 = 20
997: const audio.DRUM_MODALS_MAX: u64 = 6
998: struct audio.HybridDrumRack { .. }
999: fn audio.HybridDrumRack.reset(mut rack: HybridDrumRack)
1000: fn audio.HybridDrumRack.new() -> HybridDrumRack
1001: fn audio.HybridDrumRack.trigger(mut rack: HybridDrumRack, role: PadRole, clips: [Buffer], clip_onsets: [u64], vel: f32, pitch_semitones: f32, pan_override: Option<f32>, tight: f32, punch: f32, bright: f32, room: f32, seed: u64,)
1002: fn audio.HybridDrumRack.step(mut rack: HybridDrumRack, clips: [Buffer], inject_denorm: bool,) -> (f32, f32, f32, f32, f32, f32)
1003: enum audio.FmAlgo { TwoTwo ThreeToOne Stack4 Additive4 }
1004: const audio.FM_DEFAULT_RELEASE_MS: f32 = 120.0
1005: struct audio.FmOpEnv { attack_ms: f32 = 1.2, decay_ms: f32 = 250.0, sustain: f32 = 0.0, release_ms: f32 = 120.0 }
1006: struct audio.FmPatch { algo: FmAlgo = FmAlgo.TwoTwo, ratios: [f32; 4] = [1.0, 2.0, 1.003, 3.005], levels: [f32; 4] = [0.66, 0.25, 0.62, 0.20], mod_index: f32 = 1.0, feedback: f32 = 0.08, envs: [FmOpEnv; 4] = [FmOpEnv {}; 4] }
1007: struct audio.FmVoice { active: bool = false, gate: bool = false, age: u32 = 0u32, algo: FmAlgo = FmAlgo.TwoTwo, phases: simd<f32, 4> = std.simd.f32x4.splat(0.0), dts_2x: simd<f32, 4> = std.simd.f32x4.splat(0.0), base_dts_2x: simd<f32, 4> = std.simd.f32x4.splat(0.0), envs: simd<f32, 4> = std.simd.f32x4.splat(0.0), decays_2x: simd<f32, 4> = std.simd.f32x4.splat(0.9999), levels: simd<f32, 4> = std.simd.f32x4.splat(0.0), base_levels: simd<f32, 4> = std.simd.f32x4.splat(0.0), fb_amt: f32 = 0.0, fb_prev: f32 = 0.0, att_env: f32 = 0.0, att_inc: f32 = 0.02, attack_ms: f32 = 1.2, sustain: f32 = 0.0, release_ms: f32 = 120.0, rel_c: f32 = 0.00017356873, rel_env: f32 = 1.0, sample_rate: f32 = 48000.0, pan_l: f32 = 1.0, pan_r: f32 = 1.0, t_scale: f32 = 1.0, glide_ratio: f64 = 1.0, glide_step_2x: f64 = 1.0, glide_rem_2x: u64 = 0, base_freq_hz: f32 = 220.0, custom_env: bool = false, op_stage: [u8; 4] = [0u8; 4], op_att_c: simd<f32, 4> = std.simd.f32x4.splat(1.0), op_sus: simd<f32, 4> = std.simd.f32x4.splat(0.0), op_rel_d: simd<f32, 4> = std.simd.f32x4.splat(0.9999), op_att_ms: [f32; 4] = [1.2; 4], op_dec_ms: [f32; 4] = [250.0; 4], op_rel_ms: [f32; 4] = [120.0; 4], dn_l: HalfbandPoly = HalfbandPoly {}, dn_r: HalfbandPoly = HalfbandPoly {} }
1008: fn audio.FmVoice.new() -> FmVoice
1009: fn audio.FmVoice.new_with_rate(sr_hz: f32) -> FmVoice
1010: fn audio.FmVoice.set_sample_rate(mut v: FmVoice, sr_hz: f32)
1011: fn audio.FmVoice.set_release(mut v: FmVoice, ms: f32)
1012: fn audio.FmVoice.set_sustain(mut v: FmVoice, sustain: f32)
1013: fn audio.FmVoice.release(mut v: FmVoice)
1014: fn audio.FmVoice.is_active(v: FmVoice) -> bool
1015: fn audio.pick_fm_voice(voices: [FmVoice]) -> u64
1016: fn audio.FmVoice.trigger(mut v: FmVoice, algo: FmAlgo, freq_hz: f32, vel: f32, pan: f32, bright: f32, tight: f32, warm: f32,)
1017: fn audio.FmVoice.shape(mut v: FmVoice, attack_ms: f32, decay_mul: f32, detune_cents: f32)
1018: fn audio.FmVoice.set_glide(mut v: FmVoice, glide_st: f32, glide_ms: f32)
1019: fn audio.FmVoice.set_ratios(mut v: FmVoice, ratios: [f32; 4])
1020: fn audio.FmVoice.set_op_levels(mut v: FmVoice, levels: [f32; 4])
1021: fn audio.FmVoice.set_mod_index(mut v: FmVoice, index: f32)
1022: fn audio.FmVoice.set_op_envs(mut v: FmVoice, envs: [FmOpEnv; 4])
1023: fn audio.FmVoice.set_mod_env(mut v: FmVoice, env: FmOpEnv)
1024: fn audio.FmVoice.trigger_custom(mut v: FmVoice, patch: FmPatch, freq_hz: f32, vel: f32, pan: f32)
1025: fn audio.FmVoice.current_ratio(v: FmVoice) -> f32
1026: fn audio.FmVoice.step(mut v: FmVoice) -> (f32, f32)
1027: const audio.VOCAL_MIN_FRAMES: u64 = 64
1028: enum audio.Vowel { A E I O U }
1029: struct audio.FormantShape { freqs: [f32; 3] = [730.0, 1090.0, 2440.0], bws: [f32; 3] = [80.0, 90.0, 120.0], gains: [f32; 3] = [1.00, 0.65, 0.36] }
1030: fn audio.vowel_formants(v: Vowel) -> FormantShape
1031: fn audio.vowel_morph(a: Vowel, b: Vowel, t: f32) -> FormantShape
1032: struct audio.FormantFilter { .. }
1033: fn audio.FormantFilter.from_shape(shape: FormantShape) -> FormantFilter
1034: fn audio.FormantFilter.new(v: Vowel) -> FormantFilter
1035: fn audio.FormantFilter.snap_formants(mut f: FormantFilter, shape: FormantShape)
1036: fn audio.FormantFilter.set_formants(mut f: FormantFilter, shape: FormantShape)
1037: fn audio.FormantFilter.set_vowel(mut f: FormantFilter, v: Vowel)
1038: fn audio.FormantFilter.set_morph(mut f: FormantFilter, a: Vowel, b: Vowel, t: f32)
1039: fn audio.FormantFilter.reset(mut f: FormantFilter)
1040: fn audio.FormantFilter.step(mut f: FormantFilter, x: f32) -> f32
1041: enum audio.VoicePart { Soprano Alto Tenor Bass }
1042: struct audio.FormantShape5 { freqs: [f32; 5] = [650.0, 1080.0, 2650.0, 2950.0, 3850.0], bws: [f32; 5] = [80.0, 90.0, 120.0, 130.0, 140.0], gains: [f32; 5] = [1.00, 0.66, 0.38, 0.28, 0.14] }
1043: fn audio.satb_formants(part: VoicePart, v: Vowel) -> FormantShape5
1044: fn audio.satb_morph(part: VoicePart, a: Vowel, b: Vowel, t: f32) -> FormantShape5
1045: struct audio.FormantBand { x1: f32 = 0.0, x2: f32 = 0.0, y1: f32 = 0.0, y2: f32 = 0.0, cur_b0: f32 = 0.0, cur_na1: f32 = 0.0, cur_na2: f32 = 0.0, cur_w: f32 = 0.0, tgt_b0: f32 = 0.0, tgt_na1: f32 = 0.0, tgt_na2: f32 = 0.0, tgt_w: f32 = 0.0 }
1046: fn audio.FormantBand.set(mut b: FormantBand, fc: f32, bw: f32, gain: f32, snap: bool)
1047: fn audio.FormantBand.reset(mut b: FormantBand)
1048: fn audio.FormantBand.step(mut b: FormantBand, x: f32) -> f32
1049: struct audio.VocalVoice { .. }
1050: fn audio.VocalVoice.new() -> VocalVoice
1051: fn audio.VocalVoice.reset(mut v: VocalVoice)
1052: fn audio.VocalVoice.new_part(part: VoicePart) -> VocalVoice
1053: fn audio.VocalVoice.set_part(mut v: VocalVoice, part: Option<VoicePart>)
1054: fn audio.VocalVoice.set_breath_tilt(mut v: VocalVoice, tilt: f32)
1055: fn audio.pick_vocal_voice(voices: [VocalVoice]) -> u64
1056: fn audio.VocalVoice.trigger(mut v: VocalVoice, freq_hz: f32, dur_frames: u64, vel: f32, pan: f32, vowel: Vowel, vowel_end: Vowel, morph: f32, attack_ms: f32, release_ms: f32, breath: f32, bright: f32, vib_cents: f32, vib_hz: f32, detune_cents: f32, glide_st: f32, glide_ms: f32, room: f32, seed: u64,)
1057: fn audio.VocalVoice.current_hz(v: VocalVoice) -> f32
1058: fn audio.VocalVoice.step(mut v: VocalVoice) -> (f32, f32)
1059: enum audio.ModalMaterial { Wood Glass Metal Membrane Bell }
1060: struct audio.ModalVoice { .. }
1061: fn audio.ModalVoice.new() -> ModalVoice
1062: fn audio.ModalVoice.reset(mut m: ModalVoice)
1063: fn audio.pick_modal_voice(voices: [ModalVoice]) -> u64
1064: fn audio.modal_material_ratios(mat: ModalMaterial) -> [f32; 16]
1065: fn audio.ModalVoice.trigger(mut m: ModalVoice, mat: ModalMaterial, base_hz: f32, vel: f32, pan: f32, tight: f32, bright: f32, seed: u64,)
1066: fn audio.ModalVoice.step(mut m: ModalVoice, inject_denorm: bool) -> (f32, f32)
1067: struct audio.PluckVoice { .. }
1068: fn audio.PluckVoice.new() -> PluckVoice
1069: fn audio.new_pluck_pool(count: u64) -> Vec<PluckVoice>
1070: fn audio.pick_pluck_voice(voices: [PluckVoice]) -> u64
1071: fn audio.PluckVoice.reset(mut p: PluckVoice)
1072: fn audio.PluckVoice.trigger(mut p: PluckVoice, freq_hz: f32, vel: f32, pan: f32, damping: f32, pick_pos: f32, bright: f32, room: f32, seed: u64,)
1073: fn audio.PluckVoice.step(mut p: PluckVoice) -> (f32, f32)
1074: struct audio.ReeseTone { cutoff_hz: f32 = 420.0, resonance: f32 = 0.30, grit: f32 = 0.35, warm: f32 = 0.60, detune_cents: f32 = 14.0, interval_st: f32 = 0.0, pair_b_mix: f32 = 0.0, reese_mix: f32 = 0.55, sub_mix: f32 = 1.0, env_amt: f32 = 1.0 }
1075: const audio.REESE_DEFAULT_RELEASE_MS: f32 = 280.0
1076: struct audio.ReeseBass { cur_oct: f32 = 5.2, target_oct: f32 = 5.2, glide_c: f32 = 1.0, bend_st: f32 = 0.0, sub_phase: f32 = 0.0, saw_ph: simd<f32, 4> = std.simd.f32x4.from_array([0.0, 0.37, 0.61, 0.83]), ratios: simd<f32, 4>, amp_env: f32 = 0.0, gate: bool = false, rem_frames: u64 = 0, att_c: f32 = 0.01, release_ms: f32, rel_c: f32, vel: f32 = 0.8, punch_env: f32 = 0.0, punch_c: f32 = 0.9997, dive_oct: f32 = 0.0, glide_ms: f32 = 0.0, attack_ms: f32 = 0.5, sample_rate: f32 = 48000.0, tone: ReeseTone = ReeseTone {}, ms_cut: MidSideLowCut = MidSideLowCut {}, lad_l: LadderFilter = LadderFilter {}, lad_r: LadderFilter = LadderFilter {}, sat: TapeSaturator = TapeSaturator {} }
1077: fn audio.ReeseBass.new() -> ReeseBass
1078: fn audio.ReeseBass.new_with_rate(sr_hz: f32) -> ReeseBass
1079: fn audio.ReeseBass.set_sample_rate(mut r: ReeseBass, sr_hz: f32)
1080: fn audio.ReeseBass.set_tone(mut r: ReeseBass, tone: ReeseTone)
1081: fn audio.ReeseBass.set_release(mut r: ReeseBass, ms: f32)
1082: fn audio.ReeseBass.release(mut r: ReeseBass)
1083: fn audio.ReeseBass.is_active(r: ReeseBass) -> bool
1084: fn audio.ReeseBass.trigger(mut r: ReeseBass, freq_hz: f32, vel: f32, dur_frames: u64, glide_ms: f32, attack_ms: f32, release_ms: f32, dive_oct: f32,)
1085: fn audio.ReeseBass.update_quantum(mut r: ReeseBass)
1086: fn audio.ReeseBass.current_hz(r: ReeseBass) -> f32
1087: fn audio.ReeseBass.step(mut r: ReeseBass) -> (f32, f32)
1088: const audio.RISER_MIN_FRAMES: u64 = 64
1089: struct audio.TensionRiser { active: bool = false, pos: u64 = 0, total: u64 = 1, gain: f32 = 0.35, bright: f32 = 0.6, bp_l: CytomicSvf = CytomicSvf {}, bp_r: CytomicSvf = CytomicSvf {}, osc: UnisonSupersaw = UnisonSupersaw { ph_a: std.simd.f32x4.splat(0.0) ph_b: std.simd.f32x4.splat(0.25) }, rng: u64 = 0x215E_2001u64 }
1090: fn audio.TensionRiser.new() -> TensionRiser
1091: fn audio.TensionRiser.trigger(mut r: TensionRiser, dur_frames: u64, gain: f32, bright: f32, seed: u64)
1092: fn audio.TensionRiser.update_quantum(mut r: TensionRiser)
1093: fn audio.TensionRiser.step(mut r: TensionRiser) -> (f32, f32)
1094: struct audio.SwellSpec { freq_hz: f32 = 146.83, len_frames: u64 = 24000, t60_s: f32 = 2.6, bright: f32 = 0.4, breath: f32 = 0.4, gain: f32 = 0.5, seed: u64 = 0x5E11_0001u64 }
1095: struct audio.SwellSlot { .. }
1096: struct audio.SwellVoice { .. }
1097: const audio.SWELL_MIN_FRAMES: u64 = 512
1098: const audio.SWELL_MAX_FRAMES: u64 = 480_000
1099: fn audio.swell_length(frames: u64) -> u64
1100: const audio.SWELL_VOICES: u64 = 6
1101: struct audio.SwellBank { .. }
1102: fn audio.SwellBank.new() -> SwellBank
1103: fn audio.SwellBank.clear(mut bank: SwellBank)
1104: fn audio.SwellBank.add(mut bank: SwellBank, spec: SwellSpec) -> u32
1105: fn audio.SwellBank.add_from_buffer(mut bank: SwellBank, source: Buffer, len_frames: u64, gain: f32) -> u32
1106: fn audio.SwellBank.active_count(bank: SwellBank) -> u64
1107: fn audio.SwellBank.trigger(mut bank: SwellBank, slot: u32)
1108: fn audio.SwellBank.stop_all(mut bank: SwellBank)
1109: fn audio.SwellBank.step(mut bank: SwellBank) -> (f32, f32)
1110: fn audio.pick_voice_slot<T>(voices: [T], active: T -> bool, age: T -> u32) -> u64
1111: enum audio.SfzLoopMode { NoLoop, OneShot, LoopContinuous, LoopSustain }
1112: enum audio.SfzCurve { Power Gain }
1113: enum audio.SfzOffMode { Fast Normal }
1114: struct audio.SfzRegion { sample_id: u64 = 0u64, lokey: u8 = 0u8, hikey: u8 = 127u8, pitch_keycenter: u8 = 60u8, transpose: i32 = 0, tune: f32 = 0.0f32, pitch_keytrack: f32 = 100.0f32, lovel: u8 = 0u8, hivel: u8 = 127u8, amp_veltrack: f32 = 100.0f32, locc1: u8 = 0u8, hicc1: u8 = 127u8, xf_velcurve: SfzCurve = SfzCurve.Power, xf_cccurve: SfzCurve = SfzCurve.Power, xfin_lovel: u8 = 0u8, xfin_hivel: u8 = 0u8, xfout_lovel: u8 = 127u8, xfout_hivel: u8 = 127u8, xfin_locc1: u8 = 0u8, xfin_hicc1: u8 = 0u8, xfout_locc1: u8 = 127u8, xfout_hicc1: u8 = 127u8, lorand: f32 = 0.0f32, hirand: f32 = 1.0f32, seq_length: u32 = 1u32, seq_position: u32 = 1u32, loop_mode: SfzLoopMode = SfzLoopMode.NoLoop, loop_start: u64 = 0u64, loop_end: u64 = 0u64, loop_crossfade: f32 = 0.0f32, offset: u64 = 0u64, end: Option<u64> = .None, ampeg_delay: f32 = 0.0f32, ampeg_attack: f32 = 0.0f32, ampeg_hold: f32 = 0.0f32, ampeg_decay: f32 = 0.0f32, ampeg_sustain: f32 = 100.0f32, ampeg_release: f32 = 0.01f32, volume: f32 = 0.0f32, pan: f32 = 0.0f32, cutoff: f32 = 0.0f32, resonance: f32 = 0.0f32, group: u32 = 0u32, off_by: u32 = 0u32, off_mode: SfzOffMode = SfzOffMode.Fast }
1115: struct audio.SfzDef { regions: Vec<SfzRegion>, sample_paths: Vec<str>, rejected_paths: u64 = 0u64 }
1116: struct audio.SfzBank { def: SfzDef, samples: Vec<Buffer> }
1117: fn audio.SfzBank.new(move def: SfzDef, move samples: Vec<Buffer>) -> SfzBank
1118: struct audio.SfzNote { key: u8 = 60u8, vel: u8 = 100u8, gain_db: f32 = 0.0f32, pan: f32 = 0.0f32, cc1: f32 = 1.0f32, detune_cents: f32 = 0.0f32 }
1119: struct audio.SfzSeqSlot { used: bool = false, key: u8 = 0u8, group: u32 = 0u32, count: u32 = 0u32 }
1120: struct audio.SfzSeqCounters { slots: Vec<SfzSeqSlot> }
1121: fn audio.SfzSeqCounters.new() -> SfzSeqCounters
1122: fn audio.SfzSeqCounters.get(sc: SfzSeqCounters, key: u8, group: u32) -> u32
1123: fn audio.SfzSeqCounters.bump(mut sc: SfzSeqCounters, key: u8, group: u32)
1124: enum audio.SfzSection { None, Control, Global, Master, Group, Region, Other }
1125: struct audio.SfzScope { reg: SfzRegion = SfzRegion {}, sample: str = "", has_sample: bool = false, sample_too_long: bool = false, disabled: bool = false, .. }
1126: fn audio.parse_sfz_note(raw: str) -> Option<u8>
1127: fn audio.normalize_sfz_path(default_path: str, sample: str) -> Option<str>
1128: fn audio.parse_sfz(text: str) -> SfzDef
1129: fn audio.sfz_xfade_gain(x: f32, in_lo: u8, in_hi: u8, out_lo: u8, out_hi: u8, curve: SfzCurve) -> f32
1130: fn audio.SfzRegion.vel_xfade(reg: SfzRegion, vel: u8) -> f32
1131: fn audio.SfzRegion.cc1_xfade(reg: SfzRegion, cc1: f32) -> f32
1132: fn audio.SfzRegion.has_cc1_xfade(reg: SfzRegion) -> bool
1133: fn audio.SfzRegion.vel_gain(reg: SfzRegion, vel: u8) -> f32
1134: fn audio.SfzRegion.matches_gate(reg: SfzRegion, key: u8, vel: u8, cc1: f32, rand_val: f32) -> bool
1135: fn audio.SfzRegion.matches(reg: SfzRegion, key: u8, vel: u8, cc1: f32, rand_val: f32, seq_counter: u32) -> bool
1136: fn audio.SfzDef.match_regions(def: SfzDef, key: u8, vel: u8, cc1: f32, rand_val: f32, seq_counters: SfzSeqCounters,) -> Vec<u64>
1137: const audio.SFZ_DEFAULT_MAX_VOICES: u64 = 64u64
1138: const audio.SFZ_MAX_VOICES_CAP: u64 = 256u64
1139: enum audio.SfzEnvStage { Delay Attack Hold Decay Sustain Release }
1140: struct audio.SfzVoice { active: bool = false, releasing: bool = false, choking: bool = false, region_idx: u64 = 0u64, sample_id: u64 = 0u64, pos: f64 = 0.0, key: u8 = 0u8, off_by: u32 = 0u32, off_mode: SfzOffMode = SfzOffMode.Fast, loop_mode: SfzLoopMode = SfzLoopMode.NoLoop, has_cc1_xf: bool = false, env_stage: SfzEnvStage = SfzEnvStage.Release, env_level: f32 = 0.0f32, env_timer: u64 = 0u64, att_inc: f32 = 1.0f32, dec_coeff: f32 = 1.0f32, sustain_level: f32 = 1.0f32, rel_coeff: f32 = 1.0f32, choke_dec: f32 = 1.0f32, gain_l: f32 = 1.0f32, gain_r: f32 = 1.0f32, pitch_ratio: f64 = 1.0, use_filter: bool = false, filter_l: CytomicSvf = CytomicSvf {}, filter_r: CytomicSvf = CytomicSvf {}, birth_seq: u64 = 0u64 }
1141: struct audio.SfzPlayer { sample_rate: u32, voices: Vec<SfzVoice>, rng: u64, seq_counters: SfzSeqCounters, cc1_target: f32 = 1.0f32, cc1_smooth: f32 = 1.0f32, cc1_coeff: f32 = 1.0f32, cc1_set: bool = false, pitch_bend_st: f32 = 0.0f32, next_birth: u64 = 0u64, .. }
1142: fn audio.SfzPlayer.new(sample_rate: u32, max_voices: u64, seed: u64) -> SfzPlayer
1143: fn audio.SfzPlayer.active_voices(p: SfzPlayer) -> u64
1144: fn audio.SfzPlayer.set_cc1(mut p: SfzPlayer, value: f32)
1145: fn audio.SfzPlayer.set_cc1_midi(mut p: SfzPlayer, value: u8)
1146: fn audio.SfzPlayer.set_pitch_bend(mut p: SfzPlayer, semitones: f32)
1147: fn audio.SfzPlayer.note_off(mut p: SfzPlayer, key: u8)
1148: fn audio.SfzPlayer.all_notes_off(mut p: SfzPlayer)
1149: fn audio.SfzPlayer.note_on(mut p: SfzPlayer, bank: SfzBank, note: SfzNote) -> u64
1150: fn audio.SfzPlayer.render_stereo_add(mut p: SfzPlayer, bank: SfzBank, mut out: Vec<f32>, start_frame: u64, frames: u64,)
1151: fn audio.SfzPlayer.render_stereo(mut p: SfzPlayer, bank: SfzBank, frames: u64) -> Buffer
1152: fn audio.Buffer.seam_delta(buf: Buffer) -> f32
1153: struct audio.LoopSpec { loop_ns: Option<u64> = .None, tail_ns: u64 = 0, preroll_ns: u64 = 0, tail_fade_ns: u64 = 200_000_000, preroll_ms: f32 = 500.0 }
1154: fn audio.LoopSpec.bars(grid: BeatGrid, loop_bars: u32, tail_bars: u32) -> LoopSpec
1155: fn audio.Score.compile_studio(sc: Score) -> Studio
1156: fn audio.Score.bounce_raw(sc: Score, kit: KitBank) -> Buffer
1157: fn audio.Score.bounce(sc: Score, kit: KitBank) -> Buffer
1158: fn audio.Score.bounce_loop(sc: Score, kit: KitBank, spec: LoopSpec) -> Buffer
1159: struct audio.StemBuffer { name: str, audio: Buffer }
1160: fn audio.Score.bounce_stems(sc: Score, kit: KitBank) -> Vec<StemBuffer>
1161: fn audio.Score.space(mut sc: Score, t60_s: f32, predelay_ms: f32, damp: f32, size: f32)
1162: fn audio.Score.mono_below(mut sc: Score, hz: f32)
1163: fn audio.Score.tail_fade(mut sc: Score, start_ns: u64)
1164: fn audio.Score.reese_note(mut sc: Score, spec: ReeseSpec)
1165: fn audio.Score.reese(mut sc: Score, rack: Rack, bar_start: u32, bar_end: u32, degree_steps: str, vels: str, octave: i32, glide_ms: f32, tone: ReeseTone,)
1166: fn audio.Score.glass(mut sc: Score, spec: GlassSpec)
1167: fn audio.Score.glass_chord_ns(mut sc: Score, rack: Rack, at_ns: u64, chord: Chord, vel: f32, attack_ms: f32, decay_mul: f32, spread_cents: f32, stagger_ms: f32,)
1168: fn audio.Score.automate_ns(mut sc: Score, param: AutoParam, start_ns: u64, end_ns: u64, from: f32, to: f32, curve: AutoCurve)
1169: fn audio.Score.lock_steps(mut sc: Score, param: AutoParam, bar_start: u32, bar_end: u32, steps: str, lo: f32, hi: f32, glide_ms: f32)
1170: fn audio.Score.swell(mut sc: Score, cue: SwellCue)
1171: fn audio.Score.boom(mut sc: Score, spec: BoomSpec)
1172: fn audio.Score.braam(mut sc: Score, spec: BraamSpec)
1173: struct audio.Rack { .. }
1174: fn audio.Rack.braun_kit() -> Rack
1175: fn audio.Rack.warm_analog_sub() -> Rack
1176: fn audio.Rack.glass_fm_pluck() -> Rack
1177: fn audio.Rack.hardware_foley() -> Rack
1178: fn audio.Rack.tension_riser() -> Rack
1179: fn audio.Rack.tight(r: Rack, v: f32) -> Rack
1180: fn audio.Rack.warm(r: Rack, v: f32) -> Rack
1181: fn audio.Rack.grit(r: Rack, v: f32) -> Rack
1182: fn audio.Rack.room(r: Rack, v: f32) -> Rack
1183: fn audio.Rack.punch(r: Rack, v: f32) -> Rack
1184: fn audio.Rack.bright(r: Rack, v: f32) -> Rack
1185: fn audio.Rack.with_algo(r: Rack, algo: FmAlgo) -> Rack
1186: struct audio.KitBank { .. }
1187: fn audio.KitBank.empty() -> KitBank
1188: fn audio.KitBank.with_clips(move clips: Vec<Buffer>, move onsets: Vec<u64>) -> Option<KitBank>
1189: struct audio.Score { groove: Groove, key: Key, dur_ns: u64, pump_db: f32, target_lufs: f32, ceiling_dbtp: f32, room_air_bed: Option<(u64, f32)> = .None, space: Option<[f32; 4]> = .None, grit: Option<GritSpec> = .None, mono_hz: f32, tail_fade_ns: Option<u64> = .None, events: Vec<ScheduledEvent>, track_counter: u32 }
1190: fn audio.Score.new(groove: Groove, key: Key, dur_ns: u64) -> Score
1191: fn audio.Score.sidechain_pump_db(mut sc: Score, db: f32)
1192: fn audio.Score.master_target(mut sc: Score, target_lufs: f32, ceiling_dbtp: f32)
1193: fn audio.Score.room_air(mut sc: Score, clip_slot: u64, gain_db: f32)
1194: fn audio.pattern_bar_end(sc: Score, bar_end: u32) -> u32
1195: fn audio.Score.drums(mut sc: Score, rack: Rack, role: PadRole, bar_start: u32, bar_end: u32, steps: str, vels: str,)
1196: fn audio.Score.drums_panned(mut sc: Score, rack: Rack, role: PadRole, bar_start: u32, bar_end: u32, steps: str, vels: str, pan: Option<f32>, pitch_st: f32,)
1197: fn audio.Score.drum_hit(mut sc: Score, spec: DrumSpec)
1198: fn audio.Score.modal_hit(mut sc: Score, spec: ModalSpec)
1199: struct audio.LaneHit { g_step: u32, degree: u8, vel: f32, hold: u64 }
1200: fn audio.degree_lane(sc: Score, bar_start: u32, bar_end: u32, steps: str, vels: str) -> Vec<LaneHit>
1201: fn audio.Score.bass(mut sc: Score, rack: Rack, bar_start: u32, bar_end: u32, degree_steps: str, vels: str, octave: i32, glide_ms: f32,)
1202: fn audio.Score.bass_note_ns(mut sc: Score, rack: Rack, at_ns: u64, dur_ns: u64, midi_note: f32, vel: f32, glide_ms: f32)
1203: fn audio.Score.pluck(mut sc: Score, rack: Rack, bar_start: u32, bar_end: u32, degree_steps: str, vels: str, octave: i32,)
1204: struct audio.ChordFan { at_ns: u64, vel: f32 }
1205: fn audio.chord_fan(at_ns: u64, count: u8, vel: f32, stagger_ms: f32, vel_scale: f32, vel_drop: f32) -> Vec<ChordFan>
1206: fn audio.Score.pluck_chord_ns(mut sc: Score, rack: Rack, at_ns: u64, chord: Chord, vel: f32, stagger_ms: f32)
1207: fn audio.Score.cue_ns(mut sc: Score, rack: Rack, role: PadRole, at_ns: u64, gain_db: f32, pitch_st: f32, pan: f32)
1208: fn audio.Score.riser_ns(mut sc: Score, rack: Rack, start_ns: u64, end_ns: u64, gain_db: f32)
1209: fn audio.Score.sidechain_pulse_ns(mut sc: Score, at_ns: u64, vel: f32)
1210: fn audio.step_default_vel(ch: u8) -> f32
1211: struct audio.StepCell { hit: bool, hold: bool, degree: u8, vel: f32 }
1212: fn audio.parse_cell(step_ch: u8, vel_ch: u8, default_vel: f32) -> Option<StepCell>
1213: struct audio.BoomSpec { at_ns: u64 = 0, midi: f32 = 31.0, vel: f32 = 1.0, decay_ms: f32 = 720.0, punch: f32 = 0.88, grit: f32 = 0.60, room: f32 = 0.60 }
1214: fn audio.BoomSpec.at(spec: BoomSpec, at_ns: u64) -> BoomSpec
1215: struct audio.BraamSpec { at_ns: u64 = 0, dur_ns: u64 = 1_000_000_000u64, midi: f32 = 31.0, vel: f32 = 0.95, swell_ms: f32 = 520.0, grit: f32 = 0.70, dissonant_st: f32 = 1.0, room: f32 = 0.64 }
1216: struct audio.ReeseSpec { rack: Rack = Rack.warm_analog_sub(), at_ns: u64 = 0, dur_ns: u64 = 480_000_000u64, midi: f32 = 26.0, vel: f32 = 0.90, glide_ms: f32 = 0.0, tone: ReeseTone = ReeseTone {}, dive_oct: f32 = 0.0 }
1217: struct audio.GlassSpec { rack: Rack = Rack.glass_fm_pluck(), at_ns: u64 = 0, midi: f32 = 62.0, vel: f32 = 0.50, pan: f32 = 0.0, attack_ms: f32 = 0.0, decay_mul: f32 = 1.0, detune_cents: f32 = 0.0, glide_st: f32 = 0.0, glide_ms: f32 = 0.0 }
1218: fn audio.GlassSpec.at(spec: GlassSpec, at_ns: u64) -> GlassSpec
1219: struct audio.SwellCue { end_ns: u64 = 0, len_ns: u64 = 480_000_000u64, midi: f32 = 50.0, gain_db: f32 = -8.0, bright: f32 = 0.40, breath: f32 = 0.50, t60_s: f32 = 3.0 }
1220: fn audio.SwellCue.ending(cue: SwellCue, end_ns: u64) -> SwellCue
1221: struct audio.DrumSpec { rack: Rack = Rack.braun_kit(), at_ns: u64 = 0, role: PadRole = PadRole.Kick, vel: f32 = 0.90, pitch_st: f32 = 0.0, pan: Option<f32> = .None }
1222: struct audio.ModalSpec { at_ns: u64 = 0, midi: f32 = 62.0, vel: f32 = 0.80, pan: f32 = 0.0, material: ModalMaterial = ModalMaterial.Wood, tight: f32 = 0.80, bright: f32 = 0.60, room: f32 = 0.25, seed: Option<u64> = .None }
1223: fn audio.ModalSpec.at(spec: ModalSpec, at_ns: u64) -> ModalSpec
1224: struct audio.VocalSpec { at_ns: u64 = 0, dur_ns: u64 = 750_000_000u64, midi: f32 = 62.0, vel: f32 = 0.80, pan: f32 = 0.0, vowel: Vowel = Vowel.A, vowel_end: Vowel = Vowel.A, morph: f32 = 1.0, attack_ms: f32 = 45.0, release_ms: f32 = 220.0, breath: f32 = 0.14, bright: f32 = 0.55, vibrato_cents: f32 = 12.0, vibrato_hz: f32 = 5.2, detune_cents: f32 = 6.0, glide_st: f32 = 0.0, glide_ms: f32 = 0.0, room: f32 = 0.45, seed: Option<u64> = .None }
1225: fn audio.VocalSpec.at(spec: VocalSpec, at_ns: u64) -> VocalSpec
1226: struct audio.PluckSpec { at_ns: u64 = 0, midi: f32 = 62.0, vel: f32 = 0.82, pan: f32 = 0.0, damping: f32 = 0.28, bright: f32 = 0.58, pick_pos: f32 = 0.26, room: f32 = 0.28, seed: Option<u64> = .None }
1227: fn audio.PluckSpec.at(spec: PluckSpec, at_ns: u64) -> PluckSpec
1228: fn audio.PluckSpec.harpsichord(at_ns: u64, midi: f32, vel: f32) -> PluckSpec
1229: fn audio.PluckSpec.nylon_guitar(at_ns: u64, midi: f32, vel: f32) -> PluckSpec
1230: fn audio.PluckSpec.upright_bass(at_ns: u64, midi: f32, vel: f32) -> PluckSpec
1231: struct audio.ChipSpec { at_ns: u64 = 0, dur_ns: u64 = 240_000_000u64, midi: f32 = 69.0, vel: f32 = 0.80, pan: f32 = 0.0, wave: ChipWave = ChipWave.Pulse, duty: ChipDuty = ChipDuty.Duty25, arp_hz: f32 = 0.0, st1: f32 = 0.0, st2: f32 = 0.0, attack_ms: f32 = 2.0, decay_ms: f32 = 0.0, sustain: f32 = 1.0, release_ms: f32 = 18.0, glide_st: f32 = 0.0, glide_ms: f32 = 0.0, room: f32 = 0.12, seed: Option<u64> = .None }
1232: fn audio.ChipSpec.at(spec: ChipSpec, at_ns: u64) -> ChipSpec
1233: struct audio.GritSpec { bits: f32 = 12.0, downsample: f32 = 2.0, drive: f32 = 0.35, chorus_mix: f32 = 0.30, chorus_rate_hz: f32 = 0.65, chorus_depth_ms: f32 = 2.4 }
1234: fn audio.Score.vocal_note(mut sc: Score, spec: VocalSpec)
1235: fn audio.Score.vocal_chord_ns(mut sc: Score, at_ns: u64, dur_ns: u64, chord: Chord, vowel: Vowel, vowel_end: Vowel, vel: f32, stagger_ms: f32,)
1236: fn audio.Score.string_pluck(mut sc: Score, spec: PluckSpec)
1237: fn audio.Score.string_plucks(mut sc: Score, bar_start: u32, bar_end: u32, degree_steps: str, vels: str, octave: i32, damping: f32, pick_pos: f32, bright: f32,)
1238: fn audio.Score.chip_note(mut sc: Score, spec: ChipSpec)
1239: fn audio.Score.chip(mut sc: Score, wave: ChipWave, duty: ChipDuty, bar_start: u32, bar_end: u32, degree_steps: str, vels: str, octave: i32,)
1240: fn audio.Score.grit_fx(mut sc: Score, spec: GritSpec)
1241: const audio.sfx.HARMONIC_D5: f64 = 587.33
1242: const audio.sfx.HARMONIC_A5: f64 = 880.0
1243: const audio.sfx.HARMONIC_D6: f64 = 1174.66
1244: fn audio.sfx.harmonic_tick_hz(step: u64) -> f64
1245: fn audio.sfx.Track.add_studio_bed(mut tr: Track, dur_s: f64, root_hz: f64, level_db: f32)
1246: fn audio.sfx.Track.add_anticipation_riser(mut tr: Track, hit_s: f64, lead_s: f64, level_db: f32)
1247: fn audio.sfx.Track.add_cinema_impact(mut tr: Track, hit_s: f64, pitch: f64, level_db: f32)
1248: fn audio.sfx.Track.add_cinema_impact_with(mut tr: Track, body: [f32], body_sr: u32, edge: [f32], edge_sr: u32, hit_s: f64, pitch: f64, level_db: f32,)
1249: fn audio.sfx.Track.add_harmonic_tick(mut tr: Track, hit_s: f64, freq_hz: f64, pan: f32, level_db: f32)
1250: enum audio.sfx.FoleyLevel { Hero Accent Tactile Shimmer Bed }
1251: const audio.sfx.FOLEY_MIN_GAIN: f64 = 0.08
1252: fn audio.sfx.FoleyLevel.gain(lvl: FoleyLevel) -> f64
1253: fn audio.sfx.Track.lock_hit(mut tr: Track, t_ns: u64, pitch_hz: f64, pan: f32, lvl: FoleyLevel)
1254: fn audio.sfx.Track.cascade_tick(mut tr: Track, t_ns: u64, step_ix: u64, pan: f32, lvl: FoleyLevel)
1255: fn audio.sfx.Track.whoosh(mut tr: Track, t_ns: u64, dur_ms: f64, f0: f64, f1: f64, pan0: f32, pan1: f32, lvl: FoleyLevel,)
1256: fn audio.sfx.Track.proof_stamp(mut tr: Track, t_ns: u64, lvl: FoleyLevel)
1257: fn audio.sfx.Track.verify_chime(mut tr: Track, t_ns: u64, lvl: FoleyLevel)
1258: fn audio.sfx.Track.key_press(mut tr: Track, t_ns: u64, pan: f32, lvl: FoleyLevel)
1259: struct audio.sfx.GrainScan { from_s: f64, to_s: f64, duration_s: f64, level_db: f32, pitch_st: f64 = 0.0, glide_st: f64 = 0.0, grain_ms: f64 = 94.0, scatter_ms: f64 = 26.0, spread_cents: f64 = 13.0, pan: f32 = 0.0, width: f32 = 0.56 }
1260: fn audio.sfx.Track.grains(mut tr: Track, sound: audio.Buffer, at_ns: u64, scan: GrainScan)
1261: enum audio.sfx.ModalMaterial { Wood Glass Metal Bell Felt }
1262: fn audio.sfx.Track.strike(mut tr: Track, at_ns: u64, mat: ModalMaterial, pitch_hz: f64, dur_ms: f64, brightness: f64, pan: f32, gain: f64,)
1263: fn audio.sfx.Track.clack(mut tr: Track, at_ns: u64, count: u32, span_ms: f64, pan: f32, gain: f64,)
1264: fn audio.sfx.Track.friction(mut tr: Track, at_ns: u64, dur_ms: f64, f_lo: f64, f_hi: f64, pan0: f32, pan1: f32, gain: f64,)
1265: fn audio.sfx.Track.sample(mut tr: Track, clip: audio.Buffer, at_ns: u64, gain_db: f64, pan: f32, pitch: f64,)
1266: fn audio.sfx.Track.sample_hit(mut tr: Track, clip: audio.Buffer, hit_ns: u64, gain_db: f64, pan: f32, pitch: f64,)
1267: fn audio.sfx.Track.tap(mut tr: Track, at_ns: u64, freq_hz: f64, drop_ratio: f64, dur_ms: f64, click_mix: f64, pan: f32, gain: f64,)
1268: fn audio.sfx.Track.chime(mut tr: Track, at_ns: u64, freq_hz: f64, dur_ms: f64, harm2: f64, pan: f32, gain: f64,)
1269: fn audio.sfx.Track.sweep(mut tr: Track, at_ns: u64, dur_ms: f64, f_start: f64, f_end: f64, q: f64, pan_start: f32, pan_end: f32, gain: f64,)
1270: fn audio.sfx.Track.brush(mut tr: Track, at_ns: u64, dur_ms: f64, f_hz: f64, pan: f32, gain: f64,)
1271: fn audio.sfx.Track.glide_tone(mut tr: Track, at_ns: u64, dur_ms: f64, f_start: f64, f_end: f64, pan_start: f32, pan_end: f32, gain: f64,)
1272: fn audio.sfx.Track.sub_lock(mut tr: Track, at_ns: u64, f_start: f64, f_end: f64, dur_ms: f64, gain: f64,)
1273: fn audio.sfx.Track.key_tick(mut tr: Track, at_ns: u64, pan: f32, gain: f64)
1274: fn audio.sfx.Track.mouse_click(mut tr: Track, at_ns: u64, pan: f32, gain: f64)
1275: fn audio.sfx.Track.stamp_thunk(mut tr: Track, at_ns: u64, pan: f32, gain: f64)
1276: fn audio.sfx.Track.wipe_zip(mut tr: Track, at_ns: u64, dur_ms: f64, pan: f32, gain: f64)
1277: fn audio.sfx.Track.modal_pop(mut tr: Track, at_ns: u64, gain: f64)
1278: fn audio.sfx.Track.tab_switch(mut tr: Track, at_ns: u64, pan: f32, gain: f64)
1279: fn audio.sfx.Track.ticker_tick(mut tr: Track, at_ns: u64, pitch_ratio: f64, gain: f64)
1280: fn audio.sfx.Track.cha_ching(mut tr: Track, at_ns: u64, gain: f64)
1281: fn audio.sfx.Track.page_flip(mut tr: Track, at_ns: u64, pan: f32, gain: f64)
1282: fn audio.sfx.Track.highlighter_swipe(mut tr: Track, at_ns: u64, dur_ms: f64, pan0: f32, pan1: f32, gain: f64)
1283: fn audio.sfx.Track.add_room_tone(mut tr: Track, level_dbfs: f32)
1284: fn audio.sfx.Track.add_early_reflections(mut tr: Track, mix: f32)
1285: const audio.sfx.SFX_MAX_FRAMES: u64 = 60_000_000u64
1286: struct audio.sfx.Track { sample_rate: u32, samples: Vec<f32>, rng: u64 }
1287: fn audio.sfx.Track.new(duration_ns: u64, sample_rate: u32) -> Track
1288: fn audio.sfx.Track.frames(tr: Track) -> u64
1289: fn audio.sfx.Track.to_buffer(move tr: Track) -> audio.Buffer
1290: fn audio.sfx.Track.master_clean(move tr: Track, target_lufs: f32, ceiling_dbtp: f32) -> audio.Buffer
1291: fn audio.sfx.Track.master_loop(move tr: Track, target_lufs: f32, ceiling_dbtp: f32, preroll_ms: f32,) -> audio.Buffer
1292: fn audio.sfx.Track.mix_buffer(mut tr: Track, src: audio.Buffer, start_ns: u64, gain_db: f32)
1293: fn audio.sfx.Track.white_noise(mut tr: Track) -> f64
1294: struct audio.sfx.Biquad { b0: f64, b1: f64, b2: f64, a1: f64, a2: f64, z1: f64, z2: f64 }
1295: fn audio.sfx.Biquad.step(mut f: Biquad, x: f64) -> f64
1296: fn audio.sfx.Biquad.set_bandpass(mut f: Biquad, sr: f64, f0: f64, q: f64)
1297: fn audio.sfx.biquad_bandpass(sr: f64, f0: f64, q: f64) -> Biquad
1298: fn audio.sfx.biquad_highpass(sr: f64, f0: f64, q: f64) -> Biquad
1299: const audio.sfx.BRONZE_GONG_S: f64 = 5.5
1300: struct audio.sfx.VelvetCue { dur_s: f64, hit_s: f64, bass_level: f64 = 1.0, sub_level: f64 = 1.0, gong_level: f64 = 1.0 }
1301: struct audio.sfx.VelvetRamp { .. }
1302: fn audio.sfx.VelvetRamp.next(mut r: VelvetRamp, u: f64, refresh: bool) -> f64
1303: fn audio.sfx.Track.add_bronze_gong(mut tr: Track, at_ns: u64, gain: f64)
1304: fn audio.sfx.Track.add_velvet_swell(mut tr: Track, at_ns: u64, cue: VelvetCue)
1305: fn audio.test_tone(frames: u64, hz: f64, amp: f64, amp2: f64) -> Vec<f32>
1306: fn audio.test_noise(frames: u64, amp: f32, seed: u64) -> Vec<f32>
1307: fn audio.test_stereo(x: [f32]) -> Buffer
1308: fn audio.test_kick_into(mut buf: Buffer, at: u64, amp: f64, drive: f64, ceiling: f64)
1309: fn audio.test_crossing_hz(x: [f32], from: u64, to: u64) -> f64
1310: fn audio.test_rms(x: [f32], from: u64, to: u64) -> f64
1311: fn audio.test_tone_amp(x: [f32], from: u64, to: u64, hz: f64) -> f64
1312: fn audio.test_cents(hz: f64, want: f64) -> f64
1313: struct audio.CriticReport { bars: u64, sub_spread_db: f32, bar_env_corr: Option<f32>, sharp_transients: u64 }
1314: fn audio.Buffer.sharp_transients(buf: Buffer) -> u64
1315: fn audio.Buffer.attack_contrast_db(hit: Buffer) -> Option<f32>
1316: fn audio.attack_loss_db(dry: Buffer, wet: Buffer) -> Option<f32>
1317: fn audio.analyze_critic(buf: Buffer, bar_frames: u64) -> CriticReport
1318: fn audio.CriticReport.to_json(rep: CriticReport) -> str
1319: struct audio.QaReport { sample_rate: u32, frames: u64, duration_ms: u64, integrated_lufs: f32, max_momentary_lufs: f32, true_peak_dbtp: f32, lra_lu: f32, rms_dbfs: f32, peak_dbfs: f32, crest_factor_db: f32, sub_db: f32, low_db: f32, mid_db: f32, high_db: f32, sub_side_db: f32, stereo_correlation: f32, dc_offset: f32, click_count: u64, max_step: f32, seam_delta: f32, seam_ok: bool, clipped_samples: u64, passed: bool }
1320: fn audio.analyze_qa_loop(buf: Buffer, target_lufs: f32, lufs_tol: f32, max_dbtp: f32, max_seam_delta: Option<f32>,) -> QaReport
1321: fn audio.analyze_qa(buf: Buffer, target_lufs: f32, lufs_tol: f32, max_dbtp: f32) -> QaReport
1322: fn audio.Buffer.stitched_wrap_clicks(buf: Buffer) -> u64
1323: fn audio.QaReport.to_json(rep: QaReport) -> str
1324: fn audio.QaReport.to_table(rep: QaReport) -> str
````
### 5.2 `std.sys.Process`: `spawn_io`/`spawn_stdin`/`spawn_stdout_raw`/`Process.Test` (+ `sys.Process`)
#### `std.sig` — 62 Treffer
````text
837: fn cli.parse_self<T: cli.Command>() -> T needs { std.sys.Env, std.sys.Process } fails { cli.Usage }
838: fn cli.run<T: cli.Command>(body: T -> u8 fails E) -> u8 needs { std.sys.Env, std.sys.Process, std.sys.Stdio } fails E
3931: fn std.perf.wait4_rusage(pid: i32) -> (std.sys.Exit, std.perf.RusageDelta) needs { std.sys.Process } fails { std.os.Errno }
3947: fn std.perf.HwCounters.open_inherited() -> std.perf.HwCounters needs { std.sys.Process }
3949: fn std.perf.HwCounters.open_profile_core() -> std.perf.HwCounters needs { std.sys.Process }
3950: fn std.perf.HwCounters.open_profile_mem() -> std.perf.HwCounters needs { std.sys.Process }
3951: fn std.perf.HwCounters.open_profile_aux() -> std.perf.HwCounters needs { std.sys.Process }
3966: fn std.perf.Span.begin_with_rss() -> std.perf.Span needs { std.sys.Process }
3973: fn std.perf.PerfSampler.open(pid: i32, freq_hz: u64, ring_pages: u64) -> Option<std.perf.PerfSampler> needs { std.sys.Process }
3976: fn std.perf.PerfSampler.sample_exec(bin: str, args: Vec<str>, freq_hz: u64, ring_pages: u64) -> Option<std.perf.PerfTrace> needs { std.sys.Process }
4195: layer std.sim.SimHost = { SimClock, SimRandom, std.sys.SimFs, SimNet, SimPoll, SimSysEnv, std.sys.Stdio.Null, std.sys.Process.Test }
5256: shareable service std.sys.Process default std.sys.SystemProcess
5257: fn std.sys.Process.run_status(cmd: std.sys.Command) -> std.sys.Output from {} fails { std.sys.IoError }
5258: fn std.sys.Process.self_path() -> str fails { std.sys.IoError }
5259: fn std.sys.Process.pid() -> u32
5260: fn std.sys.Process.kill(pid: u64, sig: i32) fails { std.os.Errno }
5261: fn std.sys.Process.ignore_sigpipe()
5262: fn std.sys.Process.exit(code: u8)
5263: fn std.sys.allows_native_spawn() -> bool needs { std.sys.Process }
6113: fn std.sys.Process.run(cmd: std.sys.Command) -> std.sys.Output from {} needs { std.sys.Process } fails { std.sys.IoError, std.sys.Nonzero }
6114: layer std.sys.SystemProcess: std.sys.Process
6115: layer std.sys.Process.Test: std.sys.Process
6118: fn std.sys.run_prepared_batch(cmds: Vec<std.sys.Command>, width: u64, launch: (std.sys.Command, std.sys.SigSet) -> Result<std.sys.Child, std.sys.IoError>,) -> Vec<std.sys.BytesOutput> needs { std.sys.Process } fails { std.sys.IoError }
6119: fn std.sys.run_batch(cmds: Vec<std.sys.Command>, width: u64) -> Vec<std.sys.Output> needs { std.sys.Process } fails { std.sys.IoError }
6120: fn std.sys.run_bytes_batch(cmds: Vec<std.sys.RawCommand>, width: u64) -> Vec<std.sys.BytesOutput> needs { std.sys.Process } fails { std.sys.IoError }
6121: fn std.sys.run_capture_batch(window: Vec<std.sys.Command>, width: u64) -> Vec<std.sys.BytesOutput> needs { std.sys.Process } fails { std.sys.IoError }
6124: fn std.sys.run_batch_each(cmds: Vec<std.sys.Command>, width: u64, mut out: Vec<std.sys.Output>, mut progress: std.sys.BatchProgress, on_done: (std.sys.BatchProgress, std.sys.Output) -> bool,) -> Option<std.sys.IoError> needs { std.sys.Process }
6125: fn std.sys.run_argvs(argvs: Vec<Vec<str>>, width: u64) -> Vec<std.sys.Output> needs { std.sys.Process } fails { std.sys.IoError }
6136: fn std.sys.spawn_stdin(cmd: std.sys.Command) -> std.sys.PipeChild needs { std.sys.Process } fails { std.sys.IoError }
6137: fn std.sys.PipeChild.close(move c: std.sys.PipeChild) -> std.sys.Output needs { std.sys.Process } fails { std.sys.IoError }
6138: fn std.sys.PipeChild.close_exit(move c: std.sys.PipeChild) -> std.sys.Exit needs { std.sys.Process } fails { std.sys.IoError }
6139: fn std.sys.PipeChild.abort(move c: std.sys.PipeChild) needs { std.sys.Process }
6140: fn std.sys.spawn_stdin_raw(cmd: std.sys.RawCommand, opts: std.sys.SpawnOptions) -> std.sys.PipeChild needs { std.sys.Process } fails { std.sys.IoError }
6143: fn std.sys.spawn_io(cmd: std.sys.Command, options: std.sys.SpawnOptions) -> std.sys.IoChild needs { std.sys.Process } fails { std.sys.IoError }
6147: fn std.sys.IoChild.close_stdin(mut c: std.sys.IoChild) needs { std.sys.Process }
6154: fn std.sys.IoChild.close(move c: std.sys.IoChild) -> std.sys.Output needs { std.sys.Process } fails { std.sys.IoError }
6155: fn std.sys.IoChild.close_exit(move c: std.sys.IoChild) -> std.sys.Exit needs { std.sys.Process } fails { std.sys.IoError }
6156: fn std.sys.IoChild.wait(move c: std.sys.IoChild) -> std.sys.Exit needs { std.sys.Process } fails { std.sys.IoError }
6157: fn std.sys.IoChild.abort(move c: std.sys.IoChild) needs { std.sys.Process }
6159: fn std.sys.IoChild.detach(move c: std.sys.IoChild) -> std.Result<u32, std.sys.IoDetachError> needs { std.sys.Process }
6160: fn std.sys.IoChild.abort_if_cancelled(move c: std.sys.IoChild) -> std.Option<std.sys.IoChild> needs { std.sys.Process }
6166: fn std.sys.PipeChild.write_all(mut c: std.sys.PipeChild, bytes: [u8]) needs { std.sys.Process } fails { std.sys.IoError }
6167: fn std.sys.PipeChild.read_some(mut c: std.sys.PipeChild, mut into: std.bytes.Bytes) -> u64 needs { std.sys.Process } fails { std.sys.IoError }
6168: fn std.sys.PipeChild.read_within(mut c: std.sys.PipeChild, mut into: std.bytes.Bytes, timeout_ns: u64) -> u64 needs { std.sys.Process } fails { std.sys.IoError }
6169: fn std.sys.PipeChild.read_stderr_some(mut c: std.sys.PipeChild, mut into: std.bytes.Bytes) -> u64 needs { std.sys.Process } fails { std.sys.IoError }
6170: fn std.sys.PipeChild.close_stdin(mut c: std.sys.PipeChild) needs { std.sys.Process }
6172: fn std.sys.spawn_stdout_raw(cmd: std.sys.RawCommand, opts: std.sys.SpawnOptions) -> std.sys.ReadPipeChild needs { std.sys.Process } fails { std.sys.IoError }
6173: fn std.sys.ReadPipeChild.read_some(mut c: std.sys.ReadPipeChild, mut into: std.bytes.Bytes) -> u64 needs { std.sys.Process } fails { std.sys.IoError }
6174: fn std.sys.ReadPipeChild.close(move c: std.sys.ReadPipeChild) -> std.sys.Exit needs { std.sys.Process } fails { std.sys.IoError }
6175: fn std.sys.ReadPipeChild.abort(move c: std.sys.ReadPipeChild) needs { std.sys.Process }
6176: fn std.sys.run_raw_inherit(cmd: std.sys.RawCommand, opts: std.sys.SpawnOptions) -> std.sys.Exit needs { std.sys.Process } fails { std.sys.IoError }
6179: fn std.sys.run_bytes(cmd: std.sys.Command, limit: u64) -> std.sys.BytesOutput needs { std.sys.Process } fails { std.sys.IoError }
6184: fn std.sys.ReadPipeChild.read_within(mut c: std.sys.ReadPipeChild, mut into: std.bytes.Bytes, timeout_ns: u64) -> u64 needs { std.sys.Process } fails { std.sys.IoError }
6257: layer std.sys.Signals.Live: std.sys.Signals needs { std.sys.Process }
6258: fn std.sys.ignore_sigpipe_scoped() -> std.sys.SigpipeGuard needs { std.sys.Process } fails { std.os.Errno }
6259: fn std.sys.SigpipeGuard.restore(move g: std.sys.SigpipeGuard) needs { std.sys.Process }
6260: fn std.sys.SigpipeGuard.reraise(move g: std.sys.SigpipeGuard) needs { std.sys.Process }
6545: fn std.test.assert_clang_c11(prefix: str, files: [ClangFile], checks: [str], extra_flags: [str],) needs { std.sys.Fs, std.sys.Env, std.sys.Process } fails { std.sys.IoError, std.sys.Nonzero }
6546: fn std.test.make_dir_link_in(flavor: std.path.PathFlavor, link_path: str, target: str) needs { std.sys.Env, std.sys.Process } fails { std.sys.IoError }
6547: fn std.test.make_dir_link(link_path: str, target: str) needs { std.sys.Env, std.sys.Process } fails { std.sys.IoError }
6548: fn std.test.try_make_file_link_in(flavor: std.path.PathFlavor, link_path: str, target: str) -> bool needs { std.sys.Env, std.sys.Process } fails { std.sys.IoError }
6549: fn std.test.try_make_file_link(link_path: str, target: str) -> bool needs { std.sys.Env, std.sys.Process } fails { std.sys.IoError }
````
#### `pkg.sig` — 0 Treffer
````text
(no matches)
````
### 5.2 `std.crypto.Sha256`
#### `std.sig` — 19 Treffer
````text
1239: struct std.crypto.HmacSha256 { .. }
1240: fn std.crypto.HmacSha256.new(key: [u8]) -> HmacSha256
1241: fn std.crypto.HmacSha256.update(mut m: HmacSha256, data: [u8]) requires !m.inner.is_wiped()
1242: fn std.crypto.HmacSha256.wipe(mut m: HmacSha256)
1243: fn std.crypto.HmacSha256.is_wiped(m: HmacSha256) -> bool
1244: fn std.crypto.HmacSha256.finish_into_wipe(mut m: HmacSha256, mut out: [u8]) requires !m.inner.is_wiped() && !m.outer.is_wiped() && out.len >= HMAC_SHA256_LEN
1245: fn std.crypto.HmacSha256.fork(m: HmacSha256) -> HmacSha256
1246: fn std.crypto.HmacSha256.finish_into(m: HmacSha256, mut out: [u8]) requires !m.inner.is_wiped() && !m.outer.is_wiped() && out.len == HMAC_SHA256_LEN
1247: fn std.crypto.HmacSha256.finish(mut m: HmacSha256) -> [u8; 32] requires !m.inner.is_wiped() && !m.outer.is_wiped()
1248: impl std.crypto.Wipe for std.crypto.HmacSha256
1371: struct std.crypto.Sha256 { .. }
1372: fn std.crypto.Sha256.new() -> Sha256
1373: fn std.crypto.Sha256.update(mut h: Sha256, data: [u8]) requires !h.wiped
1374: fn std.crypto.Sha256.wipe(mut h: Sha256)
1375: fn std.crypto.Sha256.reset(mut h: Sha256)
1376: fn std.crypto.Sha256.is_wiped(h: Sha256) -> bool
1377: fn std.crypto.Sha256.finish_into_wipe(mut h: Sha256, mut out: [u8]) requires !h.wiped && out.len >= 32
1378: fn std.crypto.Sha256.finish_into(h: Sha256, mut out: [u8]) requires !h.wiped && out.len == 32
1379: fn std.crypto.Sha256.finish(mut h: Sha256) -> [u8; 32] requires !h.wiped
````
#### `pkg.sig` — 7 Treffer
````text
3604: enum git.ObjectFormat { Auto, Sha1, Sha256 }
8832: enum merkle.HashAlg { Sha256, Blake3 }
13369: enum tls.HashAlg { Sha256, Sha384, Sha512 }
13377: enum tls.CipherSuite { Aes128GcmSha256, Aes256GcmSha384, ChaCha20Poly1305Sha256 }
13378: const tls.SUITES: [CipherSuite; 3] = [CipherSuite.Aes128GcmSha256, CipherSuite.Aes256GcmSha384, CipherSuite.ChaCha20Poly1305Sha256]
13389: enum tls.SigScheme { EcdsaP256Sha256 EcdsaP384Sha384 Ed25519 RsaPssRsaeSha256 RsaPssRsaeSha384 RsaPssRsaeSha512 RsaPssPssSha256 RsaPssPssSha384 RsaPssPssSha512 }
19690: enum xz.Check { None, Crc32, Crc64, Sha256 }
````
### 5.2 `std.sys.Env.arg`
#### `std.sig` — 3 Treffer
````text
5632: fn std.sys.Env.arg(i: u64) -> std.Option<str>
5633: fn std.sys.Env.arg0_bytes() -> std.Option<std.bytes.Bytes>
5634: fn std.sys.Env.arg_bytes(i: u64) -> std.Option<std.bytes.Bytes>
````
#### `pkg.sig` — 0 Treffer
````text
(no matches)
````
### 5.2 `std.sys.Env.var`
#### `std.sig` — 6 Treffer
````text
5356: fn std.sys.Env.var_non_empty(name: str) -> std.Option<str> needs { std.sys.Env }
5357: fn std.sys.Env.var_strict(name: str) -> std.Option<str> needs { std.sys.Env } fails { std.Malformed }
5358: fn std.sys.Env.vars() -> Vec<(str, str)> needs { std.sys.Env }
5629: fn std.sys.Env.var(name: str) -> std.Option<str>
5630: fn std.sys.Env.var_bytes(name: str) -> std.Option<std.bytes.Bytes>
5631: fn std.sys.Env.vars_bytes() -> Vec<std.sys.EnvEntryBytes>
````
#### `pkg.sig` — 0 Treffer
````text
(no matches)
````
### 5.2 `std.sys.Fs.lstat`
#### `std.sig` — 1 Treffer
````text
5435: fn std.sys.Fs.lstat(path: str) -> std.sys.Stat needs { std.sys.Fs } fails { std.sys.IoError }
````
#### `pkg.sig` — 0 Treffer
````text
(no matches)
````
### 5.3 Spike §4b.4: `normalize`/`nfc`/`unicode` in `std.sig` (+ `pkg.sig` zum Vergleich)
#### `std.sig` — 8 Treffer
````text
3847: fn std.path.normalize_in(flavor: PathFlavor, p: str) -> str
3848: fn std.path.normalize(p: str) -> str
3903: fn std.path.OsPath.normalize_in(p: OsPath, flavor: PathFlavor) -> OsPath
3904: fn std.path.OsPath.normalize(p: OsPath) -> OsPath
3913: fn std.path.is_normalized(p: str) -> bool
6933: fn std.text.unicode_version() -> str
6978: fn std.url.domain_to_unicode(domain: str) -> str fails { std.Malformed }
6979: fn std.url.domain_to_unicode_with(domain: str, options: std.url.IdnaOptions) -> str fails { std.Malformed }
````
#### `pkg.sig` — 56 Treffer
````text
1127: fn audio.normalize_sfz_path(default_path: str, sample: str) -> Option<str>
3152: fn decimal.Decimal.normalize(x: Decimal) -> Decimal
3172: fn diff.Options.normalizes(o: Options) -> bool
3197: enum diff.MatchTier { Exact Unicode Trailing None }
3202: fn diff.normalize_copy(s: [u8]) -> std.bytes.Bytes
3206: fn diff.find_normalized(view: [u8], needle: [u8]) -> Vec<MatchSpan>
3215: fn diff.normalize_into(d: [u8], from: u64, to: u64, mut buf: [u8], cap: u64) -> Option<u64>
3236: const diff.BDIFF_TIER_UNICODE: u32 = 1u32
6742: fn image.abi.c_normalize(bytes: [u8], max_width: u32, max_height: u32, max_base64_bytes: u64, max_pixels: u32, auto_resize: bool, background: u32, mut out: [u8],) -> i64
6745: fn image.cabi.c_normalize(bytes: [u8], max_width: u32, max_height: u32, max_base64_bytes: u64, max_pixels: u32, auto_resize: bool, background: u32, mut out: [u8],) -> i64
6891: fn image.normalize(bytes: [u8], limits: Limits) -> NormalizeResult
7139: enum image.NormalizeResult { Unchanged, Content { bytes: Vec<u8>, mime: str }, SizeError { w: u32, h: u32, input_base64_bytes: u64 }, DecodeError, Unsupported }
8177: fn math.DQuat.try_normalize(q: DQuat) -> Option<DQuat>
8178: fn math.DQuat.normalize_or_identity(q: DQuat) -> DQuat
8211: fn math.DVec2.try_normalize(a: DVec2) -> Option<DVec2>
8212: fn math.DVec2.normalize_or_zero(a: DVec2) -> DVec2
8250: fn math.DVec3.try_normalize(a: DVec3) -> Option<DVec3>
8251: fn math.DVec3.normalize_or_zero(a: DVec3) -> DVec3
8289: fn math.DVec4.try_normalize(a: DVec4) -> Option<DVec4>
8290: fn math.DVec4.normalize_or_zero(a: DVec4) -> DVec4
8382: fn math.Quat.try_normalize(q: Quat) -> Option<Quat>
8383: fn math.Quat.normalize_or_zero(q: Quat) -> Quat
8384: fn math.Quat.normalize_or_identity(q: Quat) -> Quat
8566: fn math.Vec2.try_normalize(a: Vec2) -> Option<Vec2>
8567: fn math.Vec2.normalize_or_zero(a: Vec2) -> Vec2
8603: fn math.Vec3.try_normalize(a: Vec3) -> Option<Vec3>
8604: fn math.Vec3.normalize_or_zero(a: Vec3) -> Vec3
8640: fn math.Vec4.try_normalize(a: Vec4) -> Option<Vec4>
8641: fn math.Vec4.normalize_or_zero(a: Vec4) -> Vec4
8931: enum mermaid.TextOptions.Charset { Unicode Ascii }
8932: struct mermaid.TextOptions { charset: TextOptions.Charset = .Unicode, max_cols: u64 = 120u64, max_rows: u64 = 120u64, limits: Limits = Limits {} }
11268: struct regex.CompileOptions { unicode: bool = true, ucp: bool = false, word: bool = false, budget: BudgetMode = BudgetMode.ConstBounded, longest: bool = false, dialect: Dialect = Dialect.Default }
11270: fn regex.Matcher.compile_with_unicode(pattern: str, tables: Unicode, options: CompileOptions) -> Matcher fails { Refused }
11276: fn regex.ascii() -> Unicode
11308: fn regex.parse(text: str, u: Unicode) -> Parsed fails { Refused }
11309: fn regex.parse_unicode(text: str) -> Parsed fails { Refused }
11311: fn regex.parse_runtime_with_unicode(text: str, u: Unicode) -> Parsed fails { Refused }
11312: fn regex.parse_unicode_ucp(text: str) -> Parsed fails { Refused }
11322: struct regex.Unicode { general: buf<u8>, properties: buf<u8>, folding: buf<u8> }
11328: fn regex.pattern(text: str, u: Unicode) -> Compiled fails { Refused }
11329: fn regex.pattern_unicode(text: str) -> Compiled fails { Refused }
11375: fn regex.pike(text: str, u: Unicode) -> Pike fails { Refused }
11376: fn regex.pike_unicode(text: str) -> Pike fails { Refused }
11440: fn regex.ucd.normalize_prop_name(raw: str) -> str
11579: struct secp256k1.NormalizedSignature { signature: Signature, was_high_s: bool }
11595: fn secp256k1.Signature.normalized(sig: Signature, ctx: Context) -> NormalizedSignature needs { Native }
11949: fn sketch.Kll.normalized_rank_error(s: Kll) -> f64
12626: struct terminal.Grid { cols: u64, rows: u64, front_a: buf<u64>, front_b: buf<u64>, next_a: buf<u64>, next_b: buf<u64>, row_damage: buf<u64>, generation: u64, painted: buf<u64>, front_hashes: buf<u64>, clip: ui.tokens.Area, clips: buf<ui.tokens.Area>, clip_depth: u64, pool: GraphemePool, cursor_col: u64, cursor_row: u64, cursor_visible: bool, glyphs: Glyphs, width_method: ui.tokens.WidthMethod = ui.tokens.WidthMethod.Unicode, links: Vec<str>, .. }
12674: struct terminal.Caps { color: std.sys.ColorDepth, glyphs: Glyphs, glyph_override: bool, osc8: bool = false, osc52: bool = false, rep: bool = false, bce: bool = true, grapheme_clusters: bool = false, mux: Mux = Mux.None, kind: Kind = Kind.Unknown, ver_major: u16 = 0u16, ver_minor: u16 = 0u16, ver_patch: u16 = 0, from_xtversion: bool = false, remote: bool = false, in_screen: bool = false, env_tmux_inner: bool = false, env_wcwidth_hint: bool = false, env_grapheme_hint: bool = false, kitty_keyboard: bool = true, explicit_cursor_pos: bool = false, mode_2027: u8 = MODE_2027_UNKNOWN, force_width: Option<ui.tokens.WidthMethod> = Option<ui.tokens.WidthMethod>.None, width_method: ui.tokens.WidthMethod = ui.tokens.WidthMethod.Unicode, notify: NotifyProto = NotifyProto.None, force_truecolor: bool = false, force_hyperlink: Option<bool> = Option<bool>.None, explicit_width: bool = false, scaled_text: bool = false, sgr_pixels: bool = false, kitty_graphics: bool = false, sixel: bool = false, sync: bool = false, bracketed_paste: bool = false, focus_tracking: bool = false, color_scheme_updates: bool = false, program_status: bool = false, osc52_support: Support = .Unknown, image_protocol: ImageProtocol = .Auto, graphics_disabled: bool = false, kitty_graphics_queried: bool = false, sixel_queried: bool = false, reply_settled: bool = false, term_name: str = "", term_version: str = "", sync_mode: SyncOutputMode = .Auto, notify_override: Option<NotifyProto> = .None, force_explicit_width: Option<bool> = .None, explicit_width_probed: bool = false, bracketed_paste_queried: bool = false, notify_queried: bool = false, kitty_keyboard_queried: bool = false, cpr_startup_seen: bool = false, explicit_width_probe_first_col: u16 = 0, xt_hyperlink: bool = false, xt_sixel: bool = false, probed_explicit_width: bool = false, probed_scaled_text: bool = false, probed_notify: NotifyProto = .None }
12959: struct terminal.Look { theme: ui.tokens.Theme, depth: std.sys.ColorDepth, undercurl: bool = false, links: bool = false, bce: bool = true, glyphs: Glyphs = Glyphs.Octant, glyph_override: bool = false, explicit_cursor_pos: bool = false, width_method: ui.tokens.WidthMethod = ui.tokens.WidthMethod.Unicode, block_truecolor: bool = false, force_truecolor: bool = false, force_hyperlink: Option<bool> = Option<bool>.None, hover: Option<Spot> = Option<Spot>.None, ground: Ground = Ground {} }
14297: struct tui.engine.Laid { rect: Vec<ui.tokens.Area>, inner: Vec<ui.tokens.Area>, pos_x: Vec<i64>, pos_y: Vec<i64>, in_x: Vec<i64>, in_y: Vec<i64>, pref_w: Vec<u16>, pref_h: Vec<u16>, content_w: Vec<u64>, content_h: Vec<u64>, main_sz: Vec<u64>, main_frozen: Vec<u8>, scroll_bar: Vec<u8> = [], w_dep_h: Vec<u8> = [], base_pref_w: Vec<u16> = [], rem_node: Vec<u32> = [], rem_val: Vec<u64> = [], rem_ord: Vec<u32> = [], probe_keys: Vec<u64> = [], probe_vals: Vec<u64> = [], probe_gens: Vec<u32> = [], overlays: Vec<u32>, ov_stack: Vec<u32> = [], cols: u16, rows: u16, place_visits: u64 = 0, probe_gen: u32 = 1, probe_len: u64 = 0, probe_on: bool = false, probe_truncated: bool = false, reprobe_steps: u64 = 0, width_method: ui.tokens.WidthMethod = .Unicode }
14522: struct tui.View<Msg> { decl: tui.engine.Decl, msgs: Vec<Msg>, cols: u16, rows: u16, now_ns: u64, focused: Id, hovered: Id, mouse_col: i16, mouse_row: i16, last_node: u32, active_rich: u32, reads_viewport: bool, theme: Theme, width_method: ui.tokens.WidthMethod = .Unicode, .. }
15450: fn ui.normalized_border(p: PaintRect) -> (f32, Color)
16292: fn ui.engine.damp_stretch(normalized: f32) -> f32
16882: fn ui.OpacityWindow.normalize(w: ui.OpacityWindow) -> ui.OpacityWindow
17440: enum ui.tokens.WidthMethod { Wcwidth, Unicode, NoZwj, UnicodeWide }
````
### 5.4 Spike §4b.7: `tar`/`gzip`/`archive`/`decompress` in `pkg.sig` und `std.sig`

Hinweis: wörtlicher Substring-Grep (wie `grep -i -E 'tar|gzip|archive|decompress'`) — `tar` trifft daher auch Teilwörter wie `start`. Die vollständigen Trefferlisten stehen unten; Wortgrenzen-Variante ist daraus ableitbar.
#### `pkg.sig` — 737 Treffer
````text
5: # schedule, shader, sql, sql.pg, sql.sqlite, svg, syntax, tar, terminal, time, timeline,
51: struct arrow.ListArray { .. }
52: struct arrow.FixedSizeListArray { .. }
53: struct arrow.StructArray { .. }
55: enum arrow.Array { Null(NullArray) Boolean(BooleanArray) Primitive(PrimitiveArray) Binary(BinaryArray) FixedSizeBinary(FixedSizeBinaryArray) List(ListArray) FixedSizeList(FixedSizeListArray) Struct(StructArray) Dictionary(DictionaryArray) }
122: fn arrow.validate_offsets_i32(offsets: [u8], start_elem: u64, len: u64, max_data_len: u64) fails { Error }
123: fn arrow.validate_offsets_i64(offsets: [u8], start_elem: u64, len: u64, max_data_len: u64) fails { Error }
166: fn arrow.ListArray.from_parts(move item_field: Field, is_large: bool, move offsets: Buffer, move values: Array, move nulls: NullBuffer, offset: u64, len: u64 ) -> ListArray fails { Error }
167: fn arrow.ListArray.len(a: ListArray) -> u64
168: fn arrow.ListArray.offset(a: ListArray) -> u64
169: fn arrow.ListArray.is_large(a: ListArray) -> bool
170: fn arrow.ListArray.item_field(a: ListArray) -> view Field from { a }
171: fn arrow.ListArray.values(a: ListArray) -> view Array from { a }
172: fn arrow.ListArray.offsets_bytes(a: ListArray) -> [u8] from { a }
173: fn arrow.ListArray.nulls_view(a: ListArray) -> NullView from { a }
174: fn arrow.ListArray.null_count(a: ListArray) -> u64
175: fn arrow.ListArray.is_valid(a: ListArray, i: u64) -> bool requires i < a.len()
176: fn arrow.ListArray.value_range(a: ListArray, i: u64) -> (u64, u64) requires i < a.len()
177: fn arrow.ListArray.into_slice(move a: ListArray, offset: u64, len: u64) -> ListArray fails { Error }
178: fn arrow.ListArray.slice(a: ListArray, offset: u64, len: u64) -> ListArray fails { Error }
179: fn arrow.FixedSizeListArray.from_parts(move item_field: Field, list_size: i32, move values: Array, move nulls: NullBuffer, offset: u64, len: u64 ) -> FixedSizeListArray fails { Error }
180: fn arrow.FixedSizeListArray.len(a: FixedSizeListArray) -> u64
181: fn arrow.FixedSizeListArray.offset(a: FixedSizeListArray) -> u64
182: fn arrow.FixedSizeListArray.list_size(a: FixedSizeListArray) -> u64
183: fn arrow.FixedSizeListArray.item_field(a: FixedSizeListArray) -> view Field from { a }
184: fn arrow.FixedSizeListArray.values(a: FixedSizeListArray) -> view Array from { a }
185: fn arrow.FixedSizeListArray.nulls_view(a: FixedSizeListArray) -> NullView from { a }
186: fn arrow.FixedSizeListArray.null_count(a: FixedSizeListArray) -> u64
187: fn arrow.FixedSizeListArray.is_valid(a: FixedSizeListArray, i: u64) -> bool requires i < a.len()
188: fn arrow.FixedSizeListArray.into_slice(move a: FixedSizeListArray, offset: u64, len: u64) -> FixedSizeListArray fails { Error }
189: fn arrow.FixedSizeListArray.slice(a: FixedSizeListArray, offset: u64, len: u64) -> FixedSizeListArray fails { Error }
190: fn arrow.StructArray.from_parts(move fields: Vec<Field>, move columns: Vec<Array>, move nulls: NullBuffer, len: u64 ) -> StructArray fails { Error }
191: fn arrow.StructArray.len(a: StructArray) -> u64
192: fn arrow.StructArray.num_fields(a: StructArray) -> u64
193: fn arrow.StructArray.fields(a: StructArray) -> [Field] from { a }
194: fn arrow.StructArray.column(a: StructArray, i: u64) -> view Array from { a } requires i < a.columns.len()
195: fn arrow.StructArray.nulls_view(a: StructArray) -> NullView from { a }
196: fn arrow.StructArray.null_count(a: StructArray) -> u64
197: fn arrow.StructArray.is_valid(a: StructArray, i: u64) -> bool requires i < a.len()
198: fn arrow.StructArray.into_slice(move a: StructArray, offset: u64, len: u64) -> StructArray fails { Error }
199: fn arrow.StructArray.slice(a: StructArray, offset: u64, len: u64) -> StructArray fails { Error }
222: struct arrow.ColumnSpan { null_start: u64, null_len: u64, null_count: u64, buf1_start: u64, buf1_len: u64, buf2_start: u64, buf2_len: u64 }
309: fn arrow.Buffer.into_slice(move b: Buffer, start: u64, len: u64) -> Buffer fails { Error }
310: fn arrow.Buffer.slice(b: Buffer, start: u64, len: u64) -> Buffer fails { Error }
316: fn arrow.BufferView.slice(v: BufferView, start: u64, len: u64) -> BufferView from { v } fails { Error }
396: fn arrow.eq_i64_view(v: PrimitiveView, target: i64) -> BooleanArray fails { Error }
422: fn arrow.FbTable.vec_table_at(t: FbTable, data_start: u64, count: u64, idx: u64) -> FbTable from { t } fails { Error }
433: fn arrow.FbBuilder.push_uoffset(mut b: FbBuilder, target: u32)
438: fn arrow.FbBuilder.start_table(mut b: FbBuilder, num_fields: u64)
445: fn arrow.FbBuilder.add_uoffset(mut b: FbBuilder, slot: u64, target: u32)
466: const arrow.DEFAULT_MAX_DECOMPRESSED_BYTES: u64 = 268_435_456u64
469: struct arrow.IpcReadOptions { max_message_bytes: u64 = DEFAULT_MAX_MESSAGE_BYTES, max_decompressed_bytes: u64 = DEFAULT_MAX_DECOMPRESSED_BYTES }
472: struct arrow.IpcDecompressScratch { .. }
473: fn arrow.IpcDecompressScratch.new() -> IpcDecompressScratch
475: struct arrow.EncapsulatedMessage { header_type: u8, fb_start: u64, fb_len: u64, body_start: u64, body_len: u64, next_pos: u64 }
485: fn arrow.decode_record_batch_ipc(schema: Schema, rb_tbl: FbTable, body: [u8], options: IpcReadOptions, mut scratch: IpcDecompressScratch, dicts: [DictEntry] ) -> RecordBatch fails { Error }
486: fn arrow.apply_dictionary_batch_ipc(schema: Schema, db_tbl: FbTable, body: [u8], options: IpcReadOptions, mut scratch: IpcDecompressScratch, mut dicts: Vec<DictEntry> ) fails { Error }
487: fn arrow.decode_batch_layout_ipc(schema: Schema, rb_tbl: FbTable, ipc_bytes: [u8], body_start: u64, body_len: u64 ) -> BatchLayout fails { Error }
585: struct audio.SyncStart { wait_ms: f32, skip_ms: f32 }
588: fn audio.schedule_delay_ms(beat_in_ms: f32, offset_s: f32) -> SyncStart
641: fn audio.mix_resampled(mut samples: Vec<f32>, dst_sr: u32, src: Buffer, dst_start_ns: u64, src_in_f: u64, src_out_f: u64, gain_db: f32, fade_in_ms: f32, fade_out_ms: f32,)
660: fn audio.AutoLanes.start(mut a: AutoLanes, p: AutoParam, from: f32, to: f32, dur_frames: u64, curve: AutoCurve, from_current: bool)
661: fn audio.AutoLanes.start_lagged(mut a: AutoLanes, p: AutoParam, from: f32, to: f32, dur_frames: u64, curve: AutoCurve, from_current: bool, lag: u64)
671: struct audio.StudioControls { drum: [f32; 4] = DRUM_DEFAULTS, drum_target: [f32; 4] = DRUM_DEFAULTS, sub_warm: f32 = 0.68, sub_grit: f32 = 0.24, sub_bright: f32 = 0.55, fm_rev_send: f32 = 0.44, fm_dly_send: f32 = 0.32, modal_rev_send: f32 = 0.22, reese_rev_send: f32 = 0.10, send_mul: f32 = 1.0, glass_mul: f32 = 1.0 }
703: struct audio.LufsStats { integrated_lufs: f32, max_momentary_lufs: f32, lra_lu: f32, true_peak_dbtp: f32, clipped_samples: u64 }
711: fn audio.master_buffer_lufs(raw_buf: Buffer, target_lufs: f32, ceiling_dbtp: f32) -> Buffer
712: fn audio.master_loop(loop_buf: Buffer, target_lufs: f32, ceiling_dbtp: f32, preroll_ms: f32) -> Buffer
714: enum audio.ScheduledEvent { Drum { frame: u64 pad_role: PadRole = PadRole.Kick vel: f32 = 0.8 pan: Option<f32> = .None pitch_st: f32 = 0.0 tight: f32 = 0.7 warm: f32 = 0.5 grit: f32 = 0.2 room: f32 = 0.2 punch: f32 = 0.6 bright: f32 = 0.5 seed: u64 = DEFAULT_EVENT_SEED } SubBass { frame: u64 dur_frames: u64 = 0 freq_hz: f32 = 55.0 vel: f32 = 0.8 glide_ms: f32 = 0.0 tight: f32 = 0.7 warm: f32 = 0.5 grit: f32 = 0.2 punch: f32 = 0.6 bright: f32 = 0.5 } FmPluck { frame: u64 fm_algo: FmAlgo = FmAlgo.TwoTwo freq_hz: f32 = 55.0 vel: f32 = 0.8 pan: f32 = 0.0 tight: f32 = 0.7 warm: f32 = 0.5 room: f32 = 0.2 bright: f32 = 0.5 attack_ms: f32 = 0.0 decay_mul: f32 = 1.0 detune_cents: f32 = 0.0 glide_st: f32 = 0.0 glide_ms: f32 = 0.0 } ModalHit { frame: u64 modal_mat: ModalMaterial = ModalMaterial.Glass freq_hz: f32 = 55.0 vel: f32 = 0.8 pan: f32 = 0.0 tight: f32 = 0.7 bright: f32 = 0.5 room: f32 = 0.2 seed: u64 = DEFAULT_EVENT_SEED } RiserStart { frame: u64 dur_frames: u64 = 0 vel: f32 = 0.8 bright: f32 = 0.5 seed: u64 = DEFAULT_EVENT_SEED } SidechainPulse { frame: u64 vel: f32 = 0.8 } Reese { frame: u64 dur_frames: u64 = 0 freq_hz: f32 = 55.0 vel: f32 = 0.8 glide_ms: f32 = 0.0 room: f32 = 0.2 reese: ReeseTone = ReeseTone {} attack_ms: f32 = 0.0 release_ms: f32 = 280.0 dive_oct: f32 = 0.0 } Automate { frame: u64 dur_frames: u64 = 0 param: AutoParam = AutoParam.ReeseCutoff from: Option<f32> = .None to: f32 = 0.0 curve: AutoCurve = AutoCurve.Linear } ReverseSwell { frame: u64 spec: SwellSpec = SwellSpec {} slot: Option<u32> = .None } CinemaBoom { frame: u64 freq_hz: f32 = 55.0 vel: f32 = 0.8 decay_ms: f32 = 650.0 punch: f32 = 0.6 grit: f32 = 0.2 room: f32 = 0.2 seed: u64 = DEFAULT_EVENT_SEED } Braam { frame: u64 dur_frames: u64 = 0 freq_hz: f32 = 55.0 vel: f32 = 0.8 swell_ms: f32 = 450.0 grit: f32 = 0.2 dissonant_st: f32 = 0.0 room: f32 = 0.2 } Vocal { frame: u64 dur_frames: u64 = 0 freq_hz: f32 = 55.0 vel: f32 = 0.8 pan: f32 = 0.0 vowel: Vowel = Vowel.A vowel_end: Vowel = Vowel.A morph: f32 = 1.0 attack_ms: f32 = 0.0 release_ms: f32 = 280.0 breath: f32 = 0.4 bright: f32 = 0.5 vib_cents: f32 = 12.0 vib_hz: f32 = 5.2 detune_cents: f32 = 0.0 glide_st: f32 = 0.0 glide_ms: f32 = 0.0 room: f32 = 0.2 seed: u64 = DEFAULT_EVENT_SEED } StringPluck { frame: u64 freq_hz: f32 = 55.0 vel: f32 = 0.8 pan: f32 = 0.0 damping: f32 = 0.28 pick_pos: f32 = 0.26 bright: f32 = 0.5 room: f32 = 0.2 seed: u64 = DEFAULT_EVENT_SEED } Chip { frame: u64 dur_frames: u64 = 0 wave: ChipWave = ChipWave.Pulse duty: ChipDuty = ChipDuty.Duty25 freq_hz: f32 = 55.0 vel: f32 = 0.8 pan: f32 = 0.0 arp_hz: f32 = 0.0 arp_st1: f32 = 0.0 arp_st2: f32 = 0.0 attack_ms: f32 = 0.0 decay_ms: f32 = 650.0 sustain: f32 = 1.0 release_ms: f32 = 280.0 glide_st: f32 = 0.0 glide_ms: f32 = 0.0 room: f32 = 0.2 seed: u64 = DEFAULT_EVENT_SEED } }
726: struct audio.LadderFilter { s0: f32 = 0.0, s1: f32 = 0.0, s2: f32 = 0.0, s3: f32 = 0.0, g: f32 = 0.1, res_k: f32 = 0.0, drive: f32 = 1.0, g_step: f32 = 0.0, res_step: f32 = 0.0, g_target: f32 = 0.1, res_target: f32 = 0.0, ramp_left: u32 = 0u32 }
851: fn audio.Studio.render_block(mut st: Studio, clips: [Buffer], clip_onsets: [u64], start_frame: u64, want_frames: u64, mut out_lr: [f32],)
852: fn audio.Studio.render_block_stems(mut st: Studio, clips: [Buffer], clip_onsets: [u64], start_frame: u64, want_frames: u64, mut out_lr: [f32], mut out_stems: [f32], mut out_bus_gains: [f32],)
869: fn audio.WarmSubOsc.trigger(mut sub: WarmSubOsc, target_hz_in: f32, vel: f32, dur_frames: u64, glide_ms: f32, punch: f32)
891: struct audio.PauseSegmenter { thresholds: PauseThresholds, speech: SpeechFrames, frame: Vec<f32>, frame_len: u64, position: u64, piece_start: u64, silent_frames: u64, heard_speech: bool }
896: fn audio.PauseSegmenter.set_piece_start(mut seg: PauseSegmenter, piece_start: u64)
901: fn audio.vad_probs_to_segments(probs: [f32], n_samples: i64, frame_samples: i64, p: VadParams, mut out_starts: [i64], mut out_ends: [i64],) -> i64
919: struct audio.AnalogPolyVoice { active: bool, gate: bool, note_seq: u64, note_midi: f32, vel: f32, cur_oct: f32, target_oct: f32, glide_c: f32, osc1: [PolyBlepOsc; 8], osc2: [PolyBlepOsc; 8], sub: PolyBlepOsc, pink: PinkNoise, rng: u64, drift_s0: f32, drift_s1: f32, drift_s2: f32, pitch_tol_cents: f32, cutoff_tol_oct: f32, pan_base: f32, amp_env: AdsrEnv, mod_env: AdsrEnv, lfo1: AnalogLfo, lfo2: AnalogLfo, hpf_l: CytomicSvf, hpf_r: CytomicSvf, hpf_on: bool, lpf_l: Ladder2x, lpf_r: Ladder2x, ctl_rem: u32, last_l: f32, last_r: f32, steal_l: f32, steal_r: f32, steal_decay: f32, .. }
922: fn audio.AnalogPolyVoice.trigger(mut v: AnalogPolyVoice, p: AnalogPatch, freq_hz: f32, vel: f32, seq: u64, start_oct: f32, use_glide: bool, mod_wheel: f32, sr: f32,)
959: struct audio.BraamHorn { active: bool = false, gate: bool = false, cur_oct: f32 = 5.6147, target_oct: f32 = 5.6147, glide_c: f32 = 0.004, sub_phase: f32 = 0.0, ph_a: simd<f32, 4> = std.simd.f32x4.from_array([0.0, 0.27, 0.53, 0.79]), ph_b: simd<f32, 4> = std.simd.f32x4.from_array([0.13, 0.64, 0.38, 0.91]), ratios_a: simd<f32, 4> = std.simd.f32x4.splat(1.0), ratios_b: simd<f32, 4> = std.simd.f32x4.splat(2.0), tension_mix: f32 = 0.0, rem_frames: u64 = 0, swell_pos: u64 = 0, swell_frames: u64 = 24000, swell_env: f32 = 0.0, lip_env: f32 = 0.0, lip_decay: f32 = 0.9988, amp_env: f32 = 0.0, att_c: f32 = 0.004, rel_c: f32 = 0.00095, breath_lfo: f32 = 0.0, vel: f32 = 0.9, grit: f32 = 0.55, room_send: f32 = 0.45, key_track: f32 = 0.35, bell_flare: f32 = 0.22, breath_amt: f32 = 0.10, rng: u64 = 0xB4AA_0001u64, breath_hp: CytomicSvf = CytomicSvf {}, breath_lp: CytomicSvf = CytomicSvf {}, flare_lp_l: f32 = 0.0, flare_lp_r: f32 = 0.0, steep_dn_l: HalfbandPoly = HalfbandPoly {}, steep_dn_r: HalfbandPoly = HalfbandPoly {}, ms_cut: MidSideLowCut = MidSideLowCut {}, lad_l: LadderFilter = LadderFilter {}, lad_r: LadderFilter = LadderFilter {}, sat: TapeSaturator = TapeSaturator {}, post_side: Hp4 = Hp4 {}, rev_lp_l: f32 = 0.0, rev_lp_r: f32 = 0.0 }
1076: struct audio.ReeseBass { cur_oct: f32 = 5.2, target_oct: f32 = 5.2, glide_c: f32 = 1.0, bend_st: f32 = 0.0, sub_phase: f32 = 0.0, saw_ph: simd<f32, 4> = std.simd.f32x4.from_array([0.0, 0.37, 0.61, 0.83]), ratios: simd<f32, 4>, amp_env: f32 = 0.0, gate: bool = false, rem_frames: u64 = 0, att_c: f32 = 0.01, release_ms: f32, rel_c: f32, vel: f32 = 0.8, punch_env: f32 = 0.0, punch_c: f32 = 0.9997, dive_oct: f32 = 0.0, glide_ms: f32 = 0.0, attack_ms: f32 = 0.5, sample_rate: f32 = 48000.0, tone: ReeseTone = ReeseTone {}, ms_cut: MidSideLowCut = MidSideLowCut {}, lad_l: LadderFilter = LadderFilter {}, lad_r: LadderFilter = LadderFilter {}, sat: TapeSaturator = TapeSaturator {} }
1114: struct audio.SfzRegion { sample_id: u64 = 0u64, lokey: u8 = 0u8, hikey: u8 = 127u8, pitch_keycenter: u8 = 60u8, transpose: i32 = 0, tune: f32 = 0.0f32, pitch_keytrack: f32 = 100.0f32, lovel: u8 = 0u8, hivel: u8 = 127u8, amp_veltrack: f32 = 100.0f32, locc1: u8 = 0u8, hicc1: u8 = 127u8, xf_velcurve: SfzCurve = SfzCurve.Power, xf_cccurve: SfzCurve = SfzCurve.Power, xfin_lovel: u8 = 0u8, xfin_hivel: u8 = 0u8, xfout_lovel: u8 = 127u8, xfout_hivel: u8 = 127u8, xfin_locc1: u8 = 0u8, xfin_hicc1: u8 = 0u8, xfout_locc1: u8 = 127u8, xfout_hicc1: u8 = 127u8, lorand: f32 = 0.0f32, hirand: f32 = 1.0f32, seq_length: u32 = 1u32, seq_position: u32 = 1u32, loop_mode: SfzLoopMode = SfzLoopMode.NoLoop, loop_start: u64 = 0u64, loop_end: u64 = 0u64, loop_crossfade: f32 = 0.0f32, offset: u64 = 0u64, end: Option<u64> = .None, ampeg_delay: f32 = 0.0f32, ampeg_attack: f32 = 0.0f32, ampeg_hold: f32 = 0.0f32, ampeg_decay: f32 = 0.0f32, ampeg_sustain: f32 = 100.0f32, ampeg_release: f32 = 0.01f32, volume: f32 = 0.0f32, pan: f32 = 0.0f32, cutoff: f32 = 0.0f32, resonance: f32 = 0.0f32, group: u32 = 0u32, off_by: u32 = 0u32, off_mode: SfzOffMode = SfzOffMode.Fast }
1141: struct audio.SfzPlayer { sample_rate: u32, voices: Vec<SfzVoice>, rng: u64, seq_counters: SfzSeqCounters, cc1_target: f32 = 1.0f32, cc1_smooth: f32 = 1.0f32, cc1_coeff: f32 = 1.0f32, cc1_set: bool = false, pitch_bend_st: f32 = 0.0f32, next_birth: u64 = 0u64, .. }
1150: fn audio.SfzPlayer.render_stereo_add(mut p: SfzPlayer, bank: SfzBank, mut out: Vec<f32>, start_frame: u64, frames: u64,)
1163: fn audio.Score.tail_fade(mut sc: Score, start_ns: u64)
1165: fn audio.Score.reese(mut sc: Score, rack: Rack, bar_start: u32, bar_end: u32, degree_steps: str, vels: str, octave: i32, glide_ms: f32, tone: ReeseTone,)
1168: fn audio.Score.automate_ns(mut sc: Score, param: AutoParam, start_ns: u64, end_ns: u64, from: f32, to: f32, curve: AutoCurve)
1169: fn audio.Score.lock_steps(mut sc: Score, param: AutoParam, bar_start: u32, bar_end: u32, steps: str, lo: f32, hi: f32, glide_ms: f32)
1189: struct audio.Score { groove: Groove, key: Key, dur_ns: u64, pump_db: f32, target_lufs: f32, ceiling_dbtp: f32, room_air_bed: Option<(u64, f32)> = .None, space: Option<[f32; 4]> = .None, grit: Option<GritSpec> = .None, mono_hz: f32, tail_fade_ns: Option<u64> = .None, events: Vec<ScheduledEvent>, track_counter: u32 }
1192: fn audio.Score.master_target(mut sc: Score, target_lufs: f32, ceiling_dbtp: f32)
1195: fn audio.Score.drums(mut sc: Score, rack: Rack, role: PadRole, bar_start: u32, bar_end: u32, steps: str, vels: str,)
1196: fn audio.Score.drums_panned(mut sc: Score, rack: Rack, role: PadRole, bar_start: u32, bar_end: u32, steps: str, vels: str, pan: Option<f32>, pitch_st: f32,)
1200: fn audio.degree_lane(sc: Score, bar_start: u32, bar_end: u32, steps: str, vels: str) -> Vec<LaneHit>
1201: fn audio.Score.bass(mut sc: Score, rack: Rack, bar_start: u32, bar_end: u32, degree_steps: str, vels: str, octave: i32, glide_ms: f32,)
1203: fn audio.Score.pluck(mut sc: Score, rack: Rack, bar_start: u32, bar_end: u32, degree_steps: str, vels: str, octave: i32,)
1208: fn audio.Score.riser_ns(mut sc: Score, rack: Rack, start_ns: u64, end_ns: u64, gain_db: f32)
1229: fn audio.PluckSpec.nylon_guitar(at_ns: u64, midi: f32, vel: f32) -> PluckSpec
1237: fn audio.Score.string_plucks(mut sc: Score, bar_start: u32, bar_end: u32, degree_steps: str, vels: str, octave: i32, damping: f32, pick_pos: f32, bright: f32,)
1239: fn audio.Score.chip(mut sc: Score, wave: ChipWave, duty: ChipDuty, bar_start: u32, bar_end: u32, degree_steps: str, vels: str, octave: i32,)
1269: fn audio.sfx.Track.sweep(mut tr: Track, at_ns: u64, dur_ms: f64, f_start: f64, f_end: f64, q: f64, pan_start: f32, pan_end: f32, gain: f64,)
1271: fn audio.sfx.Track.glide_tone(mut tr: Track, at_ns: u64, dur_ms: f64, f_start: f64, f_end: f64, pan_start: f32, pan_end: f32, gain: f64,)
1272: fn audio.sfx.Track.sub_lock(mut tr: Track, at_ns: u64, f_start: f64, f_end: f64, dur_ms: f64, gain: f64,)
1290: fn audio.sfx.Track.master_clean(move tr: Track, target_lufs: f32, ceiling_dbtp: f32) -> audio.Buffer
1291: fn audio.sfx.Track.master_loop(move tr: Track, target_lufs: f32, ceiling_dbtp: f32, preroll_ms: f32,) -> audio.Buffer
1292: fn audio.sfx.Track.mix_buffer(mut tr: Track, src: audio.Buffer, start_ns: u64, gain_db: f32)
1319: struct audio.QaReport { sample_rate: u32, frames: u64, duration_ms: u64, integrated_lufs: f32, max_momentary_lufs: f32, true_peak_dbtp: f32, lra_lu: f32, rms_dbfs: f32, peak_dbfs: f32, crest_factor_db: f32, sub_db: f32, low_db: f32, mid_db: f32, high_db: f32, sub_side_db: f32, stereo_correlation: f32, dc_offset: f32, click_count: u64, max_step: f32, seam_delta: f32, seam_ok: bool, clipped_samples: u64, passed: bool }
1320: fn audio.analyze_qa_loop(buf: Buffer, target_lufs: f32, lufs_tol: f32, max_dbtp: f32, max_seam_delta: Option<f32>,) -> QaReport
1321: fn audio.analyze_qa(buf: Buffer, target_lufs: f32, lufs_tol: f32, max_dbtp: f32) -> QaReport
1387: fn binfmt.AdhocSignPlan.start_code_directory(plan: AdhocSignPlan) -> Vec<u8>
1452: struct binfmt.ArArchive { thin: bool, members: Vec<ArMember> }
1475: fn binfmt.parse_ar(bytes: [u8]) -> Option<ArArchive>
1592: struct binfmt.NoiseRange { start: u64, end: u64, reason: NoiseReason }
1718: enum bitmap.Error { UnexpectedEof { at: u64 }, InvalidCookie { cookie: u32 }, TooManyContainers { count: u64 }, UnsortedKeys { index: u64 }, InvalidOffset { index: u64, offset: u64 }, InvalidContainerData { index: u64 }, CardinalityMismatch { index: u64, expected: u32, actual: u32 }, TrailingBytes { consumed: u64, total: u64 }, IndexOutOfRange { index: u64 }, InvalidRange { start: u64, end: u64 } }
1731: fn bitmap.Roaring.from_range(start: u64, end: u64) -> Roaring fails { Error }
1742: fn bitmap.Roaring.insert_range(mut r: Roaring, start: u64, end: u64)
1743: fn bitmap.Roaring.remove_range(mut r: Roaring, start: u64, end: u64)
1744: fn bitmap.Roaring.flip_range(mut r: Roaring, start: u64, end: u64)
1753: fn bitmap.Roaring.range_cardinality(r: Roaring, start: u64, end: u64) -> u64
1754: fn bitmap.Roaring.contains_range(r: Roaring, start: u64, end: u64) -> bool
1912: fn brotli.decompress(input: [u8], max_out: u64) -> Vec<u8> fails { Error }
1913: fn brotli.decompress_into(input: [u8], max_out: u64, mut out: Vec<u8>) -> u64 fails { Error }
2145: fn bsqlite.Output.settle_number(mut out: Output, start: u64) needs { std.sys.Fs } fails { Error }
2153: enum bsqlite.Plan { NoTable, Join, HashJoin, Derived, Compound, CountStar, RowidSeek(i64), RowidRange(RowRange), IndexEq, IndexRange, IndexScan, PrimaryIndex, TableScan, LimitZero }
2166: fn bsqlite.IndexCursor.entry(mut c: IndexCursor, mut p: Pager, i: u64, plan: IndexPlan, lits: [u8], slots: [u64], mut target: Vec<OwnedVal>) -> (Ordering, Option<i64>) needs { std.sys.Fs } fails { Error }
2192: struct bsqlite.WinDef { name: StrSpan, spec: WinSpec, at: u32 = 0, expr_start: u32 = 0, expr_end: u32 = 0 }
2213: fn bsqlite.internal.next_sql(b: [u8], start: u64) -> (u64, u64) fails { Error }
2253: fn bsqlite.Parser.fragment(p: Parser, start: u64) -> str
2310: enum bsqlite.Checkpoint { Passive, Full, Restart, Truncate }
2651: enum cbor.Event { Unsigned { value: u64 } Negative { value: u64 } Bytes { start: u64, len: u64 } BytesIndef Text { start: u64, len: u64 } TextIndef Array { len: Option<u64> } Map { len: Option<u64> } Tag { tag: u64 } Bool { value: bool } Null Undefined Simple { value: u8 } Float16 { bits: u16 } Float32 { value: f32 } Float64 { value: f64 } Break }
2845: fn blood_core.domain(space: CacheSpace, rules: ContentDigest, target_options: ContentDigest, runtime: ContentDigest) -> DomainDigest
2866: fn blood_core.Reads.peer(mut ctx: Self, target: OutputKey)
2902: enum blood_core.DraftTarget { Bound(DefId), Local(DraftId) }
2903: struct blood_core.DefDraft { form: Vec<u8>, slots: Vec<DraftTarget> }
2905: enum blood_core.DefClash { Name, Body, DeleteEdit, MissingTarget }
2968: fn csv.index_rows_prefix(data: [u8], start_at: u64, start_line: u64, o: Options, eof: bool, stride: u64, row_base: u64, abs_base: u64, mut offsets: Vec<u64>,) -> CountResult fails { Error }
2972: struct csv.FieldSpan { start: u64, end: u64, quoting: Quoting }
3021: fn csv.unescape_into(data: [u8], opts: Options, start: u64, end: u64, mut out: std.bytes.Bytes)
3074: fn decimal.Decimal.mul_rounded(a: Decimal, b: Decimal, target_scale: u8, rounding: Rounding) -> Decimal fails { InvalidScale, std.Overflow }
3078: fn decimal.Decimal.div_rounded(a: Decimal, b: Decimal, target_scale: u8, rounding: Rounding,) -> Decimal fails { InvalidScale, std.DivByZero, std.Overflow }
3085: fn decimal.Decimal.rescale(x: Decimal, target_scale: u8, rounding: Rounding) -> Decimal fails { InvalidScale, std.Overflow }
3086: fn decimal.Decimal.rescale_exact(x: Decimal, target_scale: u8) -> Decimal fails { InvalidScale, std.Overflow, Inexact }
3184: struct diff.Edit { op: EditOp, a_start: u64, a_len: u64, b_start: u64, b_len: u64 }
3185: struct diff.Hunk { a_start: u64, a_count: u64, b_start: u64, b_count: u64, edits: Vec<Edit> }
3196: struct diff.MatchSpan { start: u64, end: u64 }
3207: fn diff.next_norm_start(view: [u8], from: u64, first: u8) -> u64
3220: struct diff.SplitRegion { starts: Vec<u64>, text_ends: Vec<u64>, endings: Vec<MatchSpan> }
3283: fn diff.Window.start(w: Window) -> u64
3294: struct diff.HunkHeader { a_start: u64, a_count: u64, b_start: u64, b_count: u64 }
3295: struct diff.Span { start: u64, end: u64 }
3299: enum diff.NoNewlineTarget { Context Add Delete Unknown }
3300: enum diff.PatchRow { OldFile { label: Span, raw: Span } NewFile { label: Span, raw: Span } HunkHeader { header: HunkHeader, section: Span, raw: Span } Context { old_line: u64, new_line: u64, text: Span, raw: Span } Add { new_line: u64, text: Span, raw: Span } Delete { old_line: u64, text: Span, raw: Span } NoNewline { target: NoNewlineTarget, raw: Span } Meta { text: Span, raw: Span } }
3310: fn diff.hunk_header(d: [u8], start: u64, end: u64) -> Option<HunkHeader>
3313: fn diff.start_ink(mut out: std.bytes.Bytes, ink: Ink)
3318: fn diff.Rows.push(mut w: Rows, mut out: std.bytes.Bytes, d: [u8], starts: [u64], from: u64, to: u64, prefix: str, ink: Ink, p: Presentation, limit: u64) -> bool
3380: struct fuzzy.ByteSpan { start: u64, end: u64 }
3386: fn fuzzy.line_start_back(text: [u8], floor: u64, hit: u64, sep: u8) -> u64
3387: struct fuzzy.ScanHit { start: u64, len_cr: u64, score: i64 }
3395: fn fuzzy.Matcher.score_ascii_window(mut m: Matcher, needle: [u8], text: [u8], start: u64, end: u64, fold: CaseFold, goal: MatchGoal,) -> Option<i64> requires start <= end && end <= text.len && start + 64 <= text.len && end - start < 64
3404: struct fuzzy.QueryToken { start: u64, end: u64, has_escape: bool }
3521: enum git.index.Error { TooShort { at: u64 } BadMagic UnsupportedVersion { version: u32 } Truncated { at: u64 } BadEntry { at: u64 } BadPath { at: u64 } BadExtension { at: u64 } BadChecksum { at: u64 } UnsupportedExtension { code: u32 } NotARepo BadGitFile }
3562: fn git.index.resolve(start: str) -> git.Repo needs { std.sys.Fs } fails { Error, std.sys.IoError }
3563: fn git.index.open_with(start: str, options: Options) -> (git.Repo, Index) needs { std.sys.Fs } fails { Error, std.sys.IoError }
3565: fn git.index.tracked_under(start: str, options: Options) -> Vec<str> needs { std.sys.Fs } fails { Error, std.sys.IoError, std.Malformed }
3579: struct git.object.Tag { target: git.Oid, target_kind: git.ObjectKind, name: str, tagger: Option<Signature>, message: str }
3613: enum git.Error { NotARepo BadGitFile InvalidOid ObjectNotFound AmbiguousPrefix BadObject { at: u64 } BadPack { at: u64 } BadPackIndex { at: u64 } BadDelta { at: u64 } DeltaDepthExceeded DeltaCycle ObjectTooLarge { size: u64 } ChecksumMismatch DecompressFailed RefNotFound BadRef RefLoop BadRevSpec PathNotFound UnsupportedFormat Index { error: git.index.Error } }
3655: enum git.refs.RefTarget { Direct { oid: git.Oid } Symbolic { target: str } }
3656: struct git.refs.Ref { name: str, target: RefTarget, peeled: Option<git.Oid> = .None }
3659: fn git.refs.parse_loose_ref(fmt: git.ObjectFormat, raw: [u8]) -> RefTarget fails { git.Error }
3681: fn git.discover(start: str) -> Repo needs { std.sys.Fs } fails { Error, std.sys.IoError }
3683: fn git.open(start: str) -> Repo needs { std.sys.Fs } fails { Error, std.sys.IoError }
3896: fn gpu.Gpu.begin_render(move e: Encoder, target: Texture, load: LoadOp, store: StoreOp, clear: ClearColor) -> RenderPass fails { Error }
4033: fn graph.BfsTree.start(t: BfsTree) -> NodeId
4038: fn graph.BfsTree.path_to(t: BfsTree, target: NodeId) -> Option<Vec<NodeId>>
4040: fn graph.DistancesU64.start(d: DistancesU64) -> NodeId
4046: fn graph.ShortestPathsU64.start(sp: ShortestPathsU64) -> NodeId
4051: fn graph.ShortestPathsU64.path_to(sp: ShortestPathsU64, target: NodeId) -> Option<Vec<NodeId>>
4053: fn graph.DistancesF64.start(d: DistancesF64) -> NodeId
4058: fn graph.ShortestPathsF64.start(sp: ShortestPathsF64) -> NodeId
4063: fn graph.ShortestPathsF64.path_to(sp: ShortestPathsF64, target: NodeId) -> Option<Vec<NodeId>>
4065: fn graph.ShortestPathsI64.start(sp: ShortestPathsI64) -> NodeId
4070: fn graph.ShortestPathsI64.path_to(sp: ShortestPathsI64, target: NodeId) -> Option<Vec<NodeId>>
4132: fn graph.DiGraph.dijkstra_distances_u64<N>(g: DiGraph<N, u64>, start: NodeId) -> DistancesU64 fails { Error }
4133: fn graph.DiGraph.dijkstra_u64<N>(g: DiGraph<N, u64>, start: NodeId) -> ShortestPathsU64 fails { Error }
4134: fn graph.DiGraph.dijkstra_u64_to<N>(g: DiGraph<N, u64>, start: NodeId, goal: NodeId) -> Option<PathU64> fails { Error }
4135: fn graph.DiGraph.bidirectional_dijkstra_u64<N>(g: DiGraph<N, u64>, start: NodeId, goal: NodeId,) -> Option<PathU64> fails { Error }
4136: fn graph.DiGraph.bidirectional_dijkstra_cost_u64<N>(g: DiGraph<N, u64>, start: NodeId, goal: NodeId,) -> Option<u64> fails { Error }
4137: fn graph.DiGraph.astar_u64<N>(g: DiGraph<N, u64>, start: NodeId, goal: NodeId, heuristic: NodeId -> u64 from { heuristic },) -> Option<PathU64> fails { Error }
4138: fn graph.DiGraph.dijkstra_distances_f64<N>(g: DiGraph<N, f64>, start: NodeId) -> DistancesF64 fails { Error }
4139: fn graph.DiGraph.dijkstra_f64<N>(g: DiGraph<N, f64>, start: NodeId) -> ShortestPathsF64 fails { Error }
4140: fn graph.DiGraph.dijkstra_f64_to<N>(g: DiGraph<N, f64>, start: NodeId, goal: NodeId) -> Option<PathF64> fails { Error }
4141: fn graph.DiGraph.dijkstra_u64_by<N, E>(g: DiGraph<N, E>, start: NodeId, weight_of: (view E) -> u64 from { weight_of },) -> ShortestPathsU64 fails { Error }
4142: fn graph.DiGraph.bellman_ford_i64<N>(g: DiGraph<N, i64>, start: NodeId) -> ShortestPathsI64 fails { Error }
4143: fn graph.DiGraph.bellman_ford_f64<N>(g: DiGraph<N, f64>, start: NodeId) -> ShortestPathsF64 fails { Error }
4144: fn graph.UnGraph.dijkstra_distances_u64<N>(g: UnGraph<N, u64>, start: NodeId) -> DistancesU64 fails { Error }
4145: fn graph.UnGraph.dijkstra_u64<N>(g: UnGraph<N, u64>, start: NodeId) -> ShortestPathsU64 fails { Error }
4146: fn graph.UnGraph.dijkstra_u64_to<N>(g: UnGraph<N, u64>, start: NodeId, goal: NodeId) -> Option<PathU64> fails { Error }
4147: fn graph.UnGraph.bidirectional_dijkstra_u64<N>(g: UnGraph<N, u64>, start: NodeId, goal: NodeId,) -> Option<PathU64> fails { Error }
4148: fn graph.UnGraph.bidirectional_dijkstra_cost_u64<N>(g: UnGraph<N, u64>, start: NodeId, goal: NodeId,) -> Option<u64> fails { Error }
4149: fn graph.UnGraph.astar_u64<N>(g: UnGraph<N, u64>, start: NodeId, goal: NodeId, heuristic: NodeId -> u64 from { heuristic },) -> Option<PathU64> fails { Error }
4150: fn graph.UnGraph.dijkstra_distances_f64<N>(g: UnGraph<N, f64>, start: NodeId) -> DistancesF64 fails { Error }
4151: fn graph.UnGraph.dijkstra_f64<N>(g: UnGraph<N, f64>, start: NodeId) -> ShortestPathsF64 fails { Error }
4152: fn graph.UnGraph.dijkstra_f64_to<N>(g: UnGraph<N, f64>, start: NodeId, goal: NodeId) -> Option<PathF64> fails { Error }
4153: fn graph.UnGraph.dijkstra_u64_by<N, E>(g: UnGraph<N, E>, start: NodeId, weight_of: (view E) -> u64 from { weight_of },) -> ShortestPathsU64 fails { Error }
4154: fn graph.UnGraph.bellman_ford_i64<N>(g: UnGraph<N, i64>, start: NodeId) -> ShortestPathsI64 fails { Error }
4155: fn graph.UnGraph.bellman_ford_f64<N>(g: UnGraph<N, f64>, start: NodeId) -> ShortestPathsF64 fails { Error }
4156: fn graph.CsrDiGraph.dijkstra_distances_u64<N>(g: CsrDiGraph<N, u64>, start: NodeId) -> DistancesU64 fails { Error }
4157: fn graph.CsrDiGraph.dijkstra_u64<N>(g: CsrDiGraph<N, u64>, start: NodeId) -> ShortestPathsU64 fails { Error }
4158: fn graph.CsrDiGraph.dijkstra_u64_to<N>(g: CsrDiGraph<N, u64>, start: NodeId, goal: NodeId,) -> Option<PathU64> fails { Error }
4159: fn graph.CsrDiGraph.astar_u64<N>(g: CsrDiGraph<N, u64>, start: NodeId, goal: NodeId, heuristic: NodeId -> u64 from { heuristic },) -> Option<PathU64> fails { Error }
4160: fn graph.CsrDiGraph.dijkstra_distances_f64<N>(g: CsrDiGraph<N, f64>, start: NodeId) -> DistancesF64 fails { Error }
4161: fn graph.CsrDiGraph.dijkstra_f64<N>(g: CsrDiGraph<N, f64>, start: NodeId) -> ShortestPathsF64 fails { Error }
4162: fn graph.CsrDiGraph.dijkstra_f64_to<N>(g: CsrDiGraph<N, f64>, start: NodeId, goal: NodeId,) -> Option<PathF64> fails { Error }
4163: fn graph.CsrDiGraph.bellman_ford_i64<N>(g: CsrDiGraph<N, i64>, start: NodeId) -> ShortestPathsI64 fails { Error }
4164: fn graph.CsrDiGraph.bellman_ford_f64<N>(g: CsrDiGraph<N, f64>, start: NodeId) -> ShortestPathsF64 fails { Error }
4165: fn graph.CsrUnGraph.dijkstra_distances_u64<N>(g: CsrUnGraph<N, u64>, start: NodeId) -> DistancesU64 fails { Error }
4166: fn graph.CsrUnGraph.dijkstra_u64<N>(g: CsrUnGraph<N, u64>, start: NodeId) -> ShortestPathsU64 fails { Error }
4167: fn graph.CsrUnGraph.dijkstra_u64_to<N>(g: CsrUnGraph<N, u64>, start: NodeId, goal: NodeId,) -> Option<PathU64> fails { Error }
4168: fn graph.CsrUnGraph.bidirectional_dijkstra_u64<N>(g: CsrUnGraph<N, u64>, start: NodeId, goal: NodeId,) -> Option<PathU64> fails { Error }
4169: fn graph.CsrUnGraph.bidirectional_dijkstra_cost_u64<N>(g: CsrUnGraph<N, u64>, start: NodeId, goal: NodeId,) -> Option<u64> fails { Error }
4170: fn graph.CsrUnGraph.astar_u64<N>(g: CsrUnGraph<N, u64>, start: NodeId, goal: NodeId, heuristic: NodeId -> u64 from { heuristic },) -> Option<PathU64> fails { Error }
4171: fn graph.CsrUnGraph.dijkstra_distances_f64<N>(g: CsrUnGraph<N, f64>, start: NodeId) -> DistancesF64 fails { Error }
4172: fn graph.CsrUnGraph.dijkstra_f64<N>(g: CsrUnGraph<N, f64>, start: NodeId) -> ShortestPathsF64 fails { Error }
4173: fn graph.CsrUnGraph.dijkstra_f64_to<N>(g: CsrUnGraph<N, f64>, start: NodeId, goal: NodeId,) -> Option<PathF64> fails { Error }
4174: fn graph.CsrUnGraph.bellman_ford_i64<N>(g: CsrUnGraph<N, i64>, start: NodeId) -> ShortestPathsI64 fails { Error }
4175: fn graph.CsrUnGraph.bellman_ford_f64<N>(g: CsrUnGraph<N, f64>, start: NodeId) -> ShortestPathsF64 fails { Error }
4179: fn graph.DiGraph.tarjan_scc<N, E>(g: DiGraph<N, E>) -> Components
4183: fn graph.CsrDiGraph.tarjan_scc<N, E>(g: CsrDiGraph<N, E>) -> Components
4186: fn graph.DiGraph.bfs<N, E>(g: DiGraph<N, E>, start: NodeId) -> Vec<NodeId> fails { Error }
4187: fn graph.DiGraph.bfs_tree<N, E>(g: DiGraph<N, E>, start: NodeId) -> BfsTree fails { Error }
4188: fn graph.DiGraph.dfs_preorder<N, E>(g: DiGraph<N, E>, start: NodeId) -> Vec<NodeId> fails { Error }
4189: fn graph.DiGraph.dfs_postorder<N, E>(g: DiGraph<N, E>, start: NodeId) -> Vec<NodeId> fails { Error }
4193: fn graph.UnGraph.bfs<N, E>(g: UnGraph<N, E>, start: NodeId) -> Vec<NodeId> fails { Error }
4194: fn graph.UnGraph.bfs_tree<N, E>(g: UnGraph<N, E>, start: NodeId) -> BfsTree fails { Error }
4195: fn graph.UnGraph.dfs_preorder<N, E>(g: UnGraph<N, E>, start: NodeId) -> Vec<NodeId> fails { Error }
4196: fn graph.UnGraph.dfs_postorder<N, E>(g: UnGraph<N, E>, start: NodeId) -> Vec<NodeId> fails { Error }
4201: fn graph.CsrDiGraph.bfs<N, E>(g: CsrDiGraph<N, E>, start: NodeId) -> Vec<NodeId> fails { Error }
4202: fn graph.CsrDiGraph.bfs_tree<N, E>(g: CsrDiGraph<N, E>, start: NodeId) -> BfsTree fails { Error }
4203: fn graph.CsrDiGraph.dfs_preorder<N, E>(g: CsrDiGraph<N, E>, start: NodeId) -> Vec<NodeId> fails { Error }
4204: fn graph.CsrDiGraph.dfs_postorder<N, E>(g: CsrDiGraph<N, E>, start: NodeId) -> Vec<NodeId> fails { Error }
4208: fn graph.CsrUnGraph.bfs<N, E>(g: CsrUnGraph<N, E>, start: NodeId) -> Vec<NodeId> fails { Error }
4209: fn graph.CsrUnGraph.bfs_tree<N, E>(g: CsrUnGraph<N, E>, start: NodeId) -> BfsTree fails { Error }
4210: fn graph.CsrUnGraph.dfs_preorder<N, E>(g: CsrUnGraph<N, E>, start: NodeId) -> Vec<NodeId> fails { Error }
4211: fn graph.CsrUnGraph.dfs_postorder<N, E>(g: CsrUnGraph<N, E>, start: NodeId) -> Vec<NodeId> fails { Error }
4245: enum grpc.Compression { Identity, Gzip }
4246: enum grpc.AcceptedEncodings { IdentityOnly, IdentityOrGzip }
4250: fn grpc.peer_accepts_gzip(fields: Vec<http.H2Field>) -> bool
4333: struct grpc.RequestHead { path: str, content_type: http.h2.GrpcContentType, encoding: Compression, timeout_ns: Option<u64>, accepts_gzip: bool, metadata: Metadata }
4353: fn grpc.ServerCall.peer_accepts_gzip(c: ServerCall) -> bool
4354: fn grpc.ServerCall.enable_gzip_response(mut c: ServerCall) -> bool
4372: fn grpc.ServerHandler.start(mut h: Self, mut call: ServerCall) fails { Status }
4814: fn http.call(method: Method, target: str, headers: str = "", body: str = "") -> Response needs { App }
4874: enum http.HostTargetMatch { Found { host_index: u32, index: u64, param_count: u8, query: ParamSpan, has_query: bool, policy: PolicySummary }, OptionsStar { host_index: u32, allow: view str }, WrongMethod { host_index: u32, allow: view str }, NotFound, BadTarget, HostMismatch, InvalidHost }
4875: impl std.Eq for http.HostTargetMatch
4876: impl std.Show for http.HostTargetMatch
4890: fn http.HostRouter.match_target_bytes(h: HostRouter, sni: Option<[u8]>, host: [u8], method: Method, target: [u8], mut spans: [ParamSpan; 16],) -> HostTargetMatch from { h }
4947: enum http.TargetMatch { Found { index: u64, param_count: u8, query: ParamSpan, has_query: bool, policy: PolicySummary }, OptionsStar { allow: view str }, WrongMethod { allow: view str }, NotFound, BadTarget }
4948: impl std.Eq for http.TargetMatch
4949: impl std.Show for http.TargetMatch
4975: fn http.Router.match_target_bytes(r: Router, method: Method, target: [u8], mut spans: [ParamSpan; 16],) -> TargetMatch from { r }
5073: enum http.TestReqError { EmptyTarget, BadTargetByte { at: u64, byte: u8 }, BadHeader(InvalidHeader), EmptyHost, BadHost, EmptySni, BadSni }
5077: fn http.TestReq.new(method: Method, target: str) -> TestReq
5078: fn http.TestReq.get(target: str) -> TestReq
5079: fn http.TestReq.post(target: str) -> TestReq
5080: fn http.TestReq.put(target: str) -> TestReq
5081: fn http.TestReq.patch(target: str) -> TestReq
5082: fn http.TestReq.delete(target: str) -> TestReq
5083: fn http.TestReq.head(target: str) -> TestReq
5084: fn http.TestReq.options(target: str) -> TestReq
5095: fn http.TestReq.req_target(r: TestReq) -> view str from { r }
5143: struct http.Url { scheme: Scheme, host: str, port: u16, target: str }
5158: struct http.ReplyHead { status: u16, minor: u8 = 1, headers: str, framing: http.BodyFraming, body_start: u64 }
5159: struct http.ReplyHeadSpan { status: u16, minor: u8 = 1, head_start: u64, head_end: u64, framing: http.BodyFraming, body_start: u64 }
5182: struct http.ContentEncodings { gzip: bool = true, zstd: bool = true, deflate: bool = true }
5184: fn http.ContentEncodings.gzip_only() -> ContentEncodings
5185: struct http.DecompressConfig { max_bytes: u64 = CLIENT_DEFAULT_MAX_RESPONSE_BYTES, max_zstd_window: u64 = DECOMPRESS_DEFAULT_MAX_ZSTD_WINDOW, encodings: ContentEncodings = ContentEncodings.all(), max_wire_bytes: Option<u64> = Option.None }
5186: fn http.decode_content(encoding: str, data: [u8], max_bytes: u64, max_zstd_window: u64 = DECOMPRESS_DEFAULT_MAX_ZSTD_WINDOW,) -> Vec<u8> fails { ResponseError }
5187: layer http.Client.Decompress(max_bytes: u64): Client needs { Client }
5188: layer http.Client.DecompressWith(config: DecompressConfig): Client needs { Client }
5191: enum http.RequestError { InvalidUrl { detail: str }, InvalidHeader { err: InvalidHeader }, Insecure, PrivateAddress { host: str, addr: str }, Downgrade { target: str }, BadRedirect { detail: str }, TooManyRedirects { max: u8 }, Connect { detail: str }, Dns { host: str, detail: str }, Tls { kind: TlsErrorKind, detail: str }, Timeout { phase: TimeoutPhase }, Cancelled, Transport { detail: str }, BodyRead { detail: str } }
5328: enum http.StubMatch { Exact { path: str }, Prefix { prefix: str }, Target { target: str }, Url { url: str }, Any }
5381: fn http.WsClient.connect_into(host: str, target: str, nonce: [u8; 16], extra_headers: [(str, str)], protocol: Option<str>, config: WsClientConfig, mut scratch: std.bytes.Bytes,) -> WsClient fails { WsError }
5382: fn http.WsClient.connect(host: str, target: str, nonce: [u8; 16], extra_headers: [(str, str)], protocol: Option<str>, config: WsClientConfig,) -> WsClient fails { WsError }
5570: enum http.UpstreamTarget { Tcp { host: str, port: u16 }, Unix { path: str } }
5571: fn http.parse_upstream_target(spec: str) -> http.UpstreamTarget fails { http.FetchError }
5750: enum http.h2.GrpcEncoding { Identity, Gzip, Unsupported }
5753: fn http.h2.grpc_accepts_gzip(value: [u8]) -> bool
5778: enum http.H2GrpcEvent { None, GrpcHeaders { head: H2GrpcHead }, DataSlice { stream: u32, start: u64, stop: u64, end_stream: bool }, DataBytes { stream: u32, bytes: Vec<u8>, end_stream: bool }, Trailers { stream: u32, fields: Vec<H2Field> }, Reset { stream: u32, code: u32 } }
5779: struct http.H2GrpcUnary { ok: bool = false, stream: u32 = 0, path_gen: u64 = 0, path_slot: u32 = 0, has_timeout: bool = false, timeout_ns: u64 = 0, start: u64 = 0, stop: u64 = 0, frame_pos: u64 = 0 }
5817: struct http.H2GrpcHead { path: str = "", custom_fields: Vec<H2Field> = [], path_gen: u64 = 0, timeout_ns: u64 = 0, stream: u32 = 0, path_slot: u32 = 0, content_type_kind: u8 = 0, grpc_encoding_kind: u8 = 0, status_err_kind: u8 = 0, end_stream: bool = false, path_valid: bool = false, method_ok: bool = false, scheme_ok: bool = false, authority_ok: bool = false, accepts_gzip: bool = false, has_timeout: bool = false, has_custom_meta: bool = false, user_agent_only: bool = false }
5943: fn http.h3.Client.send_request_bytes(mut c: Client, target: RequestTarget, headers: Vec<Header>, body: [u8],) -> quic.StreamId needs { quic.Native, std.sys.Net, std.sys.Clock } fails { Error }
6053: const http.h3.ERR_QPACK_DECOMPRESSION_FAILED: u64 = 0x0200u64
6073: enum http.h3.Error { InvalidConfig { detail: str }, InvalidArgument { detail: str }, InvalidState { detail: str }, BufferTooSmall { needed: u64 }, FrameError { code: u64, detail: str }, SettingsError { detail: str }, ProtocolError { code: u64, detail: str }, MessageError { detail: str }, QpackDecompression { detail: str }, QpackEncoderStream { detail: str }, QpackDecoderStream { detail: str }, FieldSectionTooLarge { size: u64, limit: u64 }, BlockedStreamsExceeded { limit: u64 }, StreamReset { stream_id: u64, code: u64 }, GoAway { id: u64 }, Closed { is_application: bool, code: u64, reason: str }, Timeout, Transport { detail: str } }
6084: struct http.h3.RequestTarget { method: str = "GET", scheme: str = "https", authority: str, path: str = "/" }
6131: struct http.RequestHead { method: http.Method, target: std.bytes.Span, path_len: u32, minor: u8, headers: std.bytes.Span, header_count: u32, content_length: u64, chunked: bool, keep_alive: bool, expect_continue: bool = false, header_mask: u8 = 0xff, authority: std.bytes.Span = std.bytes.Span { off: 0, len: 0 }, upgrade: bool = false }
6155: fn http.target(rx: [u8], head: http.RequestHead) -> str
6191: fn http.internal.in_range(id: u32, start: u32, end: u32) -> bool
6364: struct http.RequestMeta { request_id: u64 = 0u64, start_ns: u64 = 0u64, conn_id: ConnId = NO_CONN_ID, route_id: u32 = NO_ROUTE, match_status: u16 = 0u16, body_plan: BodyPlan = BodyPlan.Buffer {}, trace: Option<std.log.SpanContext> = .None, cancelled: bool = false }
6365: fn http.RequestMeta.from_request(req: Request, conn_id: ConnId, request_id: u64, start_ns: u64, body_plan: BodyPlan,) -> RequestMeta
6394: fn http.TestServer.get(server: TestServer, target: str) -> TestRes needs { Exchange }
6395: fn http.TestServer.post_json<T: std.Json>(server: TestServer, target: str, value: T) -> TestRes needs { Exchange }
6470: enum http.Accepted { Conn { fd: i32 }, Empty, Retry, Starved, Failed { code: i32 } }
6499: enum http.StreamAction { Respond, StartSse { config: SseConfig }, UpgradeDetach }
6586: struct http.ByteRange { start: u64, end: u64 }
6647: fn http.uring.cancel_once(mut ring: std.sys.Uring, target_ud: u64, ud: u64) -> bool
6648: fn http.uring.push_cancel(mut ring: std.sys.Uring, mut pending_cancel: Vec<u64>, target_ud: u64)
6715: fn http.Tls.connect_start(fd_raw_or_token: u64, config: TlsConnectConfig) -> TlsStream from {} fails { ClientError }
6860: struct image.jpeg.Metadata { w: u32, h: u32, max_h: u32, max_v: u32, restart_interval: u32, adobe_transform: u8, has_adobe: bool, has_jfif: bool, rgb_component_ids: bool, scanned: u32, progressive: bool }
6866: struct image.jpeg.Segment { start: u64, end: u64 }
6873: fn image.lod_for(w: u32, h: u32, target_w: u32, target_h: u32) -> Lod
6887: fn image.LodCache.load(mut c: LodCache, bytes: [u8], target_w: u32, target_h: u32, caps: Caps) -> LodKey fails { Error }
6892: struct image.Window { start: u32, offset: u32, count: u32 }
6973: fn image.png.is_all_byte(raw: [u8], target: u8) -> bool
7321: fn jni.get_byte_array_region(env: JniEnv, arr: JByteArray, start: i32, mut out: [u8]) needs { std.Unsafe, JniCall } fails { JniError }
7322: fn jni.set_byte_array_region(env: JniEnv, arr: JByteArray, start: i32, data: [u8]) needs { std.Unsafe, JniCall } fails { JniError }
7608: fn kmeans.fit_replay(values: [f64], dims: u64, centroids: [f64], order: [u32], starts: [u64], opts: Options) -> Model needs { std.tasks.Tasks } fails { Error }
7609: fn kmeans.fit_replay_f32(values: [f32], dims: u64, centroids: [f32], order: [u32], starts: [u64], opts: Options) -> Model needs { std.tasks.Tasks } fails { Error }
7625: const kv.DEFAULT_TARGET_FILE_BYTES: u64 = 16_777_216u64
7629: struct kv.Config { memtable_bytes: u64 = DEFAULT_MEMTABLE_BYTES, blob_threshold: u64 = DEFAULT_BLOB_THRESHOLD, blob_file_max_bytes: u64 = DEFAULT_BLOB_FILE_MAX, l0_trigger: u32 = DEFAULT_L0_TRIGGER, l1_max_bytes: u64 = DEFAULT_L1_MAX_BYTES, level_ratio: u64 = DEFAULT_LEVEL_RATIO, target_file_bytes: u64 = DEFAULT_TARGET_FILE_BYTES, block_size: u64 = DEFAULT_BLOCK_SIZE, cold_block_size: u64 = DEFAULT_COLD_BLOCK_SIZE, bits_per_key: u32 = DEFAULT_BITS_PER_KEY, checksum: ChecksumKind = ChecksumKind.Xxh64, durability: Durability = Durability.Stable, verify_on_open: VerifyMode = VerifyMode.Fast, block_cache_slots: u64 = DEFAULT_CACHE_SLOTS, auto_compact: bool = true }
7663: fn kv.KvDb.compact_to_level(mut db: KvDb, target_level: u8) needs { std.sys.Fs } fails { Error }
7708: fn kv.MemIter.seek(mut it: MemIter, m: MemTable, target: [u8]) fails { Error }
7754: fn kv.TableIter.seek(mut it: TableIter, r: SstReader, target: [u8]) needs { std.sys.Fs } fails { Error }
7958: fn log.Filter.Spec.matches(spec: Filter.Spec, level: std.log.Level, target: str) -> bool
7974: struct log.OwnedRecord { kind: Record.Kind, level: std.log.Level, target: str, ts_ns: i64, ctx: Option<std.log.SpanContext>, parent_id: Option<std.log.SpanId>, msg: str, fields: Vec<OwnedField>, duration_ns: u64, status: std.log.SpanStatus }
7989: struct log.SpanTracker.Meta { ctx: std.log.SpanContext, parent_id: Option<std.log.SpanId>, parent_is_remote: bool = false, start_ns: u64 }
7992: struct log.SpanTracker.Active { ctx: std.log.SpanContext, parent_id: Option<std.log.SpanId>, parent_is_remote: bool = false, start_wall_ns: i64, start_ns: u64, level: std.log.Level, target: str, name: str, fields: Vec<OwnedField>, .. }
8002: fn log.SpanTracker.begin_emitted(mut t: SpanTracker, meta: SpanTracker.Meta, level: std.log.Level, target: str, name: str, downstream_opened: bool, start_wall_ns: i64 = 0, move fields: Vec<OwnedField> = [],) -> bool
8061: fn lz4.decompress_block_slice_at(src: [u8], mut dst: [u8], base: u64) -> u64 fails { Error }
8063: fn lz4.decompress_frame_with_scratch_into(src: [u8], max_out: u64, mut scratch: DecompressScratch, mut out: Vec<u8>,) -> u64 fails { Error }
8064: fn lz4.decompress_frame_slice(src: [u8], mut dst: [u8]) -> u64 fails { Error }
8072: struct lz4.DecompressScratch { .. }
8073: fn lz4.DecompressScratch.new() -> DecompressScratch
8082: fn lz4.decompress_block_slice(src: [u8], mut dst: [u8]) -> u64 fails { Error }
8083: fn lz4.decompress_block_into(src: [u8], max_out: u64, mut out: Vec<u8>) -> u64 fails { Error }
8084: fn lz4.decompress_block(src: [u8], max_out: u64) -> Vec<u8> fails { Error }
8088: fn lz4.decompress_frame_into(src: [u8], max_out: u64, mut out: Vec<u8>) -> u64 fails { Error }
8089: fn lz4.decompress_frame(src: [u8], max_out: u64) -> Vec<u8> fails { Error }
8096: enum materials.GrainTag { None Standard Knit Tarnish Enamel Agate Bark WeavePlain WeaveTwill WeaveSatin WeaveKilim }
8411: struct math.tex.GlyphPartRecord { glyph: u16, start_connector_len: f32, end_connector_len: f32, full_advance: f32, is_extender: bool }
8413: struct math.tex.CmapRange { start_cp: u32, end_cp: u32, start_gid: u16 }
8444: fn math.tex.span_eq_str(data: [u8], start: u64, len: u64, lit: str) -> bool
8494: struct math.tex.NodeRange { start: u32, len: u32 }
8495: struct math.tex.MathDoc.TableLayout { align: Node.Alignment = .Center, columns: NodeRange = NodeRange { start: 0, len: 0 }, row_gaps: NodeRange = NodeRange { start: 0, len: 0 }, row_rules: NodeRange = NodeRange { start: 0, len: 0 } }
8496: struct math.tex.TextSpan { start: u32, len: u32 }
8775: struct md.Span { start: u64, end: u64 }
8780: enum md.ListKind { Bullet Ordered { start: u64 } }
8782: struct md.TableLayout { start: u64, end: u64, body: u64 }
8928: enum mermaid.SeqEvent { Message { from: u32 to: u32 dotted: bool head_from: SeqArrow head_to: SeqArrow label: str activate_to: bool deactivate_from: bool } Note { pos: SeqNotePos from: u32 to: u32 text: str } Activate { who: u32 } Deactivate { who: u32 } BlockStart { kind: SeqBlockKind, label: str, fill: Option<color.Rgba> } BlockDivider { label: str } BlockEnd }
9023: enum mermaid.Scene.MarkerKind { FilledArrow OpenArrow HollowTriangle FilledDiamond HollowDiamond Circle Cross StartDot EndBullseye }
9132: fn metrics.linear_buckets(start: f64, width: f64, count: u64) -> Vec<f64> fails { Error }
9133: fn metrics.exponential_buckets(start: f64, factor: f64, count: u64) -> Vec<f64> fails { Error }
9212: fn motion.curve_window(t_ns: u64, start_ns: u64, dur_ns: u64, e: Ease) -> f32
9213: fn motion.snap_window(t_ns: u64, start_ns: u64, dur_ns: u64) -> f32
9214: fn motion.whip_window(t_ns: u64, start_ns: u64, dur_ns: u64) -> f32
9219: fn motion.Knot.start(site: Knot) -> Mark
9242: fn motion.retarget(mut m: Value, to: f32)
9264: fn motion.Odometer.target(o: Odometer) -> u64
9273: struct motion.Segment { target: f32, x0: f32, v0: f32, form: Form }
9274: fn motion.segment(s: Spring, x0: f32, v0: f32, target: f32) -> Segment
9276: fn motion.sample(s: Spring, x0: f32, v0: f32, target: f32, t: f32) -> Pose
9277: fn motion.retarget_at(s: Spring, seg: Segment, t: f32, target: f32) -> Segment
9703: enum otel.AttrValue { Bool(bool), Int(i64), Float(f64), Str(str), BoolArray(Vec<bool>), IntArray(Vec<i64>), FloatArray(Vec<f64>), StrArray(Vec<str>), Bytes(Vec<u8>) }
9731: enum otel.Compression { Identity, Gzip }
9833: struct otel.NumberDataPoint { start_time_unix_nano: u64 = 0u64, time_unix_nano: u64 = 0u64, value: Option<NumberValue> = .None, attributes: Vec<Attribute> = [], flags: u32 = 0u32 }
9838: struct otel.HistogramDataPoint { start_time_unix_nano: u64 = 0u64, time_unix_nano: u64 = 0u64, count: u64 = 0u64, sum: Option<f64> = .None, bucket_counts: Vec<u64> = [], explicit_bounds: Vec<f64> = [], attributes: Vec<Attribute> = [], flags: u32 = 0u32, min: Option<f64> = .None, max: Option<f64> = .None }
9897: struct otel.SpanData { context: TraceContext, parent_span_id: Option<std.log.SpanId> = .None, parent_is_remote: bool = false, name: str = "", kind: SpanKind = .Internal, start_time_unix_nano: u64 = 0u64, end_time_unix_nano: u64 = 0u64, attributes: Vec<Attribute> = [], dropped_attributes_count: u32 = 0u32, events: Vec<Event> = [], dropped_events_count: u32 = 0u32, links: Vec<Link> = [], dropped_links_count: u32 = 0u32, status: SpanStatus = .Unset, scope: Scope = Scope {} }
9900: struct otel.Span { context: TraceContext, parent_span_id: Option<std.log.SpanId> = .None, parent_is_remote: bool = false, name: str = "", kind: SpanKind = .Internal, start_time_unix_nano: u64 = 0u64, attributes: Vec<Attribute> = [], dropped_attributes_count: u32 = 0u32, events: Vec<Event> = [], dropped_events_count: u32 = 0u32, links: Vec<Link> = [], dropped_links_count: u32 = 0u32, status: SpanStatus = .Unset, scope: Scope = Scope {}, limits: SpanLimits = SpanLimits.default(), is_recording: bool = false }
9919: fn otel.Tracer.start_span(mut t: Tracer, name: str, kind: SpanKind, parent: Option<TraceContext>, start_time_unix_nano: u64,) -> Span
9920: fn otel.Tracer.start_root(mut t: Tracer, name: str, start_time_unix_nano: u64) -> Span
9921: fn otel.Tracer.start_now(mut t: Tracer, name: str, kind: SpanKind, parent: Option<TraceContext> = .None,) -> Span needs { std.sys.Clock }
9987: enum parquet.CompressionCodec { Uncompressed, Snappy, Gzip, Lzo, Brotli, Lz4, Zstd, Lz4Raw }
10023: enum parquet.Error { InvalidMagic, Truncated, InvalidFooterLength, InvalidThrift, DepthLimit, Overflow, UnsupportedCodec { code: i32 }, UnsupportedEncoding { code: i32 }, UnsupportedType { code: i32 }, UnsupportedSchema { msg: str }, InvalidSnappy, InvalidZstd, InvalidGzip, InvalidBitWidth { width: u64 }, InvalidRle, InvalidDictionary, InvalidPage, InvalidDelta, ColumnNotFound { name: str }, InvalidQuery { msg: str }, SizeLimit }
10030: fn parquet.ThriftCursor.new(start: u64, end: u64) -> ThriftCursor
10032: fn pdf.Lexer.new(start: u64, end: u64) -> Lexer
10047: enum pdf.Error { InvalidHeader, MissingStartXref, InvalidXref { at: u64 }, InvalidTrailer, InvalidObject { obj_num: u64, at: u64 }, InvalidStream { obj_num: u64 }, UnexpectedEof { at: u64 }, DepthLimitExceeded, CycleDetected { obj_num: u64 }, ObjectNotFound { obj_num: u64 }, BadDecompress { msg: str }, Unsupported { what: str }, InvalidPageTree { msg: str }, InvalidPageRange { msg: str }, LimitExceeded { what: str }, Syntax { at: u64, msg: str } }
10050: struct pdf.ByteSpan { src: SpanSrc, start: u64, len: u64 }
10053: enum pdf.Obj { Null, Bool(bool), Int(i64), Real(ByteSpan), Str(ByteSpan), Name(ByteSpan), Array { start: u32, len: u32 }, Dict { start: u32, len: u32 }, Ref { num: u32, gen: u16 }, Stream { dict: ObjId, data_src: SpanSrc, data_start: u64, data_len: u64 } }
10266: struct pg.IntArray { items: Vec<i64> }
10267: fn pg.IntArray.new(move items: Vec<i64>) -> IntArray
10268: fn pg.IntArray.parse(s: str) -> IntArray fails { Error }
10269: fn pg.IntArray.to_text(a: IntArray) -> str
10270: fn pg.IntArray.to_param(a: IntArray) -> Param
10271: struct pg.TextArray { items: Vec<str> }
10272: fn pg.TextArray.new(move items: Vec<str>) -> TextArray
10273: fn pg.TextArray.parse(s: str) -> TextArray fails { Error }
10274: fn pg.TextArray.to_text(a: TextArray) -> str
10275: fn pg.TextArray.to_param(a: TextArray) -> Param
10288: enum pg.BackendMsg { AuthOk, AuthCleartext, AuthMd5 { salt: [u8; 4] }, AuthSasl { mechanisms: Vec<str> }, AuthSaslContinue { data: Vec<u8> }, AuthSaslFinal { data: Vec<u8> }, AuthUnknown(u32), ParameterStatus { name: str, value: str }, BackendKeyData { pid: u32, secret_key: u32 }, ReadyForQuery { status: TxStatus }, RowDescription { fields: Vec<FieldDesc> }, DataRow { values: Vec<Option<Vec<u8>>> }, CommandComplete { tag: str }, EmptyQueryResponse, ParseComplete, BindComplete, NoData, CloseComplete, PortalSuspended, ErrorResponse(ServerError), NoticeResponse(ServerError), NotificationResponse { pid: u32, channel: str, payload: str }, CopyInResponse { format: u8, col_formats: Vec<u16> }, CopyOutResponse { format: u8, col_formats: Vec<u16> }, CopyData { data: Vec<u8> }, CopyDone, Unknown { tag: u8 } }
10290: struct pg.StartupParams { user: str, database: str = "", application_name: str = "", options: str = "" }
10291: fn pg.encode_startup(params: StartupParams, mut out: Vec<u8>) fails { Error }
10395: struct proto.gen.LockRange { start: i64, end: i64 }
10424: struct proto.gen.ReservedRange { start: i64, end: i64, span: Span }
10463: fn proto.Field.start(f: Field) -> u64
10531: enum proto.WireType { Varint Fixed64 LengthDelimited StartGroup EndGroup Fixed32 }
11089: fn redis.Client.lrange(mut c: Client, key: str, start: i64, stop: i64) -> Vec<str> needs { std.sys.Net, std.sys.Poll, std.sys.Clock } fails { Error }
11098: fn redis.Client.zrange_with_scores(mut c: Client, key: str, start: i64, stop: i64) -> Vec<ScoredMember> needs { std.sys.Net, std.sys.Poll, std.sys.Clock } fails { Error }
11254: fn regex.fast_lit_find_from(src: [u8], from: u64, starts: u64, needle: [u8], lp: FastLitPair) -> u64
11256: fn regex.fast_lit_spare_max(n: u64, starts: u64, hit: u64, m: u64, repl_len: u64) -> Option<u64>
11257: fn regex.fast_lit_replace_inplace(mut dst: [u8], starts: u64, hit: u64, needle: [u8], repl: [u8], lp: FastLitPair,) -> (u64, u64)
11261: fn regex.fast_icase_find_from(src: [u8], from: u64, starts: u64, needle: [u8], ip: FastIcasePair) -> u64
11307: struct regex.PatternInfo { has_upper_literal: bool, allows_ascii_fast: bool, can_match_newline: bool, lead_literals: Vec<str>, required_literals: Vec<RequiredLiteral>, anchored_start: bool, literal_newline_at: Option<u64>, literal_cr_at: Option<u64>, literal_nul_at: Option<u64>, literal_alts: Vec<str>, required_non_ascii_atom: bool, has_lookaround: bool, mixed_anchor: bool, has_lazy: bool, has_choice: bool, has_multiline: bool, captures: u64 }
11339: fn regex.PcreMatcher.has_reset_start(m: PcreMatcher) -> bool
11362: fn regex.PcreMatcher.buf_candidate_is_start(m: PcreMatcher) -> bool
11504: fn schedule.Schedule.start(s: Schedule) -> Driver
11505: fn schedule.Schedule.start_at(s: Schedule, now_ns: u64) -> Driver
11510: fn schedule.dry_run(s: Schedule, start_ns: u64, max_steps: u64, seed: u64) -> Vec<Step>
11636: const semver.VersionReq.STAR: VersionReq = VersionReq { storage: .Any, has_pre: false }
11845: fn sketch.Bloom.with_fpr(expected_items: u64, target_fpr: f64, seed: u64) -> Bloom fails { Error }
11893: fn sketch.Cuckoo.with_fpr(capacity: u64, target_fpr: f64, seed: u64) -> Cuckoo fails { Error }
11977: fn snappy.decompress_frame_with_scratch_into(src: [u8], max_out: u64, mut scratch: DecompressScratch, mut out: Vec<u8>,) -> u64 fails { Error }
11978: fn snappy.decompress_frame_slice(src: [u8], mut dst: [u8]) -> u64 fails { Error }
11996: struct snappy.DecompressScratch { .. }
11997: fn snappy.DecompressScratch.new() -> DecompressScratch
12006: fn snappy.decompress_slice(src: [u8], mut dst: [u8]) -> u64 fails { Error }
12007: fn snappy.decompress_with_scratch_into(src: [u8], max_out: u64, mut scratch: DecompressScratch, mut out: Vec<u8>,) -> u64 fails { Error }
12008: fn snappy.decompress_into(src: [u8], max_out: u64, mut out: Vec<u8>) -> u64 fails { Error }
12009: fn snappy.decompress(src: [u8], max_out: u64) -> Vec<u8> fails { Error }
12012: fn snappy.decompress_frame_into(src: [u8], max_out: u64, mut out: Vec<u8>) -> u64 fails { Error }
12013: fn snappy.decompress_frame(src: [u8], max_out: u64) -> Vec<u8> fails { Error }
12119: fn sql.internal.can_start_dollar_token(src: str, pos: u64) -> bool
12329: enum sql.sqlite.CheckpointMode { Passive, Full, Restart, Truncate }
12393: fn sql.Update.returning_star(mut u: Update)
12458: struct svg.Span { start: u64, end: u64 }
12463: enum svg.XmlEvent { Open { name: Span, self_close: bool, attr_start: u64, attr_len: u64 }, Close { name: Span } }
12506: struct svg.Context { events: Vec<XmlEvent>, event_attrs: Vec<XmlAttr>, styles: Vec<XmlAttr>, state_stack: Vec<RenderState>, path: PathBuf, stroke_path: PathBuf, stroke_sc: StrokeScratch, raster_sc: RasterScratch, shader: GradShader, gradients: Vec<LinearGradient>, layers: Vec<Canvas>, layer_ops: Vec<f64>, entity_buf: std.bytes.Bytes, ancestor_starts: Vec<u64>, visit_count: u64, stats: RenderStats, .. }
12528: struct syntax.Span { start: u64, end: u64, tone: Tone }
12534: fn syntax.start(language: str) -> Lexer
12536: fn syntax.next(mut lexer: Lexer, line: str, start_at: u64) -> Run
12538: const tar.BLOCK_SIZE: u64 = 512
12539: const tar.MAX_OCTAL_SIZE: u64 = 8_589_934_591
12540: const tar.MAX_OCTAL_UID: u64 = 2_097_151
12541: enum tar.Format { Pax, Ustar, Gnu }
12542: enum tar.Kind { Regular Directory Symlink Hardlink }
12543: enum tar.Field { Mode Uid Gid Size Mtime Checksum }
12544: enum tar.Blob { Pax Global LongName LongLink Path Link Entry Keys Owner }
12545: enum tar.Error { Truncated { at: u64 } Checksum { at: u64 } BadNumber { at: u64, field: Field } NumberOverflow { at: u64, field: Field } BadMagic { at: u64 } UnsupportedType { at: u64, flag: u8 } EntryOverrun { declared: u64, written: u64 } EntryUnderrun { declared: u64, written: u64 } TooLarge { at: u64, what: Blob, len: u64, cap: u64 } PaxMalformed { at: u64 } PathRejected { at: u64, fault: PathFault } LinkRejected { at: u64, fault: PathFault } WrongState { at: u64 } }
12546: struct tar.Header { path: str, link: str = "", kind: Kind = Kind.Regular, size: u64 = 0, mode: u32 = 420, uid: u64 = 0, gid: u64 = 0, mtime: i64 = 0, mtime_nsec: u32 = 0, uname: str = "", gname: str = "" }
12547: fn tar.Header.file(path: str, size: u64) -> Header
12548: fn tar.Header.dir(path: str) -> Header
12549: fn tar.Header.symlink(path: str, target: str) -> Header
12550: fn tar.Header.hardlink(path: str, target: str) -> Header
12551: struct tar.Globals { path: Option<str> = .None, linkpath: Option<str> = .None, size: Option<u64> = .None, uid: Option<u64> = Option.None, gid: Option<u64> = Option.None, uname: Option<str> = Option.None, gname: Option<str> = Option.None, mtime: Option<i64> = Option.None, mtime_nsec: u32 = 0 }
12552: fn tar.Globals.empty() -> Globals
12553: enum tar.Members { Stream, Extract, DirectoryIndex }
12554: struct tar.Options { members: Members = Members.Stream, max_entry_bytes: u64 = 9_223_372_036_854_775_807, max_tracked_paths: u64 = 1_048_576, max_pax_bytes: u64 = 65_536, max_global_bytes: u64 = 1_048_576, max_pax_records: u64 = 128, max_longlink_bytes: u64 = 65_536, max_path_bytes: u64 = 4_096, max_link_bytes: u64 = 4_096, max_metadata_bytes: u64 = 4_096, max_tracked_path_bytes: u64 = 67_108_864, validate_paths: bool = true, allow_backslash: bool = false, fold_ascii_case: bool = true, allow_v7: bool = true, allow_signed_checksum: bool = true, skip_root_entry: bool = true }
12555: fn tar.Options.standard() -> Options
12556: fn tar.Options.extract() -> Options
12557: fn tar.Options.raw() -> Options
12558: enum tar.PathFault { Empty TooLong NulByte Backslash Absolute DrivePrefix ParentEscape Duplicate Conflict NotPriorFile Root }
12559: enum tar.Step { Entry { header: Header } Data { at: u64, len: u64 } EntryEnd End NeedMore }
12560: struct tar.Reader { .. }
12561: fn tar.Reader.new() -> Reader
12562: fn tar.Reader.with_options(opts: Options) -> Reader
12563: fn tar.Reader.fill(mut r: Reader, append: (mut std.bytes.Bytes) -> u64 from { append } fails E) -> u64 fails E
12564: fn tar.Reader.push(mut r: Reader, chunk: [u8])
12565: fn tar.Reader.finish(mut r: Reader)
12566: fn tar.Reader.buffer(r: Reader) -> [u8]
12567: fn tar.Reader.offset(r: Reader) -> u64
12568: fn tar.Reader.next(mut r: Reader) -> Step fails { Error }
12569: fn tar.Reader.skip_data(mut r: Reader) -> u64
12570: fn tar.Reader.expect_end(mut r: Reader) fails { Error }
12571: struct tar.Writer { .. }
12572: fn tar.Writer.new() -> Writer
12573: fn tar.Writer.with_options(opts: Options) -> Writer
12574: fn tar.Writer.for_format(format: Format, opts: Options) -> Writer
12575: fn tar.Writer.with_globals(move globals: Globals, opts: Options) -> Writer
12576: fn tar.Writer.format(w: Writer) -> Format
12577: fn tar.Writer.bytes_written(w: Writer) -> u64
12578: fn tar.Writer.begin_entry(mut w: Writer, h: Header, mut out: Vec<u8>) fails { Error }
12579: fn tar.Writer.pass_data(mut w: Writer, chunk: [u8]) -> [u8] fails { Error }
12580: fn tar.Writer.write_data(mut w: Writer, chunk: [u8], mut out: Vec<u8>) fails { Error }
12581: fn tar.Writer.end_entry(mut w: Writer, mut out: Vec<u8>) fails { Error }
12582: fn tar.Writer.write_entry(mut w: Writer, h: Header, data: [u8], mut out: Vec<u8>) fails { Error }
12583: fn tar.Writer.finish(move w: Writer, mut out: Vec<u8>) fails { Error }
12674: struct terminal.Caps { color: std.sys.ColorDepth, glyphs: Glyphs, glyph_override: bool, osc8: bool = false, osc52: bool = false, rep: bool = false, bce: bool = true, grapheme_clusters: bool = false, mux: Mux = Mux.None, kind: Kind = Kind.Unknown, ver_major: u16 = 0u16, ver_minor: u16 = 0u16, ver_patch: u16 = 0, from_xtversion: bool = false, remote: bool = false, in_screen: bool = false, env_tmux_inner: bool = false, env_wcwidth_hint: bool = false, env_grapheme_hint: bool = false, kitty_keyboard: bool = true, explicit_cursor_pos: bool = false, mode_2027: u8 = MODE_2027_UNKNOWN, force_width: Option<ui.tokens.WidthMethod> = Option<ui.tokens.WidthMethod>.None, width_method: ui.tokens.WidthMethod = ui.tokens.WidthMethod.Unicode, notify: NotifyProto = NotifyProto.None, force_truecolor: bool = false, force_hyperlink: Option<bool> = Option<bool>.None, explicit_width: bool = false, scaled_text: bool = false, sgr_pixels: bool = false, kitty_graphics: bool = false, sixel: bool = false, sync: bool = false, bracketed_paste: bool = false, focus_tracking: bool = false, color_scheme_updates: bool = false, program_status: bool = false, osc52_support: Support = .Unknown, image_protocol: ImageProtocol = .Auto, graphics_disabled: bool = false, kitty_graphics_queried: bool = false, sixel_queried: bool = false, reply_settled: bool = false, term_name: str = "", term_version: str = "", sync_mode: SyncOutputMode = .Auto, notify_override: Option<NotifyProto> = .None, force_explicit_width: Option<bool> = .None, explicit_width_probed: bool = false, bracketed_paste_queried: bool = false, notify_queried: bool = false, kitty_keyboard_queried: bool = false, cpr_startup_seen: bool = false, explicit_width_probe_first_col: u16 = 0, xt_hyperlink: bool = false, xt_sixel: bool = false, probed_explicit_width: bool = false, probed_scaled_text: bool = false, probed_notify: NotifyProto = .None }
12756: enum terminal.ClipboardTarget { Clipboard, Primary, Secondary, Select }
12758: fn terminal.write_clipboard_target(mut out: std.bytes.Bytes, target: ClipboardTarget, payload: [u8], mux: Mux,) -> bool
12759: fn terminal.write_clipboard_query(mut out: std.bytes.Bytes, target: ClipboardTarget, mux: Mux)
12891: const terminal.PASTE_START: u8 = 1
12955: fn terminal.Screen.keys_from_start(mut u: Screen)
12980: fn terminal.write_split_viewport_scroll(mut out: std.bytes.Bytes, source_top_line: u32, target_top_line: u32, scroll_lines: u32,)
13095: struct timeline.Span { start_ns: u64, end_ns: u64 }
13096: fn timeline.Span.new(start_ns: u64, end_ns: u64) -> Span
13103: struct timeline.Stagger { start_ns: u64, gap_ns: u64, count: u32 }
13104: fn timeline.Stagger.new(start_ns: u64, gap_ns: u64, count: u32) -> Stagger
13107: fn timeline.ramp(t_ns: u64, start_ns: u64, dur_ns: u64) -> f32
13109: fn timeline.ease_window(t_ns: u64, start_ns: u64, dur_ns: u64) -> f32
13496: struct toml.Span { start: u64, end: u64 }
13502: struct toml.CstArrayItem { leading: Vec<ArrayTrivia>, value: CstValue, value_span: Span, same_line_pre_comma: Option<Span>, pre_comma_trivia: Vec<ArrayTrivia>, comma_span: Option<Span>, inline_comment: Option<Span> }
13503: struct toml.CstArray { span: Span, multiline: bool, items: Vec<CstArrayItem>, trailing: Vec<ArrayTrivia> }
13506: enum toml.CstValue { Scalar { span: Span }, Array { arr: CstArray }, InlineTable { table: CstInlineTable } }
13511: struct toml.CstSection { kind: HeaderKind, leading_comments: Vec<CommentLine>, header_line_span: Span, header_indent_span: Span, header_keys: Vec<KeySegment>, header_inline_comment: Option<Span>, header_eol_span: Span, items: Vec<Item>, start_offset: u64, end_offset: u64, addr: Vec<AddrPart> }
13594: struct toml.Node { definition: Definition = .Implicit, focus: Focus = .Skip, has_open: bool = false, fields_private: bool = false, open_count: u64 = 0, fields: Vec<Field> = [], pool_start: u64 = 0, pool_len: u64 = 0, hashes: Vec<u64> = [], body: std.bytes.Bytes = std.bytes.Bytes.new(), body_start: u64 = 0, body_len: u64 = 0, slots: buf<u64> = std.buf.new<u64>() }
13642: fn toml.pool_fields_batch(mut d: Doc, raw: u64, count: u64, starts: [u64; 32], lens: [u64; 32], shapes: [u8; 32], end_off: u64,) -> bool
13647: fn toml.active_body_commit(mut d: Doc, raw: u64, in_pool: bool, start: u64, mut body: std.bytes.Bytes)
13659: fn toml.array_seek_target(parent: Focus, segs: [SeekSeg]) -> i64
13707: enum toml.ArraySink { Tree, Skip, Index { target: u64 }, Last }
13711: fn toml.array_contents_exact(mut p: Parser, s: [u8], src: str, depth: u64, sink: ArraySink, mut items: Vec<Value>, mut last_start: u64) fails { Error }
13716: fn toml.inline_start(mut at: u64, s: [u8], depth: u64, spec: Spec) -> bool fails { ValueFault }
13720: fn toml.spill_inline(mut at: u64, s: [u8], depth: u64, spec: Spec, mode: Mode, starts: [u64], lens: [u64], shapes: [u8], saved: u64, mut out: std.bytes.Bytes,) -> bool
13735: fn toml.capture_time_src(s: [u8], src: str, start: u64, end: u64, insert_at: u64, mode: Mode) -> str fails { Error }
13736: fn toml.push_time(mut out: std.bytes.Bytes, s: [u8], start: u64, end: u64, insert_at: u64)
13737: fn toml.scan_float_value(s: [u8], start: u64, end: u64, has_under: bool) -> f64 fails { ValueFault }
13738: fn toml.emit_scalar(token: ScalarToken, s: [u8], start: u64, end: u64, tagged: bool, mut out: std.bytes.Bytes) fails { ValueFault }
13775: struct tree_sitter.GssSlice { version: u32, start: u32, len: u32 }
13853: struct tree_sitter.QueryNode { id: u32, start_byte: u32, end_byte: u32, start_point: Point, end_point: Point, symbol: u16, alias_symbol: u16, flags: u16, .. }
13867: fn tree_sitter.query_cursor_set_byte_range(mut c: QueryCursor, start: u32, end: u32) -> bool
13868: fn tree_sitter.query_cursor_set_point_range(mut c: QueryCursor, start: Point, end: Point) -> bool
13869: fn tree_sitter.query_cursor_set_containing_byte_range(mut c: QueryCursor, start: u32, end: u32) -> bool
13870: fn tree_sitter.query_cursor_set_containing_point_range(mut c: QueryCursor, start: Point, end: Point) -> bool
13874: fn tree_sitter.query_cursor_set_max_start_depth(mut c: QueryCursor, depth: Option<u32>)
13900: fn tree_sitter.ext_lexer_start(src: [u8], start_pos: u32) -> ExtLexer
13919: struct tree_sitter.ActionEntry { start: u32, count: u8, reusable: u8 }
13959: struct tree_sitter.InputEdit { start_byte: u32, old_end_byte: u32, new_end_byte: u32, start_point: Point, old_end_point: Point, new_end_point: Point }
13964: struct tree_sitter.CowEditEntry { parent_child_slot: u64, node_id: u32, start_byte: u32, old_end_byte: u32, new_end_byte: u32, start_pt: Point, old_end_pt: Point, new_end_pt: Point }
13987: fn tree_sitter.node_children_start(n: Node) -> u64
14002: fn tree_sitter.tree_new_node(mut tree: Tree, lang: Language, symbol: u16, production_id: u16, parse_state: u16, children_start: u32, child_count: u32, extra_flags: u16, dyn_prec_delta: i32,) -> u32
14167: fn tui.canvas_area(d: tui.engine.Decl, l: tui.engine.Laid, target: Id) -> Option<ui.tokens.Area>
14169: fn tui.canvas_origin(d: tui.engine.Decl, l: tui.engine.Laid, target: Id) -> Option<(i64, i64)>
14170: fn tui.paint_canvas(d: tui.engine.Decl, l: tui.engine.Laid, target: Id, mut g: terminal.Grid, draw: (ui.tokens.Area, mut terminal.Grid) -> ())
14177: fn tui.fuzzy_score(query: str, target: str) -> Option<i64>
14195: fn tui.engine.FocusState.set(mut f: FocusState, d: Decl, target: tui.Id) -> bool
14208: fn tui.engine.line_bounds(text: str, start: u64, limit: u64) -> (u64, u64)
14227: const tui.engine.ALIGN_START: u8 = 1u8
14230: const tui.engine.JUSTIFY_START: u8 = 0u8
14296: fn tui.engine.Decl.find(d: Decl, target: tui.Id) -> u32
14359: fn tui.TextInputState.replace_range(mut s: TextInputState, start: u64, end: u64, text: str) -> bool
14394: struct tui.kit.TableCol { title: str, width: tui.Sizing, align: ui.tokens.TextAlign = .Start, sortable: bool = true }
14465: enum tui.Align { Stretch, Start, Center, End }
14466: enum tui.Justify { Start, Center, End, SpaceBetween, SpaceAround }
14487: struct tui.Box { background: ui.tokens.PackedColor = ui.tokens.PackedColor.default(), hover_background: ui.tokens.PackedColor = ui.tokens.PackedColor.default(), border_color: ui.tokens.PackedColor = ui.tokens.PackedColor.default(), padding: Insets = Insets {}, width: Sizing = .Hug, height: Sizing = .Hug, min_width: u16 = 0, max_width: u16 = 65535, min_height: u16 = 0, max_height: u16 = 65535, gap: u8 = 0, align: Align = .Stretch, justify: Justify = .Start, border: Border = .None, clip: bool = false, focusable: bool = false, selected: bool = false }
14494: struct tui.Scroll { background: ui.tokens.PackedColor = ui.tokens.PackedColor.default(), border_color: ui.tokens.PackedColor = ui.tokens.PackedColor.default(), padding: Insets = Insets {}, offset_x: u32 = 0, offset_y: u32 = 0, width: Sizing = .Hug, height: Sizing = .Hug, min_width: u16 = 0, max_width: u16 = 65535, min_height: u16 = 0, max_height: u16 = 65535, gap: u8 = 0, align: Align = .Stretch, justify: Justify = .Start, border: Border = .None, focusable: bool = false, selected: bool = false, scrollbar: bool = true }
14496: struct tui.Overlay { background: ui.tokens.PackedColor = ui.tokens.PackedColor.default(), border_color: ui.tokens.PackedColor = ui.tokens.PackedColor.default(), padding: Insets = Insets {}, width: Sizing = .Hug, height: Sizing = .Hug, min_width: u16 = 0, max_width: u16 = 65535, min_height: u16 = 0, max_height: u16 = 65535, offset_x: i16 = 0, offset_y: i16 = 0, gap: u8 = 0, align: Align = .Stretch, justify: Justify = .Start, border: Border = .None, anchor: Anchor = .Center, backdrop_alpha: u8 = 0, focusable: bool = false, selected: bool = false, backdrop: bool = true, trap_focus: bool = true }
14498: struct tui.TextOptions { foreground: ui.tokens.PackedColor = ui.tokens.PackedColor.default(), background: ui.tokens.PackedColor = ui.tokens.PackedColor.default(), width: Sizing = .Hug, height: Sizing = .Hug, attributes: u16 = 0, cut: ui.tokens.Cut = .Right, align: ui.tokens.TextAlign = .Start, bold: bool = false, dim: bool = false, italic: bool = false, underline: bool = false, reverse: bool = false, strike: bool = false, wrap: bool = false }
14734: struct ui.android.EditorSpan { start: u32 = 0u32, end: u32 = 0u32, rgb: u32 = 0u32, flags: u32 = 0u32 }
14748: const ui.android.BACK_START: u32 = 2u32
14893: fn ui.app.WindowKind.surface_mode(k: ui.app.WindowKind, start_hidden: bool) -> ui.SurfaceMode
14899: struct ui.authority.Member { target: Target, parent: u32, enabled: bool = true, eligible: bool, first_job: u32 = NO_IDX }
14911: fn ui.authority.Registry.start(mut r: Registry, owner: Owner, slot: Slot) -> Option<Ticket>
14916: fn ui.authority.field_projected(f: RouteTable, target: Target) -> bool
14927: struct ui.authority.Target { owner: Owner, window: u64, epoch: u64, action: u32 }
14928: struct ui.authority.Right { target: Target, enabled: bool }
14940: fn ui.authority.ControlRegistry.start(mut a: ControlRegistry, owner: Owner, slot: Slot) -> Option<Ticket>
14943: struct ui.authority.Pick { stamp: Stamp, target: Target }
14945: struct ui.authority.Region { degrees: f32 = 0.0, pivot_x: f32 = 0.0, pivot_y: f32 = 0.0, x: f32, y: f32, w: f32, h: f32, lane: Lane = .Control, target: Option<Target>, clip_x: f32 = 0.0, clip_y: f32 = 0.0, clip_w: f32 = 0.0, clip_h: f32 = 0.0, r_tl: f32 = 0.0, r_tr: f32 = 0.0, r_br: f32 = 0.0, r_bl: f32 = 0.0 }
14948: struct ui.authority.FieldRoute { target: Target, kind: FieldKind, text_rev: u64, first_stop: u32 = 0, stop_count: u32 = 0 }
14963: fn ui.authority.admit(a: ControlRegistry, p: Pick) -> Option<Target>
14971: fn ui.authority.check_right(p: Pick, live: Option<Right>) -> Option<Target>
15131: fn ui.doc.Selection.start(s: Selection) -> u64
15134: struct ui.doc.ByteSpan { start: u64 = 0, end: u64 = 0 }
15153: fn ui.doc.remap_span(span: ByteSpan, delta: EditDelta, start_edge: Edge, end_edge: Edge) -> Option<ByteSpan>
15180: fn ui.Scene.mark_document<Msg>(mut w: Scene<Msg>, s: SharedDocument, field: ui.Id, utf8: [u8], cursor_start: u32, cursor_end: u32) -> bool
15242: fn ui.TextField.preedit(mut f: TextField, text: str, start: u64, end: u64)
15275: fn ui.FieldLine.nearest(line: FieldLine, target: f32) -> u64
15444: enum ui.Pin { Start, Center, End }
15445: struct ui.PaintRect { at: Rect, fill: Color, radius: f32 = 0.0, pin_x: Pin = .Start, pin_y: Pin = .Start, border_w: f32 = 0.0, border_color: Color = Color.clear(), material: u32 = 0u32 }
15492: struct ui.handoff.StyleTarget { radius: f32 = 0.0, border_w: f32 = 0.0, fill_rgba: [f32; 4] = [0.0, 0.0, 0.0, 0.0], alpha: f32 }
15493: struct ui.handoff.MorphSnapshot { key: StyleKey, sampled_ns: u64, bounds: [f32; 4], bounds_velocity: [f32; 4], style: StyleTarget, style_velocity: StyleTarget }
15524: enum ui.SurfaceMode { Standard { start_hidden: bool = false unified_toolbar: bool = false tabbed: bool = false min_w_pt: f32 = 0.0 min_h_pt: f32 = 0.0 } FloatingPanel { start_hidden: bool = false focus: ui.PanelFocus = ui.PanelFocus.NonActivating ignores_mouse: bool = false min_w_pt: f32 = 0.0 min_h_pt: f32 = 0.0 } OverlayHud { start_hidden: bool = false ignores_mouse: bool = false } Headless { scale: ui.BackingScale = ui.BackingScale.Retina2x min_w_pt: f32 = 0.0 min_h_pt: f32 = 0.0 } }
15527: const ui.WINDOW_START_HIDDEN: u64 = 128u64
15568: struct ui.ImeCursor { x: f32, y: f32, w: f32, h: f32, sel_start: u32, sel_end: u32, active: u32, pad: u32 }
15570: fn ui.ImeCursor.at(rect: ui.Rect, sel_start: u32, sel_end: u32) -> ui.ImeCursor
15580: fn ui.SurfaceMode.starts_hidden(m: ui.SurfaceMode) -> bool
15635: fn ui.WindowHost.hide_to_app(host: u64, target_pid: i32) -> u64 = "blood_ui_hide_to_app"
15709: enum ui.LayoutRule { PillPadAsymmetry, RowAlignmentDrift, ContentOverflow, ClipSlice, ZeroSizeInteractive, TinyHitTarget, SiblingOverlap, DuplicateSiblingKey, ViewportRead, TextBelow6pt, SquircleClip, ConcentricRadius, RedundantOverdraw, FocusInHiddenFade, LowContrast, HoverLayoutShift, CanvasOverflow, AuditDefect { kind: ui.AuditKind } }
15711: struct ui.LayoutFinding { rule: ui.LayoutRule, node: u32, other: u32, detail: str, rect: ui.Rect, target_rect: ui.Rect, measured: f32 = 0.0, limit: f32 = 0.0 }
15788: const ui.kit.DEFAULT_AVATAR_PT: f32 = 28.0
15789: enum ui.kit.AvatarShape { Circle, Rounded }
15790: fn ui.kit.avatar_size(size_pt: f32) -> f32
15791: fn ui.kit.avatar_corners(shape: AvatarShape, size: f32) -> (ui.CornerShape, f32)
15792: fn ui.kit.avatar_initials<Msg>(mut v: ui.View<Msg>, key: str, initials: str, size_pt: f32, bg: ui.Color, fg: ui.Color, shape: AvatarShape,)
15793: fn ui.kit.avatar_image<Msg>(mut v: ui.View<Msg>, key: str, image: ui.ImageId, size_pt: f32, shape: AvatarShape,)
15827: struct ui.kit.MenuConfig { width: f32 = 220.0, max_height: f32 = 320.0, radius: f32 = 6.0, side: PopoverSide = .Bottom, align: PopoverAlign = .Start, dismiss_on_outside: bool = false, dismiss_on_escape: bool = true }
15841: enum ui.kit.PopoverAlign { Start Center End }
15845: struct ui.kit.PopoverConfig { width: f32 = 280.0, max_height: f32 = 360.0, radius: f32 = 8.0, pad: f32 = 12.0, side: PopoverSide = .Bottom, align: PopoverAlign = .Start, dismiss_on_outside: bool = true, dismiss_on_escape: bool = true }
15962: const ui.MENU_TAG_SUBMENU_START: u8 = 3u8
15975: enum ui.MenuNode { Item { pub id: u32 pub label: str pub chord: Option<ui.KeyChord> pub enabled: bool pub checked: bool } Line SubmenuStart { pub label: str } SubmenuEnd }
16007: fn ui.engine.SpringBook.at(mut b: ui.engine.SpringBook, id: ui.Id, target: f32, token: motion.Token, now_ns: u64) -> f32
16031: fn ui.engine.Tracks.start_sizes(mut t: Tracks, d: Decl, prev: Shown, now: u64, kind: FrameKind, mut out: SizeInputs)
16037: fn ui.engine.style_target(s: ui.Style) -> ui.handoff.StyleTarget
16038: fn ui.engine.Tracks.surface_to(mut t: Tracks, id: ui.Id, from: ui.handoff.StyleTarget, velocity: ui.handoff.StyleTarget, style: ui.Style, now: u64)
16083: fn ui.motion.rate_step(current: f32, target: f32, rate_per_second: f32, dt_seconds: f32) -> f32
16084: enum ui.motion.TrackState { Rest(f32) Sprung { seg: motion.Segment, start_ns: u64, end_ns: u64 } Linear { from: f32, to: f32, rate: f32, start_ns: u64, end_ns: u64 } }
16086: fn ui.motion.bounded_spring(s: motion.Spring, from: f32, velocity: f32, target: f32, tolerance: f32,) -> (motion.Segment, f32)
16089: fn ui.motion.Track.retarget(mut t: Track, target: f32, curve: Curve, now_ns: u64, tolerance: f32 = DEFAULT_TOLERANCE)
16091: fn ui.motion.Track.start_from(mut t: Track, from: motion.Pose, target: f32, curve: Curve, now_ns: u64, tolerance: f32 = DEFAULT_TOLERANCE,)
16092: fn ui.motion.Track.aim(mut t: Track, target: f32, token: motion.Token, pref: ui.MotionPref, now_ns: u64)
16096: fn ui.motion.Track.target(t: Track) -> f32
16099: struct ui.PaintText { at: ui.Rect, color: ui.Color, font: ui.Font, pin_x: ui.Pin = .Start, pin_y: ui.Pin = .Start, scale: f32 = 1.0, trim_cap: bool = false, shift_x: f32 = 0.0, shift_y: f32 = 0.0, fade_y: f32 = 0.0 }
16190: struct ui.engine.Managed { owner: ui.authority.Owner, action: Action, editor: Option<EditorTarget>, disabled: bool, blocked: bool = false, draggable: bool = false, parent: Option<ui.authority.Owner> = .None, .. }
16191: struct ui.engine.Membership { live: Vec<Managed>, shortcuts: Vec<ui.authority.Owner>, flags: Vec<u8>, mark: Vec<u32>, live_at: Vec<u32>, cold_ix: Vec<u32>, cold: Vec<MountCold>, cold_targets: Vec<ui.authority.Target>, cold_editors: Vec<EditorTarget>, ids: Vec<ui.Id> = [], index: IdIndex, has_key_dups: bool = false, has_right_click: bool = false }
16201: fn ui.engine.input_owner_live(a: ui.authority.ControlRegistry, m: Membership, tgt: InputTarget) -> bool
16202: fn ui.engine.input_owner_wants(a: ui.authority.ControlRegistry, m: Membership, tgt: InputTarget, mask: ui.InputMask,) -> bool
16208: fn ui.engine.Membership.projected(m: Membership, hit: Hit) -> Option<ui.authority.Target>
16216: struct ui.engine.ModalRange { start: u64, end: u64, depth: u32 }
16226: struct ui.engine.Preedit { field: ui.Id, len: u32, cursor_start: u32, cursor_end: u32, doc_rev: u64 = 0, start: u64 = 0, end: u64 = 0 }
16228: struct ui.engine.DragGrip { owner: ui.authority.Owner, window: u64, epoch: u64, rect: ui.Rect, start_x: f32, start_y: f32 }
16232: struct ui.engine.InputTarget { owner: ui.authority.Owner, window: u64, epoch: u64 }
16233: struct ui.engine.InputGrip { owner: ui.authority.Owner, window: u64, epoch: u64, button: ui.Button, started_on_top: bool = true, serial: u64, rect: ui.Rect }
16241: struct ui.engine.Ephemera { hover: ui.Id, press: ui.Id, grip: Option<ui.authority.Pick> = .None, grip_serial: u64 = 0, held_field_tap: Option<ui.authority.Pick> = .None, drag: Option<ui.engine.DragGrip> = .None, input_grip: Option<ui.engine.InputGrip> = .None, input_hover: Option<ui.engine.InputTarget> = .None, input_ancestors: Vec<ui.engine.InputTarget> = [], input_focused: Option<ui.engine.InputTarget> = .None, input_focused_rect: ui.Rect = ui.Rect.zero(), input_clicks: ui.engine.InputClickTracker = ui.engine.InputClickTracker {}, focus: ui.Id, focus_owner: Option<ui.authority.Owner> = .None, pointer_focus: bool = false, voice: ui.Id, pointer_x: f32, pointer_y: f32, pointer: ui.engine.Pointer = .Away, caret: Option<ui.engine.Caret>, selection: Option<ui.engine.Selection>, declared_selection: Option<ui.engine.DeclaredSelection> = .None, deferred_selection: Option<ui.engine.DeclaredSelection> = .None, preedit: Option<ui.engine.Preedit>, preedit_bytes: Vec<u8>, preedit_document: Option<ui.authority.Owner> = .None, cancel_ime: bool = false, scroll: Vec<ui.engine.ScrollAt>, scroll_cap: u64, scroll_clock: u64, pixel_scale: f32 = 1.0, .. }
16248: fn ui.engine.Ephemera.track_ancestor(mut e: Ephemera, target: InputTarget)
16249: fn ui.engine.Ephemera.forget_ancestor(mut e: Ephemera, target: InputTarget) -> bool
16250: fn ui.engine.Ephemera.tracks_input(e: Ephemera, target: InputTarget) -> bool
16258: fn ui.engine.Ephemera.set_preedit(mut e: ui.engine.Ephemera, field: ui.Id, utf8: [u8], cursor_start: u32, cursor_end: u32) -> bool
16259: fn ui.engine.set_marked(mut e: Ephemera, field: ui.Id, utf8: [u8], cursor_start: u32, cursor_end: u32, doc_rev: u64, start: u64, end: u64) -> bool
16260: fn ui.engine.Ephemera.begin_preedit(mut e: Ephemera, field: ui.Id, doc: ui.doc.Document, selection: ui.doc.Selection, utf8: [u8], cursor_start: u32, cursor_end: u32) -> bool
16346: struct ui.engine.Shortcut { binding: KeyBind, target: Option<ui.authority.Target> }
16354: struct ui.engine.FocusedInputRoute { target: ui.authority.Target, rect: ui.Rect }
16355: struct ui.engine.EditorTarget { field: ui.Id, document: ui.authority.Owner, target: ui.authority.Target }
16356: struct ui.engine.DisplayedField { target: ui.authority.Target, text_rect: ui.Rect, align: ui.TextAlign, slide_dx: f32, wide_field: bool, line_w: f32, value_len: u32, .. }
16358: struct ui.engine.FrameData { block: Option<u64> = .None, focus: Option<ui.authority.Target> = .None, focused_field: Option<ui.authority.FieldRoute> = .None, focused_input: Option<FocusedInputRoute> = .None, top_modal: Option<u32> = .None, tabs: Vec<ui.authority.Target>, scrolls: Vec<ScrollRange>, editors: Vec<EditorTarget>, fields: Vec<DisplayedField>, drags: Vec<DisplayedRect>, inputs: Vec<DisplayedRect> = [], keys: Vec<DisplayedKey>, occluded: Vec<ui.Id>, .. }
16361: struct ui.engine.Routing { window: u64, revision: u64 = 0, routes_hash: u64 = 0, prepared: Option<ui.authority.Stamp> = .None, current: Option<u64> = .None, overlays: Vec<ui.authority.Region>, scratch: ui.authority.RouteTable, staged: FrameData, submitted: FrameData, displayed: FrameData, pointer_routes: ui.authority.RouteTable, pointer_frame: FrameData, pointer_frozen: bool = false, hover_path: Vec<InputTarget> = [], published_path: Vec<InputTarget> = [], preserve_pointer: bool = false, backdrops: Vec<u32> }
16364: fn ui.engine.push_field(mut r: Routing, target: ui.authority.Target, decl: Decl, laid: Laid, shown: Shown, fields: [FieldBinding], stops: [ui.authority.GlyphStop], mut slide: u64)
16372: fn ui.engine.Routing.staged_has_tab(r: Routing, target: ui.authority.Target) -> bool
16386: fn ui.engine.field_in_list(list: Vec<DisplayedField>, target: ui.authority.Target) -> Option<DisplayedField>
16387: fn ui.Scene.pointer_displayed_field<Msg>(w: Scene<Msg>, target: ui.authority.Target) -> Option<ui.engine.DisplayedField>
16397: fn ui.Scene.input_target_reachable_for_down<Msg>(w: Scene<Msg>, target: ui.engine.InputTarget, button: ui.Button, x: f32, y: f32) -> bool
16503: fn ui.engine.field_preedit<Msg>(mut w: ui.Scene<Msg>, text: str, cursor_start: u32, cursor_end: u32) -> bool
16529: fn ui.engine.content_h_laid(decl: ui.engine.Decl, i: u64, target: Vec<ui.Rect>) -> f32
16534: fn ui.engine.inset_span(start: f32, len: f32, bw: f32) -> (f32, f32)
16547: struct ui.engine.MemoEntry<Msg> { scope: ui.Id = ui.NO_KEY, hash: u64 = 0, key: Vec<u8> = [], has_ix: bool = false, ix: u64 = 0u64, window: u64 = 0, stamp: u64 = 0, rtl: bool = false, width: f32 = 0.0, height: f32 = 0.0, reads_viewport: bool = false, reads_hover: bool = false, reads_measure: bool = false, measure_miss: bool = false, hovered: ui.Id = ui.Id.none(), measure_font_epoch: u64 = 0u64, measure_fill_rev: u64 = 0u64, measure_drop_rev: u64 = 0u64, start_ord: u32 = 0u32, ord_delta: u32 = 0u32, seen: u64 = 0, ready: bool = false, decl: Decl, msgs: Vec<Msg>, remap: Vec<u32> = [], has_extras: bool = false, in_overlay: bool = false, has_indexed_kinds: bool = false, placeable: bool = false, layout: MemoLayout = MemoLayout {} }
16548: struct ui.engine.MemoStart { nodes: u64 = 0, bytes: u64 = 0, msgs: u64 = 0, tracks: u64 = 0, lists: u64 = 0, shares: u64 = 0, marks: u64 = 0, slides: u64 = 0, live_boxes: u64 = 0, paints: u64 = 0, paint_texts: u64 = 0, images: u64 = 0, icons: u64 = 0, surfaces: u64 = 0, tris: u64 = 0, keys: u64 = 0, sprung: u64 = 0, fields: u64 = 0, canvases: u64 = 0, strokes: u64 = 0, start_ord: u32 = 0u32 }
16549: struct ui.engine.Recording { slot: u64, start: MemoStart }
16554: fn ui.engine.memo_start<Msg>(v: ui.View<Msg>, start_ord: u32) -> MemoStart
16565: fn ui.engine.append_extras(src: Decl, a: MemoStart, msgs: u64, mut dst: Decl)
16566: fn ui.engine.memo_closed<Msg>(v: ui.View<Msg>, a: MemoStart) -> bool
16567: fn ui.engine.capture_memo<Msg: std.Clone>(mut entry: MemoEntry<Msg>, src: Decl, msgs: Vec<Msg>, start: MemoStart)
16569: struct ui.engine.MemoLayout { source: Option<ui.engine.HostText> = .None, outline: Option<ui.OutlineText> = .None, nat: Vec<ui.Size> = [], target: Vec<ui.Rect> = [], base: Vec<f32> = [], line: Vec<f32> = [], cap: Vec<f32> = [], line_h: Vec<f32> = [], lines: u64 = 0, wraps: u64 = 0, exact_x: bool = false, exact_y: bool = false, max_abs_x: f32 = 0.0, max_abs_y: f32 = 0.0, saves: u64 = 0u64, shifts: u64 = 0u64 }
16586: struct ui.engine.Sprung { seg: motion.Segment, start_ns: u64, end_ns: u64 }
16616: fn ui.engine.Tracks.retarget(mut t: ui.engine.Tracks, id: ui.Id, prop: ui.Prop, to: f32, t_ns: u64)
16622: fn ui.engine.start_tracks(decl: ui.engine.Decl, laid: ui.engine.Laid, prev: ui.engine.Shown, mut t: ui.engine.Tracks, t_ns: u64)
16631: fn ui.engine.MotionTrace.assert_clean(tr: ui.engine.MotionTrace, target: f32, eps: f32) -> ui.engine.Clean
16632: fn ui.engine.MotionTrace.assert_bouncy(tr: ui.engine.MotionTrace, target: f32, eps: f32) -> ui.engine.Clean
16633: fn ui.engine.MotionTrace.late_frames(tr: ui.engine.MotionTrace, target: f32, eps: f32, settle_ns: u64) -> u64
16670: struct ui.engine.Laid { nat: Vec<ui.Size>, target: Vec<ui.Rect>, base: Vec<f32>, line: Vec<f32>, probes: Vec<u8>, track_w: Vec<f32>, .. }
16721: enum ui.Input { Move { x: f32, y: f32 } Down { x: f32, y: f32 } Up { x: f32, y: f32 } Wheel { x: f32 y: f32 dy: f32 dx: f32 = 0.0 phase: ui.ScrollPhase = ui.ScrollPhase.None momentum_phase: ui.ScrollPhase = ui.ScrollPhase.None precise: bool = false } Pan { x: f32, y: f32, dy: f32 } Key { key: ui.KeyIn, mods: ui.Mods = ui.Mods {} } Preedit { text: str, cursor_start: u32 = 0u32, cursor_end: u32 = 0u32 } Commit { text: str, composed: bool = false } Cancel Focus { id: ui.Id } Activate { id: ui.Id } Voice { id: ui.Id } Resize { width: f32, height: f32 } Tick { now_ns: u64 } }
16725: struct ui.Scene<Msg> { slab: ui.engine.Frame<Msg>, eph: ui.engine.Ephemera, motion: ui.engine.Tracks, a11y: ui.engine.Access, authority: ui.authority.ControlRegistry, latch: ui.authority.DisplayedLatch, auto_confirm: bool = true, image_boundary: u64 = 0, routing: ui.engine.Routing, members: ui.engine.Membership, bindings: Vec<ui.engine.Bindings<Msg>>, draft: View<Msg>, staged: bool = false, pending: ui.engine.FrameKind, later: Vec<ui.engine.Later<Msg>>, now_ns: u64, shown_ns: u64, frames: u64, quit: bool, key_handled: bool = false, escape_keeps_pointer_focus: bool = false, platform_editor_drawn: ui.Id = ui.Id.none(), fullscreen: bool, clipboard: str, clipboard_dirty: bool = false, host_clip: HostClip = .Local, surfaces_dirty: bool = false, scroll_moved: bool = false, pending_focus: Option<ui.authority.Target> = .None, live_routes_hash: u64 = 0, sidecars: ui.engine.SidecarCaps = ui.engine.SidecarCaps {}, hover_fast_hits: u64 = 0u64, last_probe_nodes: u64 = 0u64, input_stashed: Option<ui.Input> = .None, input_pending_msg: Vec<Msg> = [], input_pending_grip: Option<ui.engine.InputGrip> = .None, input_down_passed: Vec<ui.engine.InputTarget> = [], input_pending_leave: Option<ui.engine.InputTarget> = .None, .. }
16757: fn ui.target_live_admitted(a: ui.authority.ControlRegistry, t: ui.authority.Target) -> bool
16760: fn ui.activate_confirmed_focus<Msg>(mut w: Scene<Msg>, target: ui.authority.Target) -> bool
16764: fn ui.swap_draw_target<Msg>(mut w: Scene<Msg>)
16801: fn ui.start_refresh_draft<Msg>(mut w: ui.Scene<Msg>)
16809: struct ui.engine.InputDriver { phase: InputPhase = .Done, floor: u64 = 0u64, need: ui.engine.FrameKind = ui.engine.FrameKind.Idle, edit_field: ui.Id = ui.Id.none(), edit_op: ui.FieldOperation = ui.FieldOperation.Type, edit_owner: ui.authority.Owner = ui.authority.Owner { key: 0u64, gen: 0u64 }, edit_prev: Option<DeclaredSelection> = .None, tick_now: u64 = 0u64, tick_idx: u64 = 0u64, tick_rem: u64 = 0u64, next_drag: Option<DragGrip> = .None, flags: u8 = 0u8, probe_role: ProbeRole = .None, next_leave: Option<InputTarget> = .None, check_ancestors: Option<(f32, f32)> = .None, next_ancestor: u64 = 0, ancestor_change: Option<(InputTarget, bool)> = .None, pending_extra: PendingHostKey = .None, prev_input_focused: Option<InputTarget> = .None, prev_input_focused_rect: ui.Rect = ui.Rect.zero(), hover_undo: HoverUndo = .None, promoted_ancestor: Option<InputTarget> = .None, input_serial: u64 = 0u64, input_meta: InputMeta = InputMeta {}, input_flags: u8 = 0u8, focus_sync_steps: u8 = 0u8 }
16865: enum ui.Align { Start Center End Baseline }
16866: enum ui.Justify { Start Center End SpaceBetween SpaceAround SpaceEvenly }
16879: struct ui.OpacityWindow { start: f32 = 0.0, end: f32 = 1.0 }
16881: fn ui.OpacityWindow.new(start: f32, end: f32) -> ui.OpacityWindow
16885: fn ui.OpacityWindow.invert_pose(w: ui.OpacityWindow, a: f32, v: f32, target: f32) -> (f32, f32)
16918: struct ui.Box { style: ui.StyleId = ui.StyleId.none(), w: ui.Sizing = ui.Sizing.Fill, h: ui.Sizing = ui.Sizing.Hug, gap: f32 = 0.0, min_w: f32 = 0.0, max_w: f32 = 0.0, min_h: f32 = 0.0, max_h: f32 = 0.0, align: ui.Align = ui.Align.Start, justify: ui.Justify = ui.Justify.Start, snap: bool = false, pad: ui.Insets = ui.Insets.unset() }
17040: enum ui.terminal.LinkTarget { Url(str), File { path: str, line: Option<u64>, col: Option<u64> } }
17041: struct ui.terminal.DetectedLink { start_byte: u64, end_byte: u64, target: LinkTarget }
17047: fn ui.terminal.rn_line_sel_bounds(snap: vt.Snapshot, top_continued: bool, start_abs: u64, end_abs: u64) -> (u64, u64)
17063: struct ui.terminal.HoverLink { row: u64, start_col: u64, end_col: u64, target: LinkTarget }
17065: enum ui.terminal.PaneAction { SendBytes(std.bytes.Bytes), ResizePty { size: vt.GridSize, pixels: Option<vt.PixelSize> }, CopyText(str), OpenLink(LinkTarget), RequestPaste, Bell, TitleChanged(str), CwdChanged(str), OscExt(vt.OscExtEvent), TmuxControl(vt.TmuxCcEvent) }
17089: fn ui.terminal.snap_row_text_and_cols(row: vt.RowSnapshot, row_idx: u64, cols: u64, method: ui.tokens.WidthMethod, unmerged_ri: [u64], wide_pua: [u64], mut out_text: str, mut byte_row: Vec<u64>, mut byte_col_start: Vec<u64>, mut byte_col_end: Vec<u64>,)
17290: struct ui.tokens.BidiRun { start: u64, len: u64, level: u8 }
17383: enum ui.tokens.TextOverflow { Clip EllipsisEnd EllipsisStart EllipsisMiddle FadeEnd { width: u32 } }
17386: enum ui.tokens.TextAlign { Start Center End }
17388: struct ui.tokens.TextStyle { size: Pt64 = Pt64 { raw: 896 }, line_height: Pt64 = Pt64 { raw: 0 }, letter_spacing: Pt64 = Pt64 { raw: 0 }, color: TokColor = TOK_INK_TEXT, font: FontSlot = FontSlot.Ui, max_lines: u16 = 0, weight: u16 = 400, overflow: TextOverflow = TextOverflow.Clip, wrap: TextWrap = TextWrap.Words, align: TextAlign = TextAlign.Start, direction: TextDirection = TextDirection.Ltr, flags: u8 = TEXT_FLAG_NONE }
17390: struct ui.tokens.TextSpan { start: u32 = 0, len: u32 = 0, tag: u32 = 0, style_ix: u16 = 0 }
17393: enum ui.tokens.RichError { SpanOutOfBounds { item_ix: u32, start: u32, len: u32 } SpanNotCharBoundary { item_ix: u32, offset: u32 } InvalidStyle { item_ix: u32, style_ix: u16 } TextTooLong TooManyStyles TooManyItems }
17395: struct ui.tokens.PositionedRun { x: i64 = 0, y: i64 = 0, width: i64 = 0, line: u32 = 0, item_ix: u32 = 0, byte_start: u32 = 0, byte_len: u32 = 0, atom_id: u32 = 0, style_ix: u16 = 0, is_atom: bool = false, is_ellipsis: bool = false }
17396: struct ui.tokens.RichLine { y: i64 = 0, baseline_y: i64 = 0, ascent: i64 = 0, descent: i64 = 0, height: i64 = 0, width: i64 = 0, run_start: u32 = 0, run_len: u32 = 0, fade_width: u32 = 0, truncated: bool = false, rtl: bool = false }
17446: struct ui.tokens.TextLine { start: u64, end: u64, cols: u64 }
17448: fn ui.tokens.wrap_break_with(s: str, start: u64, limit: u64, max_cols: u64, method: WidthMethod) -> ui.tokens.LineBreak
17449: fn ui.tokens.wrap_break(s: str, start: u64, limit: u64, max_cols: u64) -> ui.tokens.LineBreak
17515: struct ui.View<Msg> { window: u64 = 1, decl: ui.engine.Decl, springs: ui.engine.SpringBook = ui.engine.SpringBook {}, msgs: Vec<Msg>, fields: Vec<ui.engine.FieldBinding>, field_stops: Vec<ui.authority.GlyphStop>, request: Option<ui.engine.FieldRequest> = .None, drag_request: Option<ui.engine.DragRequest> = .None, input_request: Option<ui.engine.InputRequest> = .None, input_reply: u8 = 0u8, is_probe: bool = false, request_consumed: bool = false, reply: Option<Msg> = .None, open: Vec<u32>, probe_target_seen: bool = false, vw: f32, vh: f32, now_ns: u64, reads_viewport: bool, reads_hover: bool = false, reads_measure: bool = false, edit_gen: u64 = 0u64, .. }
17531: fn ui.View.seed_probe<Msg>(mut v: ui.View<Msg>, prior: ui.engine.Decl, target: ui.Id, include_self: bool)
17616: enum ui.DragKind { Start Move End Cancel }
17617: struct ui.DragEvent { kind: ui.DragKind, x: f32, y: f32, start_x: f32, start_y: f32, dx: f32, dy: f32, rect: ui.Rect }
17651: struct ui.engine.FieldBinding { node: u32, id: ui.Id, selection: ui.doc.Selection, text_rev: u64, first_stop: u32, stop_count: u32, kind: ui.authority.FieldKind, value_len: u32 = 0, read_only: bool = false, input_owner: FieldBinding.InputOwner = .Scene, editor: Option<EditorTarget> = .None, top_inset: f32 = 0.0, scroll_y: f32 = 0.0, swipe_dismiss: bool = false, follow_caret: bool = false, smooth_ime_step: bool = false }
17679: fn ui.engine.SimpleFieldBook.rollback_to(mut b: SimpleFieldBook, target: u64)
17701: fn ui.View.spring<Msg>(mut v: ui.View<Msg>, name: str, target: f32, token: motion.Token) -> f32
17933: struct ui.engine.PresentArgs { flags: u64, sidebar_w_milli: u64 }
17934: fn ui.engine.ShellCore.present_args(c: ui.engine.ShellCore, kind: ui.engine.FrameKind, active: bool) -> ui.engine.PresentArgs
17988: fn ui.Window.hide_to_app(mut sh: ui.Window, target_pid: i32) -> bool needs { ui.WindowHost }
18004: struct ui.engine.LiveTarget { slot: u32, quad: u32, at: ui.Rect, alpha: f32, clip: ui.Rect, flags: u32, capsule: bool, expected: QuadInst }
18010: fn ui.engine.accepts_live(t: LiveTarget, v: ui.LiveBox) -> bool
18011: fn ui.engine.live_quad(t: LiveTarget, v: ui.LiveBox) -> QuadInst
18072: fn ui.live_relayout_cb(target_host: u64, modal_ev: ui.engine.HostEvent, box_id: u64) -> u64 needs { ui.WindowHost }
18073: fn ui.live_relayout_dispatch(target_host: u64, modal_ev: ui.engine.HostEvent, box_id: u64) -> u64 needs { ui.WindowHost }
18528: fn verify.internal.chart_node(id: str, label: str, mark: verify.ChartMark, targets: [str], via: Option<str>) -> verify.ChartNode
18575: struct verify.StepFrame { start: u64, end: u64, action_tag: str }
18584: fn verify.Trial.record_span(mut tr: Trial, start: u64, end: u64, action_tag: str)
18685: struct verify.ChartNode { id: str, label: str, mark: ChartMark, targets: Vec<str>, via: str }
18806: enum vt.KittyDeleteTarget { All, ById, ByNumber, AtCursor, Frames, AtCell, AtCellZ, ByRange, ByCol, ByRow, ByZIndex }
18807: struct vt.KittyDeleteSpec { target: KittyDeleteTarget, free_data: bool }
18811: struct vt.KittyCommand { action: KittyAction, format: KittyFormat, format_unknown: bool, medium: KittyMedium, zlib: bool, more: bool, quiet: KittyQuiet, image_id: u32, image_number: u32, placement_id: u32, width: u32, height: u32, src_x: u32, src_y: u32, src_w: u32, src_h: u32, cell_x_off: u32, cell_y_off: u32, cols: u32, rows: u32, no_cursor_move: bool, is_virtual: bool, z_index: i32, delete: KittyDeleteSpec, parent_image_id: u32, parent_placement_id: u32, rel_col: i32, rel_row: i32, data_size: u64, data_offset: u64, base_frame: u32, edit_frame: u32, root_frame: u32, gap_ms: i32, bg_rgba: u32, composition: KittyComposition, anim_state: Option<KittyAnimState>, loops: Option<u32>, has_format: bool, has_zlib: bool, has_delete: bool, payload_start: u64 }
18896: struct vt.ResizeMap { old_sb: u64, src_start: u64, new_sb: u64, old_cols: u64 }
18913: struct vt.Page { cells: buf<u64>, meta: buf<RowMeta>, start_row: u64, row_count: u64, styles: StyleTable, graphemes: GraphemePool, links: LinkPool, epoch: u64, storage: PageStorage, .. }
18944: enum vt.PageDecodeError { BadMagic, UnsupportedVersion, CorruptHeader, CorruptPayload, TrailingBytes, DecompressFailed(std.compress.zstd.Error) }
18945: fn vt.PageList.materialize_page_with(mut pl: PageList, pid: u64, mut scratch: std.compress.zstd.DecompressScratch, mut raw_buf: Vec<u8>,)
18973: fn vt.LinkPool.unbind_range(mut p: LinkPool, start_off: u32, end_off: u32)
19031: enum vt.GlyphAlignX { Start, Center, End }
19032: enum vt.GlyphAlignY { Start, Center, End, Baseline }
19059: enum vt.PromptEvent { PromptStart, CommandStart, CommandExecuted, CommandEnd { exit_code: Option<i32> } }
19061: struct vt.MarkTarget { abs_row: u64, col: u64, row_id: RowId }
19068: fn vt.PromptMarks.remap(mut m: PromptMarks, targets: [Option<MarkTarget>])
19177: struct vt.SearchMatch { abs_row: u64, start_col: u64, end_col: u64 }
19180: fn vt.search_start(s: Screen, needle: str) -> SearchState
19196: struct vt.BgSpan { start_col: u64, end_col: u64, color: Color }
19197: struct vt.LinkSpan { start_col: u64, end_col: u64, id: str, uri: str }
19198: struct vt.CellRun { start_col: u64, end_col: u64, text: str, style: Style, pinned: bool }
19244: enum vt.ColorTarget { Palette(u8), Foreground, Background, Cursor }
19247: fn vt.Palette.get(p: Palette, target: ColorTarget) -> Rgb
19248: fn vt.Palette.set(mut p: Palette, target: ColorTarget, color: Rgb)
19249: fn vt.Palette.reset(mut p: Palette, target: ColorTarget)
19264: enum vt.ScrollTarget { Delta(i64), Top, Bottom, PageUp, PageDown }
19267: enum vt.Event { Bell, Title(str), IconTitle(str), Cwd(str), Reply(std.bytes.Bytes), PromptMark(PromptEvent), PaletteChanged { target: ColorTarget, color: Option<Rgb> }, OscExt(OscExtEvent), TmuxControl(TmuxCcEvent) }
19281: fn vt.Terminal.palette_color(t: Terminal, target: ColorTarget) -> Rgb
19308: fn vt.Terminal.scroll(mut t: Terminal, target: ScrollTarget)
19329: fn vt.Terminal.decompress_all_scrollback(mut t: Terminal)
19344: fn vt.Terminal.search_start(t: Terminal, needle: str) -> SearchState
19407: enum walk.GlobstarMode { Double MultiStar }
19408: fn walk.glob_at_plain_bytes(pat: [u8], text: [u8], case_mode: CaseMode, globstar: GlobstarMode = .Double,) -> bool
19658: enum xml.TokenKind { Text StartTag EndTag EmptyTag Comment Cdata Pi Declaration }
19659: struct xml.Token { kind: TokenKind, start: u64, end: u64, name_start: u64, name_end: u64, prefix_end: u64, local_start: u64, body_start: u64, body_end: u64, attr_count: u64 }
19660: struct xml.Attribute { name_start: u64, name_end: u64, prefix_end: u64, local_start: u64, value_start: u64, value_end: u64, quote: u8 }
19684: fn xz.decompress(input: [u8], max_out: u64) -> Vec<u8> fails { Error }
19685: fn xz.decompress_with(input: [u8], options: Options) -> Vec<u8> fails { Error }
19686: fn xz.decompress_into(input: [u8], options: Options, mut out: Vec<u8>) -> u64 fails { Error }
19707: struct yaml.EmitOptions { indent: u8 = 2, explicit_start: bool = false, canonical: bool = false }
19791: enum zip.Feature { Encrypted EnhancedDeflate PatchedData UnsupportedFlags { bits: u16 } SplitArchive CompressionMethod { method: u16 } }
19792: enum zip.Error { Truncated Malformed InvalidName { len: u64 } DuplicateEntry Overlap Unsupported { feature: Feature } TooManyEntries { count: u64, limit: u64 } ArchiveTooLarge { size: u64, limit: u64 } EntryTooLarge { size: u64, limit: u64 } AggregateTooLarge { used: u64, size: u64, limit: u64 } InflatedTooLarge { limit: u64 } SizeMismatch CrcMismatch Missing }
19794: const zip.DEFAULT_MAX_ARCHIVE_BYTES: u64 = 268_435_456
19798: struct zip.Options { max_entries: u64 = DEFAULT_MAX_ENTRIES, max_archive_bytes: u64 = DEFAULT_MAX_ARCHIVE_BYTES, max_entry_bytes: u64 = DEFAULT_MAX_ENTRY_BYTES, max_inflated_bytes: u64 = DEFAULT_MAX_INFLATED_BYTES, max_inflate_bytes: u64 = DEFAULT_MAX_INFLATE_BYTES }
19803: struct zip.Archive { .. }
19804: fn zip.Archive.new() -> Archive
19805: fn zip.Archive.entries(archive: Archive) -> [Entry]
19806: fn zip.Archive.into_entries(move archive: Archive) -> Vec<Entry>
19807: fn zip.Archive.find(archive: Archive, path: str) -> Option<u64>
19808: fn zip.Archive.from_bytes(data: [u8]) -> Archive fails { Error }
19809: fn zip.Archive.from_bytes_with(data: [u8], opts: Options) -> Archive fails { Error }
19810: fn zip.Archive.bytes_at(archive: Archive, index: u64, opts: Options) -> Vec<u8> fails { Error }
19811: fn zip.Archive.bytes(archive: Archive, path: str, opts: Options) -> Vec<u8> fails { Error }
19812: fn zip.Archive.bytes_at_into(archive: Archive, index: u64, options: Options, mut scratch: DecodeScratch, mut out: Vec<u8>) -> u64 fails { Error }
19813: fn zip.Archive.bytes_into(archive: Archive, path: str, options: Options, mut scratch: DecodeScratch, mut out: Vec<u8>) -> u64 fails { Error }
19814: fn zip.Archive.put_entry(mut archive: Archive, move entry: Entry) -> () fails { Error }
19815: fn zip.Archive.put(mut archive: Archive, path: str, plain: [u8], method: Method) -> () fails { Error }
19816: fn zip.Archive.remove(mut archive: Archive, path: str) -> bool
19817: fn zip.Archive.to_bytes(archive: Archive) -> Vec<u8>
````
#### `std.sig` — 155 Treffer
````text
144: fn bind.charge_empty_item(mut r: Reader, start: u64, before: u64) fails { Malformed }
601: fn std.bytes.starts_with(d: [u8], prefix: [u8]) -> bool
606: fn std.bytes.trim_ascii_start(d: [u8]) -> [u8] from { d }
844: fn cli.matches_bytes_target(move spec: cli.Spec, args: [std.bytes.Bytes], os: u8) -> cli.Matches fails { cli.Usage }
938: struct std.compress.gzip.Huffman { counts: [u16; 16], symbols: buf<u16>, codes: buf<u32>, table: buf<u32>, root_bits: u64 }
939: const std.compress.gzip.DEFAULT_MAX_OUT: u64 = 67_108_864
940: const std.compress.gzip.WINDOW: u64 = 32_768
941: const std.compress.gzip.EMIT_HIGH: u64 = 65_536
942: const std.compress.gzip.READ_CHUNK: u64 = 65_536
943: const std.compress.gzip.ROOT_BITS: u64 = 10
944: enum std.compress.gzip.Error { BadMagic, Corrupt, Truncated, ChecksumMismatch, OutputTooLarge }
945: struct std.compress.gzip.Options { max_out: u64 = DEFAULT_MAX_OUT }
946: fn std.compress.gzip.Options.standard() -> Options
947: enum std.compress.gzip.Phase { Magic, Method, Flags, Mtime, Xfl, Os, ExtraLen, Extra, Name, Comment, HeaderCrc, BlockHeader, StoredLen, StoredData, Compressed, Trailer }
948: struct std.compress.gzip.Decoder { .. }
949: fn std.compress.gzip.Decoder.new() -> Decoder
950: fn std.compress.gzip.Decoder.with_options(opts: Options) -> Decoder
951: fn std.compress.gzip.Decoder.bytes_out(d: Decoder) -> u64
952: fn std.compress.gzip.Decoder.is_finished(d: Decoder) -> bool
953: fn std.compress.gzip.Decoder.staged_input(d: Decoder) -> u64
954: fn std.compress.gzip.Decoder.members(d: Decoder) -> u64
955: fn std.compress.gzip.Decoder.push_bounded(mut d: Decoder, chunk: [u8], max_step_out: u64, mut out: Vec<u8>) -> (u64, u64) fails { Error }
956: fn std.compress.gzip.Decoder.finish_bounded(mut d: Decoder, max_step: u64, mut out: Vec<u8>) -> u64 fails { Error }
957: fn std.compress.gzip.Decoder.finish(mut d: Decoder, mut out: Vec<u8>) -> u64 fails { Error }
958: fn std.compress.gzip.compress_level_with_scratch_into(input: [u8], level: u8, mut scratch: std.compress.deflate.CompressScratch, mut out: Vec<u8>) -> u64
959: fn std.compress.gzip.compress_with_scratch_into(input: [u8], mut scratch: std.compress.deflate.CompressScratch, mut out: Vec<u8>) -> u64
960: fn std.compress.gzip.compress_level_into(input: [u8], level: u8, mut out: Vec<u8>) -> u64
961: fn std.compress.gzip.compress_into(input: [u8], mut out: Vec<u8>) -> u64
962: fn std.compress.gzip.compress_level(input: [u8], level: u8) -> Vec<u8>
963: fn std.compress.gzip.compress(input: [u8]) -> Vec<u8>
964: struct std.compress.gzip.Reader { .. }
965: fn std.compress.gzip.Reader.open(move fd: std.os.BorrowedFd) -> Reader
966: fn std.compress.gzip.Reader.with_options(move fd: std.os.BorrowedFd, opts: Options) -> Reader
967: fn std.compress.gzip.Reader.next(mut r: Reader, mut out: Vec<u8>, max_step: u64) -> Option<u64> needs { std.os.Libc } fails { std.os.Errno, Error }
968: fn std.compress.gzip.Reader.bytes_out(r: Reader) -> u64
969: fn std.compress.gzip.decompress_fd(move fd: std.os.BorrowedFd, max_out: u64, sink: [u8] -> bool) -> u64 needs { std.os.Libc } fails { std.os.Errno, Error }
970: fn std.compress.gzip.decompress_into(input: [u8], max_out: u64, mut out: Vec<u8>) -> u64 fails { Error }
971: fn std.compress.gzip.decompress(input: [u8], max_out: u64) -> Vec<u8> fails { Error }
974: fn std.compress.zstd.decompress(input: [u8], max_out: u64) -> Vec<u8> fails { Error }
975: fn std.compress.zstd.decompress_with_dict(input: [u8], dict: Dict, max_out: u64) -> Vec<u8> fails { Error }
976: fn std.compress.zstd.decompress_with_scratch_into(input: [u8], max_out: u64, mut scratch: DecompressScratch, mut out: Vec<u8>) -> u64 fails { Error }
977: fn std.compress.zstd.decompress_into(input: [u8], max_out: u64, mut out: Vec<u8>) -> u64 fails { Error }
1045: struct std.compress.zstd.DecompressScratch { .. }
1046: fn std.compress.zstd.DecompressScratch.new() -> DecompressScratch
1717: fn std.Gen.mark(len_slot: u64, start: u64) needs { std.Gen }
1757: fn std.hash.fnv1a_from(start: u64, d: [u8]) -> u64
1761: fn std.hash.fnv1a32_from(start: u32, d: [u8]) -> u32
1888: fn std.iter.range(start: u64, end: u64) -> std.Range
1892: fn std.iter.range_inclusive(start: u64, end: u64) -> std.InclusiveRange
2119: fn std.json.check_depth_at(bytes: [u8], start: u64, base_depth: u64) fails { std.json.Bad }
2234: linear struct std.log.SpanOpen { ctx: SpanContext, parent_id: Option<SpanId>, start_ns: u64 }
2235: fn std.log.SpanOpen.new(ctx: SpanContext, parent_id: Option<SpanId>, start_ns: u64) -> SpanOpen
2246: fn std.Log.enabled(level: Level, target: str) -> bool
2247: fn std.Log.emit(level: Level, target: str, ctx: Option<SpanContext>, msg: str, fields: [Field])
2248: fn std.Log.begin_span(level: Level, target: str, parent: Option<SpanContext>, name: str, fields: [Field]) -> Option<SpanOpen>
2251: fn std.Log.log(level: Level, target: str, msg: str, fields: [Field] = EMPTY_FIELDS, ctx: Option<SpanContext> = .None) needs { std.Log }
2257: fn std.Log.span_at(level: Level, target: str, parent: Option<SpanContext>, name: str, fields: [Field] = EMPTY_FIELDS) -> Span needs { std.Log }
2648: struct std.meta.Schema { target: std.meta.Def, trait_def: std.meta.Def, defs: std.Vec<std.meta.DefInfo>, types: std.Vec<std.meta.TyNode>, implemented: std.Vec<std.meta.Ty>, uses: std.Vec<std.meta.Def>, layouts: std.Vec<std.meta.Layout> = [], def_attrs: std.Vec<std.Vec<std.meta.AttrArg>> = [] }
2668: enum std.meta.Item { Layer { name: str, params: std.Vec<std.meta.ParamSig>, needs: std.Vec<std.meta.Ty>, ops: std.Vec<std.meta.ImplFn>, target: std.Option<std.meta.Def> = std.Option.None, }, Fn { name: str, params: std.Vec<std.meta.ParamSig>, return_type: std.meta.Ty, needs: std.Vec<std.meta.Ty>, overflow: std.meta.OverflowMode, body: std.meta.Expr, }, Type { name: str, linear: bool, variants: std.Vec<std.meta.Variant>, }, Struct { name: str, linear: bool = false, inherit_copy: bool = false, fields: std.Vec<std.meta.StructField>, attrs: std.Vec<std.meta.Attr> = [], forward_attrs: std.Vec<std.meta.ForwardAttr> = [], }, Impl { trait_def: std.meta.Def, self_type: std.meta.Ty, fns: std.Vec<std.meta.ImplFn>, }, Const { name: str, ty: std.meta.Ty, value: std.meta.Expr, } }
2749: fn std.meta.check_target_non_linear(s: std.meta.Schema) fails { std.meta.Refused }
2787: enum std.meta.TyNode { Unit, Bool, Scalar { kind: std.meta.Scalar }, Str, Named { def: std.meta.Def, args: Vec<std.meta.Ty> }, Slice { elem: std.meta.Ty }, Array { len: u32, elem: std.meta.Ty }, Tuple { items: Vec<std.meta.Ty> }, Variant { target: std.meta.Def, variant: str }, Closure { ty: std.meta.ClosureType }, Param { index: u32 }, Buf { elem: std.meta.Ty }, Any { target: std.meta.Def }, Fn { ty: std.meta.FnType }, Simd { lane: std.meta.Scalar, width: u32 }, View { elem: std.meta.Ty }, Mut { elem: std.meta.Ty }, Text { form: std.meta.TextForm }, SelfType, Other, Emitted { item: u64 }, ClosureFrom { ty: std.meta.ClosureType, from: std.meta.FromClause } }
2791: enum std.meta.ExprNode { Lit { lit: std.meta.Literal }, Local { name: str }, Def { target: std.meta.Def, type_args: Vec<std.meta.Ty> = [] }, Unary { op: std.meta.UnOp, operand: std.meta.Expr }, Binary { op: std.meta.BinOp, lhs: std.meta.Expr, rhs: std.meta.Expr }, Let { ty: std.meta.Ty, value: std.meta.Expr, name: str, body: std.meta.Expr }, Assign { place: std.meta.Expr, value: std.meta.Expr }, Block { stmts: Vec<std.meta.Expr>, has_tail: bool, tail: std.meta.Expr }, If { cond: std.meta.Expr, then_branch: std.meta.Expr, else_branch: std.meta.Expr }, Match { scrutinee: std.meta.Expr, arms: Vec<std.meta.MatchArm> }, TailLoop { inits: Vec<std.meta.LoopInit>, body: std.meta.Expr }, Recur { args: Vec<std.meta.Expr> }, Break { value: std.meta.Expr }, Region { body: std.meta.Expr }, Call { callee: std.meta.Def, type_args: Vec<std.meta.Ty>, has_member: bool, member: str, args: Vec<std.meta.CallArg> }, StructInit { ty: std.meta.Def, type_args: Vec<std.meta.Ty>, fields: Vec<std.meta.FieldInit> }, EnumInit { ty: std.meta.Def, type_args: Vec<std.meta.Ty>, variant: str, fields: Vec<std.meta.FieldInit> }, Field { field: str, base: std.meta.Expr }, Index { base: std.meta.Expr, index: std.meta.Expr }, Tuple { items: Vec<std.meta.Expr> }, Hole { name: str, expected_type: std.meta.Ty }, ByteSlice { base: std.meta.Expr, start: std.meta.Expr, end: std.meta.Expr }, For { each: std.meta.ForExpr }, Fail { value: std.meta.Expr }, Propagate { value: std.meta.Expr }, Try { body: std.meta.Expr, arms: Vec<std.meta.MatchArm>, pass_on: bool }, StructUpdate { ty: std.meta.Def, type_args: Vec<std.meta.Ty>, fields: Vec<std.meta.FieldInit>, base: std.meta.Expr }, ProvideItems { items: Vec<std.meta.ProvideItem>, body: std.meta.Expr }, CallClosure { closure: str, args: Vec<std.meta.CallArg> }, Closure { closure: std.meta.Closure }, ArrayRepeat { len: u32, value: std.meta.Expr }, List { items: Vec<std.meta.ListItem>, clause: Option<std.meta.ListClause> }, Is { base: std.meta.Expr, pattern: std.meta.Pat }, Destructure { ty: std.meta.Ty, value: std.meta.Expr, else_body: Option<std.meta.Expr>, pattern: std.meta.Pat, body: std.meta.Expr }, Assert { service: std.meta.Def, cond: std.meta.Expr }, Scope { max_concurrency: Option<u64>, body: std.meta.Expr }, All { arms: Vec<std.meta.Expr> }, Race { arms: Vec<std.meta.Expr>, ok_only: bool = false }, Fork { body: std.meta.Expr }, Quote { quote: std.meta.Quote }, FailValue { value: std.meta.Expr, on_fail: std.meta.OnFail }, Quoted { expr: std.meta.Expr, site: str }, QuoteRead { slot: std.meta.Expr }, QuoteLet { slot: std.meta.Expr, ty: std.meta.Ty, value: std.meta.Expr, body: std.meta.Expr }, Unit, Bool { value: bool }, Int { value: i64 }, Uint { value: u64 }, LitU64 { value: u64 }, LitI64 { value: i64 }, Str { value: str }, Param { index: u32 }, Buffer { op: std.meta.BufOp, elem: std.meta.Ty, args: Vec<std.meta.Expr> }, Provide { services: Vec<std.meta.Def>, body: std.meta.Expr }, Return { value: std.meta.Expr }, Defer { action: std.meta.Expr, body: std.meta.Expr }, Errdefer { action: std.meta.Expr, body: std.meta.Expr }, Move { value: std.meta.Expr }, WithTimeout { duration_ty: std.meta.Def, timeout_ty: std.meta.Def, wait_fn: std.meta.Def, duration: std.meta.Expr, body: std.meta.Expr } }
2800: enum std.meta.ForSource { Range { start: std.meta.Expr, end: std.meta.Expr }, Seq { access: std.meta.Convention, seq: std.meta.Expr } }
2808: fn std.meta.positional_variant(mut b: std.meta.Builder, target: std.meta.Def, variant: str, inits: Vec<std.meta.FieldInit>) -> std.meta.Expr
2811: fn std.meta.check_target_non_generic(s: std.meta.Schema, trait_name: str) fails { std.meta.Refused }
2821: fn std.meta.target_field(s: std.meta.Schema, field: std.meta.Field) -> bool
2822: fn std.meta.is_target_ty(s: std.meta.Schema, t: std.meta.Ty) -> bool
3211: fn std.os.linux() -> bool = @intrinsic("target_linux")
3213: fn std.os.target() -> std.os.Os = @intrinsic("target_os_enum")
3214: fn std.os.target_os() -> u8 = @intrinsic("target_os")
3219: const std.os.EXE_SUFFIX: str = std.os.os_names(std.os.target()).exe_suffix
3220: const std.os.TEST_BIN_SUFFIX: str = std.os.os_names(std.os.target()).test_bin_suffix
3221: const std.os.DLL_PREFIX: str = std.os.os_names(std.os.target()).dll_prefix
3222: const std.os.DLL_SUFFIX: str = std.os.os_names(std.os.target()).dll_suffix
3223: const std.os.NULL_DEVICE: str = std.os.os_names(std.os.target()).null_device
3470: fn std.os.DirCursor.chunk_has_name(cur: std.os.DirCursor, buf: std.bytes.Bytes, target: str) -> bool
3495: fn std.os.BorrowedDirFd.symlinkat(dir: std.os.BorrowedDirFd, target: str, name: str) needs { std.os.Libc } fails { std.os.Errno }
3496: fn std.os.symlinkat(target: str, dir: std.os.DirFd, name: str) needs { std.os.Libc } fails { std.os.Errno }
3497: fn std.os.symlink(target: str, link: str) needs { std.os.Libc } fails { std.os.Errno }
3559: const std.os.AF_INET6: i32 = net_consts_for_os(std.os.target()).af_inet6
3564: const std.os.SOL_SOCKET: i32 = net_consts_for_os(std.os.target()).sol_socket
3565: const std.os.SO_REUSEADDR: i32 = net_consts_for_os(std.os.target()).so_reuseaddr
3566: const std.os.SO_BROADCAST: i32 = net_consts_for_os(std.os.target()).so_broadcast
3568: const std.os.SO_REUSEPORT: i32 = match std.os.target() { .Linux => 15, .MacOs => 512, .Windows | .Wasm => 0 }
3569: const std.os.SO_ERROR: i32 = net_consts_for_os(std.os.target()).so_error
3579: const std.os.IPV6_V6ONLY: i32 = match std.os.target() { .Linux => 26i32, .MacOs | .Windows => 27i32, .Wasm => 0i32 }
3583: const std.os.TCP_NOPUSH: i32 = if std.os.target() is .MacOs { 4 } else { 0 }
3586: const std.os.TCP_FASTOPEN: i32 = match std.os.target() { .Linux => 23, .MacOs => 261, .Windows | .Wasm => 15 }
3589: const std.os.SO_SNDBUF: i32 = net_consts_for_os(std.os.target()).so_sndbuf
3590: const std.os.SO_RCVBUF: i32 = net_consts_for_os(std.os.target()).so_rcvbuf
3595: const std.os.FIONREAD: u64 = net_consts_for_os(std.os.target()).fionread
3623: enum std.os.TcpConnectStart { Connected { fd: std.os.Fd }, InProgress { fd: std.os.Fd } }
3624: fn std.os.tcp_connect_start(addr: std.sys.SocketAddr) -> std.os.TcpConnectStart needs { std.os.Libc } fails { std.os.Errno }
3758: const std.os.UNIX_PATH_MAX: u64 = match std.os.target() { .Linux => 107, .MacOs => 103, .Windows | .Wasm => 0 }
3806: fn std.FieldPatch.apply<T>(move p: FieldPatch<T>, mut target: Option<T>)
3852: fn std.path.resolve_start_in(flavor: PathFlavor, base: str, path: str) -> ResolveWalk
3853: fn std.path.resolve_start(base: str, path: str) -> ResolveWalk
3855: fn std.path.resolve_link(mut w: ResolveWalk, target: str, raw_path: str,) fails { std.sys.IoError }
3900: fn std.path.OsPath.starts_with_bytes(p: OsPath, prefix: [u8]) -> bool
3930: struct std.perf.RusageDelta { peak_rss_bytes: Option<u64>, minor_faults: u64, major_faults: u64, voluntary_csw: u64, involuntary_csw: u64, user_ns: u64 = 0u64, sys_ns: u64 = 0u64 }
3978: struct std.perf.BenchConfig { target_batch_ns: u64 = 5_000_000u64, warmup_batches: u64 = 3u64, samples: u64 = 15u64, max_batch_iters: u64 = BENCH_MAX_FIXED_BATCH_ITERS, fixed_batch_iters: Option<u64> = Option<u64>.None, bytes_per_iter: Option<u64> = Option<u64>.None }
4224: struct std.sim.SimRangeLock { slot: u64, id: u64, start: u64, len: u64, exclusive: bool }
4232: enum std.sim.SimOp { Read { path: str }, Write { path: str, bytes: Vec<u8> }, List { path: str }, Stat { path: str }, Remove { path: str }, Rename { from: str, to: str }, Exchange { from: str, to: str }, Link { from: str, to: str }, Symlink { target: str, link: str }, SetTimes { path: str, atime: std.sys.FileTime, mtime: std.sys.FileTime, follow: bool }, CreateDir { path: str }, ReadLink { path: str }, Resolve { path: str }, Exists { path: str }, MakeDirAll { path: str }, RemoveTree { path: str }, Open { path: str, how: std.sys.OpenHow }, ReadSome { fd: i32 }, ReadSomeMax { fd: i32, max_bytes: u64 }, ReadAt { fd: i32, at: u64, len: u64 }, WriteAt { fd: i32, at: u64, bytes: Vec<u8> }, WriteFd { fd: i32, bytes: Vec<u8> }, Sync { fd: i32 }, SyncAs { fd: i32, mode: std.os.SyncMode }, OrderedVolatile, Lock { fd: i32, how: std.os.FlockMode }, StatFd { fd: i32 }, Truncate { fd: i32, len: u64 }, SetTimesFd { fd: i32, atime: std.sys.FileTime, mtime: std.sys.FileTime }, Close { fd: i32 }, Reset, Cut { at: u64, before: bool }, CutState, CutCrash { seed: u64 }, Dump }
4253: service std.sim.CutSweepTarget
4254: fn std.sim.CutSweepTarget.setup() fails { std.sys.IoError }
4255: fn std.sim.CutSweepTarget.run() fails { std.sys.IoError }
4256: fn std.sim.CutSweepTarget.verify() -> bool fails { std.sys.IoError }
4263: fn std.sim.sim_fs_cut_sweep() -> std.sim.CutSweep needs { std.sim.Disk, std.sim.CutSweepTarget } fails { std.sys.IoError }
4268: fn std.sim.mem_tree_copy_start(from: str, to: str, opts: std.sys.CopyOptions,) -> (std.sim.MemTreeCopy, std.sim.MemTreeCopyNeed) fails { std.sys.IoError }
4280: fn std.sim.mem_tree_symlink(mut fs: std.sim.MemTree, link_path: str, target: str) fails { std.sys.IoError }
4329: fn std.sim.NetCtrl.connect_start(_addr: std.sys.SocketAddr, _now_ns: u64, _force_timeout: bool, _delay_ns: u64) -> (i32, bool) fails { std.sys.IoError }
5293: const std.sys.EAI_BADFLAGS: i32 = dns_eai_for_os(std.os.target()).badflags
5294: const std.sys.EAI_NONAME: i32 = dns_eai_for_os(std.os.target()).noname
5295: const std.sys.EAI_AGAIN: i32 = dns_eai_for_os(std.os.target()).again
5296: const std.sys.EAI_FAIL: i32 = dns_eai_for_os(std.os.target()).fail_code
5297: const std.sys.EAI_NODATA: i32 = dns_eai_for_os(std.os.target()).nodata
5298: const std.sys.EAI_FAMILY: i32 = dns_eai_for_os(std.os.target()).family
5299: const std.sys.EAI_SOCKTYPE: i32 = dns_eai_for_os(std.os.target()).socktype
5300: const std.sys.EAI_SERVICE: i32 = dns_eai_for_os(std.os.target()).service
5301: const std.sys.EAI_MEMORY: i32 = dns_eai_for_os(std.os.target()).memory
5302: const std.sys.EAI_SYSTEM: i32 = dns_eai_for_os(std.os.target()).system
5303: const std.sys.EAI_OVERFLOW: i32 = dns_eai_for_os(std.os.target()).overflow
5413: fn std.sys.Fs.symlink(_target: str, link: str) fails { std.sys.IoError }
5542: enum std.os.FlockMode { Shared, SharedNonBlocking, Exclusive, ExclusiveNonBlocking, RangeShared { start: u64, len: u64 }, RangeExclusive { start: u64, len: u64 }, RangeTestExclusive { start: u64, len: u64 }, RangeUnlock { start: u64, len: u64 }, Unlock }
5610: fn std.os.replace_preserves_mode(target_os: u8, durability: std.os.Durability) -> bool
5618: fn std.remove_tree_target_in(flavor: std.path.PathFlavor, path: str) -> str fails { std.os.Errno }
5619: fn std.remove_tree_target(path: str) -> str fails { std.os.Errno }
5722: fn std.sys.Net.connect_start(addr: std.sys.SocketAddr) -> std.os.TcpConnectStart from {} fails { std.sys.IoError }
5801: fn std.sys.pal_watch_darwin_started_ns(ctx: std.sys.DarwinWatchCtx) -> i64 needs { std.sys.Fs }
5875: fn std.sys.win_decode_reparse_target(buf: [u8], len: u64) -> Option<str>
6110: struct std.sys.RunBudget { started: u64, limit_ns: u64 }
6394: fn std.sys.Uring.push_cancel_raw(mut u: std.sys.Uring, target_user_data: u64, user_data: u64) -> bool
6395: fn std.sys.Uring.push_cancel_recv(mut u: std.sys.Uring, target_user_data: u64, user_data: u64) -> bool
6396: fn std.sys.Uring.push_cancel_accept(mut u: std.sys.Uring, target_user_data: u64, user_data: u64) -> bool
6397: fn std.sys.Uring.push_cancel_send(mut u: std.sys.Uring, target_user_data: u64, user_data: u64) -> bool
6420: struct std.tape.Span { len_slot: u64, start: u64, end: u64 }
6447: fn std.Tape.mark(mut t: std.Tape, len_slot: u64, start: u64)
6454: fn std.parse_token_u64(token: str, start: u64, end: u64) -> u64 fails { std.Malformed, std.Overflow }
6546: fn std.test.make_dir_link_in(flavor: std.path.PathFlavor, link_path: str, target: str) needs { std.sys.Env, std.sys.Process } fails { std.sys.IoError }
6547: fn std.test.make_dir_link(link_path: str, target: str) needs { std.sys.Env, std.sys.Process } fails { std.sys.IoError }
6548: fn std.test.try_make_file_link_in(flavor: std.path.PathFlavor, link_path: str, target: str) -> bool needs { std.sys.Env, std.sys.Process } fails { std.sys.IoError }
6549: fn std.test.try_make_file_link(link_path: str, target: str) -> bool needs { std.sys.Env, std.sys.Process } fails { std.sys.IoError }
6615: fn std.test.MemFs.symlink(mut fs: MemFs, link_path: str, target: str) fails { std.sys.IoError }
6689: fn std.text.starts_with(s: str, prefix: str) -> bool
6695: fn std.text.trim_start(s: str) -> str
6696: fn std.text.trim_start_view(s: str) -> view str
6790: fn std.text.push_u64_pad_start(mut s: str, x: u64, width: u64, fill: std.text.Char)
6795: fn std.text.push_pad_start(mut s: str, x: str, width: u64, fill: std.text.Char)
6866: struct std.time.Timer { start_ns: u64 }
6867: fn std.time.Timer.start() -> std.time.Timer needs { std.sys.Clock }
6931: fn std.text.char_start_before(s: str, at: u64) -> u64 requires at > 0 && at <= s.len && s.is_char_boundary(at)
7033: fn std.buf.slice_u8(b: buf<u8>, start: u64, end: u64) -> [u8] = @intrinsic("buf_slice")
7034: fn std.buf.slice<T: ?Discard>(b: buf<T>, start: u64, end: u64) -> [T] = @intrinsic("buf_slice")
7035: fn std.buf.slice_u8_mut(mut b: buf<u8>, start: u64, end: u64) -> [u8] = @intrinsic("buf_slice_mut")
7036: fn std.buf.slice_mut<T>(mut b: buf<T>, start: u64, end: u64) -> [T] = @intrinsic("buf_slice_mut")
````
## 6. Verification Ledger
### 6.1 Zeilen-/Zeichen-Zählung je Quelle (ab Platte nachgezählt)
| Datei | Zeilen | Zeichen |
|---|---|---|
| `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/words.rs` | 657 | 25954 |
| `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/mod.rs` | 1116 | 47999 |
| `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/segment.rs` | 141 | 5258 |
| `/home/leon211/Projects/cua-agent-turbo/ui/src/settings.rs` | 200 | 7824 |
| `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/piper.rs` | 460 | 21085 |
| `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/speak.rs` | 1106 | 53016 |
| `/home/leon211/Projects/cua-agent-turbo/ui/src/voice/stt.rs` | 326 | 12936 |
| `/home/leon211/Projects/cua-agent-turbo/ui/src/voices.rs` | 178 | 6089 |
| `/home/leon211/Projects/cua-agent-turbo/ui/src/models.rs` | 1400 | 64768 |
| `/home/leon211/Projects/cua-agent-turbo/ui/src/management.rs` | 383 | 15239 |
| `/home/leon211/Projects/cua-agent-turbo/agent/src/instant.ts` | 130 | 10250 |
| `/home/leon211/Projects/cua-agent-turbo/agent/test/instant.test.ts` | 307 | 18992 |
| `/home/leon211/Projects/cua-agent-turbo/agent/src/mcp.ts` | 149 | 8715 |
| `/home/leon211/Projects/cua-agent-turbo/agent/src/cli.ts` | 136 | 6779 |
| `/home/leon211/Projects/cua-agent-turbo/agent/src/control.ts` | 98 | 4845 |
| `/home/leon211/Projects/cua-agent-turbo/agent/src/mcp-jobs.ts` | 211 | 9448 |
| `/home/leon211/Projects/cua-agent-turbo/agent/test/mcp.test.ts` | 355 | 20370 |
| `/home/leon211/Projects/cua-agent-turbo/agent/test/cli.test.ts` | 200 | 13598 |
| `/home/leon211/Projects/cua-agent-turbo/agent/test/control.test.ts` | 76 | 4128 |
| `/home/leon211/.blood/toolchains/v0.0.26/share/skill/std.sig` | 7181 | 531504 |
| `/home/leon211/.blood/toolchains/v0.0.26/share/skill/pkg.sig` | 19817 | 1574487 |

### 6.2 Geparste Eintragszahlen (Quelle vs. dieses Dokument)
- Wortlisten-Arrays geparst: 0 Konstanten, 0 Einträge (mit Duplikaten), 0 distinct; davon distinct im Dokument enthalten: **0/0**
- `VOICES`-`id`s geparst: 6 (`['de_DE-kerstin-low', 'de_DE-ramona-low', 'de_DE-eva_k-x_low', 'en_US-amy-medium', 'en_US-kristin-medium', 'en_GB-alba-medium']`); SHA-256 im VOICES-Block: 12; alle im Dokument: **12/12**
- STT-Modelle `id`s im Kopfbereich: ['parakeet', 'whisper-turbo', 'whisper-small', 'vad'] (3 Modelle + Silero-VAD-`name`); SHA-256: 4; alle im Dokument: **4/4**
- `COMMANDS`-Block: 27 Zeilen; `label:`-Werte geparst: 0 (`[]`)
- MCP `name:`-Werte in `mcp.ts`: 7 (`['stoop_run_task', 'stoop_task_status', 'stoop_cancel_task', 'stoop_kill', 'stoop_status', 'stoop_providers', 'stoop']`); `unlock`-Treffer in `mcp.ts`: 1
- Tests: `words.rs` 7 `#[test]`-Funktionen, `voice/mod.rs` 21
- Signatur-Trefferzahlen:
  - `mcp.*` in `std.sig`: 0
  - `mcp.*` in `pkg.sig`: 120
  - `mcp.stdio.*` in `std.sig`: 0
  - `mcp.stdio.*` in `pkg.sig`: 10
  - `audio.*` in `std.sig`: 0
  - `audio.*` in `pkg.sig`: 801
  - `std.sys.Process`: `spawn_io`/`spawn_stdin`/`spawn_stdout_raw`/`Process.Test` (+ `sys.Process`) in `std.sig`: 62
  - `std.sys.Process`: `spawn_io`/`spawn_stdin`/`spawn_stdout_raw`/`Process.Test` (+ `sys.Process`) in `pkg.sig`: 0
  - `std.crypto.Sha256` in `std.sig`: 19
  - `std.crypto.Sha256` in `pkg.sig`: 7
  - `std.sys.Env.arg` in `std.sig`: 3
  - `std.sys.Env.arg` in `pkg.sig`: 0
  - `std.sys.Env.var` in `std.sig`: 6
  - `std.sys.Env.var` in `pkg.sig`: 0
  - `std.sys.Fs.lstat` in `std.sig`: 1
  - `std.sys.Fs.lstat` in `pkg.sig`: 0
  - spike-normalize-unicode in `std.sig`: 8
  - spike-normalize-unicode in `pkg.sig`: 56
  - spike-tar-gzip-archive-decompress in `pkg.sig`: 737
  - spike-tar-gzip-archive-decompress in `std.sig`: 155
- `pw-record --list-containers`: Exit `0`, 27 Ausgabezeilen
### 6.3 `git status --short` (verbatim, nach dem ersten Schreiben)
bloody-stoop (`/home/leon211/.t3/projects/bloody-stoop`, HEAD kurz `b74bb2e` des stoop-Orakels zum Abgleich):
````text
?? docs/ETAPPE2_VOICE_UNIFY_TABLES.md
````
stoop-Orakel (`/home/leon211/Projects/cua-agent-turbo` @ `b74bb2e`):
````text
(clean — keine Ausgabe)
````

### 6.4 Temp-Dateien
Dieses Skript lief per stdin-Heredoc (`python3 - <<'PY' ... PY`), hat **keine** Temp-Datei angelegt (kein `tempfile`, keine Zwischendatei in `/tmp` oder sonstwo; einzige geschriebene Datei ist diese). `/tmp`-Namensvergleich (vorher vs. nachher, nur Namen, keine Inhalte gelesen): neu `[]`, verschwunden `[]` — beides wird vom Host-System/Betriebgetrieben, nicht von diesem Extraktionslauf (das Skript erzeugt unter `/tmp` nichts). Finale Dokument-SHA-256 wird nach dem Einbetten dieses Ledgers im Abschlussbericht genannt; `wc -l`/`wc -c` stehen in §6.2 des finalen Stands (Nachzählung durch den Orchestrator möglich).

