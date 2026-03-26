#include "MainWindow.h"

#include <QAction>
#include <QFileDialog>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>

#include <QDir>
#include <QFileInfo>

#include "StepXdeImporter.h"
#include "Analyzer.h"
#include "RunArtifacts.h"
#include "RepairPipeline.h"
#include "StepXdeExporter.h"

#include <TCollection_AsciiString.hxx>
#include <TDF_Tool.hxx>

MainWindow::MainWindow(QWidget* parent)
  : QMainWindow(parent)
{
  setupUi();
}

void MainWindow::setupUi()
{
  m_view = new OccViewWidget(this);
  setCentralWidget(m_view);

  setupMenu();
  setupDocks();

  statusBar()->showMessage(tr("就绪"));
  setWindowTitle(tr("PreProcessorTool"));
}

void MainWindow::setupMenu()
{
  auto* fileMenu = menuBar()->addMenu(tr("文件(&F)"));
  auto* openAct = new QAction(tr("打开STEP(&O)..."), this);
  openAct->setShortcut(QKeySequence::Open);
  connect(openAct, &QAction::triggered, this, &MainWindow::onOpenStep);
  fileMenu->addAction(openAct);

  auto* saveAct = new QAction(tr("导出STEP(&E)..."), this);
  saveAct->setShortcut(QKeySequence::Save);
  connect(saveAct, &QAction::triggered, this, &MainWindow::onSaveStepAs);
  fileMenu->addAction(saveAct);

  auto* analyzeAct = new QAction(tr("诊断(&A)"), this);
  analyzeAct->setShortcut(QKeySequence("Ctrl+A"));
  connect(analyzeAct, &QAction::triggered, this, &MainWindow::onAnalyze);
  fileMenu->addAction(analyzeAct);

  auto* repairAct = new QAction(tr("修复(一键)(&R)"), this);
  repairAct->setShortcut(QKeySequence("Ctrl+R"));
  connect(repairAct, &QAction::triggered, this, &MainWindow::onRepair);
  fileMenu->addAction(repairAct);

  auto* verifyAct = new QAction(tr("验证(&V)"), this);
  verifyAct->setShortcut(QKeySequence("Ctrl+V"));
  connect(verifyAct, &QAction::triggered, this, &MainWindow::onVerify);
  fileMenu->addAction(verifyAct);

  fileMenu->addSeparator();
  auto* exitAct = new QAction(tr("退出(&X)"), this);
  exitAct->setShortcut(QKeySequence::Quit);
  connect(exitAct, &QAction::triggered, this, &QWidget::close);
  fileMenu->addAction(exitAct);
}

void MainWindow::setupDocks()
{
  m_treeDock = new QDockWidget(tr("装配树"), this);
  m_tree = new QTreeWidget(m_treeDock);
  m_tree->setHeaderLabels({tr("名称"), tr("Label")});
  m_treeDock->setWidget(m_tree);
  addDockWidget(Qt::LeftDockWidgetArea, m_treeDock);

  m_logDock = new QDockWidget(tr("日志"), this);
  m_log = new QPlainTextEdit(m_logDock);
  m_log->setReadOnly(true);
  m_logDock->setWidget(m_log);
  addDockWidget(Qt::BottomDockWidgetArea, m_logDock);
}

void MainWindow::logLine(const QString& s)
{
  if (!m_log) return;
  m_log->appendPlainText(s);
}

void MainWindow::onOpenStep()
{
  const QString path = QFileDialog::getOpenFileName(
    this, tr("打开STEP文件"), QString(), tr("STEP Files (*.step *.stp)"));
  if (path.isEmpty()) return;

  m_currentStepPath = path;
  logLine(tr("选择文件: %1").arg(path));
  statusBar()->showMessage(tr("正在导入（XDE）..."));

  StepXdeImporter importer;
  auto result = importer.importFile(path);
  if (!result.ok) {
    logLine(tr("导入失败: %1").arg(result.error));
    statusBar()->showMessage(tr("导入失败"));
    QMessageBox::warning(this, tr("导入失败"), result.error);
    return;
  }

  m_doc = result.preDoc;
  m_displayItems = result.items;

  // Update tree (minimal: list free shapes)
  m_tree->clear();
  for (const auto& it : m_displayItems) {
    QTreeWidgetItem* node = new QTreeWidgetItem();
    node->setText(0, tr("FreeShape"));
    // Label entry string is useful for debug; keep it even if name missing
    TCollection_AsciiString entry;
    TDF_Tool::Entry(it.label, entry);
    node->setText(1, QString::fromLatin1(entry.ToCString()));
    m_tree->addTopLevelItem(node);
  }

  // Display
  m_view->clearAll();
  auto ctx = m_view->context();
  if (!ctx.IsNull()) {
    for (const auto& it : m_displayItems) {
      if (!it.ais.IsNull()) {
        ctx->Display(it.ais, Standard_False);
      }
    }
    ctx->UpdateCurrentViewer();
  }
  m_view->fitAll();

  logLine(tr("XDE 导入成功: FreeShapes=%1").arg(m_displayItems.size()));
  statusBar()->showMessage(tr("导入成功"));
}

void MainWindow::onAnalyze()
{
  if (!m_doc.isValid() || m_displayItems.isEmpty()) {
    QMessageBox::information(this, tr("提示"), tr("请先导入STEP文件"));
    return;
  }

  statusBar()->showMessage(tr("正在诊断..."));

  Analyzer analyzer;

  // MVP：对每个 FreeShape 分析，汇总到一个简单 report
  QJsonObject report;
  report["tool"] = "PreProcessorTool";
  report["inputStep"] = m_currentStepPath;

  QJsonObject itemsObj;
  int idx = 0;
  for (const auto& it : m_displayItems) {
    if (it.ais.IsNull()) continue;
    const TopoDS_Shape sh = it.ais->Shape();
    const ShapeStats st = analyzer.analyze(sh);

    TCollection_AsciiString entry;
    TDF_Tool::Entry(it.label, entry);
    QJsonObject one;
    one["label"] = QString::fromLatin1(entry.ToCString());
    one["stats"] = Analyzer::toJson(st);
    itemsObj[QString("freeShape_%1").arg(++idx)] = one;
  }
  report["freeShapes"] = itemsObj;

  // Prepare run dir
  const QString runsBase = QDir(QCoreApplication::applicationDirPath()).filePath("runs");
  QFileInfo fi(m_currentStepPath);
  auto runRes = RunArtifacts::createRunDir(runsBase, fi.completeBaseName());
  if (!runRes.ok) {
    QMessageBox::warning(this, tr("诊断失败"), runRes.error);
    statusBar()->showMessage(tr("诊断失败"));
    return;
  }

  QString err;
  const QString reportJsonPath = QDir(runRes.runDir).filePath("report.json");
  const QString reportMdPath = QDir(runRes.runDir).filePath("report.md");

  if (!RunArtifacts::writeJsonFile(reportJsonPath, report, &err)) {
    QMessageBox::warning(this, tr("写报告失败"), err);
    statusBar()->showMessage(tr("诊断失败"));
    return;
  }

  // Markdown: put a short summary plus the first shape stats
  QString md;
  md += "## PreProcessorTool 诊断报告\n\n";
  md += QString("- 输入: `%1`\n").arg(m_currentStepPath);
  md += QString("- FreeShapes: %1\n").arg(m_displayItems.size());
  md += QString("- 报告目录: `%1`\n\n").arg(runRes.runDir);
  md += "### 第一个 FreeShape（示例）\n\n";
  if (!m_displayItems.isEmpty() && !m_displayItems[0].ais.IsNull()) {
    md += Analyzer::toMarkdown(analyzer.analyze(m_displayItems[0].ais->Shape()));
  }

  if (!RunArtifacts::writeTextFile(reportMdPath, md, &err)) {
    QMessageBox::warning(this, tr("写报告失败"), err);
    statusBar()->showMessage(tr("诊断失败"));
    return;
  }

  logLine(tr("诊断完成。输出: %1").arg(runRes.runDir));
  statusBar()->showMessage(tr("诊断完成"));
}

void MainWindow::onRepair()
{
  if (!m_doc.isValid() || m_displayItems.isEmpty()) {
    QMessageBox::information(this, tr("提示"), tr("请先导入STEP文件"));
    return;
  }

  statusBar()->showMessage(tr("正在修复..."));
  logLine("开始修复流水线（ShapeFix + Sewing）...");

  RepairPipeline pipe;
  RepairPipeline::Params p;
  auto res = pipe.run(m_doc, m_displayItems, p);
  if (!res.ok) {
    QMessageBox::warning(this, tr("修复失败"), res.error);
    statusBar()->showMessage(tr("修复失败"));
    return;
  }

  // Refresh viewer
  auto ctx = m_view->context();
  if (!ctx.IsNull()) {
    ctx->RemoveAll(Standard_False);
    for (const auto& it : m_displayItems) {
      if (!it.ais.IsNull()) {
        ctx->Display(it.ais, Standard_False);
      }
    }
    ctx->UpdateCurrentViewer();
  }
  m_view->fitAll();

  logLine(tr("修复完成。处理 FreeShapes=%1").arg(res.processed));
  statusBar()->showMessage(tr("修复完成"));
}

void MainWindow::onVerify()
{
  if (m_displayItems.isEmpty()) {
    QMessageBox::information(this, tr("提示"), tr("请先导入STEP文件"));
    return;
  }

  Analyzer analyzer;
  int okCount = 0;
  int total = 0;
  for (const auto& it : m_displayItems) {
    if (it.ais.IsNull()) continue;
    const ShapeStats st = analyzer.analyze(it.ais->Shape());
    ++total;
    if (st.brepCheckValid) ++okCount;
  }

  const QString msg = tr("验证完成：%1/%2 通过 BRepCheck").arg(okCount).arg(total);
  logLine(msg);
  statusBar()->showMessage(msg);
  QMessageBox::information(this, tr("验证结果"), msg);
}

void MainWindow::onSaveStepAs()
{
  if (!m_doc.isValid()) {
    QMessageBox::information(this, tr("提示"), tr("请先导入STEP文件"));
    return;
  }

  const QString outPath = QFileDialog::getSaveFileName(
    this, tr("导出STEP文件"), QString(), tr("STEP Files (*.step *.stp)"));
  if (outPath.isEmpty()) return;

  statusBar()->showMessage(tr("正在导出..."));
  StepXdeExporter exporter;
  auto res = exporter.exportFile(m_doc, outPath, true);
  if (!res.ok) {
    QMessageBox::warning(this, tr("导出失败"), res.error);
    statusBar()->showMessage(tr("导出失败"));
    return;
  }

  if (res.usedFallback) {
    logLine(tr("导出成功（Fallback：仅几何）: %1").arg(outPath));
  } else {
    logLine(tr("导出成功（XDE/STEPCAF）: %1").arg(outPath));
  }
  statusBar()->showMessage(tr("导出成功"));
}

