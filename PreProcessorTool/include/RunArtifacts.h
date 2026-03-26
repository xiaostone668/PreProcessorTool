#pragma once

#include <QString>
#include <QJsonObject>

class RunArtifacts
{
public:
  struct CreateResult
  {
    bool ok = false;
    QString error;
    QString runDir;
  };

  static CreateResult createRunDir(const QString& baseDir, const QString& inputPathStem);
  static bool writeTextFile(const QString& path, const QString& text, QString* outError = nullptr);
  static bool writeJsonFile(const QString& path, const QJsonObject& obj, QString* outError = nullptr);
};

