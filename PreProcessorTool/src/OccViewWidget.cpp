#include "OccViewWidget.h"

#include <QMouseEvent>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QWheelEvent>

#include <AIS_InteractiveContext.hxx>
#include <Aspect_Window.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <V3d_View.hxx>

#ifdef _WIN32
  #include <WNT_Window.hxx>
  #include <windows.h>
#endif

OccViewWidget::OccViewWidget(QWidget* parent)
  : QWidget(parent)
{
  setAttribute(Qt::WA_PaintOnScreen);
  setAttribute(Qt::WA_NoSystemBackground);
  setMouseTracking(true);
}

OccViewWidget::~OccViewWidget()
{
  m_view.Nullify();
  m_context.Nullify();
  m_viewer.Nullify();
  m_graphicDriver.Nullify();
  m_displayConnection.Nullify();
}

void OccViewWidget::ensureInitialized()
{
  if (m_initialized) return;

  m_displayConnection = new Aspect_DisplayConnection();
  m_graphicDriver = new OpenGl_GraphicDriver(m_displayConnection);
  m_viewer = new V3d_Viewer(m_graphicDriver);
  m_viewer->SetDefaultLights();
  m_viewer->SetLightOn();

  m_context = new AIS_InteractiveContext(m_viewer);
  m_view = m_viewer->CreateView();

#ifdef _WIN32
  Handle(WNT_Window) win = new WNT_Window(reinterpret_cast<Aspect_Handle>(winId()));
  m_view->SetWindow(win);
  if (!win->IsMapped()) win->Map();
#else
  // Other platforms: implement platform window binding when needed.
#endif

  m_view->SetBackgroundColor(Quantity_NOC_BLACK);
  m_view->MustBeResized();
  m_view->TriedronDisplay(Aspect_TOTP_LEFT_LOWER, Quantity_NOC_WHITE, 0.08, V3d_ZBUFFER);
  m_initialized = true;
}

void OccViewWidget::clearAll()
{
  ensureInitialized();
  if (!m_context.IsNull()) {
    m_context->RemoveAll(Standard_True);
  }
}

void OccViewWidget::fitAll()
{
  ensureInitialized();
  if (!m_view.IsNull()) {
    m_view->FitAll(0.01, Standard_True);
    m_view->Redraw();
  }
}

void OccViewWidget::paintEvent(QPaintEvent* e)
{
  (void)e;
  ensureInitialized();
  if (!m_view.IsNull()) {
    m_view->Redraw();
  }
}

void OccViewWidget::resizeEvent(QResizeEvent* e)
{
  QWidget::resizeEvent(e);
  ensureInitialized();
  if (!m_view.IsNull()) {
    m_view->MustBeResized();
  }
}

void OccViewWidget::mousePressEvent(QMouseEvent* e)
{
  m_lastPos = e->pos();
  QWidget::mousePressEvent(e);
}

void OccViewWidget::mouseMoveEvent(QMouseEvent* e)
{
  ensureInitialized();
  if (m_view.IsNull()) return;

  const QPoint p = e->pos();
  const int dx = p.x() - m_lastPos.x();
  const int dy = p.y() - m_lastPos.y();

  if (e->buttons() & Qt::LeftButton) {
    m_view->Rotation(dx, dy);
  } else if (e->buttons() & Qt::MiddleButton) {
    m_view->Pan(dx, -dy);
  } else if (e->buttons() & Qt::RightButton) {
    m_view->Zoom(m_lastPos.x(), m_lastPos.y(), p.x(), p.y());
  }

  m_lastPos = p;
  QWidget::mouseMoveEvent(e);
}

void OccViewWidget::wheelEvent(QWheelEvent* e)
{
  ensureInitialized();
  if (m_view.IsNull()) return;

  const QPoint angleDelta = e->angleDelta();
  if (angleDelta.y() == 0) return;

  const double factor = (angleDelta.y() > 0) ? 0.9 : 1.1;
  m_view->SetZoom(factor);
  m_view->Redraw();
  e->accept();
}

