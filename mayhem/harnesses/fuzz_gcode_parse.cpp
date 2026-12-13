// CAM G-code (Path::Toolpath::setFromGCode / Path::Command::setFromGCode, src/Mod/CAM/App): the
// parser behind importing .gcode/.nc files and Path.Path("<gcode>"). Each input is parsed, printed
// back as G-code and walked for its length and bounding box.
#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>

#include <Base/Exception.h>
#include <Mod/CAM/App/Path.h>

#include "app_init.h"

// The walker reads CAM preferences and the DXF reader takes the GIL to resolve text encodings, so
// both need the application (parameters + Python) up, as in FreeCAD itself.
extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    fuzzInitApplication();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::string text(reinterpret_cast<const char*>(data), size);
    try {
        Path::Toolpath path;
        path.setFromGCode(text);
        (void)path.toGCode();
        (void)path.getLength();
        (void)path.getBoundBox();
    }
    catch (const Base::Exception&) {
    }
    catch (const std::exception&) {
    }
    return 0;
}
