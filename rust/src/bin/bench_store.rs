use std::env;
use std::time::Instant;

use sumi_rs::store::NoteStore;

fn main() {
    let args: Vec<String> = env::args().collect();
    if args.len() < 3 {
        eprintln!("usage: sumi-bench <note-dir> <runs>");
        std::process::exit(2);
    }
    let runs: usize = args[2].parse().unwrap_or(1).max(1);
    let mut load_ms = Vec::with_capacity(runs);
    let mut search_ms = Vec::with_capacity(runs);
    let mut empty_ms = Vec::with_capacity(runs);
    let mut note_count = 0;
    let mut hits = 0;

    for _ in 0..runs {
        let mut store = NoteStore::new(&args[1]);
        let start = Instant::now();
        store.load().expect("load");
        load_ms.push(start.elapsed().as_secs_f64() * 1000.0);
        note_count = store.notes().len();

        let start = Instant::now();
        hits = store.search("設計").len();
        search_ms.push(start.elapsed().as_secs_f64() * 1000.0);

        let start = Instant::now();
        let all = store.search("").len();
        empty_ms.push(start.elapsed().as_secs_f64() * 1000.0);
        assert_eq!(all, note_count);
    }

    fn median(values: &mut [f64]) -> f64 {
        values.sort_by(|a, b| a.total_cmp(b));
        let middle = values.len() / 2;
        if values.len().is_multiple_of(2) {
            (values[middle - 1] + values[middle]) / 2.0
        } else {
            values[middle]
        }
    }

    println!(
        "{{\"notes\":{note_count},\"hits\":{hits},\"load_ms\":{:.3},\"search_ms\":{:.3},\"empty_search_ms\":{:.3}}}",
        median(&mut load_ms),
        median(&mut search_ms),
        median(&mut empty_ms)
    );
}
