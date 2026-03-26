#pragma once

#include <QString>
#include <QVector>

#include <TopoDS_Shape.hxx>
#include <TDF_Label.hxx>

#include "PreDoc.h"
#include "StepXdeImporter.h"

class RepairPipeline
{
public:
  struct Params
  {
    double shapeFixPrecision = 1.0e-4;
    double sewingTolerance = 1.0e-3;
  };

  struct Result
  {
    bool ok = false;
    QString error;
    int processed = 0;
  };

  Result run(PreDoc& doc, QVector<DisplayItem>& items, const Params& p) const;
};

