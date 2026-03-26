#include "PreDoc.h"

#include <XCAFApp_Application.hxx>

void PreDoc::clear()
{
  m_doc.Nullify();
}

bool PreDoc::createEmptyXde()
{
  try {
    Handle(XCAFApp_Application) app = XCAFApp_Application::GetApplication();
    if (app.IsNull()) return false;

    Handle(TDocStd_Document) doc;
    app->NewDocument("MDTV-XCAF", doc);
    if (doc.IsNull()) return false;

    m_doc = doc;
    return true;
  } catch (...) {
    return false;
  }
}

