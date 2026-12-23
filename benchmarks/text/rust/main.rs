use std::{env, hint::black_box, time::Instant};

const NEEDLE: &str = "runtime::trace::<String>";

fn input(case: &str) -> String {
    let unit = match case {
        "text_find_short" => return format!("let x = {NEEDLE};\n"),
        "text_find_sparse" => "x",
        "text_find_dense" | "text_find_missing" => "runtime::trace::<Stryng> ",
        _ => panic!("unknown case"),
    };
    let prefix = 65536 - NEEDLE.len();
    let mut text = unit.repeat(prefix.div_ceil(unit.len()));
    text.truncate(prefix);
    if case != "text_find_missing" {
        text.push_str(NEEDLE);
    }
    text
}

fn search(text: &str) -> usize {
    text.find(NEEDLE).map_or(0, |i| i + 1)
}

fn main() {
    let args: Vec<_> = env::args().collect();
    if args[1] == "verify" {
        println!("{}", search(&input(&args[2])));
        return;
    }
    let text = input(&args[1]);
    let count: usize = args[2].parse().unwrap();
    let mut checksum = 0;
    let start = Instant::now();
    for _ in 0..count {
        checksum += search(black_box(text.as_str()));
    }
    println!("{count} {} {checksum}", start.elapsed().as_nanos());
}
