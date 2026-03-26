#pragma once

#include <QString>
#include <QVector>

#include <AIS_InteractiveContext.hxx>
#include <AIS_Shape.hxx>
#include <Quantity_Color.hxx>

#include <TDF_Label.hxx>

#include "PreDoc.h"

struct DisplayItem
{
  TDF_Label label;
  Handle(AIS_Shape) ais;
};

class StepXdeImporter
{
public:
  struct Result
  {
    bool ok = false;
    QString error;
    PreDoc preDoc;
    QVector<DisplayItem> items;
  };

  Result importFile(const QString& stepPath) const;

private:
  static QString labelToString(const TDF_Label& lab);
  static QString labelName(const TDF_Label& lab);
};

