#include "Analyzer.h"

#include <limits>

#include <BRepCheck_Analyzer.hxx>
#include <BRep_Tool.hxx>
#include <TopAbs.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopTools_IndexedMapOfShape.hxx>

static void computeToleranceStats(const TopoDS_Shape& shape,
                                  double& outMin,
                                  double& outMax,
                                  double& outAvg)
{
  double minTol = std::numeric_limits<double>::infinity();
  double maxTol = 0.0;
  double sumTol = 0.0;
  int n = 0;

  // Vertices
  for (TopExp_Explorer exp(shape, TopAbs_VERTEX); exp.More(); exp.Next()) {
    const TopoDS_Vertex v = TopoDS::Vertex(exp.Current());
    const double t = BRep_Tool::Tolerance(v);
    minTol = std::min(minTol, t);
    maxTol = std::max(maxTol, t);
    sumTol += t;
    ++n;
  }

  // Edges
  for (TopExp_Explorer exp(shape, TopAbs_EDGE); exp.More(); exp.Next()) {
    const TopoDS_Edge e = TopoDS::Edge(exp.Current());
    const double t = BRep_Tool::Tolerance(e);
    minTol = std::min(minTol, t);
    maxTol = std::max(maxTol, t);
    sumTol += t;
    ++n;
  }

  // Faces
  for (TopExp_Explorer exp(shape, TopAbs_FACE); exp.More(); exp.Next()) {
    const TopoDS_Face f = TopoDS::Face(exp.Current());
    const double t = BRep_Tool::Tolerance(f);
    minTol = std::min(minTol, t);
    maxTol = std::max(maxTol, t);
    sumTol += t;
    ++n;
  }

  if (n == 0) {
    outMin = 0.0;
    outMax = 0.0;
    outAvg = 0.0;
    return;
  }

  outMin = std::isfinite(minTol) ? minTol : 0.0;
  outMax = maxTol;
  outAvg = sumTol / static_cast<double>(n);
}

ShapeStats Analyzer::analyze(const TopoDS_Shape& shape) const
{
  ShapeStats s;
  if (shape.IsNull()) return s;

  TopTools_IndexedMapOfShape solidMap, shellMap, faceMap, edgeMap, vertexMap;
  TopExp::MapShapes(shape, TopAbs_SOLID, solidMap);
  TopExp::MapShapes(shape, TopAbs_SHELL, shellMap);
  TopExp::MapShapes(shape, TopAbs_FACE, faceMap);
  TopExp::MapShapes(shape, TopAbs_EDGE, edgeMap);
  TopExp::MapShapes(shape, TopAbs_VERTEX, vertexMap);

  s.solids = solidMap.Extent();
  s.shells = shellMap.Extent();
  s.faces = faceMap.Extent();
  s.edges = edgeMap.Extent();
  s.vertices = vertexMap.Extent();

  computeToleranceStats(shape, s.tolMin, s.tolMax, s.tolAvg);

  try {
    BRepCheck_Analyzer chk(shape, Standard_False);
    s.brepCheckValid = chk.IsValid();
  } catch (...) {
    s.brepCheckValid = false;
  }

  return s;
}

QJsonObject Analyzer::toJson(const ShapeStats& s)
{
  QJsonObject o;
  o["solids"] = s.solids;
  o["shells"] = s.shells;
  o["faces"] = s.faces;
  o["edges"] = s.edges;
  o["vertices"] = s.vertices;
  o["brepCheckValid"] = s.brepCheckValid;
  o["tolMin"] = s.tolMin;
  o["tolMax"] = s.tolMax;
  o["tolAvg"] = s.tolAvg;
  return o;
}

QString Analyzer::toMarkdown(const ShapeStats& s)
{
  QString md;
  md += "## 几何诊断报告\n\n";
  md += QString("- BRepCheck 通过: **%1**\n").arg(s.brepCheckValid ? "YES" : "NO");
  md += "\n## 拓扑统计\n\n";
  md += QString("- Solids: %1\n").arg(s.solids);
  md += QString("- Shells: %1\n").arg(s.shells);
  md += QString("- Faces: %1\n").arg(s.faces);
  md += QString("- Edges: %1\n").arg(s.edges);
  md += QString("- Vertices: %1\n").arg(s.vertices);
  md += "\n## 容差统计（Vertex/Edge/Face）\n\n";
  md += QString("- min: %1\n").arg(s.tolMin, 0, 'g', 12);
  md += QString("- max: %1\n").arg(s.tolMax, 0, 'g', 12);
  md += QString("- avg: %1\n").arg(s.tolAvg, 0, 'g', 12);
  md += "\n";
  return md;
}

