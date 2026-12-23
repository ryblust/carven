package main

import (
	"fmt"
	"os"
	"strconv"
	"strings"
	"time"
)

const needle = "runtime::trace::<String>"

func input(name string) string {
	var unit string
	switch name {
	case "text_find_short":
		return "let x = " + needle + ";\n"
	case "text_find_sparse":
		unit = "x"
	case "text_find_dense", "text_find_missing":
		unit = "runtime::trace::<Stryng> "
	default:
		panic("unknown case")
	}
	prefix := 65536 - len(needle)
	text := strings.Repeat(unit, prefix/len(unit)+1)[:prefix]
	if name == "text_find_missing" {
		return text
	}
	return text + needle
}

func main() {
	args := os.Args
	if args[1] == "verify" {
		fmt.Println(strings.Index(input(args[2]), needle) + 1)
		return
	}
	text := input(args[1])
	count, err := strconv.Atoi(args[2])
	if err != nil || count <= 0 {
		panic("invalid count")
	}
	var checksum uint64
	start := time.Now()
	for range count {
		checksum += uint64(strings.Index(text, needle) + 1)
	}
	fmt.Println(count, time.Since(start).Nanoseconds(), checksum)
}
