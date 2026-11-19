#pragma once

#include <QImage>
#include <QPointer>
#include <QQuickPaintedItem>

class TimelineEngine;

class VideoFrameItem : public QQuickPaintedItem {
  Q_OBJECT
  Q_PROPERTY(QObject* engine READ engine WRITE setEngine NOTIFY engineChanged)
  Q_PROPERTY(bool sourceMode READ sourceMode WRITE setSourceMode NOTIFY sourceModeChanged)
  // When false, paint() draws the raw frame and leaves effect application to
  // a QML ShaderEffect layered on top (the GPU preview path). Default true
  // keeps the CPU fallback working.
  Q_PROPERTY(bool paintEffects READ paintEffects WRITE setPaintEffects NOTIFY paintEffectsChanged)

 public:
  explicit VideoFrameItem(QQuickItem* parent = nullptr);

  QObject* engine() const;
  void setEngine(QObject* engine);

  bool sourceMode() const;
  void setSourceMode(bool sourceMode);
  bool paintEffects() const;
  void setPaintEffects(bool paintEffects);

  void paint(QPainter* painter) override;

 signals:
  void engineChanged();
  void sourceModeChanged();
  void paintEffectsChanged();

 private slots:
  void onFrameChanged();

 private:
  QPointer<TimelineEngine> m_engine;
  bool m_sourceMode = false;
  bool m_paintEffects = true;
};
