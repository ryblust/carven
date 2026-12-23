#[unsafe(no_mangle)]
pub unsafe extern "C" fn score_tags(data: *const u8, size: usize) -> usize {
    let values = unsafe { std::slice::from_raw_parts(data, size) };
    values
        .iter()
        .map(|value| match value {
            0 => 3,
            1 => 17,
            2 => 5,
            3 => 29,
            4 => 11,
            5 => 7,
            6 => 23,
            _ => 2,
        })
        .sum()
}
