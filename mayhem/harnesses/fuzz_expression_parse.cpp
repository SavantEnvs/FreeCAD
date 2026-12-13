// FreeCAD expressions (App::Expression::parse, src/App/Expression.y/.l): the language of property
// expressions and spreadsheet cells, stored as text in every .FCStd document. Each input is parsed
// against an object of a live document (as the expression engine does), printed back
// (toString, what Document.xml stores) and evaluated.
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <string>
#include <unistd.h>

#include <CXX/Exception.hxx>
#include <App/Application.h>
#include <App/Document.h>
#include <App/DocumentObject.h>
#include <App/Expression.h>
#include <Base/Exception.h>

#include "app_init.h"

static App::DocumentObject* owner = nullptr;

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    fuzzInitApplication();
    // One document with one object owning the expressions, as in tests/src/App/Expression.cpp.
    App::Document* doc = App::GetApplication().newDocument("FuzzExpr", "FuzzExpr");
    owner = doc->addObject("App::VarSet", "VarSet");
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::string text(reinterpret_cast<const char*>(data), size);
    try {
        App::ExpressionPtr e(App::Expression::parse(owner, text));
        if (e) {
            (void)e->toString(true);
            App::ExpressionPtr v(e->eval());
            if (v) {
                (void)v->toString();
            }
        }
    }
    catch (const Base::Exception&) {
    }
    catch (const Py::Exception&) {
        PyErr_Clear();
    }
    catch (const std::exception&) {
    }
    return 0;
}
