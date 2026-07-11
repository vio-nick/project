#pragma once

#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QWidget>

#include "common/GameSnapshot.h"

namespace shooter {

class GameSceneViewModel;

class GameWidget : public QWidget {
    Q_OBJECT

public:
    explicit GameWidget(GameSceneViewModel* sceneViewModel, QWidget* parent = nullptr);

signals:
    void aimTargetChanged(const QPointF& worldPosition);
    void firingChanged(bool firing);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    void syncFromViewModel();
    QRectF arenaViewport() const;
    QPointF mapToArena(const QPointF& widgetPosition) const;

    GameSceneViewModel* sceneViewModel_ {nullptr};
    GameSnapshot scene_ {};
    QSizeF arenaSize_ {};
};

}  // namespace shooter
