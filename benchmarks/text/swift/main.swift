import Foundation

private let needle = Data("runtime::trace::<String>".utf8)

private func input(_ name: String) -> Data {
    let unit: String
    switch name {
    case "text_find_short":
        return Data("let x = ".utf8) + needle + Data(";\n".utf8)
    case "text_find_sparse":
        unit = "x"
    case "text_find_dense", "text_find_missing":
        unit = "runtime::trace::<Stryng> "
    default:
        fatalError("unknown case")
    }
    let prefix = 65536 - needle.count
    var text = Data(String(repeating: unit, count: prefix / unit.utf8.count + 1).utf8.prefix(prefix))
    if name != "text_find_missing" {
        text.append(needle)
    }
    return text
}

// Search the same bytes without Unicode normalization or grapheme indexing.
@inline(never)
private func search(_ text: Data) -> UInt64 {
    guard let match = text.range(of: needle) else { return 0 }
    return UInt64(match.lowerBound + 1)
}

let args = CommandLine.arguments
if args[1] == "verify" {
    print(search(input(args[2])))
} else {
    let text = input(args[1])
    let count = Int(args[2])!
    var checksum: UInt64 = 0
    let start = DispatchTime.now().uptimeNanoseconds
    for _ in 0..<count {
        checksum += search(text)
    }
    print(count, DispatchTime.now().uptimeNanoseconds - start, checksum)
}
