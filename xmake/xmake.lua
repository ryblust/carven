local directory = os.scriptdir()

rule("carven.build")
    set_extensions(".cv")

    before_prepare_files(function (target)
        local options = import("core.base.option")
        local json = import("core.base.json")
        local prefix = path.absolute("../../..", directory)
        local compiler = path.join(prefix, "bin", os.host() == "windows" and "carven.exe" or "carven")
        local output = path.absolute(path.join(target:autogendir(), "rules", "carven"), os.projectdir())
        local argv = {"compile", "-o", output}

        local tests = target:extraconf("rules", "carven", "tests")
        local entry = target:extraconf("rules", "carven", "entry")
        assert(type(tests) ~= "table",
            "carven: embedded test runners are unsupported; use a separate binary with tests = true")
        assert(tests == nil or type(tests) == "boolean", "carven: tests must be a boolean")
        assert(entry == nil or type(entry) == "boolean", "carven: entry must be a boolean")
        if entry == nil then entry = target:kind() == "binary" end
        if tests then
            assert(entry and target:kind() == "binary", "carven: tests require a binary with a generated entry")
            table.insert(argv, "--tests")
        elseif not entry then
            table.insert(argv, "--no-entry")
        end

        local roots = {}
        for _, source in ipairs(target:sourcefiles()) do
            if path.extension(source) == ".cv" then table.insert(roots, source) end
        end
        assert(#roots > 0, "carven: no .cv roots for " .. target:name())
        table.sort(roots)
        table.join2(argv, roots)
        if options.get("dry-run") then
            print(os.args(table.join(compiler, argv)))
            return
        end

        -- Carven owns product reuse and reports the native inputs for these roots.
        os.vexecv(compiler, argv, {curdir = os.projectdir()})
        local inputs = assert(json.loadfile(path.join(output, "manifest.json")))
        assert(not tests or inputs.test_runner, "carven: missing generated test runner")
        target:add("files", inputs.native_sources)
        for _, dir in ipairs(inputs.include_dirs) do
            if os.isdir(dir) then target:add("includedirs", dir, {public = true}) end
        end
        for _, group in ipairs(inputs.system_libraries) do
            local platform = group.platform
            if platform == "all" or target:is_plat(platform)
                or platform == "windows" and target:is_plat("mingw")
                or platform == "macos" and target:is_plat("macosx") then
                target:add("syslinks", group.libraries, {public = true})
            end
        end
    end)

rule("carven")
    add_deps("carven.build", "c++")
