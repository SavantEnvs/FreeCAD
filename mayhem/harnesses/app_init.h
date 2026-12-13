// One-time FreeCAD start-up shared by the harnesses whose code reads application state (parameters,
// the Python interpreter, documents): the same App::Application::init FreeCAD runs at launch and its
// own C++ tests run (tests/src/App/InitApplication.h). The user config/data dirs are pointed at a
// fresh scratch dir under $TMPDIR (FreeCAD's documented FREECAD_USER_HOME override), since $HOME may
// be read-only.
#pragma once
#include <array>
#include <cstdlib>
#include <string>
#include <unistd.h>

#include <App/Application.h>

inline void fuzzInitApplication()
{
    const char* tmp = getenv("TMPDIR");
    static std::string home = std::string(tmp && *tmp ? tmp : "/tmp") + "/fuzz_fchome_XXXXXX";
    if (mkdtemp(home.data())) {
        setenv("FREECAD_USER_HOME", home.c_str(), 1);
        setenv("XDG_CACHE_HOME", (home + "/cache").c_str(), 1);
        setenv("XDG_CONFIG_HOME", (home + "/config").c_str(), 1);
        setenv("XDG_DATA_HOME", (home + "/data").c_str(), 1);
    }
    static std::array<const char*, 1> argv {"FreeCAD"};
    App::Application::Config()["ExeName"] = "FreeCAD";
    App::Application::init(1, const_cast<char**>(argv.data()));
}
