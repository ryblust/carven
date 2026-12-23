@_cdecl("count_digits")
func countDigits(_ data: UnsafePointer<UInt8>, _ size: Int) -> UInt {
    var count: UInt = 0
    for byte in UnsafeBufferPointer(start: data, count: size) {
        count &+= byte &- 48 <= 9 ? 1 : 0
    }
    return count
}

@_cdecl("count_floats")
func countFloats(_ data: UnsafePointer<Float>, _ size: Int, _ threshold: Float) -> UInt {
    var count: UInt = 0
    for value in UnsafeBufferPointer(start: data, count: size) {
        count &+= value > threshold ? 1 : 0
    }
    return count
}
