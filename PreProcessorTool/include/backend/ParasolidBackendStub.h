#pragma once

#include "IRepairBackend.h"

class ParasolidBackendStub final : public IRepairBackend
{
public:
  QString name() const override { return "ParasolidBackend"; }

  bool isAvailable(QString* reason = nullptr) const override
  {
    if (reason) {
      *reason = "未配置 Parasolid SDK/DLL/License（当前仅保留接口与协议，不影响 OCCT 路径）";
    }
    return false;
  }

  bool run(const QString& inputStepPath,
           const QString& outStepPath,
           const QJsonObject& params,
           QJsonObject* outReport,
           QString* outError) override
  {
    (void)inputStepPath;
    (void)outStepPath;
    (void)params;
    if (outReport) {
      QJsonObject rep;
      rep["ok"] = false;
      rep["backend"] = name();
      rep["message"] = "stub";
      *outReport = rep;
    }
    if (outError) {
      *outError = "Parasolid 后端未实现（stub）";
    }
    return false;
  }
};

