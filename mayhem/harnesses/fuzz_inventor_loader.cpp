// Base::InventorLoader: FreeCAD's own OpenInventor ASCII reader (Coordinate3, Normal,
// IndexedFaceSet/FaceSet) used when importing .iv meshes.
#include <cstddef>
#include <cstdint>
#include <exception>
#include <sstream>
#include <string>

#include <Base/Builder3D.h>
#include <Base/Exception.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::istringstream in(std::string(reinterpret_cast<const char*>(data), size));
    try {
        Base::InventorLoader loader(in);
        if (loader.read() && loader.isValid()) {
            (void)loader.getPoints().size();
            (void)loader.getFaces().size();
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
