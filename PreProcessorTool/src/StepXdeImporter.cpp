#include "StepXdeImporter.h"

#include <QFileInfo>

#include <STEPCAFControl_Reader.hxx>

#include <TDataStd_Name.hxx>
#include <TDF_Tool.hxx>

#include <XCAFDoc_ColorTool.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>

#include <TopLoc_Location.hxx>
#include <TopoDS_Shape.hxx>

static bool tryGetGenColor(const Handle(XCAFDoc_ColorTool)& colorTool,
                           const TDF_Label& lab,
                           Quantity_Color& outColor)
{
  if (colorTool.IsNull()) return false;

  // Try instance color, then referred shape color.
  if (colorTool->GetColor(lab, XCAFDoc_ColorGen, outColor)) return true;

  TDF_Label ref;
  Handle(XCAFDoc_ShapeTool) shapeTool = XCAFDoc_DocumentTool::ShapeTool(lab.Root());
  if (!shapeTool.IsNull() && shapeTool->GetReferredShape(lab, ref)) {
    if (colorTool->GetColor(ref, XCAFDoc_ColorGen, outColor)) return true;
  }

  return false;
}

StepXdeImporter::Result StepXdeImporter::importFile(const QString& stepPath) const
{
  Result r;

  QFileInfo fi(stepPath);
  if (!fi.exists()) {
    r.ok = false;
    r.error = QString("文件不存在: %1").arg(stepPath);
    return r;
  }

  PreDoc pre;
  if (!pre.createEmptyXde()) {
    r.ok = false;
    r.error = "创建 XDE 文档失败";
    return r;
  }

  try {
    STEPCAFControl_Reader reader;

    IFSelect_ReturnStatus stat = reader.ReadFile(stepPath.toStdString().c_str());
    if (stat != IFSelect_RetDone) {
      r.ok = false;
      r.error = QString("STEP 读取失败: %1").arg(stepPath);
      return r;
    }

    const bool transferOk = reader.Transfer(pre.doc());
    if (!transferOk) {
      r.ok = false;
      r.error = "STEPCAF Transfer 失败（无法转换到 XDE 文档）";
      return r;
    }

    Handle(XCAFDoc_ShapeTool) shapeTool = XCAFDoc_DocumentTool::ShapeTool(pre.doc()->Main());
    Handle(XCAFDoc_ColorTool) colorTool = XCAFDoc_DocumentTool::ColorTool(pre.doc()->Main());

    if (shapeTool.IsNull()) {
      r.ok = false;
      r.error = "XCAF ShapeTool 不可用（可能缺少 TKXCAF/TKVCAF/TKLCAF 等库）";
      return r;
    }

    TDF_LabelSequence freeShapes;
    shapeTool->GetFreeShapes(freeShapes);
    if (freeShapes.Length() == 0) {
      r.ok = false;
      r.error = "未发现 FreeShapes（STEP 可能不包含可用几何/装配）";
      return r;
    }

    for (Standard_Integer i = 1; i <= freeShapes.Length(); ++i) {
      const TDF_Label& lab = freeShapes.Value(i);
      TopoDS_Shape sh = shapeTool->GetShape(lab);
      if (sh.IsNull()) continue;

      Handle(AIS_Shape) ais = new AIS_Shape(sh);

      Quantity_Color c;
      if (tryGetGenColor(colorTool, lab, c)) {
        ais->SetColor(c);
      }

      DisplayItem item;
      item.label = lab;
      item.ais = ais;
      r.items.push_back(item);
    }

    r.ok = true;
    r.preDoc = pre;
    return r;
  } catch (...) {
    r.ok = false;
    r.error = "导入发生未知异常";
    return r;
  }
}

QString StepXdeImporter::labelToString(const TDF_Label& lab)
{
  TCollection_AsciiString entry;
  TDF_Tool::Entry(lab, entry);
  return QString::fromLatin1(entry.ToCString());
}

QString StepXdeImporter::labelName(const TDF_Label& lab)
{
  Handle(TDataStd_Name) nameAttr;
  if (lab.FindAttribute(TDataStd_Name::GetID(), nameAttr) && !nameAttr.IsNull()) {
    const TCollection_ExtendedString& xs = nameAttr->Get();
    // OCCT ExtendedString stores UTF-16 on Windows (Standard_ExtCharacter),
    // which is not necessarily wchar_t. Convert via UTF-16 explicitly.
    return QString::fromUtf16(reinterpret_cast<const char16_t*>(xs.ToExtString()), xs.Length());
  }
  return QString();
}

