// Part BREP import + model refine: Part::TopoShape::importBrep (OCCT BRepTools reader, as used by
// Part.read()/Import of .brep files) followed by TopoShape::removeSplitter(), FreeCAD's
// ModelRefine face unifier (src/Mod/Part/App/modelRefine.cpp) that Refine=true runs on every
// Part/PartDesign feature, then the validity check.
#include <cstddef>
#include <cstdint>
#include <exception>
#include <sstream>
#include <string>

#include <Standard_Failure.hxx>

#include <Base/Exception.h>
#include <Mod/Part/App/TopoShape.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::istringstream in(std::string(reinterpret_cast<const char*>(data), size));
    try {
        Part::TopoShape shape;
        shape.importBrep(in);
        if (!shape.isNull()) {
            Part::TopoShape refined(shape.removeSplitter());
            (void)refined.isValid();
        }
    }
    catch (const Standard_Failure&) {
    }
    catch (const Base::Exception&) {
    }
    catch (const std::exception&) {
    }
    return 0;
}
