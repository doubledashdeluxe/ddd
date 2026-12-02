pub trait Counter {
    const TOTAL: &str;
}

impl Counter for u64 {
    const TOTAL: &str = "Total";
}
