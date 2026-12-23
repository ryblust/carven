#[path = "../../control/rust/kernel.rs"]
mod control;

#[unsafe(no_mangle)]
pub unsafe extern "C" fn count_digits(data: *const u8, size: usize) -> usize {
    // The native driver owns the input and supplies its exact initialized extent.
    let values = unsafe { std::slice::from_raw_parts(data, size) };
    values.iter().filter(|value| value.is_ascii_digit()).count()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn count_floats(data: *const f32, size: usize, threshold: f32) -> usize {
    let values = unsafe { std::slice::from_raw_parts(data, size) };
    values.iter().filter(|&&value| value > threshold).count()
}
