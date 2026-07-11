#pragma once

#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QWidget>

#include "view/ViewBindings.h"

namespace shooter {

class GameWidget : public QWidget {
    Q_OBJECT

public:
    explicit GameWidget(QWidget* parent = nullptr);

    void setSceneAccessor(SceneAccessor accessor);
    void setArenaSizeAccessor(ArenaSizeAccessor accessor);
    void refreshScene();
    void refreshArenaSize();

signals:
    void aimTargetChanged(const QPointF& worldPosition);
    void firingChanged(bool firing);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    QRectF arenaViewport() const;
    QPointF mapToArena(const QPointF& widgetPosition) const;

    SceneAccessor sceneAccessor_ {};
    ArenaSizeAccessor arenaSizeAccessor_ {};
};

}  // namespace shooter
