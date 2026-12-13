// ParameterManager::LoadDocument: the user.cfg/system.cfg XML (and imported preference packs) parsed
// with xerces into the FCParamGroup tree, then walked like the preference code does.
#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>

#include <xercesc/framework/MemBufInputSource.hpp>

#include <Base/Exception.h>
#include <Base/Parameter.h>

static void walk(const Base::Reference<ParameterGrp>& grp, int depth)
{
    if (depth > 64) {
        return;
    }
    (void)grp->GetBoolMap();
    (void)grp->GetIntMap();
    (void)grp->GetUnsignedMap();
    (void)grp->GetFloatMap();
    (void)grp->GetASCIIMap();
    for (auto& sub : grp->GetGroups()) {
        walk(sub, depth + 1);
    }
}

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    ParameterManager::Init();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    try {
        Base::Reference<ParameterManager> mgr = ParameterManager::Create();
        XERCES_CPP_NAMESPACE::MemBufInputSource src(data, size, "fuzz");
        if (mgr->LoadDocument(src) == 1) {
            walk(Base::Reference<ParameterGrp>(mgr), 0);
        }
    }
    catch (const Base::Exception&) {
    }
    catch (const std::exception&) {
    }
    return 0;
}
