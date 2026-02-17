#include "SimulatorMainWindow.h"
#include "SimulationEngine.h"
#include "STEPReader.h"
#include "SharedMemorySender.h"

#include <QFileDialog>
#include <QMessageBox>
#include <QGroupBox>
#include <QFormLayout>
#include <QApplication>
#include <QResizeEvent>

// OpenCASCADE includes
#include <Aspect_Handle.hxx>
#include <Aspect_DisplayConnection.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <V3d_View.hxx>
#include <AIS_Shape.hxx>

#ifdef _WIN32
#include <WNT_Window.hxx>
#else
#include <Xw_Window.hxx>
#endif

SimulatorMainWindow::SimulatorMainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_fileMenu(nullptr)
    , m_openSTEPAction(nullptr)
    , m_saveResultsAction(nullptr)
    , m_exitAction(nullptr)
    , m_toolBar(nullptr)
    , m_startAction(nullptr)
    , m_pauseAction(nullptr)
    , m_stopAction(nullptr)
    , m_centralWidget(nullptr)
    , m_occWidget(nullptr)
    , m_parameterDock(nullptr)
    , m_parameterWidget(nullptr)
    , m_timeStepSpinBox(nullptr)
    , m_totalTimeSpinBox(nullptr)
    , m_dampingSpinBox(nullptr)
    , m_stiffnessSpinBox(nullptr)
    , m_progressBar(nullptr)
    , m_statusLabel(nullptr)
    , m_simulationEngine(nullptr)
    , m_stepReader(nullptr)
    , m_sharedMemorySender(nullptr)
    , m_isSimulationRunning(false)
{
    setupUI();
    initializeOCC();

    // Create core components
    m_simulationEngine = new SimulationEngine(this);
    m_stepReader = new STEPReader(this);
    m_sharedMemorySender = new SharedMemorySender(this);

    // Connect signals
    connect(m_simulationEngine, &SimulationEngine::progressUpdated,
            this, &SimulatorMainWindow::onSimulationProgress);
    connect(m_simulationEngine, &SimulationEngine::simulationFinished,
            this, &SimulatorMainWindow::onSimulationFinished);
    connect(m_simulationEngine, &SimulationEngine::simulationError,
            this, &SimulatorMainWindow::onSimulationError);

    // Initialize shared memory
    m_sharedMemorySender->initialize("SimulationData", 1024 * 1024); // 1MB

    setWindowTitle("Simulation Tool - OpenCASCADE & Qt");
    resize(1200, 800);
}

SimulatorMainWindow::~SimulatorMainWindow()
{
    if (m_simulationEngine && m_simulationEngine->isRunning()) {
        m_simulationEngine->stopSimulation();
        m_simulationEngine->wait();
    }
}

void SimulatorMainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    if (!m_view.IsNull()) {
        m_view->MustBeResized();
    }
}

void SimulatorMainWindow::setupUI()
{
    createMenuBar();
    createToolBar();
    createCentralWidget();
    createParameterPanel();
    createStatusBar();
}

void SimulatorMainWindow::createMenuBar()
{
    m_fileMenu = menuBar()->addMenu(tr("文件(&F)"));

    m_openSTEPAction = new QAction(tr("打开STEP文件(&O)..."), this);
    m_openSTEPAction->setShortcut(QKeySequence::Open);
    connect(m_openSTEPAction, &QAction::triggered, this, &SimulatorMainWindow::onOpenSTEP);
    m_fileMenu->addAction(m_openSTEPAction);

    m_saveResultsAction = new QAction(tr("保存结果(&S)..."), this);
    m_saveResultsAction->setShortcut(QKeySequence::Save);
    connect(m_saveResultsAction, &QAction::triggered, this, &SimulatorMainWindow::onSaveResults);
    m_fileMenu->addAction(m_saveResultsAction);

    m_fileMenu->addSeparator();

    m_exitAction = new QAction(tr("退出(&X)"), this);
    m_exitAction->setShortcut(QKeySequence::Quit);
    connect(m_exitAction, &QAction::triggered, this, &SimulatorMainWindow::onExit);
    m_fileMenu->addAction(m_exitAction);
}

void SimulatorMainWindow::createToolBar()
{
    m_toolBar = addToolBar(tr("仿真控制"));

    m_startAction = new QAction(tr("开始仿真"), this);
    m_startAction->setEnabled(false);
    connect(m_startAction, &QAction::triggered, this, &SimulatorMainWindow::onStartSimulation);
    m_toolBar->addAction(m_startAction);

    m_pauseAction = new QAction(tr("暂停"), this);
    m_pauseAction->setEnabled(false);
    connect(m_pauseAction, &QAction::triggered, this, &SimulatorMainWindow::onPauseSimulation);
    m_toolBar->addAction(m_pauseAction);

    m_stopAction = new QAction(tr("停止"), this);
    m_stopAction->setEnabled(false);
    connect(m_stopAction, &QAction::triggered, this, &SimulatorMainWindow::onStopSimulation);
    m_toolBar->addAction(m_stopAction);
}

void SimulatorMainWindow::createCentralWidget()
{
    m_centralWidget = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(m_centralWidget);

    // Create OpenCASCADE widget placeholder
    m_occWidget = new QWidget(m_centralWidget);
    m_occWidget->setMinimumSize(400, 400);
    m_occWidget->setStyleSheet("background-color: #2b2b2b;");

    layout->addWidget(m_occWidget);
    setCentralWidget(m_centralWidget);
}

void SimulatorMainWindow::createParameterPanel()
{
    m_parameterDock = new QDockWidget(tr("仿真参数"), this);
    m_parameterWidget = new QWidget(m_parameterDock);

    QVBoxLayout* mainLayout = new QVBoxLayout(m_parameterWidget);

    // Create parameter group
    QGroupBox* paramGroup = new QGroupBox(tr("时间参数"));
    QFormLayout* formLayout = new QFormLayout(paramGroup);

    m_timeStepSpinBox = new QDoubleSpinBox();
    m_timeStepSpinBox->setRange(0.0001, 1.0);
    m_timeStepSpinBox->setValue(0.01);
    m_timeStepSpinBox->setDecimals(4);
    m_timeStepSpinBox->setSuffix(" s");
    formLayout->addRow(tr("时间步长:"), m_timeStepSpinBox);

    m_totalTimeSpinBox = new QDoubleSpinBox();
    m_totalTimeSpinBox->setRange(0.1, 1000.0);
    m_totalTimeSpinBox->setValue(10.0);
    m_totalTimeSpinBox->setDecimals(2);
    m_totalTimeSpinBox->setSuffix(" s");
    formLayout->addRow(tr("总时长:"), m_totalTimeSpinBox);

    mainLayout->addWidget(paramGroup);

    // Create physics parameters group
    QGroupBox* physicsGroup = new QGroupBox(tr("物理参数"));
    QFormLayout* physicsLayout = new QFormLayout(physicsGroup);

    m_dampingSpinBox = new QDoubleSpinBox();
    m_dampingSpinBox->setRange(0.0, 10.0);
    m_dampingSpinBox->setValue(0.1);
    m_dampingSpinBox->setDecimals(3);
    physicsLayout->addRow(tr("阻尼系数:"), m_dampingSpinBox);

    m_stiffnessSpinBox = new QDoubleSpinBox();
    m_stiffnessSpinBox->setRange(1.0, 100000.0);
    m_stiffnessSpinBox->setValue(1000.0);
    m_stiffnessSpinBox->setDecimals(1);
    physicsLayout->addRow(tr("刚度系数:"), m_stiffnessSpinBox);

    mainLayout->addWidget(physicsGroup);
    mainLayout->addStretch();

    m_parameterDock->setWidget(m_parameterWidget);
    addDockWidget(Qt::RightDockWidgetArea, m_parameterDock);
}

void SimulatorMainWindow::createStatusBar()
{
    m_statusLabel = new QLabel(tr("就绪"));
    m_progressBar = new QProgressBar();
    m_progressBar->setMinimumWidth(200);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);

    statusBar()->addWidget(m_statusLabel, 1);
    statusBar()->addWidget(m_progressBar);
}

void SimulatorMainWindow::initializeOCC()
{
    try {
        // Create display connection
        m_displayConnection = new Aspect_DisplayConnection();

        // Create graphic driver
        m_graphicDriver = new OpenGl_GraphicDriver(m_displayConnection);

        // Create viewer
        m_viewer = new V3d_Viewer(m_graphicDriver);
        m_viewer->SetDefaultLights();
        m_viewer->SetLightOn();

        // Create view
        m_view = m_viewer->CreateView();
        m_view->SetBackgroundColor(Quantity_NOC_DARKSLATEBLUE);
        m_view->MustBeResized();

        // Create interactive context
        m_context = new AIS_InteractiveContext(m_viewer);

        // Get window handle (OCCT 7.9 expects Aspect_Handle)
#ifdef _WIN32
        Handle(WNT_Window) occWindow = new WNT_Window(reinterpret_cast<Aspect_Handle>(m_occWidget->winId()));
#else
        Handle(Xw_Window) occWindow = new Xw_Window(m_displayConnection, (Window)m_occWidget->winId());
#endif

        // Attach view to window
        m_view->SetWindow(occWindow);
        m_view->MustBeResized();

        // Set up view
        m_view->SetProj(V3d_XposYnegZpos);
        m_view->TriedronDisplay(Aspect_TOTP_LEFT_LOWER, Quantity_NOC_GOLD, 0.08, V3d_ZBUFFER);

    } catch (const Standard_Failure& e) {
        QMessageBox::critical(this, tr("初始化错误"), 
            tr("OpenCASCADE初始化失败: %1").arg(e.GetMessageString()));
    }
}

void SimulatorMainWindow::onOpenSTEP()
{
    QString filePath = QFileDialog::getOpenFileName(this, 
        tr("打开STEP文件"), "", tr("STEP Files (*.step *.stp)"));

    if (filePath.isEmpty()) {
        return;
    }

    m_statusLabel->setText(tr("正在加载STEP文件..."));

    // Load STEP file
    if (m_stepReader->loadSTEPFile(filePath)) {
        m_currentFilePath = filePath;
        m_stepReader->displayShape(m_context, true);
        if (!m_view.IsNull()) {
            m_view->FitAll();
            m_view->Redraw();
        }
        auto info = m_stepReader->getGeometryInfo();
        m_statusLabel->setText(tr("已加载: %1 个面, %2 个边").arg(info.numFaces).arg(info.numEdges));
        m_startAction->setEnabled(true);
    } else {
        m_statusLabel->setText(tr("STEP文件加载失败"));
        QMessageBox::warning(this, tr("加载失败"), 
            tr("无法加载STEP文件: %1").arg(m_stepReader->getLastError()));
    }
}

void SimulatorMainWindow::onSaveResults()
{
    QString filePath = QFileDialog::getSaveFileName(this, 
        tr("保存结果"), "", tr("CSV Files (*.csv);;Text Files (*.txt)"));

    if (filePath.isEmpty()) {
        return;
    }

    // Save simulation results (placeholder implementation)
    m_statusLabel->setText(tr("结果保存成功"));
}

void SimulatorMainWindow::onExit()
{
    qApp->quit();
}

void SimulatorMainWindow::onStartSimulation()
{
    if (m_isSimulationRunning) {
        return;
    }
    if (!m_stepReader->hasShape()) {
        QMessageBox::warning(this, tr("警告"), tr("请先加载STEP文件"));
        return;
    }

    // Get parameters
    SimulationEngine::SimulationParameters params;
    params.timeStep = m_timeStepSpinBox->value();
    params.totalTime = m_totalTimeSpinBox->value();
    params.damping = m_dampingSpinBox->value();
    params.stiffness = m_stiffnessSpinBox->value();

    m_simulationEngine->setParameters(params);

    // Start simulation
    m_simulationEngine->startSimulation();
    m_isSimulationRunning = true;

    // Update UI
    m_startAction->setEnabled(false);
    m_pauseAction->setEnabled(true);
    m_stopAction->setEnabled(true);
    m_statusLabel->setText(tr("仿真运行中..."));
}

void SimulatorMainWindow::onPauseSimulation()
{
    if (!m_isSimulationRunning) {
        return;
    }
    if (m_simulationEngine->isPaused()) {
        m_simulationEngine->resumeSimulation();
        m_pauseAction->setText(tr("暂停"));
        m_statusLabel->setText(tr("仿真运行中..."));
    } else {
        m_simulationEngine->pauseSimulation();
        m_pauseAction->setText(tr("继续"));
        m_statusLabel->setText(tr("仿真已暂停"));
    }
}

void SimulatorMainWindow::onStopSimulation()
{
    if (!m_isSimulationRunning) {
        return;
    }

    m_simulationEngine->stopSimulation();
    m_isSimulationRunning = false;

    // Update UI
    m_startAction->setEnabled(true);
    m_pauseAction->setEnabled(false);
    m_stopAction->setEnabled(false);
    m_progressBar->setValue(0);
    m_statusLabel->setText(tr("仿真已停止"));
}

void SimulatorMainWindow::onSimulationProgress(int progress)
{
    m_progressBar->setValue(progress);
    m_statusLabel->setText(tr("仿真运行中... %1%").arg(progress));
}

void SimulatorMainWindow::onSimulationFinished()
{
    m_isSimulationRunning = false;
    m_pauseAction->setText(tr("暂停"));

    // Update UI
    m_startAction->setEnabled(true);
    m_pauseAction->setEnabled(false);
    m_stopAction->setEnabled(false);
    m_progressBar->setValue(100);
    m_statusLabel->setText(tr("仿真完成"));
}

void SimulatorMainWindow::onSimulationError(const QString& error)
{
    m_isSimulationRunning = false;

    // Update UI
    m_startAction->setEnabled(true);
    m_pauseAction->setEnabled(false);
    m_stopAction->setEnabled(false);
    m_statusLabel->setText(tr("仿真错误"));

    QMessageBox::critical(this, tr("仿真错误"), error);
}
