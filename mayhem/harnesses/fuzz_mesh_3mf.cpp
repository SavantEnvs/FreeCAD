// 3MF mesh reader (MeshCore::MeshInput::Load3MF): zip container (zipios++), xerces DOM parse of
// 3D/3dmodel.model, build items, components and transforms.
#include <cstddef>
#include <cstdint>
#include <exception>
#include <sstream>
#include <string>

#include <xercesc/util/PlatformUtils.hpp>

#include <Base/Exception.h>
#include <Mod/Mesh/App/Core/MeshIO.h>
#include <Mod/Mesh/App/Core/MeshKernel.h>

// FreeCAD initializes xerces once at startup (App::Application::init); the 3MF reader relies on it.
extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    XERCES_CPP_NAMESPACE::XMLPlatformUtils::Initialize();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::istringstream in(std::string(reinterpret_cast<const char*>(data), size),
                          std::ios::in | std::ios::binary);
    MeshCore::MeshKernel kernel;
    MeshCore::MeshInput reader(kernel);
    try {
        if (reader.Load3MF(in)) {
            (void)kernel.CountFacets();
        }
    }
    catch (const Base::Exception&) {
    }
    catch (const std::exception&) {
    }
    return 0;
}
