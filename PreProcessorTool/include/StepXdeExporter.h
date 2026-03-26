#pragma once

#include <QString>

#include "PreDoc.h"

class StepXdeExporter
{
public:
  struct Result
  {
    bool ok = false;
    QString error;
    bool usedFallback = false;
  };

  // Prefer STEPCAF (XDE). If it fails and allowFallback=true, try geometric STEP writer.
  Result exportFile(const PreDoc& doc, const QString& outStepPath, bool allowFallback = true) const;
};

