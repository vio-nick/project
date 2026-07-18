#pragma once

#include <array>

#include <QHash>
#include <QPointF>
#include <QPixmap>
#include <QRectF>
#include <QSizeF>
#include <QVector>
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
    enum class VisualEffectType {
        obstacleBreak,
        playerHit,
        enemyHit,
        levelUp,
        transform,
        summon,
        spawn,
        stageBossDash,
        finalBossDash,
    };

    struct ActiveVisualEffect {
        VisualEffectType type {VisualEffectType::spawn};
        QPointF position {};
        Vec2 direction {1.0F, 0.0F};
        float startedAt {0.0F};
    };

    struct EnemyVisualState {
        QPointF position {};
        int health {0};
        bool isSummoned {false};
        bool isCharging {false};
    };

    QRectF arenaViewport() const;
    QPointF mapToArena(const QPointF& widgetPosition) const;
    void updateMotionState();
    void updateVisualEffects();
    void addVisualEffect(
        VisualEffectType type,
        const QPointF& position,
        float startedAt,
        Vec2 direction = {1.0F, 0.0F});
    void drawStatusPanel(QPainter& painter, const QRectF& viewport) const;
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
    QPixmap playerOneGunSprite_ {};
    QPixmap playerTwoGunSprite_ {};
    QPixmap chaserSprite_ {};
    QPixmap rangedSprite_ {};
    QPixmap stageBossSprite_ {};
    QPixmap summonedMinionSprite_ {};
    QPixmap playerProjectileSprite_ {};
    QPixmap enemyProjectileSprite_ {};
    QPixmap experienceOrbSprite_ {};
    QPixmap obstacleBreakEffectSprite_ {};
    QPixmap bossChargeWarningSprite_ {};
    QPixmap finalBossChargeWarningSprite_ {};
    QPixmap summonEffectSprite_ {};
    QPixmap playerHitEffectSprite_ {};
    QPixmap enemyHitEffectSprite_ {};
    QPixmap levelUpEffectSprite_ {};
    QPixmap transformEffectSprite_ {};
    QPixmap spawnEffectSprite_ {};
    QPixmap healthBarFrameSprite_ {};
    QPixmap healthBarFillSprite_ {};
    QPixmap bossHealthBarFrameSprite_ {};
    QPixmap bossHealthBarFillSprite_ {};
    QPixmap experienceBarFrameSprite_ {};
    QPixmap experienceBarFillSprite_ {};
    std::array<QPointF, 2> previousPlayerPositions_ {};
    std::array<bool, 2> playerPositionKnown_ {false, false};
    std::array<bool, 2> playerMoving_ {false, false};
    std::array<int, 2> previousPlayerHealth_ {0, 0};
    std::array<int, 2> previousPlayerLevel_ {0, 0};
    std::array<PlayerForm, 2> previousPlayerForm_ {PlayerForm::support, PlayerForm::survivor};
    std::array<bool, 2> previousPlayerCharging_ {false, false};
    std::array<bool, 2> playerVisualStateKnown_ {false, false};
    QHash<int, QPointF> previousEnemyPositions_ {};
    QHash<int, bool> enemyFacingLeft_ {};
    QHash<int, EnemyVisualState> previousEnemyVisualStates_ {};
    QHash<int, QRectF> previousObstacleBounds_ {};
    QVector<ActiveVisualEffect> activeVisualEffects_ {};
    float lastSceneSeconds_ {-1.0F};
};

}  // namespace shooter
