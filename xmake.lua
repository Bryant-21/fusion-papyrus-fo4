
includes("lib/commonlibf4")
includes("extern/fusion-framework-fo4/xmake.lua")

set_project("FusionPapyrus")
local fusionpapyrus_version = "4.0.0"
set_version(fusionpapyrus_version)
set_languages("c++23")
set_encodings("utf-8")
set_warnings("allextra")

add_rules("mode.debug", "mode.releasedbg")
add_rules("plugin.vsxmake.autoupdate")
set_defaultmode("releasedbg")

add_requires("spdlog v1.16.0", { configs = { header_only = false, wchar = true, std_format = true } })
add_requires("toml11 v4.4.0", "nlohmann_json")

target("FusionPapyrus")
    add_rules("commonlibf4.plugin", {
        name = "FusionPapyrus",
        author = "B21",
        description = "Papyrus functions from other Bethesda games, namespaced per game (Fusion:FO76, ...)"
    })
    set_basename("FusionPapyrus")
    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src")
    add_includedirs("include")
    fusionframework_use()
    fusionui_use()
    fusionframework_use_config()
    add_rules("utils.bin2c", { extensions = { ".toml" } })
    add_files("FusionPapyrus.toml")
    add_packages("spdlog")
    add_packages("toml11", "nlohmann_json")
    add_syslinks("bcrypt")
    add_defines("COMMONLIB_RUNTIMECOUNT=3")
    add_defines('FUSIONPAPYRUS_VERSION="' .. fusionpapyrus_version .. '"')
    set_pcxxheader("src/pch.h")
    add_shflags("/PDBALTPATH:FusionPapyrus.pdb", { force = true })
    add_shflags("/PDBSTRIPPED:$(builddir)/FusionPapyrus.stripped.pdb", { force = true })

    after_build(function (target)
        local plugin_dir = path.join(os.projectdir(), "F4SE/Plugins")
        os.mkdir(plugin_dir)
        os.cp(target:targetfile(), plugin_dir)
        os.cp(path.join(os.projectdir(), "FusionPapyrus.toml"), plugin_dir)
        if os.isdir(path.join(os.projectdir(), "assets/translations")) then os.cp(path.join(os.projectdir(), "assets/translations/FusionPapyrus_*.txt"), plugin_dir) end
        if os.isfile(target:symbolfile()) then
            os.cp(target:symbolfile(), plugin_dir)
        end
    end)

