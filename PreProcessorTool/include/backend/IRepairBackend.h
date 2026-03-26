#pragma once

#include <QString>
#include <QJsonObject>

class IRepairBackend
{
public:
  virtual ~IRepairBackend() = default;

  virtual QString name() const = 0;
  virtual bool isAvailable(QString* reason = nullptr) const = 0;

  // For future extension: unify backend contract through file-based exchange.
  // inputStepPath/outStepPath can be the same file if backend supports in-place write.
  virtual bool run(const QString& inputStepPath,
                   const QString& outStepPath,
                   const QJsonObject& params,
                   QJsonObject* outReport,
                   QString* outError) = 0;
};

