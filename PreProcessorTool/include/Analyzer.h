#pragma once

#include <QString>
#include <QJsonObject>

#include <TopoDS_Shape.hxx>

struct ShapeStats
{
  int solids = 0;
  int shells = 0;
  int faces = 0;
  int edges = 0;
  int vertices = 0;

  double tolMin = 0.0;
  double tolMax = 0.0;
  double tolAvg = 0.0;

  bool brepCheckValid = false;
};

class Analyzer
{
public:
  ShapeStats analyze(const TopoDS_Shape& shape) const;

  static QJsonObject toJson(const ShapeStats& s);
  static QString toMarkdown(const ShapeStats& s);
};

