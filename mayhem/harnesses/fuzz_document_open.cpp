// FreeCAD project files (.FCStd): App::Application::openDocument reads the zip (zipios++),
// Document.xml through Base::XMLReader, restores every object/property/extension, the string
// hasher and element maps, then resolves links and the dependency graph. The input is written to a
// scratch .FCStd file under $TMPDIR because openDocument takes a path.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <string>
#include <unistd.h>

#include <App/Application.h>
#include <App/Document.h>
#include <Base/Exception.h>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    // FreeCAD creates its user config/data dirs at start-up; point them at a fresh scratch dir under
    // $TMPDIR (FreeCAD's documented FREECAD_USER_HOME override), since $HOME may be read-only.
    const char* tmp = getenv("TMPDIR");
    static std::string home = std::string(tmp && *tmp ? tmp : "/tmp") + "/fuzz_fchome_XXXXXX";
    if (mkdtemp(home.data())) {
        setenv("FREECAD_USER_HOME", home.c_str(), 1);
        setenv("XDG_CACHE_HOME", (home + "/cache").c_str(), 1);
        setenv("XDG_CONFIG_HOME", (home + "/config").c_str(), 1);
        setenv("XDG_DATA_HOME", (home + "/data").c_str(), 1);
    }
    // Same one-time start-up as FreeCAD's own C++ tests (tests/src/App/InitApplication.h).
    static std::array<const char*, 1> argv {"FreeCAD"};
    App::Application::Config()["ExeName"] = "FreeCAD";
    App::Application::init(1, const_cast<char**>(argv.data()));
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const char* tmp = getenv("TMPDIR");
    std::string path = std::string(tmp && *tmp ? tmp : "/tmp") + "/fuzz_doc_XXXXXX.FCStd";
    int fd = mkstemps(path.data(), 6);
    if (fd < 0) {
        return 0;
    }
    const uint8_t* p = data;
    size_t left = size;
    while (left > 0) {
        ssize_t n = write(fd, p, left);
        if (n <= 0) {
            break;
        }
        p += n;
        left -= static_cast<size_t>(n);
    }
    close(fd);
    App::Document* doc = nullptr;
    try {
        doc = App::GetApplication().openDocument(path.c_str());
    }
    catch (const Base::Exception&) {
    }
    catch (const std::exception&) {
    }
    // Close every document so the next input starts from the same empty application state.
    for (auto* d : App::GetApplication().getDocuments()) {
        App::GetApplication().closeDocument(d->getName());
    }
    (void)doc;
    unlink(path.c_str());
    return 0;
}
