// Base::Quantity::parse: the flex/bison quantity/unit grammar used for every length/angle/... string
// stored in documents and typed by users, then formatting through the active units schema.
#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>

#include <Base/Exception.h>
#include <Base/Quantity.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::string s(reinterpret_cast<const char*>(data), size);
    try {
        Base::Quantity q = Base::Quantity::parse(s);
        (void)q.getUserString();
        (void)q.getUnit().getString();
    }
    catch (const Base::Exception&) {
    }
    catch (const std::exception&) {
    }
    return 0;
}
