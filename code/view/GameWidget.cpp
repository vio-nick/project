#include "view/GameWidget.h"

#include <algorithm>

#include <QBrush>
#include <QPainter>
#include <QPaintEvent>
#include <QRadialGradient>

namespace shooter {

namespace {

void drawHealthBar(
    QPainter& painter,
    const QPointF& center,
    float entityRadius,
    int health,
    int maxHealth,
    const QColor& fillColor)
{
    if (maxHealth <= 0) {
        return;
    }

    const float width = std::max(24.0F, entityRadius * 2.4F);
    const float height = 5.0F;
    const QRectF background(center.x() - width * 0.5F, center.y() - entityRadius - 12.0F, width, height);
    const float ratio = std::clamp(static_cast<float>(health) / static_cast<float>(maxHealth), 0.0F, 1.0F);
    const QRectF fill(background.x(), background.y(), background.width() * ratio, background.height());

    painter.setPen(QPen(QColor(18, 22, 28), 1));
    painter.setBrush(QColor(50, 56, 64));
    painter.drawRoundedRect(background, 2.0, 2.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(fillColor);
    painter.drawRoundedRect(fill, 2.0, 2.0);
}

void drawExperienceBar(
    QPainter& painter,
    const QPointF& center,
    float entityRadius,
    int experience,
    int experienceToNextLevel)
{
    if (experienceToNextLevel <= 0) {
        return;
    }

    const float width = std::max(24.0F, entityRadius * 2.4F);
    const float height = 4.0F;
    const QRectF background(center.x() - width * 0.5F, center.y() - entityRadius - 5.0F, width, height);
    const float ratio = std::clamp(static_cast<float>(experience) / static_cast<float>(experienceToNextLevel), 0.0F, 1.0F);
    const QRectF fill(background.x(), background.y(), background.width() * ratio, background.height());

    painter.setPen(QPen(QColor(18, 22, 28), 1));
    painter.setBrush(QColor(50, 56, 64));
    painter.drawRoundedRect(background, 2.0, 2.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(245, 247, 250));
    painter.drawRoundedRect(fill, 2.0, 2.0);
}

QString phaseText(GamePhase phase)
{
    switch (phase) {
    case GamePhase::playing:
        return "Playing";
    case GamePhase::paused:
        return "Paused";
    case GamePhase::boss:
        return "Boss";
    case GamePhase::pvp:
        return "PvP";
    case GamePhase::victory:
        return "Victory";
    case GamePhase::defeat:
        return "Defeat";
    }

    return "Unknown";
}

}  // namespace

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

    for (const PickupSnapshot& pickup : snapshot.pickups) {
        QRadialGradient glow(QPointF(pickup.position.x, pickup.position.y), pickup.radius * 1.8F);
        glow.setColorAt(0.0, QColor(255, 248, 196, 220));
        glow.setColorAt(0.45, QColor(255, 225, 112, 190));
        glow.setColorAt(1.0, QColor(255, 225, 112, 0));
        painter.setBrush(QBrush(glow));
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(QPointF(pickup.position.x, pickup.position.y), pickup.radius * 1.8F, pickup.radius * 1.8F);

        painter.setBrush(QColor(255, 238, 149));
        painter.drawEllipse(QPointF(pickup.position.x, pickup.position.y), pickup.radius * 0.75F, pickup.radius * 0.75F);
        painter.setBrush(QColor(255, 255, 255, 180));
        painter.drawEllipse(
            QPointF(pickup.position.x - pickup.radius * 0.2F, pickup.position.y - pickup.radius * 0.25F),
            pickup.radius * 0.2F,
            pickup.radius * 0.2F);
    }

    for (const EnemySnapshot& enemy : snapshot.enemies) {
        painter.setBrush(enemy.kind == EnemyKind::boss ? QColor(196, 68, 57) : QColor(224, 166, 54));
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(QPointF(enemy.position.x, enemy.position.y), enemy.radius, enemy.radius);
        drawHealthBar(
            painter,
            QPointF(enemy.position.x, enemy.position.y),
            enemy.radius,
            enemy.health,
            enemy.maxHealth,
            enemy.kind == EnemyKind::boss ? QColor(244, 111, 94) : QColor(255, 208, 96));
    }

    for (const ProjectileSnapshot& projectile : snapshot.projectiles) {
        painter.setBrush(projectile.hostileToPlayers ? QColor(244, 111, 94) : QColor(148, 189, 255));
        painter.drawEllipse(QPointF(projectile.position.x, projectile.position.y), projectile.radius, projectile.radius);
    }

    for (const PlayerSnapshot& player : snapshot.players) {
        painter.setBrush(player.id == PlayerId::one ? QColor(68, 191, 110) : QColor(94, 153, 255));
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(QPointF(player.position.x, player.position.y), player.radius, player.radius);
        drawHealthBar(
            painter,
            QPointF(player.position.x, player.position.y),
            player.radius,
            player.health,
            player.maxHealth,
            player.id == PlayerId::one ? QColor(88, 225, 128) : QColor(119, 182, 255));
        drawExperienceBar(
            painter,
            QPointF(player.position.x, player.position.y),
            player.radius,
            player.experience,
            player.experienceToNextLevel);
    }

    painter.setPen(QColor(240, 244, 247));
    painter.drawText(24, 32, QString("Phase: %1").arg(phaseText(snapshot.hud.phase)));
    painter.drawText(24, 54, QString("Time: %1").arg(snapshot.hud.elapsedSeconds, 0, 'f', 1));
    painter.drawText(24, 76, QString("Enemies: %1").arg(snapshot.hud.aliveEnemyCount));
    int playerLine = 98;
    for (const PlayerSnapshot& player : snapshot.players) {
        const QString playerLabel = player.id == PlayerId::one ? "P1" : "P2";
        painter.drawText(
            24,
            playerLine,
            QString("%1 HP %2/%3  Lv %4  XP %5/%6")
                .arg(playerLabel)
                .arg(player.health)
                .arg(player.maxHealth)
                .arg(player.level)
                .arg(player.experience)
                .arg(player.experienceToNextLevel));
        playerLine += 22;
    }

    if (snapshot.hud.phase == GamePhase::pvp) {
        painter.drawText(24, playerLine + 2, "PvP: fight until one player falls");
    }

    if (snapshot.hud.phase == GamePhase::paused) {
        painter.setPen(QColor(255, 245, 200));
        painter.drawText(rect(), Qt::AlignCenter, "Paused");
    } else if (snapshot.hud.phase == GamePhase::victory) {
        painter.setPen(QColor(215, 255, 180));
        const QString winnerText = snapshot.hud.winner.has_value()
            ? (snapshot.hud.winner.value() == PlayerId::one ? "Player 1 Wins" : "Player 2 Wins")
            : QString("Victory");
        painter.drawText(rect(), Qt::AlignCenter, winnerText);
    } else if (snapshot.hud.phase == GamePhase::defeat) {
        painter.setPen(QColor(255, 205, 190));
        painter.drawText(rect(), Qt::AlignCenter, "Defeat");
    }
}

}  // namespace shooter
