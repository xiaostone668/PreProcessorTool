#include "RunArtifacts.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>

RunArtifacts::CreateResult RunArtifacts::createRunDir(const QString& baseDir, const QString& inputPathStem)
{
  CreateResult r;
  const QString ts = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
  const QString safeStem = inputPathStem.isEmpty() ? "model" : inputPathStem;
  const QString dir = QDir(baseDir).filePath(QString("%1_%2").arg(ts, safeStem));

  QDir d;
  if (!d.mkpath(dir)) {
    r.ok = false;
    r.error = QString("创建目录失败: %1").arg(dir);
    return r;
  }

  r.ok = true;
  r.runDir = dir;
  return r;
}

bool RunArtifacts::writeTextFile(const QString& path, const QString& text, QString* outError)
{
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
    if (outError) *outError = QString("无法写文件: %1").arg(path);
    return false;
  }
  f.write(text.toUtf8());
  return true;
}

bool RunArtifacts::writeJsonFile(const QString& path, const QJsonObject& obj, QString* outError)
{
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    if (outError) *outError = QString("无法写文件: %1").arg(path);
    return false;
  }
  QJsonDocument doc(obj);
  f.write(doc.toJson(QJsonDocument::Indented));
  return true;
}

