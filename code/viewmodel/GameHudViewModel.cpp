#include "viewmodel/GameHudViewModel.h"

#include "viewmodel/GameSessionViewModel.h"

namespace shooter {

namespace {

QString upgradeText(UpgradeType upgrade)
{
    switch (upgrade) {
    case UpgradeType::damage:
        return "Damage +1";
    case UpgradeType::fireRate:
        return "Fire Rate +";
    case UpgradeType::moveSpeed:
        return "Move Speed +20";
    case UpgradeType::none:
    default:
        return "None";
    }
}

}  // namespace

GameHudViewModel::GameHudViewModel(
    GameSessionViewModel* sessionViewModel,
    QObject* parent)
    : QObject(parent)
    , sessionViewModel_(sessionViewModel)
{
    refreshFromSession();

    if (sessionViewModel_ != nullptr) {
        connect(sessionViewModel_, &GameSessionViewModel::hudChanged, this, &GameHudViewModel::refreshFromSession);
    }
}

const QString* GameHudViewModel::windowTitle() const
{
    return &windowTitle_;
}

const QString* GameHudViewModel::statusMessage() const
{
    return &statusMessage_;
}

bool GameHudViewModel::paused() const
{
    return paused_;
}

void GameHudViewModel::refreshFromSession()
{
    if (sessionViewModel_ == nullptr || sessionViewModel_->hud() == nullptr) {
        if (paused_) {
            paused_ = false;
            emit pausedChanged();
        }
        if (!statusMessage_.isEmpty()) {
            statusMessage_.clear();
            emit statusMessageChanged();
        }
        return;
    }

    const HudSnapshot* hud = sessionViewModel_->hud();
    const GameSnapshot* scene = sessionViewModel_->scene();
    const bool newPaused = hud->phase == GamePhase::paused;
    QString phasePrefix {};
    switch (hud->phase) {
    case GamePhase::bossFight:
        phasePrefix = "Boss Fight | ";
        break;
    case GamePhase::finalDialogue:
        phasePrefix = "Betrayal | ";
        break;
    case GamePhase::finalBattle:
        phasePrefix = "Final Battle | ";
        break;
    case GamePhase::paused:
        phasePrefix = "Paused | ";
        break;
    case GamePhase::defeated:
        phasePrefix = "Defeated | ";
        break;
    case GamePhase::victory:
        phasePrefix = "Victory | ";
        break;
    case GamePhase::playing:
    default:
        break;
    }
    int playerOneHealth = 0;
    int playerOneMaxHealth = 0;
    int playerTwoHealth = 0;
    int playerTwoMaxHealth = 0;
    int playerTwoLevel = 1;
    int playerTwoExperience = 0;
    int playerTwoExperienceToNextLevel = 0;
    int playerTwoDamage = 0;
    float playerTwoFireCooldown = 0.0F;
    float playerTwoMoveSpeed = 0.0F;
    UpgradeType playerTwoLastUpgrade = UpgradeType::none;
    bool bossCharging = false;
    bool finalBossCharging = false;
    float finalBossFanCooldown = 0.0F;
    float finalBossDashCooldown = 0.0F;
    float finalBossSummonCooldown = 0.0F;
    if (scene != nullptr) {
        for (const PlayerSnapshot& player : scene->players) {
            if (player.id == PlayerId::one) {
                playerOneHealth = player.health;
                playerOneMaxHealth = player.maxHealth;
                finalBossCharging = player.form == PlayerForm::finalBoss && player.isCharging;
                finalBossFanCooldown = player.bossFanCooldownRemaining;
                finalBossDashCooldown = player.bossDashCooldownRemaining;
                finalBossSummonCooldown = player.bossSummonCooldownRemaining;
            } else if (player.id == PlayerId::two) {
                playerTwoHealth = player.health;
                playerTwoMaxHealth = player.maxHealth;
                playerTwoLevel = player.level;
                playerTwoExperience = player.experience;
                playerTwoExperienceToNextLevel = player.experienceToNextLevel;
                playerTwoDamage = player.projectileDamage;
                playerTwoFireCooldown = player.fireCooldown;
                playerTwoMoveSpeed = player.moveSpeed;
                playerTwoLastUpgrade = player.lastUpgrade;
            }
        }
        for (const EnemySnapshot& enemy : scene->enemies) {
            bossCharging = bossCharging || (enemy.type == EnemyType::boss && enemy.isCharging);
        }
    }

    if (hud->phase == GamePhase::bossFight && bossCharging) {
        phasePrefix = "Boss Charging | ";
    } else if (hud->phase == GamePhase::finalBattle && finalBossCharging) {
        phasePrefix = "Final Boss Charging | ";
    }

    const QString finalBossStatus = hud->phase == GamePhase::finalBattle
        ? QString(" | P1 Boss F:%1 G:%2 H:%3")
              .arg(finalBossFanCooldown, 0, 'f', 1)
              .arg(finalBossDashCooldown, 0, 'f', 1)
              .arg(finalBossSummonCooldown, 0, 'f', 1)
        : QString {};

    const QString newStatusMessage = QString("%1P1 HP: %2/%3 | P2: Arrows Mouse Aim HP: %4/%5 Lv.%6 XP: %7/%8 DMG: %9 CD: %10 SPD: %11 Upgrade: %12 | 1 Survival 2 Boss 3 PvP | P Pause | R Restart | Time: %13 | Enemies: %14 | Defeated: %15")
        .arg(phasePrefix)
        .arg(playerOneHealth)
        .arg(playerOneMaxHealth)
        .arg(playerTwoHealth)
        .arg(playerTwoMaxHealth)
        .arg(playerTwoLevel)
        .arg(playerTwoExperience)
        .arg(playerTwoExperienceToNextLevel)
        .arg(playerTwoDamage)
        .arg(playerTwoFireCooldown, 0, 'f', 2)
        .arg(playerTwoMoveSpeed, 0, 'f', 0)
        .arg(upgradeText(playerTwoLastUpgrade))
        .arg(hud->elapsedSeconds, 0, 'f', 1)
        .arg(hud->enemyCount)
        .arg(hud->defeatedEnemyCount)
        + finalBossStatus;

    if (paused_ != newPaused) {
        paused_ = newPaused;
        emit pausedChanged();
    }

    if (statusMessage_ != newStatusMessage) {
        statusMessage_ = newStatusMessage;
        emit statusMessageChanged();
    }
}

}  // namespace shooter
