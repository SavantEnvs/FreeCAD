// App::Metadata(rawData): the package.xml parser the Addon Manager runs on metadata downloaded from
// addon repositories (xerces DOM, dependency/content/version parsing).
#include <cstddef>
#include <cstdint>
#include <exception>
#include <string>

#include <xercesc/dom/DOMException.hpp>
#include <xercesc/sax/SAXException.hpp>
#include <xercesc/util/PlatformUtils.hpp>
#include <xercesc/util/XMLException.hpp>

#include <App/Metadata.h>
#include <Base/Exception.h>

// FreeCAD initializes xerces once at startup (App::Application::init); Metadata(rawData) builds a
// MemBufInputSource before its own Initialize() call, so do the startup step here.
extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    XERCES_CPP_NAMESPACE::XMLPlatformUtils::Initialize();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    try {
        App::Metadata md(std::string(reinterpret_cast<const char*>(data), size));
        (void)md.name();
        (void)md.version().str();
        (void)md.depend().size();
        for (auto& item : md.content()) {
            (void)item.second.name();
        }
    }
    catch (const Base::Exception&) {
    }
    catch (const std::exception&) {
    }
    // Metadata.cpp: "Any exception thrown by the XML code propagates out and prevents object creation"
    catch (const XERCES_CPP_NAMESPACE::XMLException&) {
    }
    catch (const XERCES_CPP_NAMESPACE::DOMException&) {
    }
    catch (const XERCES_CPP_NAMESPACE::SAXException&) {
    }
    return 0;
}
