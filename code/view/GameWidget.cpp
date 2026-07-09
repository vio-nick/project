#include "view/GameWidget.h"

#include <QPainter>
#include <QPaintEvent>

namespace shooter {

GameWidget::GameWidget(GameViewModel* viewModel, QWidget* parent)
    : QWidget(parent)
    , viewModel_(viewModel)
{
    setMinimumSize(960, 540);

    connect(viewModel_, &GameViewModel::snapshotChanged, this, qOverload<>(&GameWidget::update));
}

void GameWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor(20, 26, 34));

    const GameSnapshot& snapshot = viewModel_->snapshot();

    painter.setPen(QPen(QColor(88, 103, 117), 2));
    painter.drawRect(rect().adjusted(8, 8, -8, -8));

    for (const EnemySnapshot& enemy : snapshot.enemies) {
        painter.setBrush(enemy.kind == EnemyKind::boss ? QColor(196, 68, 57) : QColor(224, 166, 54));
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(QPointF(enemy.position.x, enemy.position.y), enemy.radius, enemy.radius);
    }

    painter.setBrush(QColor(148, 189, 255));
    for (const ProjectileSnapshot& projectile : snapshot.projectiles) {
        painter.drawEllipse(QPointF(projectile.position.x, projectile.position.y), projectile.radius, projectile.radius);
    }

    for (const PlayerSnapshot& player : snapshot.players) {
        painter.setBrush(player.id == PlayerId::one ? QColor(68, 191, 110) : QColor(94, 153, 255));
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(QPointF(player.position.x, player.position.y), player.radius, player.radius);
    }

    painter.setPen(QColor(240, 244, 247));
    painter.drawText(24, 32, QString("Phase: %1").arg(static_cast<int>(snapshot.hud.phase)));
    painter.drawText(24, 54, QString("Time: %1").arg(snapshot.hud.elapsedSeconds, 0, 'f', 1));
    painter.drawText(24, 76, QString("Enemies: %1").arg(snapshot.hud.aliveEnemyCount));

    if (snapshot.hud.phase == GamePhase::paused) {
        painter.setPen(QColor(255, 245, 200));
        painter.drawText(rect(), Qt::AlignCenter, "Paused");
    }
}

}  // namespace shooter
