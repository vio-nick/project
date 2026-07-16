#include "view/GameWidget.h"

#include <algorithm>
#include <array>
#include <QLineF>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>
#include <QPixmap>
#include <QSet>
#include <QtMath>

#include <utility>

namespace shooter {

namespace {

QRectF fitRectWithAspectRatio(const QRectF& bounds, const QSizeF& contentSize)
{
    if (bounds.isEmpty() || contentSize.isEmpty()) {
        return {};
    }

    // 统一缩放并居中，防止窗口比例变化时拉伸游戏场地。
    const qreal scale = std::min(
        bounds.width() / contentSize.width(),
        bounds.height() / contentSize.height());
    const QSizeF scaledSize(contentSize.width() * scale, contentSize.height() * scale);
    const QPointF topLeft(
        bounds.left() + (bounds.width() - scaledSize.width()) * 0.5,
        bounds.top() + (bounds.height() - scaledSize.height()) * 0.5);
    return QRectF(topLeft, scaledSize);
}

int playerDirectionRow(const shooter::Vec2& direction)
{
    if (std::abs(direction.x) < 0.35F) {
        return direction.y < 0.0F ? 5 : 0;
    }
    if (direction.x < 0.0F) {
        return direction.y < 0.0F ? 2 : 1;
    }
    return direction.y < 0.0F ? 4 : 3;
}

bool drawSpriteFrame(
    QPainter& painter,
    const QPixmap& sheet,
    const QSize& frameSize,
    int frameCount,
    int row,
    int frameIndex,
    const QRectF& target,
    bool flipHorizontal = false)
{
    if (sheet.isNull() || frameSize.isEmpty() || frameCount <= 0) {
        return false;
    }

    const int safeFrame = frameIndex % frameCount;
    const QRect source(safeFrame * frameSize.width(), row * frameSize.height(), frameSize.width(), frameSize.height());
    if (!sheet.rect().contains(source)) {
        return false;
    }

    painter.save();
    if (flipHorizontal) {
        painter.translate(target.left() + target.right(), 0.0);
        painter.scale(-1.0, 1.0);
    }
    painter.drawPixmap(target, sheet, source);
    painter.restore();
    return true;
}

void drawWeapon(
    QPainter& painter,
    const QPixmap& weapon,
    const QPointF& playerCenter,
    const shooter::Vec2& aimDirection,
    float playerRadius)
{
    if (weapon.isNull() || shooter::lengthSquared(aimDirection) <= 0.0001F) {
        return;
    }

    const QPointF weaponCenter(
        playerCenter.x() + aimDirection.x * (playerRadius + 9.0F),
        playerCenter.y() + aimDirection.y * (playerRadius + 9.0F));
    const qreal angleDegrees = qRadiansToDegrees(std::atan2(aimDirection.y, aimDirection.x));

    painter.save();
    painter.translate(weaponCenter);
    painter.rotate(angleDegrees);
    painter.drawPixmap(
        QRectF(-weapon.width() * 0.5, -weapon.height() * 0.5, weapon.width(), weapon.height()),
        weapon,
        weapon.rect());
    painter.restore();
}

bool drawEffectFrame(
    QPainter& painter,
    const QPixmap& sheet,
    int frameCount,
    int row,
    float elapsedSeconds,
    const QRectF& target)
{
    const int frame = std::clamp(static_cast<int>(elapsedSeconds * 12.0F), 0, frameCount - 1);
    return drawSpriteFrame(painter, sheet, QSize(64, 64), frameCount, row, frame, target);
}

void drawTexturedBar(
    QPainter& painter,
    const QPixmap& frame,
    const QPixmap& fill,
    const QRectF& bounds,
    qreal ratio,
    const QColor& fallbackBackground,
    const QColor& fallbackFill)
{
    ratio = std::clamp(ratio, 0.0, 1.0);
    if (frame.isNull() || fill.isNull()) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(fallbackBackground);
        painter.drawRect(bounds);
        painter.setBrush(fallbackFill);
        painter.drawRect(QRectF(bounds.left(), bounds.top(), bounds.width() * ratio, bounds.height()));
        return;
    }

    const QRectF fillBounds = bounds.adjusted(3.0, 3.0, -3.0, -3.0);
    const int sourceWidth = std::max(1, static_cast<int>(fill.width() * ratio));
    painter.drawPixmap(
        QRectF(fillBounds.left(), fillBounds.top(), fillBounds.width() * ratio, fillBounds.height()),
        fill,
        QRect(0, 0, sourceWidth, fill.height()));
    painter.drawPixmap(bounds, frame, frame.rect());
}

void drawHealthBar(
    QPainter& painter,
    const QPointF& center,
    float radius,
    int health,
    int maxHealth,
    const QPixmap& frame,
    const QPixmap& fill)
{
    if (maxHealth <= 0) {
        return;
    }

    const qreal width = radius * 2.0;
    const QRectF bounds(center.x() - radius, center.y() - radius - 9.0, width, 4.0);
    const qreal ratio = std::clamp(static_cast<qreal>(health) / maxHealth, 0.0, 1.0);
    drawTexturedBar(painter, frame, fill, bounds, ratio, QColor(52, 35, 40), QColor(86, 218, 122));
}

void drawExperienceBar(
    QPainter& painter,
    const QPointF& center,
    float radius,
    int experience,
    int experienceToNextLevel,
    const QPixmap& frame,
    const QPixmap& fill)
{
    if (experienceToNextLevel <= 0) {
        return;
    }

    const qreal width = radius * 2.0;
    const QRectF bounds(center.x() - radius, center.y() - radius - 15.0, width, 3.0);
    const qreal ratio = std::clamp(static_cast<qreal>(experience) / experienceToNextLevel, 0.0, 1.0);
    drawTexturedBar(painter, frame, fill, bounds, ratio, QColor(27, 43, 63), QColor(111, 219, 255));
}

void drawObstacleDurabilityBar(QPainter& painter, const QRectF& bounds, int health, int maxHealth)
{
    if (maxHealth <= 0) {
        return;
    }

    const qreal ratio = std::clamp(static_cast<qreal>(health) / maxHealth, 0.0, 1.0);
    const QRectF bar(bounds.left(), bounds.top() - 6.0, bounds.width(), 3.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(33, 42, 54, 210));
    painter.drawRect(bar);
    painter.setBrush(ratio > 0.5 ? QColor(126, 208, 129) : (ratio > 0.25 ? QColor(243, 198, 92) : QColor(235, 108, 96)));
    painter.drawRect(QRectF(bar.left(), bar.top(), bar.width() * ratio, bar.height()));
}

QString phaseHeadline(shooter::GamePhase phase)
{
    switch (phase) {
    case shooter::GamePhase::bossFight:
        return "Boss Fight";
    case shooter::GamePhase::finalDialogue:
        return "Betrayal";
    case shooter::GamePhase::finalBattle:
        return "Final Battle";
    case shooter::GamePhase::paused:
        return "Paused";
    case shooter::GamePhase::defeated:
        return "Defeated";
    case shooter::GamePhase::victory:
        return "Victory";
    case shooter::GamePhase::playing:
    default:
        return {};
    }
}

struct FinalDialogueLine {
    shooter::PlayerId speaker {shooter::PlayerId::two};
    const char* text {""};
};

constexpr std::array<FinalDialogueLine, 5> kFinalDialogueLines {{
    {shooter::PlayerId::two, "终于结束了。我们撑过来了。"},
    {shooter::PlayerId::one, "是啊。多亏你替我清开了最后一条路。"},
    {shooter::PlayerId::two, "等等……你手里的武器，为什么还亮着？"},
    {shooter::PlayerId::one, "因为这座竞技场，只允许一个人活着离开。"},
    {shooter::PlayerId::one, "别回头，最后一轮。"},
}};

}  // namespace

GameWidget::GameWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(960, 540);
    setMouseTracking(true);

    const QPixmap floorSheet(":/assets/arena/floor.png");
    if (!floorSheet.isNull()) {
        arenaFloorTile_ = floorSheet.copy(320, 16, 16, 16).scaled(32, 32, Qt::IgnoreAspectRatio, Qt::FastTransformation);
    }
    const QPixmap borderSheet(":/assets/arena/border.png");
    if (!borderSheet.isNull()) {
        arenaBorderTile_ = borderSheet.copy(16, 16, 16, 16).scaled(32, 32, Qt::IgnoreAspectRatio, Qt::FastTransformation);
    }
    playerOneSprite_.load(":/assets/characters/p1_support.png");
    playerOneWalkSprite_.load(":/assets/characters/p1_support_walk.png");
    playerTwoSprite_.load(":/assets/characters/p2_survivor.png");
    playerTwoWalkSprite_.load(":/assets/characters/p2_survivor_walk.png");
    finalBossSprite_.load(":/assets/characters/p1_final_boss.png");
    playerOneGunSprite_.load(":/assets/weapons/p1_gun.png");
    playerTwoGunSprite_.load(":/assets/weapons/p2_gun.png");
    chaserSprite_.load(":/assets/enemies/chaser.png");
    rangedSprite_.load(":/assets/enemies/ranged.png");
    stageBossSprite_.load(":/assets/enemies/stage_boss.png");
    summonedMinionSprite_.load(":/assets/enemies/summoned_minion.png");
    playerProjectileSprite_.load(":/assets/projectiles/player.png");
    enemyProjectileSprite_.load(":/assets/projectiles/enemy.png");
    experienceOrbSprite_.load(":/assets/pickups/experience_orb.png");
    obstacleBreakEffectSprite_.load(":/assets/effects/obstacle_break.png");
    bossChargeWarningSprite_.load(":/assets/effects/boss_charge_warning.png");
    finalBossChargeWarningSprite_.load(":/assets/effects/final_boss_charge_warning.png");
    summonEffectSprite_.load(":/assets/effects/summon.png");
    playerHitEffectSprite_.load(":/assets/effects/hit_player.png");
    enemyHitEffectSprite_.load(":/assets/effects/hit_enemy.png");
    levelUpEffectSprite_.load(":/assets/effects/level_up.png");
    transformEffectSprite_.load(":/assets/effects/transform.png");
    spawnEffectSprite_.load(":/assets/effects/spawn.png");
    healthBarFrameSprite_.load(":/assets/ui/health_bar_frame.png");
    healthBarFillSprite_.load(":/assets/ui/health_bar_fill.png");
    bossHealthBarFrameSprite_.load(":/assets/ui/boss_health_bar_frame.png");
    bossHealthBarFillSprite_.load(":/assets/ui/boss_health_bar_fill.png");
    experienceBarFrameSprite_.load(":/assets/ui/experience_bar_frame.png");
    experienceBarFillSprite_.load(":/assets/ui/experience_bar_fill.png");
}

void GameWidget::setScene(SceneProperty scene)
{
    scene_ = scene;
}

void GameWidget::setArenaSize(ArenaSizeProperty arenaSize)
{
    arenaSize_ = arenaSize;
}

void GameWidget::refreshScene()
{
    updateMotionState();
    update();
}

void GameWidget::refreshArenaSize()
{
    update();
}

void GameWidget::updateMotionState()
{
    if (scene_ == nullptr) {
        playerPositionKnown_.fill(false);
        playerMoving_.fill(false);
        playerVisualStateKnown_.fill(false);
        previousEnemyPositions_.clear();
        enemyFacingLeft_.clear();
        previousEnemyVisualStates_.clear();
        previousObstacleBounds_.clear();
        activeVisualEffects_.clear();
        lastSceneSeconds_ = -1.0F;
        return;
    }

    for (const PlayerSnapshot& player : scene_->players) {
        const std::size_t index = static_cast<std::size_t>(player.id);
        if (index >= playerMoving_.size()) {
            continue;
        }

        const QPointF current(player.position.x, player.position.y);
        playerMoving_[index] = playerPositionKnown_[index]
            && QLineF(previousPlayerPositions_[index], current).length() > 0.05;
        previousPlayerPositions_[index] = current;
        playerPositionKnown_[index] = true;
    }

    QSet<int> currentEnemyIds;
    for (const EnemySnapshot& enemy : scene_->enemies) {
        currentEnemyIds.insert(enemy.id);
        const QPointF current(enemy.position.x, enemy.position.y);
        const auto previous = previousEnemyPositions_.constFind(enemy.id);
        if (previous != previousEnemyPositions_.cend()) {
            const qreal deltaX = current.x() - previous->x();
            if (std::abs(deltaX) > 0.05) {
                enemyFacingLeft_[enemy.id] = deltaX < 0.0;
            }
        }
        previousEnemyPositions_[enemy.id] = current;
    }

    for (auto iterator = previousEnemyPositions_.begin(); iterator != previousEnemyPositions_.end();) {
        if (!currentEnemyIds.contains(iterator.key())) {
            enemyFacingLeft_.remove(iterator.key());
            iterator = previousEnemyPositions_.erase(iterator);
        } else {
            ++iterator;
        }
    }

    updateVisualEffects();
}

void GameWidget::addVisualEffect(VisualEffectType type, const QPointF& position, float startedAt)
{
    activeVisualEffects_.append({type, position, startedAt});
}

void GameWidget::updateVisualEffects()
{
    if (scene_ == nullptr) {
        return;
    }

    const float currentSeconds = scene_->hud.elapsedSeconds;
    if (currentSeconds < lastSceneSeconds_) {
        playerVisualStateKnown_.fill(false);
        previousEnemyVisualStates_.clear();
        previousObstacleBounds_.clear();
        activeVisualEffects_.clear();
    }

    for (const PlayerSnapshot& player : scene_->players) {
        const std::size_t index = static_cast<std::size_t>(player.id);
        if (index >= playerVisualStateKnown_.size()) {
            continue;
        }

        const QPointF position(player.position.x, player.position.y);
        if (playerVisualStateKnown_[index]) {
            if (player.health < previousPlayerHealth_[index]) {
                addVisualEffect(VisualEffectType::playerHit, position, currentSeconds);
            }
            if (player.level > previousPlayerLevel_[index]) {
                addVisualEffect(VisualEffectType::levelUp, position, currentSeconds);
            }
            if (player.form != previousPlayerForm_[index] && player.form == PlayerForm::finalBoss) {
                addVisualEffect(VisualEffectType::transform, position, currentSeconds);
            }
        }

        previousPlayerHealth_[index] = player.health;
        previousPlayerLevel_[index] = player.level;
        previousPlayerForm_[index] = player.form;
        playerVisualStateKnown_[index] = true;
    }

    QHash<int, EnemyVisualState> currentEnemyStates;
    for (const EnemySnapshot& enemy : scene_->enemies) {
        const QPointF position(enemy.position.x, enemy.position.y);
        const auto previous = previousEnemyVisualStates_.constFind(enemy.id);
        if (previous == previousEnemyVisualStates_.cend()) {
            addVisualEffect(
                enemy.isSummoned ? VisualEffectType::summon : VisualEffectType::spawn,
                position,
                currentSeconds);
        } else if (enemy.health < previous->health) {
            addVisualEffect(VisualEffectType::enemyHit, position, currentSeconds);
        }
        currentEnemyStates.insert(enemy.id, {position, enemy.health, enemy.isSummoned});
    }
    previousEnemyVisualStates_ = std::move(currentEnemyStates);

    QHash<int, QRectF> currentObstacleBounds;
    for (const ObstacleSnapshot& obstacle : scene_->obstacles) {
        currentObstacleBounds.insert(
            obstacle.id,
            QRectF(obstacle.bounds.x, obstacle.bounds.y, obstacle.bounds.width, obstacle.bounds.height));
    }
    for (auto iterator = previousObstacleBounds_.cbegin(); iterator != previousObstacleBounds_.cend(); ++iterator) {
        if (!currentObstacleBounds.contains(iterator.key())) {
            addVisualEffect(VisualEffectType::obstacleBreak, iterator->center(), currentSeconds);
        }
    }
    previousObstacleBounds_ = std::move(currentObstacleBounds);

    activeVisualEffects_.erase(
        std::remove_if(
            activeVisualEffects_.begin(),
            activeVisualEffects_.end(),
            [currentSeconds](const ActiveVisualEffect& effect) {
                return currentSeconds - effect.startedAt > 1.4F;
            }),
        activeVisualEffects_.end());
    lastSceneSeconds_ = currentSeconds;
}

QRectF GameWidget::arenaViewport() const
{
    if (arenaSize_ == nullptr) {
        return {};
    }

    return fitRectWithAspectRatio(rect(), *arenaSize_);
}

QPointF GameWidget::mapToArena(const QPointF& widgetPosition) const
{
    const QRectF viewport = arenaViewport();
    if (arenaSize_ == nullptr || viewport.isEmpty()) {
        return widgetPosition;
    }

    if (arenaSize_->isEmpty()) {
        return widgetPosition;
    }

    const qreal scale = viewport.width() / arenaSize_->width();
    const qreal arenaX = (widgetPosition.x() - viewport.left()) / scale;
    const qreal arenaY = (widgetPosition.y() - viewport.top()) / scale;

    return QPointF(
        std::clamp(arenaX, 0.0, arenaSize_->width()),
        std::clamp(arenaY, 0.0, arenaSize_->height()));
}

void GameWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
    painter.fillRect(rect(), QColor(12, 16, 22));

    if (scene_ == nullptr || arenaSize_ == nullptr) {
        return;
    }

    const QRectF viewport = arenaViewport();
    if (viewport.isEmpty() || arenaSize_->isEmpty()) {
        return;
    }

    painter.fillRect(viewport, arenaFloorTile_.isNull() ? QBrush(QColor(20, 28, 38)) : QBrush(arenaFloorTile_));
    painter.save();
    // 以下绘制命令使用游戏场地坐标；裁剪可避免内容画到留白区域。
    painter.setClipRect(viewport);
    painter.translate(viewport.topLeft());
    painter.scale(viewport.width() / arenaSize_->width(), viewport.height() / arenaSize_->height());

    painter.setPen(arenaBorderTile_.isNull()
            ? QPen(QColor(104, 124, 148), 2.0)
            : QPen(QBrush(arenaBorderTile_), 10.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRectF(0.0, 0.0, arenaSize_->width(), arenaSize_->height()).adjusted(6.0, 6.0, -6.0, -6.0));

    for (const ObstacleSnapshot& obstacle : scene_->obstacles) {
        const QRectF bounds(obstacle.bounds.x, obstacle.bounds.y, obstacle.bounds.width, obstacle.bounds.height);
        const qreal healthRatio = obstacle.maxHealth > 0
            ? std::clamp(static_cast<qreal>(obstacle.health) / obstacle.maxHealth, 0.0, 1.0)
            : 1.0;
        const QColor borderColor = healthRatio > 0.5
            ? QColor(134, 148, 166)
            : (healthRatio > 0.25 ? QColor(186, 149, 103) : QColor(212, 108, 108));
        const QColor fillColor = healthRatio > 0.5
            ? QColor(67, 76, 89)
            : (healthRatio > 0.25 ? QColor(104, 86, 74) : QColor(111, 68, 68));
        painter.setPen(QPen(borderColor, 1.5));
        painter.setBrush(arenaBorderTile_.isNull() ? QBrush(fillColor) : QBrush(arenaBorderTile_));
        painter.drawRoundedRect(bounds, 6.0, 6.0);
        if (!arenaBorderTile_.isNull() && healthRatio <= 0.5) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(fillColor);
            painter.setOpacity(healthRatio > 0.25 ? 0.35 : 0.6);
            painter.drawRoundedRect(bounds, 6.0, 6.0);
            painter.setOpacity(1.0);
        }
        painter.setPen(QPen(QColor(96, 108, 123), 1.0));
        painter.drawLine(bounds.topLeft() + QPointF(8.0, 8.0), bounds.bottomRight() - QPointF(8.0, 8.0));
        painter.drawLine(QPointF(bounds.left() + 8.0, bounds.bottom() - 8.0), QPointF(bounds.right() - 8.0, bounds.top() + 8.0));
        drawObstacleDurabilityBar(painter, bounds, obstacle.health, obstacle.maxHealth);
    }

    const int animationFrame = static_cast<int>(scene_->hud.elapsedSeconds * 8.0F);
    for (const ExperienceOrbSnapshot& orb : scene_->experienceOrbs) {
        const QPointF center(orb.position.x, orb.position.y);
        const QRectF target(center.x() - 12.0, center.y() - 12.0, 24.0, 24.0);
        if (drawSpriteFrame(
                painter,
                experienceOrbSprite_,
                QSize(64, 64),
                5,
                0,
                animationFrame,
                target)) {
            continue;
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(84, 208, 255, 72));
        painter.drawEllipse(center, orb.radius * 1.8F, orb.radius * 1.8F);
        painter.setBrush(QColor(111, 229, 255));
        painter.drawEllipse(center, orb.radius, orb.radius);
        painter.setBrush(QColor(225, 253, 255));
        painter.drawEllipse(center, orb.radius * 0.35F, orb.radius * 0.35F);
    }

    for (const ProjectileSnapshot& projectile : scene_->projectiles) {
        const QPixmap& projectileSprite = projectile.faction == ProjectileFaction::player
            ? playerProjectileSprite_
            : enemyProjectileSprite_;
        const QRectF spriteTarget(
            projectile.position.x - 8.0,
            projectile.position.y - 8.0,
            16.0,
            16.0);
        if (!drawSpriteFrame(painter, projectileSprite, QSize(16, 16), 4, 0, animationFrame, spriteTarget)) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(projectile.faction == ProjectileFaction::player ? QColor(148, 196, 255) : QColor(255, 114, 98));
            painter.drawEllipse(QPointF(projectile.position.x, projectile.position.y), projectile.radius, projectile.radius);
        }
    }

    const EnemySnapshot* stageBoss = nullptr;
    for (const EnemySnapshot& enemy : scene_->enemies) {
        const QColor color = enemy.isSummoned
            ? QColor(245, 198, 86)
            : (enemy.type == EnemyType::chaser
                ? QColor(225, 133, 83)
                : (enemy.type == EnemyType::ranged ? QColor(191, 109, 225) : QColor(224, 70, 77)));
        const QPixmap* enemySprite = enemy.isSummoned
            ? &summonedMinionSprite_
            : (enemy.type == EnemyType::chaser ? &chaserSprite_ : (enemy.type == EnemyType::ranged ? &rangedSprite_ : &stageBossSprite_));
        const qreal spriteSize = enemy.type == EnemyType::boss ? 80.0 : 48.0;
        const QRectF spriteTarget(
            enemy.position.x - spriteSize * 0.5,
            enemy.position.y - spriteSize * 0.5,
            spriteSize,
            spriteSize);
        const bool spriteDrawn = drawSpriteFrame(
            painter,
            *enemySprite,
            QSize(64, 64),
            6,
            0,
            animationFrame,
            spriteTarget,
            enemyFacingLeft_.value(enemy.id, false));
        if (!spriteDrawn) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(color);
            painter.drawEllipse(QPointF(enemy.position.x, enemy.position.y), enemy.radius, enemy.radius);
        }
        if (enemy.isSummoned) {
            painter.setPen(QPen(QColor(245, 198, 86), 2.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(QPointF(enemy.position.x, enemy.position.y), enemy.radius + 3.0F, enemy.radius + 3.0F);
        }
        if (enemy.type == EnemyType::boss && enemy.isCharging) {
            const QRectF warningTarget(
                enemy.position.x - 48.0,
                enemy.position.y - 48.0,
                96.0,
                96.0);
            if (!drawSpriteFrame(
                    painter,
                    bossChargeWarningSprite_,
                    QSize(64, 64),
                    10,
                    4,
                    animationFrame,
                    warningTarget)) {
                painter.setPen(QPen(QColor(255, 221, 104), 3.0));
                painter.setBrush(Qt::NoBrush);
                painter.drawEllipse(QPointF(enemy.position.x, enemy.position.y), enemy.radius + 5.0F, enemy.radius + 5.0F);
            }
        }
        if (enemy.type == EnemyType::boss) {
            stageBoss = &enemy;
        } else {
            drawHealthBar(
                painter,
                QPointF(enemy.position.x, enemy.position.y - enemy.radius),
                enemy.radius,
                enemy.health,
                enemy.maxHealth,
                healthBarFrameSprite_,
                healthBarFillSprite_);
        }
    }

    const PlayerSnapshot* finalBossPlayer = nullptr;
    for (const PlayerSnapshot& player : scene_->players) {
        const bool isFinalBoss = player.form == PlayerForm::finalBoss;
        const std::size_t playerIndex = static_cast<std::size_t>(player.id);
        const bool isMoving = playerIndex < playerMoving_.size() && playerMoving_[playerIndex];
        const QPixmap& playerSprite = isFinalBoss
            ? finalBossSprite_
            : (player.id == PlayerId::one
                    ? (isMoving ? playerOneWalkSprite_ : playerOneSprite_)
                    : (isMoving ? playerTwoWalkSprite_ : playerTwoSprite_));
        const QSize frameSize = isFinalBoss ? QSize(64, 64) : QSize(48, 64);
        const int frameCount = isFinalBoss ? 6 : 8;
        const int directionRow = isFinalBoss ? 0 : playerDirectionRow(player.aimDirection);
        const qreal spriteWidth = isFinalBoss ? 80.0 : 60.0;
        const qreal spriteHeight = isFinalBoss ? 80.0 : 80.0;
        const QRectF spriteTarget(
            player.position.x - spriteWidth * 0.5,
            player.position.y - spriteHeight * 0.5,
            spriteWidth,
            spriteHeight);
        const bool spriteDrawn = drawSpriteFrame(
            painter,
            playerSprite,
            frameSize,
            frameCount,
            directionRow,
            animationFrame,
            spriteTarget);
        if (!spriteDrawn) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(isFinalBoss ? QColor(224, 70, 77) : (player.id == PlayerId::one ? QColor(104, 214, 146) : QColor(84, 170, 255)));
            painter.drawEllipse(QPointF(player.position.x, player.position.y), player.radius, player.radius);
        }
        const QPointF start(player.position.x, player.position.y);
        if (!isFinalBoss) {
            drawWeapon(
                painter,
                player.id == PlayerId::one ? playerOneGunSprite_ : playerTwoGunSprite_,
                start,
                player.aimDirection,
                player.radius);
        }
        if (isFinalBoss && player.isCharging) {
            const QRectF warningTarget(
                player.position.x - 48.0,
                player.position.y - 48.0,
                96.0,
                96.0);
            if (!drawSpriteFrame(
                    painter,
                    finalBossChargeWarningSprite_,
                    QSize(64, 64),
                    10,
                    7,
                    animationFrame,
                    warningTarget)) {
                painter.setPen(QPen(QColor(255, 221, 104), 3.0));
                painter.setBrush(Qt::NoBrush);
                painter.drawEllipse(QPointF(player.position.x, player.position.y), player.radius + 5.0F, player.radius + 5.0F);
            }
        }

        if (isFinalBoss) {
            painter.setPen(QPen(QColor(255, 224, 224), 2.0));
            const QPointF end(
                player.position.x + player.aimDirection.x * 42.0F,
                player.position.y + player.aimDirection.y * 42.0F);
            painter.drawLine(start, end);
        }
        painter.setPen(Qt::NoPen);
        drawHealthBar(
            painter,
            start - QPointF(0.0, 30.0),
            player.radius,
            player.health,
            player.maxHealth,
            healthBarFrameSprite_,
            healthBarFillSprite_);
        if (player.id == PlayerId::two) {
            drawExperienceBar(
                painter,
                start,
                player.radius,
                player.experience,
                player.experienceToNextLevel,
                experienceBarFrameSprite_,
                experienceBarFillSprite_);
        }
        if (isFinalBoss) {
            finalBossPlayer = &player;
        }
    }

    for (const ActiveVisualEffect& effect : activeVisualEffects_) {
        const float age = scene_->hud.elapsedSeconds - effect.startedAt;
        const QPixmap* sheet = nullptr;
        int frameCount = 0;
        int row = 0;
        qreal size = 64.0;
        switch (effect.type) {
        case VisualEffectType::obstacleBreak:
            sheet = &obstacleBreakEffectSprite_;
            frameCount = 10;
            row = 4;
            size = 96.0;
            break;
        case VisualEffectType::playerHit:
            sheet = &playerHitEffectSprite_;
            frameCount = 8;
            row = 5;
            break;
        case VisualEffectType::enemyHit:
            sheet = &enemyHitEffectSprite_;
            frameCount = 8;
            row = 7;
            break;
        case VisualEffectType::levelUp:
            sheet = &levelUpEffectSprite_;
            frameCount = 16;
            row = 2;
            size = 80.0;
            break;
        case VisualEffectType::transform:
            sheet = &transformEffectSprite_;
            frameCount = 8;
            row = 1;
            size = 112.0;
            break;
        case VisualEffectType::summon:
            sheet = &summonEffectSprite_;
            frameCount = 11;
            row = 1;
            size = 72.0;
            break;
        case VisualEffectType::spawn:
            sheet = &spawnEffectSprite_;
            frameCount = 11;
            row = 3;
            size = 72.0;
            break;
        }
        if (sheet != nullptr) {
            drawEffectFrame(
                painter,
                *sheet,
                frameCount,
                row,
                age,
                QRectF(effect.position.x() - size * 0.5, effect.position.y() - size * 0.5, size, size));
        }
    }

    painter.restore();
    if (stageBoss != nullptr || finalBossPlayer != nullptr) {
        const int health = stageBoss != nullptr ? stageBoss->health : finalBossPlayer->health;
        const int maxHealth = stageBoss != nullptr ? stageBoss->maxHealth : finalBossPlayer->maxHealth;
        const qreal frameWidth = std::min(360.0, viewport.width() - 48.0);
        const QRectF bossFrameBounds(viewport.center().x() - frameWidth * 0.5, viewport.top() + 72.0, frameWidth, 24.0);
        const QRectF bossFillBounds(
            bossFrameBounds.center().x() - 125.0,
            bossFrameBounds.center().y() - 4.5,
            250.0,
            9.0);
        const qreal healthRatio = std::clamp(static_cast<qreal>(health) / std::max(1, maxHealth), 0.0, 1.0);
        painter.save();
        painter.setPen(QPen(QColor(255, 202, 112), 1.0));
        painter.setBrush(QColor(8, 12, 18, 230));
        painter.drawRoundedRect(bossFrameBounds.adjusted(-1.0, -1.0, 1.0, 1.0), 3.0, 3.0);
        if (!bossHealthBarFrameSprite_.isNull()) {
            painter.drawPixmap(bossFrameBounds, bossHealthBarFrameSprite_, bossHealthBarFrameSprite_.rect());
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(220, 70, 78));
        painter.drawRect(QRectF(
            bossFillBounds.left(),
            bossFillBounds.top(),
            bossFillBounds.width() * healthRatio,
            bossFillBounds.height()));
        painter.restore();
    }
    drawStatusPanel(painter, viewport);
    drawPhaseOverlay(painter, viewport);
}

void GameWidget::mouseMoveEvent(QMouseEvent* event)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPointF widgetPosition = event->position();
#else
    const QPointF widgetPosition = event->localPos();
#endif
    emit aimTargetChanged(mapToArena(widgetPosition));
    QWidget::mouseMoveEvent(event);
}

void GameWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        const QPointF widgetPosition = event->position();
#else
        const QPointF widgetPosition = event->localPos();
#endif
        emit aimTargetChanged(mapToArena(widgetPosition));
        emit firingChanged(true);
    }

    QWidget::mousePressEvent(event);
}

void GameWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        emit firingChanged(false);
    }

    QWidget::mouseReleaseEvent(event);
}

void GameWidget::drawStatusPanel(QPainter& painter, const QRectF& viewport) const
{
    if (scene_ == nullptr || viewport.width() < 280.0 || viewport.height() < 110.0) {
        return;
    }

    const PlayerSnapshot* playerOne = nullptr;
    const PlayerSnapshot* playerTwo = nullptr;
    for (const PlayerSnapshot& player : scene_->players) {
        if (player.id == PlayerId::one) {
            playerOne = &player;
        } else if (player.id == PlayerId::two) {
            playerTwo = &player;
        }
    }
    if (playerOne == nullptr || playerTwo == nullptr) {
        return;
    }

    const qreal panelWidth = std::min(258.0, viewport.width() - 24.0);
    const QRectF panel(viewport.left() + 12.0, viewport.top() + 12.0, panelWidth, 86.0);
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(QColor(132, 154, 178, 170), 1.0));
    painter.setBrush(QColor(8, 13, 20, 202));
    painter.drawRoundedRect(panel, 6.0, 6.0);

    QFont titleFont = painter.font();
    titleFont.setPointSize(9);
    titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.setPen(QColor(221, 229, 238));
    painter.drawText(panel.adjusted(10.0, 5.0, -10.0, -64.0), Qt::AlignLeft | Qt::AlignVCenter, "STATUS");

    QFont bodyFont = painter.font();
    bodyFont.setPointSize(8);
    bodyFont.setBold(false);
    painter.setFont(bodyFont);
    painter.setPen(QColor(204, 216, 230));
    const QRectF textBounds = panel.adjusted(10.0, 20.0, -10.0, -6.0);
    painter.drawText(
        textBounds.adjusted(0.0, 0.0, 0.0, -45.0),
        Qt::AlignLeft | Qt::AlignVCenter,
        QString("P1 HP %1/%2    P2 HP %3/%4")
            .arg(playerOne->health)
            .arg(playerOne->maxHealth)
            .arg(playerTwo->health)
            .arg(playerTwo->maxHealth));
    painter.drawText(
        textBounds.adjusted(0.0, 15.0, 0.0, -30.0),
        Qt::AlignLeft | Qt::AlignVCenter,
        QString("P2 Lv %1  XP %2/%3  DMG %4")
            .arg(playerTwo->level)
            .arg(playerTwo->experience)
            .arg(playerTwo->experienceToNextLevel)
            .arg(playerTwo->projectileDamage));

    const QString actionState = scene_->hud.phase == GamePhase::finalBattle
        ? QString("P1 Boss  F %1  G %2  H %3")
              .arg(playerOne->bossFanCooldownRemaining, 0, 'f', 1)
              .arg(playerOne->bossDashCooldownRemaining, 0, 'f', 1)
              .arg(playerOne->bossSummonCooldownRemaining, 0, 'f', 1)
        : QString("P1 WASD auto    P2 Arrows + Mouse");
    painter.drawText(textBounds.adjusted(0.0, 30.0, 0.0, -15.0), Qt::AlignLeft | Qt::AlignVCenter, actionState);
    painter.setPen(QColor(162, 188, 214));
    painter.drawText(
        textBounds.adjusted(0.0, 45.0, 0.0, 0.0),
        Qt::AlignLeft | Qt::AlignVCenter,
        "1/2/3 Stage    P Pause    R Restart");
    painter.restore();
}

void GameWidget::drawPhaseOverlay(QPainter& painter, const QRectF& viewport) const
{
    if (scene_ == nullptr) {
        return;
    }

    const GamePhase phase = scene_->hud.phase;
    if (phase == GamePhase::playing) {
        return;
    }

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (phase == GamePhase::finalDialogue) {
        const int dialogueIndex = std::clamp(
            scene_->hud.finalDialogueLine,
            0,
            static_cast<int>(kFinalDialogueLines.size()) - 1);
        const FinalDialogueLine& dialogueLine = kFinalDialogueLines.at(static_cast<std::size_t>(dialogueIndex));
        const auto speaker = std::find_if(scene_->players.cbegin(), scene_->players.cend(), [&dialogueLine](const PlayerSnapshot& player) {
            return player.id == dialogueLine.speaker;
        });
        if (speaker == scene_->players.cend()) {
            painter.restore();
            return;
        }

        const qreal scaleX = viewport.width() / arenaSize_->width();
        const qreal scaleY = viewport.height() / arenaSize_->height();
        const QPointF mouth(
            viewport.left() + speaker->position.x * scaleX,
            viewport.top() + (speaker->position.y - speaker->radius * 0.75F) * scaleY);

        QFont dialogueFont = painter.font();
        dialogueFont.setPointSize(13);
        painter.setFont(dialogueFont);
        const QString text = QString::fromUtf8(dialogueLine.text);
        const qreal maximumWidth = std::min(420.0, viewport.width() * 0.52);
        const QRectF measuredText = painter.boundingRect(
            QRectF(0.0, 0.0, maximumWidth - 32.0, 200.0),
            Qt::AlignLeft | Qt::TextWordWrap,
            text);
        const qreal bubbleWidth = std::clamp(measuredText.width() + 32.0, 180.0, maximumWidth);
        const qreal bubbleHeight = std::max(58.0, measuredText.height() + 26.0);
        QRectF bubble(mouth.x() - bubbleWidth * 0.5, mouth.y() - bubbleHeight - 18.0, bubbleWidth, bubbleHeight);
        bubble.moveLeft(std::clamp(bubble.left(), viewport.left() + 12.0, viewport.right() - bubble.width() - 12.0));
        bubble.moveTop(std::max(viewport.top() + 12.0, bubble.top()));

        const QColor accent = dialogueLine.speaker == PlayerId::one ? QColor(226, 116, 130) : QColor(102, 205, 238);
        painter.setPen(QPen(accent, 2.0));
        painter.setBrush(QColor(12, 17, 24, 232));
        const QPolygonF tail {
            QPointF(mouth.x() - 11.0, bubble.bottom()),
            QPointF(mouth.x() + 11.0, bubble.bottom()),
            QPointF(mouth.x(), mouth.y() - 4.0),
        };
        painter.drawPolygon(tail);
        painter.drawRoundedRect(bubble, 8.0, 8.0);

        painter.setPen(accent);
        QFont speakerFont = painter.font();
        speakerFont.setBold(true);
        painter.setFont(speakerFont);
        const QString speakerName = dialogueLine.speaker == PlayerId::one ? "P1" : "P2";
        painter.drawText(bubble.adjusted(14.0, 7.0, -14.0, -bubble.height() + 28.0), Qt::AlignLeft | Qt::AlignVCenter, speakerName);
        painter.setPen(QColor(235, 240, 247));
        dialogueFont.setBold(false);
        painter.setFont(dialogueFont);
        painter.drawText(bubble.adjusted(14.0, 27.0, -14.0, -9.0), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap, text);

        QFont hintFont = painter.font();
        hintFont.setPointSize(9);
        painter.setFont(hintFont);
        painter.setPen(QColor(210, 220, 232));
        const QRectF hintBounds(viewport.left(), viewport.bottom() - 34.0, viewport.width(), 24.0);
        painter.drawText(hintBounds, Qt::AlignCenter, "Space / Enter: 下一句");
        painter.restore();
        return;
    }

    if (phase == GamePhase::bossFight || phase == GamePhase::finalBattle) {
        const qreal bannerWidth = std::min(310.0, viewport.width() - 48.0);
        const QRectF banner(
            viewport.right() - bannerWidth - 24.0,
            viewport.top() + 16.0,
            bannerWidth,
            50.0);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(8, 12, 18, 188));
        painter.drawRoundedRect(banner, 12.0, 12.0);

        painter.setPen(phase == GamePhase::finalBattle ? QColor(255, 208, 115) : QColor(255, 156, 156));
        QFont titleFont = painter.font();
        titleFont.setPointSize(14);
        titleFont.setBold(true);
        painter.setFont(titleFont);
        painter.drawText(banner.adjusted(16.0, 7.0, -16.0, -20.0), Qt::AlignLeft | Qt::AlignVCenter, phaseHeadline(phase));

        painter.setPen(QColor(220, 228, 236));
        QFont detailFont = painter.font();
        detailFont.setPointSize(9);
        detailFont.setBold(false);
        painter.setFont(detailFont);
        const QString detail = phase == GamePhase::finalBattle
            ? "P1 uses F / G / H, P2 survives and finishes the duel"
            : "Cooperate to defeat the boss";
        painter.drawText(banner.adjusted(16.0, 22.0, -16.0, -6.0), Qt::AlignLeft | Qt::AlignVCenter, detail);
        painter.restore();
        return;
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(6, 10, 14, 176));
    painter.drawRoundedRect(viewport.adjusted(80.0, 80.0, -80.0, -80.0), 18.0, 18.0);

    painter.setPen(phase == GamePhase::victory ? QColor(120, 255, 168) : QColor(255, 196, 128));
    QFont titleFont = painter.font();
    titleFont.setPointSize(26);
    titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.drawText(viewport.adjusted(40.0, 120.0, -40.0, -140.0), Qt::AlignCenter, phaseHeadline(phase));

    painter.setPen(QColor(226, 232, 240));
    QFont bodyFont = painter.font();
    bodyFont.setPointSize(12);
    bodyFont.setBold(false);
    painter.setFont(bodyFont);
    QString bodyText {};
    switch (phase) {
    case GamePhase::paused:
        bodyText = "Press P to continue";
        break;
    case GamePhase::defeated:
        bodyText = "P2 was defeated. Press R to restart";
        break;
    case GamePhase::victory:
        bodyText = "P2 defeated the final boss. Press R to play again";
        break;
    default:
        break;
    }
    painter.drawText(viewport.adjusted(40.0, 200.0, -40.0, -60.0), Qt::AlignCenter, bodyText);
    painter.restore();
}

}  // namespace shooter
