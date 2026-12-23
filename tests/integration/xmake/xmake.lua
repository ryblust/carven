includes(path.join(os.getenv("CARVEN_PREFIX"), "share", "xmake", "carven"))
set_languages("c++20")
set_targetdir("bin")

target("arithmetic")
    set_kind("static")
    add_files("crafts/math/bridge.cpp")

target("app")
    set_kind("binary")
    add_rules("carven")
    add_files("main.cv")
    add_deps("arithmetic")

target("host")
    set_kind("binary")
    add_rules("carven", {entry = false})
    add_files("library.cv", "host.cpp")

target("suite")
    set_kind("binary")
    add_rules("carven", {tests = true})
    add_files("library.cv", "checks/*.cv")
    add_tests("inline")

target("paths")
    set_kind("binary")
    add_rules("carven")
    add_files("paths.cv")
