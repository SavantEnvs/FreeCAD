// Mesh file readers (MeshCore::MeshInput::LoadFormat): STL (ascii/binary), OBJ, OFF, PLY, SMF,
// Inventor, Nastran and FreeCAD's own binary mesh format. The first input byte picks the format,
// the rest is the file content, exactly as Mesh.read()/Mesh::Importer feed an opened file.
#include <cstddef>
#include <cstdint>
#include <exception>
#include <sstream>
#include <string>

#include <Base/Exception.h>
#include <Mod/Mesh/App/Core/MeshIO.h>
#include <Mod/Mesh/App/Core/MeshKernel.h>

#include "app_init.h"

// The OBJ reader converts `mtllib` and group names with Base::Tools::escapedUnicodeToUtf8, which
// takes the Python GIL, so the application (and its interpreter) must be up, as in FreeCAD itself.
extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    fuzzInitApplication();
    return 0;
}

static const MeshCore::MeshIO::Format kFormats[] = {
    MeshCore::MeshIO::BMS, MeshCore::MeshIO::ASTL, MeshCore::MeshIO::BSTL, MeshCore::MeshIO::STL,
    MeshCore::MeshIO::OBJ, MeshCore::MeshIO::SMF,  MeshCore::MeshIO::OFF,  MeshCore::MeshIO::PLY,
    MeshCore::MeshIO::IV,  MeshCore::MeshIO::NAS,
};

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) {
        return -1;
    }
    MeshCore::MeshIO::Format fmt = kFormats[data[0] % (sizeof(kFormats) / sizeof(kFormats[0]))];
    std::istringstream in(std::string(reinterpret_cast<const char*>(data + 1), size - 1),
                          std::ios::in | std::ios::binary);
    MeshCore::MeshKernel kernel;
    MeshCore::Material mat;
    MeshCore::MeshInput reader(kernel, &mat);
    try {
        if (reader.LoadFormat(in, fmt)) {
            (void)kernel.CountFacets();
            (void)kernel.GetBoundBox();
        }
    }
    catch (const Base::Exception&) {
    }
    catch (const std::exception&) {
    }
    catch (const std::string&) {  // Base::InventorLoader signals malformed data by throwing a string
    }
    return 0;
}
