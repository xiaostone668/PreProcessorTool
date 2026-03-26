#pragma once

#include <QWidget>

#include <AIS_InteractiveContext.hxx>
#include <Aspect_DisplayConnection.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <V3d_Viewer.hxx>
#include <V3d_View.hxx>

class OccViewWidget final : public QWidget
{
  Q_OBJECT

public:
  explicit OccViewWidget(QWidget* parent = nullptr);
  ~OccViewWidget() override;

  Handle(AIS_InteractiveContext) context() const { return m_context; }
  Handle(V3d_View) view() const { return m_view; }

  void clearAll();
  void fitAll();

protected:
  void paintEvent(QPaintEvent* e) override;
  void resizeEvent(QResizeEvent* e) override;
  void mousePressEvent(QMouseEvent* e) override;
  void mouseMoveEvent(QMouseEvent* e) override;
  void wheelEvent(QWheelEvent* e) override;

private:
  void ensureInitialized();

  bool m_initialized = false;

  Handle(Aspect_DisplayConnection) m_displayConnection;
  Handle(OpenGl_GraphicDriver)     m_graphicDriver;
  Handle(V3d_Viewer)               m_viewer;
  Handle(AIS_InteractiveContext)   m_context;
  Handle(V3d_View)                 m_view;

  QPoint m_lastPos;
};

