#pragma once

#include <QMainWindow>
#include <QDockWidget>
#include <QPlainTextEdit>
#include <QTreeWidget>

#include "OccViewWidget.h"
#include "PreDoc.h"
#include "StepXdeImporter.h"

class MainWindow : public QMainWindow
{
  Q_OBJECT

public:
  explicit MainWindow(QWidget* parent = nullptr);
  ~MainWindow() override = default;

private slots:
  void onOpenStep();
  void onAnalyze();
  void onRepair();
  void onVerify();
  void onSaveStepAs();

private:
  void setupUi();
  void setupMenu();
  void setupDocks();

  OccViewWidget*   m_view = nullptr;
  QDockWidget*     m_treeDock = nullptr;
  QTreeWidget*     m_tree = nullptr;
  QDockWidget*     m_logDock = nullptr;
  QPlainTextEdit*  m_log = nullptr;

  QString m_currentStepPath;
  PreDoc  m_doc;
  QVector<DisplayItem> m_displayItems;

  void logLine(const QString& s);
};

