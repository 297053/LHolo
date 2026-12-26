add_rules("mode.debug", "mode.release")

option("levimc_repo")
    set_default("https://github.com/LiteLDev/xmake-repo.git")
    set_showmenu(true)
    set_description("Set the levimc-repo path or url")
option_end()

add_repositories("levimc-repo " .. (get_config("levimc_repo") or "https://github.com/LiteLDev/xmake-repo.git"))

add_requires("levilamina 26.60.*", {configs = {target_type = "client"}})
add_requires("levibuildscript")

if not has_config("vs_runtime") then
    set_runtimes("MD")
end

set_toolchains("clang-cl")

target("ViewSnap")
    add_rules("@levibuildscript/linkrule")
    add_rules("@levibuildscript/modpacker", {modVersion = "1.0.0"})
    add_shflags("/DELAYLOAD:bedrock_runtime.dll", {force = true})
    add_cxflags("/utf-8", "/W4", "/EHs")
    add_defines("NOMINMAX", "UNICODE")
    add_syslinks("user32", "delayimp")
    add_packages("levilamina")

    set_kind("shared")
    set_languages("c++20")

    add_files("src/**.cpp")
    add_includedirs("src")
