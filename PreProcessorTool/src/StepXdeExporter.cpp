#include "StepXdeExporter.h"

#include <QFileInfo>

#include <STEPCAFControl_Writer.hxx>
#include <STEPControl_Writer.hxx>

#include <IFSelect_ReturnStatus.hxx>

#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>

static bool geometricFallbackWrite(const Handle(TDocStd_Document)& doc, const QString& outPath, QString* outErr)
{
  Handle(XCAFDoc_ShapeTool) shapeTool = XCAFDoc_DocumentTool::ShapeTool(doc->Main());
  if (shapeTool.IsNull()) {
    if (outErr) *outErr = "Fallback：XCAF ShapeTool 不可用";
    return false;
  }

  TDF_LabelSequence freeShapes;
  shapeTool->GetFreeShapes(freeShapes);
  if (freeShapes.Length() == 0) {
    if (outErr) *outErr = "Fallback：无 FreeShapes";
    return false;
  }

  // Export the assembly root as a shape (may be a compound)
  TopoDS_Shape rootShape = shapeTool->GetShape(freeShapes.Value(1));
  if (rootShape.IsNull()) {
    if (outErr) *outErr = "Fallback：根 shape 为空";
    return false;
  }

  STEPControl_Writer w;
  w.Transfer(rootShape, STEPControl_AsIs);
  IFSelect_ReturnStatus st = w.Write(outPath.toStdString().c_str());
  if (st != IFSelect_RetDone) {
    if (outErr) *outErr = QString("Fallback：STEP 写入失败: %1").arg(outPath);
    return false;
  }
  return true;
}

StepXdeExporter::Result StepXdeExporter::exportFile(const PreDoc& doc, const QString& outStepPath, bool allowFallback) const
{
  Result r;
  if (!doc.isValid()) {
    r.ok = false;
    r.error = "无有效 XDE 文档";
    return r;
  }

  try {
    STEPCAFControl_Writer writer;
    if (writer.Transfer(doc.doc())) {
      IFSelect_ReturnStatus st = writer.Write(outStepPath.toStdString().c_str());
      if (st == IFSelect_RetDone) {
        r.ok = true;
        return r;
      }
    }

    if (!allowFallback) {
      r.ok = false;
      r.error = QString("STEPCAF 写入失败: %1").arg(outStepPath);
      return r;
    }

    QString fbErr;
    if (geometricFallbackWrite(doc.doc(), outStepPath, &fbErr)) {
      r.ok = true;
      r.usedFallback = true;
      return r;
    }

    r.ok = false;
    r.error = QString("STEPCAF 写入失败，Fallback 也失败：%1").arg(fbErr);
    return r;
  } catch (...) {
    r.ok = false;
    r.error = "导出发生未知异常";
    return r;
  }
}

