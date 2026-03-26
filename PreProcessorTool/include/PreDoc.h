#pragma once

#include <QString>

#include <TDocStd_Document.hxx>
#include <TDF_Label.hxx>

class PreDoc
{
public:
  PreDoc() = default;

  bool isValid() const { return !m_doc.IsNull(); }
  Handle(TDocStd_Document) doc() const { return m_doc; }

  void clear();

  bool createEmptyXde();

private:
  Handle(TDocStd_Document) m_doc;
};

