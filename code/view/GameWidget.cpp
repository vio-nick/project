#include "view/GameWidget.h"

#include <algorithm>

#include <QBrush>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPolygonF>
#include <QRectF>
#include <QRadialGradient>
#include <QSizeF>
#include <QStringList>

namespace shooter {

namespace {

QRectF fitRectWithAspectRatio(const QRectF& bounds, const QSizeF& contentSize)
{
    if (bounds.isEmpty() || contentSize.isEmpty()) {
        return {};
    }

    const qreal scale = std::min(
        bounds.width() / contentSize.width(),
        bounds.height() / contentSize.height());
    const QSizeF scaledSize(contentSize.width() * scale, contentSize.height() * scale);
    const QPointF topLeft(
        bounds.left() + (bounds.width() - scaledSize.width()) * 0.5,
        bounds.top() + (bounds.height() - scaledSize.height()) * 0.5);
    return QRectF(topLeft, scaledSize);
}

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
    case GamePhase::finale:
        return "Finale";
    case GamePhase::victory:
        return "Victory";
    case GamePhase::defeat:
        return "Defeat";
    }

    return "Unknown";
}

QString roleText(const PlayerSnapshot& player)
{
    switch (player.role) {
    case PlayerRole::support:
        return player.id == PlayerId::one ? "Support" : "Ally";
    case PlayerRole::survivor:
        return "Survivor";
    case PlayerRole::finalBoss:
        return "Betrayer Boss";
    }

    return "Unknown";
}

QColor enemyBaseColor(EnemyKind kind)
{
    switch (kind) {
    case EnemyKind::warrior:
        return QColor(214, 143, 72);
    case EnemyKind::archer:
        return QColor(116, 186, 101);
    case EnemyKind::mage:
        return QColor(124, 132, 232);
    case EnemyKind::boss:
        return QColor(196, 68, 57);
    }

    return QColor(224, 166, 54);
}

QColor enemyHealthColor(EnemyKind kind)
{
    switch (kind) {
    case EnemyKind::warrior:
        return QColor(255, 198, 112);
    case EnemyKind::archer:
        return QColor(162, 232, 149);
    case EnemyKind::mage:
        return QColor(164, 174, 255);
    case EnemyKind::boss:
        return QColor(244, 111, 94);
    }

    return QColor(255, 208, 96);
}

QColor projectileColor(const ProjectileSnapshot& projectile)
{
    if (!projectile.hostileToPlayers) {
        return QColor(148, 189, 255);
    }

    switch (projectile.effectKind) {
    case ProjectileEffectKind::archerShot:
        return QColor(142, 230, 158);
    case ProjectileEffectKind::mageSlow:
        return QColor(112, 215, 255);
    case ProjectileEffectKind::mageWeaken:
        return QColor(255, 168, 104);
    case ProjectileEffectKind::mageSilence:
        return QColor(193, 140, 255);
    case ProjectileEffectKind::bossBurst:
        return QColor(244, 111, 94);
    case ProjectileEffectKind::none:
        return QColor(222, 222, 222);
    }

    return QColor(222, 222, 222);
}

QColor impactColor(ImpactEffectKind kind)
{
    switch (kind) {
    case ImpactEffectKind::bossMelee:
        return QColor(244, 111, 94, 180);
    case ImpactEffectKind::bossBurst:
        return QColor(255, 134, 117, 175);
    case ImpactEffectKind::bossShield:
        return QColor(126, 208, 255, 185);
    case ImpactEffectKind::bossEntrance:
        return QColor(255, 214, 138, 175);
    case ImpactEffectKind::bossStomp:
        return QColor(255, 126, 116, 185);
    case ImpactEffectKind::warriorMelee:
        return QColor(255, 198, 112, 170);
    case ImpactEffectKind::archerHit:
        return QColor(162, 232, 149, 170);
    case ImpactEffectKind::mageSlow:
        return QColor(112, 215, 255, 175);
    case ImpactEffectKind::mageWeaken:
        return QColor(255, 168, 104, 175);
    case ImpactEffectKind::mageSilence:
        return QColor(193, 140, 255, 175);
    }

    return QColor(255, 255, 255, 160);
}

QPolygonF regularPolygon(const QPointF& center, float radius, int sides, float rotationRadians = 0.0F)
{
    QPolygonF polygon;
    polygon.reserve(sides);
    for (int index = 0; index < sides; ++index) {
        const float angle = rotationRadians + static_cast<float>(index) * 6.2831853F / static_cast<float>(sides);
        polygon << QPointF(
            center.x() + std::cos(angle) * radius,
            center.y() + std::sin(angle) * radius);
    }
    return polygon;
}

void drawEnemyShape(QPainter& painter, const EnemySnapshot& enemy)
{
    const QPointF center(enemy.position.x, enemy.position.y);

    switch (enemy.kind) {
    case EnemyKind::warrior:
        painter.drawRoundedRect(
            QRectF(center.x() - enemy.radius, center.y() - enemy.radius, enemy.radius * 2.0F, enemy.radius * 2.0F),
            4.0,
            4.0);
        painter.setBrush(QColor(88, 48, 24, 105));
        painter.drawRect(QRectF(center.x() - enemy.radius * 0.32F, center.y() - enemy.radius * 0.7F, enemy.radius * 0.64F, enemy.radius * 1.4F));
        break;
    case EnemyKind::archer:
        painter.drawPolygon(regularPolygon(center, enemy.radius, 3, -1.5707963F));
        painter.setBrush(QColor(230, 247, 220, 130));
        painter.drawEllipse(center, enemy.radius * 0.28F, enemy.radius * 0.28F);
        break;
    case EnemyKind::mage:
        painter.drawPolygon(regularPolygon(center, enemy.radius, 4, 0.7853981F));
        painter.setBrush(QColor(245, 240, 255, 135));
        painter.drawEllipse(center, enemy.radius * 0.33F, enemy.radius * 0.33F);
        break;
    case EnemyKind::boss:
        painter.drawPolygon(regularPolygon(center, enemy.radius, 8, 0.3926991F));
        painter.setBrush(QColor(255, 214, 207, 105));
        painter.drawPolygon(regularPolygon(center, enemy.radius * 0.48F, 8, 0.3926991F));
        break;
    }
}

void drawPlayerShape(QPainter& painter, const PlayerSnapshot& player)
{
    const QPointF center(player.position.x, player.position.y);

    if (player.id == PlayerId::one) {
        painter.drawEllipse(center, player.radius, player.radius);
        painter.setBrush(QColor(235, 255, 241, 135));
        painter.drawEllipse(center, player.radius * 0.45F, player.radius * 0.45F);
        return;
    }

    painter.drawPolygon(regularPolygon(center, player.radius, 6, 0.5235988F));
    painter.setBrush(QColor(235, 244, 255, 140));
    painter.drawPolygon(regularPolygon(center, player.radius * 0.45F, 4, 0.7853981F));
}

}  // namespace

GameWidget::GameWidget(GameViewModel* viewModel, QWidget* parent)
    : QWidget(parent)
    , viewModel_(viewModel)
{
    setMinimumSize(960, 540);
    setMouseTracking(true);

    connect(viewModel_, &GameViewModel::snapshotChanged, this, qOverload<>(&GameWidget::update));
}

QRectF GameWidget::arenaViewport() const
{
    if (viewModel_ == nullptr) {
        return {};
    }

    return fitRectWithAspectRatio(rect(), viewModel_->logicalArenaSize());
}

QPointF GameWidget::mapToArena(const QPointF& widgetPosition) const
{
    if (viewModel_ == nullptr) {
        return widgetPosition;
    }

    const QSizeF arenaSize = viewModel_->logicalArenaSize();
    const QRectF viewport = arenaViewport();
    if (viewport.isEmpty() || arenaSize.isEmpty()) {
        return widgetPosition;
    }

    const qreal scale = viewport.width() / arenaSize.width();
    const qreal arenaX = (widgetPosition.x() - viewport.left()) / scale;
    const qreal arenaY = (widgetPosition.y() - viewport.top()) / scale;

    return QPointF(
        std::clamp(arenaX, 0.0, arenaSize.width()),
        std::clamp(arenaY, 0.0, arenaSize.height()));
}

void GameWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor(11, 15, 20));

    if (viewModel_ == nullptr) {
        return;
    }

    const QSizeF arenaSize = viewModel_->logicalArenaSize();
    const QRectF viewport = arenaViewport();
    const GameSnapshot& snapshot = viewModel_->snapshot();
    const QRectF arenaRect(0.0, 0.0, arenaSize.width(), arenaSize.height());

    painter.fillRect(viewport, QColor(20, 26, 34));
    painter.save();
    painter.setClipRect(viewport);
    painter.translate(viewport.topLeft());
    painter.scale(viewport.width() / arenaSize.width(), viewport.height() / arenaSize.height());

    painter.setPen(QPen(QColor(88, 103, 117), 2));
    painter.drawRect(arenaRect.adjusted(8.0, 8.0, -8.0, -8.0));

    for (const ObstacleSnapshot& obstacle : snapshot.obstacles) {
        const QRectF obstacleRect(
            obstacle.center.x - obstacle.halfSize.x,
            obstacle.center.y - obstacle.halfSize.y,
            obstacle.halfSize.x * 2.0F,
            obstacle.halfSize.y * 2.0F);
        const QRectF shadowRect = obstacleRect.translated(6.0, 6.0);
        const float durability = obstacle.maxHealth > 0
            ? std::clamp(static_cast<float>(obstacle.health) / static_cast<float>(obstacle.maxHealth), 0.0F, 1.0F)
            : 1.0F;

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(10, 14, 18, 95));
        painter.drawRoundedRect(shadowRect, 10.0, 10.0);

        painter.setBrush(QColor(
            static_cast<int>(64 + durability * 32.0F),
            static_cast<int>(72 + durability * 24.0F),
            static_cast<int>(78 + durability * 26.0F)));
        painter.drawRoundedRect(obstacleRect, 10.0, 10.0);

        painter.setBrush(QColor(
            static_cast<int>(98 + durability * 30.0F),
            static_cast<int>(108 + durability * 28.0F),
            static_cast<int>(116 + durability * 29.0F),
            190));
        painter.drawRoundedRect(
            QRectF(obstacleRect.x() + 6.0, obstacleRect.y() + 6.0, obstacleRect.width() - 12.0, std::max(10.0, obstacleRect.height() * 0.32)),
            7.0,
            7.0);

        painter.setPen(QPen(QColor(148, 161, 172, 140), 1.5));
        painter.drawRoundedRect(obstacleRect.adjusted(1.0, 1.0, -1.0, -1.0), 10.0, 10.0);

        if (durability < 0.8F) {
            painter.setPen(QPen(QColor(34, 40, 48, 170), 2.0));
            painter.drawLine(
                QPointF(obstacleRect.center().x() - obstacleRect.width() * 0.18, obstacleRect.y() + obstacleRect.height() * 0.22),
                QPointF(obstacleRect.center().x() + obstacleRect.width() * 0.08, obstacleRect.y() + obstacleRect.height() * 0.6));
        }
        if (durability < 0.55F) {
            painter.setPen(QPen(QColor(22, 28, 34, 190), 2.0));
            painter.drawLine(
                QPointF(obstacleRect.x() + obstacleRect.width() * 0.68, obstacleRect.y() + obstacleRect.height() * 0.18),
                QPointF(obstacleRect.x() + obstacleRect.width() * 0.52, obstacleRect.y() + obstacleRect.height() * 0.75));
        }
        if (durability < 0.35F) {
            painter.setPen(QPen(QColor(18, 22, 28, 210), 2.2));
            painter.drawLine(
                QPointF(obstacleRect.x() + obstacleRect.width() * 0.28, obstacleRect.y() + obstacleRect.height() * 0.72),
                QPointF(obstacleRect.x() + obstacleRect.width() * 0.74, obstacleRect.y() + obstacleRect.height() * 0.4));
        }
    }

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

    for (const ImpactEffectSnapshot& effect : snapshot.effects) {
        const QColor color = impactColor(effect.kind);
        painter.setPen(QPen(color, 3));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QPointF(effect.position.x, effect.position.y), effect.radius, effect.radius);
        painter.setPen(QPen(QColor(color.red(), color.green(), color.blue(), 90), 1.5));
        painter.drawEllipse(QPointF(effect.position.x, effect.position.y), effect.radius * 0.65F, effect.radius * 0.65F);
    }

    for (const EnemySnapshot& enemy : snapshot.enemies) {
        if (enemy.kind == EnemyKind::boss && (enemy.invulnerable || enemy.shielded || enemy.charging)) {
            QColor auraColor(255, 214, 138, 120);
            if (enemy.shielded) {
                auraColor = QColor(126, 208, 255, 125);
            } else if (enemy.charging) {
                auraColor = QColor(255, 126, 116, 120);
            }

            painter.setPen(QPen(auraColor, enemy.shielded ? 3.0 : 2.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(
                QPointF(enemy.position.x, enemy.position.y),
                enemy.radius * (enemy.shielded ? 1.7F : 1.45F),
                enemy.radius * (enemy.shielded ? 1.7F : 1.45F));
        }

        painter.setBrush(enemyBaseColor(enemy.kind));
        painter.setPen(Qt::NoPen);
        drawEnemyShape(painter, enemy);
        drawHealthBar(
            painter,
            QPointF(enemy.position.x, enemy.position.y),
            enemy.radius,
            enemy.health,
            enemy.maxHealth,
            enemyHealthColor(enemy.kind));
    }

    for (const ProjectileSnapshot& projectile : snapshot.projectiles) {
        painter.setBrush(projectileColor(projectile));
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(QPointF(projectile.position.x, projectile.position.y), projectile.radius, projectile.radius);
    }

    for (const PlayerSnapshot& player : snapshot.players) {
        if (player.slowRemaining > 0.0F) {
            painter.setPen(QPen(QColor(112, 215, 255, 170), 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(QPointF(player.position.x, player.position.y), player.radius * 1.35F, player.radius * 1.35F);
        }
        if (player.weakenRemaining > 0.0F) {
            painter.setPen(QPen(QColor(255, 168, 104, 170), 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(QPointF(player.position.x, player.position.y), player.radius * 1.6F, player.radius * 1.6F);
        }
        if (player.silenceRemaining > 0.0F) {
            painter.setPen(QPen(QColor(193, 140, 255, 170), 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(QPointF(player.position.x, player.position.y), player.radius * 1.9F, player.radius * 1.9F);
        }

        painter.setBrush(player.id == PlayerId::one ? QColor(68, 191, 110) : QColor(94, 153, 255));
        if (player.role == PlayerRole::finalBoss) {
            painter.setBrush(QColor(210, 82, 70));
        }
        painter.setPen(Qt::NoPen);
        drawPlayerShape(painter, player);
        if (player.id == PlayerId::two && player.role == PlayerRole::survivor) {
            painter.setPen(QPen(QColor(180, 220, 255, 190), 2));
            const QPointF start(player.position.x, player.position.y);
            const QPointF end(player.position.x + player.aimDirection.x * 36.0F, player.position.y + player.aimDirection.y * 36.0F);
            painter.drawLine(start, end);
        }
        drawHealthBar(
            painter,
            QPointF(player.position.x, player.position.y),
            player.radius,
            player.health,
            player.maxHealth,
            player.role == PlayerRole::finalBoss ? QColor(255, 133, 121) : (player.id == PlayerId::one ? QColor(88, 225, 128) : QColor(119, 182, 255)));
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
            QString("%1 %2  HP %3/%4  Lv %5  XP %6/%7")
                .arg(playerLabel)
                .arg(roleText(player))
                .arg(player.health)
                .arg(player.maxHealth)
                .arg(player.level)
                .arg(player.experience)
                .arg(player.experienceToNextLevel));
        playerLine += 18;
        QStringList statusParts {};
        if (player.autoAim && player.role != PlayerRole::finalBoss) {
            statusParts << "Auto aim";
        }
        if (player.role == PlayerRole::finalBoss) {
            statusParts << "Skills: F / G / H";
        } else if (player.id == PlayerId::two) {
            statusParts << "Aim: mouse";
        }
        if (player.slowRemaining > 0.0F) {
            statusParts << QString("Slow %1s").arg(player.slowRemaining, 0, 'f', 1);
        }
        if (player.weakenRemaining > 0.0F) {
            statusParts << QString("Weaken x%1 %2s").arg(player.damageMultiplier, 0, 'f', 1).arg(player.weakenRemaining, 0, 'f', 1);
        }
        if (player.silenceRemaining > 0.0F) {
            statusParts << QString("Silenced %1s").arg(player.silenceRemaining, 0, 'f', 1);
        }
        if (!statusParts.isEmpty()) {
            painter.setPen(QColor(215, 225, 238));
            painter.drawText(24, playerLine, statusParts.join("  |  "));
        }
        playerLine += 22;
    }

    if (snapshot.hud.phase == GamePhase::finale) {
        painter.drawText(24, playerLine + 2, "Finale: P2 survives the betrayal, P1 controls the boss");
    }

    if (snapshot.hud.phase == GamePhase::paused) {
        painter.setPen(QColor(255, 245, 200));
        painter.drawText(arenaRect, Qt::AlignCenter, "Paused");
    } else if (snapshot.hud.phase == GamePhase::victory) {
        painter.setPen(QColor(215, 255, 180));
        const QString winnerText = snapshot.hud.winner.has_value()
            ? (snapshot.hud.winner.value() == PlayerId::one ? "Player 1 Wins" : "Player 2 Survived")
            : QString("Victory");
        painter.drawText(arenaRect, Qt::AlignCenter, winnerText);
    } else if (snapshot.hud.phase == GamePhase::defeat) {
        painter.setPen(QColor(255, 205, 190));
        painter.drawText(arenaRect, Qt::AlignCenter, "Defeat");
    }

    painter.restore();
}

void GameWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (viewModel_ != nullptr) {
        const QPointF arenaPosition = mapToArena(event->position());
        viewModel_->setAimTarget(PlayerId::two, {static_cast<float>(arenaPosition.x()), static_cast<float>(arenaPosition.y())});
    }

    QWidget::mouseMoveEvent(event);
}

void GameWidget::mousePressEvent(QMouseEvent* event)
{
    if (viewModel_ != nullptr && event->button() == Qt::LeftButton) {
        const QPointF arenaPosition = mapToArena(event->position());
        viewModel_->setAimTarget(PlayerId::two, {static_cast<float>(arenaPosition.x()), static_cast<float>(arenaPosition.y())});
        viewModel_->setFiring(PlayerId::two, true);
    }

    QWidget::mousePressEvent(event);
}

void GameWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (viewModel_ != nullptr && event->button() == Qt::LeftButton) {
        viewModel_->setFiring(PlayerId::two, false);
    }

    QWidget::mouseReleaseEvent(event);
}

}  // namespace shooter
