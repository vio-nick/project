#pragma once

#include <array>

#include <QHash>
#include <QPointF>
#include <QPixmap>
#include <QRectF>
#include <QSizeF>
#include <QWidget>

#include "view/ViewBindings.h"

namespace shooter {

class GameWidget : public QWidget {
    Q_OBJECT

public:
    explicit GameWidget(QWidget* parent = nullptr);

    void setScene(SceneProperty scene);
    void setArenaSize(ArenaSizeProperty arenaSize);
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
    void updateMotionState();
    void drawPhaseOverlay(QPainter& painter, const QRectF& viewport) const;

    SceneProperty scene_ {nullptr};
    ArenaSizeProperty arenaSize_ {nullptr};
    QPixmap arenaFloorTile_ {};
    QPixmap arenaBorderTile_ {};
    QPixmap playerOneSprite_ {};
    QPixmap playerOneWalkSprite_ {};
    QPixmap playerTwoSprite_ {};
    QPixmap playerTwoWalkSprite_ {};
    QPixmap finalBossSprite_ {};
    QPixmap chaserSprite_ {};
    QPixmap rangedSprite_ {};
    QPixmap stageBossSprite_ {};
    QPixmap summonedMinionSprite_ {};
    std::array<QPointF, 2> previousPlayerPositions_ {};
    std::array<bool, 2> playerPositionKnown_ {false, false};
    std::array<bool, 2> playerMoving_ {false, false};
    QHash<int, QPointF> previousEnemyPositions_ {};
    QHash<int, bool> enemyFacingLeft_ {};
};

}  // namespace shooter
