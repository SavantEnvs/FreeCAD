// DXF (CDxfRead::DoRead, src/Mod/Import/App/dxf/dxf.cpp): FreeCAD's hand-written DXF reader used
// by the C++ DXF importer for user-opened .dxf files. A CDxfRead subclass with the base no-op entity
// callbacks drives the full parse (header, tables, blocks, entities). CDxfRead takes a path, so the
// input is written to a scratch file under $TMPDIR.
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <string>
#include <unistd.h>

#include <Base/Exception.h>
#include <Mod/Import/App/dxf/dxf.h>

#include "app_init.h"

// The walker reads CAM preferences and the DXF reader takes the GIL to resolve text encodings, so
// both need the application (parameters + Python) up, as in FreeCAD itself.
extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    fuzzInitApplication();
    return 0;
}

namespace
{
class FuzzDxfRead: public CDxfRead
{
public:
    explicit FuzzDxfRead(const std::string& path)
        : CDxfRead(path)
    {}
};
}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const char* tmp = getenv("TMPDIR");
    std::string path = std::string(tmp && *tmp ? tmp : "/tmp") + "/fuzz_dxf_XXXXXX.dxf";
    int fd = mkstemps(path.data(), 4);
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
    try {
        FuzzDxfRead reader(path);
        if (!reader.Failed()) {
            reader.DoRead(false);
        }
    }
    catch (const Base::Exception&) {
    }
    catch (const std::exception&) {
    }
    unlink(path.c_str());
    return 0;
}
