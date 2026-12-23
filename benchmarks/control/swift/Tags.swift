@_cdecl("score_tags")
func scoreTags(_ data: UnsafePointer<UInt8>, _ size: Int) -> UInt {
    var count: UInt = 0
    for tag in UnsafeBufferPointer(start: data, count: size) {
        let score: UInt
        switch tag {
        case 0: score = 3
        case 1: score = 17
        case 2: score = 5
        case 3: score = 29
        case 4: score = 11
        case 5: score = 7
        case 6: score = 23
        default: score = 2
        }
        count &+= score
    }
    return count
}
