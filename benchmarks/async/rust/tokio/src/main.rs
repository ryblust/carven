use std::time::Instant;
use tokio::runtime::Builder;

async fn leaf<const DEFERRED: bool>(value: u64) -> u64 {
    if DEFERRED {
        tokio::task::yield_now().await;
    }
    value + 1
}

async fn direct<const DEFERRED: bool>(count: u64) -> u64 {
    let mut checksum = 0;
    for index in 0..count {
        checksum += leaf::<DEFERRED>((42 + index) % 1_048_576).await;
    }
    checksum
}

async fn stored<const DEFERRED: bool>(count: u64) -> u64 {
    let mut checksum = 0;
    for index in 0..count {
        let value = (42 + index) % 1_048_576;
        let pending = leaf::<DEFERRED>(value);
        let following = value + 1;
        checksum += pending.await + following;
    }
    checksum
}

async fn joined<const DEFERRED: bool>(count: u64) -> u64 {
    let mut checksum = 0;
    for index in 0..count {
        let value = (42 + index) % 1_048_576;
        let first = tokio::spawn(leaf::<DEFERRED>(value));
        let second = tokio::spawn(leaf::<DEFERRED>(value + 1));
        checksum += first.await.unwrap() + second.await.unwrap();
    }
    checksum
}

fn main() {
    let mut args = std::env::args().skip(1);
    let name = args.next().expect("workload name");
    let count = args
        .next()
        .expect("iteration count")
        .parse::<u64>()
        .unwrap();
    let runtime = Builder::new_current_thread().build().unwrap();
    runtime.block_on(async {
        let start = Instant::now();
        let checksum = match name.as_str() {
            "sync" => (0..count).map(|index| (42 + index) % 1_048_576 + 1).sum(),
            "ready" => direct::<false>(count).await,
            "yield" => direct::<true>(count).await,
            "stored" => stored::<false>(count).await,
            "stored_yield" => stored::<true>(count).await,
            "join2_ready" => joined::<false>(count).await,
            "join2_yield" => joined::<true>(count).await,
            _ => panic!("unknown workload"),
        };
        let elapsed = start.elapsed().as_nanos();
        println!("{count} {elapsed} {checksum}");
    });
}
