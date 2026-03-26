#include "RepairPipeline.h"

#include <BRepBuilderAPI_Sewing.hxx>
#include <ShapeFix_Shape.hxx>

#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>

RepairPipeline::Result RepairPipeline::run(PreDoc& doc, QVector<DisplayItem>& items, const Params& p) const
{
  Result r;
  if (!doc.isValid()) {
    r.ok = false;
    r.error = "无有效 XDE 文档";
    return r;
  }

  Handle(XCAFDoc_ShapeTool) shapeTool = XCAFDoc_DocumentTool::ShapeTool(doc.doc()->Main());
  if (shapeTool.IsNull()) {
    r.ok = false;
    r.error = "XCAF ShapeTool 不可用";
    return r;
  }

  for (auto& it : items) {
    TopoDS_Shape sh = shapeTool->GetShape(it.label);
    if (sh.IsNull()) continue;

    // Step 1: ShapeFix
    Handle(ShapeFix_Shape) fixer = new ShapeFix_Shape(sh);
    fixer->SetPrecision(p.shapeFixPrecision);
    fixer->SetMinTolerance(p.shapeFixPrecision * 0.1);
    fixer->SetMaxTolerance(p.shapeFixPrecision * 10.0);
    fixer->Perform();
    TopoDS_Shape fixed = fixer->Shape();
    if (fixed.IsNull()) continue;

    // Step 2: Sewing
    BRepBuilderAPI_Sewing sewing(p.sewingTolerance);
    sewing.Add(fixed);
    sewing.Perform();
    TopoDS_Shape sewn = sewing.SewedShape();
    if (!sewn.IsNull()) {
      fixed = sewn;
    }

    // Write back into XDE label (best-effort; keeps label identity)
    shapeTool->SetShape(it.label, fixed);

    // Update display shape
    if (!it.ais.IsNull()) {
      it.ais->SetShape(fixed);
    }

    ++r.processed;
  }

  r.ok = true;
  return r;
}

