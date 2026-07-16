#include <QtTest/QtTest>

#include "model/GameModel.h"
#include "viewmodel/GameHudViewModel.h"
#include "viewmodel/GameSceneViewModel.h"
#include "viewmodel/GameSessionViewModel.h"

namespace {

shooter::GameConfig finalBattleViewModelTestConfig()
{
    shooter::GameConfig config {};
    config.arenaWidth = 100.0F;
    config.arenaHeight = 80.0F;
    config.initialEnemySpawnDelay = 10.0F;
    config.bossAppearSeconds = 0.01F;
    config.bossHealth = 2;
    config.bossMoveSpeed = 0.0F;
    config.bossContactDamage = 0;
    config.bossFireCooldown = 100.0F;
    config.playerOneAutoFireCooldown = 100.0F;
    config.finalBossContactDamage = 0;
    return config;
}

void enterFinalBattle(shooter::GameSessionViewModel& sessionViewModel)
{
    sessionViewModel.applyPlayerInput(shooter::PlayerId::two, shooter::PlayerInput {});
    sessionViewModel.advanceFrame(0.01F);
    sessionViewModel.applyPlayerInput(
        shooter::PlayerId::two,
        shooter::PlayerInput {
            .firing = true,
            .aimDirection = {0.0F, -1.0F},
        });
    sessionViewModel.advanceFrame(0.05F);
    sessionViewModel.applyPlayerInput(shooter::PlayerId::two, shooter::PlayerInput {});
    QCOMPARE(sessionViewModel.scene()->hud.phase, shooter::GamePhase::finalDialogue);
    for (int line = 0; line < sessionViewModel.scene()->hud.finalDialogueLineCount; ++line) {
        QCOMPARE(sessionViewModel.scene()->hud.finalDialogueLine, line);
        sessionViewModel.continueFinalDialogue();
    }
}

}  // namespace

class SessionViewModelTests : public QObject {
    Q_OBJECT

private slots:
    void movesPlayersThroughPlayerIdCommands();
    void pauseStopsTickProgress();
    void restartResetsSceneState();
    void stageSelectionUpdatesSceneAndHud();
    void mouseAimControlsProjectileDirection();
    void enemySpawnUpdatesSceneSnapshot();
    void bossPhaseUpdatesSceneAndHud();
    void bossChargeStateReachesHud();
    void finalBossAbilityUpdatesSceneAndHud();
    void hudExposesP2GrowthState();
    void signalNotificationsReachBoundViewModels();
};

// 验证 ViewModel 按玩家 ID 转发移动命令，并更新两个玩家的场景快照。
void SessionViewModelTests::movesPlayersThroughPlayerIdCommands()
{
    shooter::GameModel model {};
    shooter::GameSessionViewModel sessionViewModel(&model);
    shooter::GameSceneViewModel sceneViewModel(&sessionViewModel);
    shooter::GameHudViewModel hudViewModel(&sessionViewModel);
    const float playerOneStartX = sceneViewModel.scene()->players.at(0).position.x;
    const float playerTwoStartX = sceneViewModel.scene()->players.at(1).position.x;

    const shooter::PlayerInput playerOneInput {
        .moveX = -1.0F,
    };
    const shooter::PlayerInput playerTwoInput {
        .moveX = 1.0F,
    };
    sessionViewModel.applyPlayerInput(shooter::PlayerId::one, playerOneInput);
    sessionViewModel.applyPlayerInput(shooter::PlayerId::two, playerTwoInput);
    sessionViewModel.advanceFrame(0.5F);

    QVERIFY(sceneViewModel.scene()->players.at(0).position.x < playerOneStartX);
    QVERIFY(sceneViewModel.scene()->players.at(1).position.x > playerTwoStartX);
}

// 验证暂停命令会停止帧推进，并将暂停状态同步给场景和 HUD。
void SessionViewModelTests::pauseStopsTickProgress()
{
    shooter::GameModel model {};
    shooter::GameSessionViewModel sessionViewModel(&model);
    shooter::GameSceneViewModel sceneViewModel(&sessionViewModel);
    shooter::GameHudViewModel hudViewModel(&sessionViewModel);
    const float startTime = sceneViewModel.scene()->hud.elapsedSeconds;

    sessionViewModel.togglePause();
    sessionViewModel.advanceFrame(1.0F);

    QCOMPARE(sceneViewModel.scene()->hud.phase, shooter::GamePhase::paused);
    QCOMPARE(sceneViewModel.scene()->hud.elapsedSeconds, startTime);
    QVERIFY(hudViewModel.paused());
}

// 验证重开命令会恢复初始快照并清理已生成的投射物。
void SessionViewModelTests::restartResetsSceneState()
{
    shooter::GameModel model {};
    shooter::GameSessionViewModel sessionViewModel(&model);
    shooter::GameSceneViewModel sceneViewModel(&sessionViewModel);
    shooter::GameHudViewModel hudViewModel(&sessionViewModel);
    const float initialPlayerTwoX = sceneViewModel.scene()->players.at(1).position.x;

    const shooter::PlayerInput input {
        .moveX = 1.0F,
        .firing = true,
    };
    sessionViewModel.applyPlayerInput(shooter::PlayerId::two, input);
    sessionViewModel.advanceFrame(0.4F);
    QVERIFY(sceneViewModel.scene()->players.at(1).position.x > initialPlayerTwoX);
    QVERIFY(!sceneViewModel.scene()->projectiles.empty());

    sessionViewModel.restart();

    QCOMPARE(sceneViewModel.scene()->hud.phase, shooter::GamePhase::playing);
    QCOMPARE(sceneViewModel.scene()->hud.elapsedSeconds, 0.0F);
    QCOMPARE(sceneViewModel.scene()->players.size(), 2U);
    QCOMPARE(sceneViewModel.scene()->players.at(1).position.x, initialPlayerTwoX);
    QVERIFY(sceneViewModel.scene()->projectiles.empty());
}

// 验证阶段选择命令会更新场景快照，并让 HUD 显示对应阶段名称。
void SessionViewModelTests::stageSelectionUpdatesSceneAndHud()
{
    shooter::GameModel model {};
    shooter::GameSessionViewModel sessionViewModel(&model);
    shooter::GameSceneViewModel sceneViewModel(&sessionViewModel);
    shooter::GameHudViewModel hudViewModel(&sessionViewModel);

    sessionViewModel.selectStage(shooter::GameStage::boss);
    QCOMPARE(sceneViewModel.scene()->hud.phase, shooter::GamePhase::bossFight);
    QCOMPARE(sceneViewModel.scene()->enemies.size(), 1U);
    QVERIFY(hudViewModel.statusMessage()->startsWith("Boss Fight |"));

    sessionViewModel.selectStage(shooter::GameStage::pvp);
    QCOMPARE(sceneViewModel.scene()->hud.phase, shooter::GamePhase::finalDialogue);
    QCOMPARE(sceneViewModel.scene()->players.at(0).form, shooter::PlayerForm::support);
    QVERIFY(hudViewModel.statusMessage()->startsWith("Betrayal |"));
    for (int line = 0; line < sceneViewModel.scene()->hud.finalDialogueLineCount; ++line) {
        sessionViewModel.continueFinalDialogue();
    }
    QCOMPARE(sceneViewModel.scene()->hud.phase, shooter::GamePhase::finalBattle);
    QCOMPARE(sceneViewModel.scene()->players.at(0).form, shooter::PlayerForm::finalBoss);
    QVERIFY(hudViewModel.statusMessage()->startsWith("Final Battle |"));
}

// 验证 P2 的瞄准输入经 ViewModel 进入 Model 后会决定子弹飞行方向。
void SessionViewModelTests::mouseAimControlsProjectileDirection()
{
    shooter::GameModel model {};
    shooter::GameSessionViewModel sessionViewModel(&model);
    shooter::GameSceneViewModel sceneViewModel(&sessionViewModel);
    shooter::GameHudViewModel hudViewModel(&sessionViewModel);

    const shooter::PlayerInput input {
        .firing = true,
        .aimDirection = {0.0F, -1.0F},
    };
    sessionViewModel.applyPlayerInput(shooter::PlayerId::two, input);
    sessionViewModel.advanceFrame(0.05F);

    QVERIFY(!sceneViewModel.scene()->projectiles.empty());
    QVERIFY(sceneViewModel.scene()->projectiles.front().velocity.y < 0.0F);
}

// 验证 Model 刷怪后，SceneViewModel 会收到并暴露最新敌人快照。
void SessionViewModelTests::enemySpawnUpdatesSceneSnapshot()
{
    shooter::GameConfig config {};
    config.initialEnemySpawnDelay = 0.1F;
    config.minimumEnemySpawnInterval = 1.0F;
    shooter::GameModel model(config);
    shooter::GameSessionViewModel sessionViewModel(&model);
    shooter::GameSceneViewModel sceneViewModel(&sessionViewModel);

    sessionViewModel.advanceFrame(1.0F);

    QVERIFY(!sceneViewModel.scene()->enemies.empty());
    QCOMPARE(sceneViewModel.scene()->hud.enemyCount, 1);
}

// 验证生存计时进入 Boss 阶段后，场景敌人与 HUD 文本会同步切换。
void SessionViewModelTests::bossPhaseUpdatesSceneAndHud()
{
    shooter::GameConfig config {};
    config.initialEnemySpawnDelay = 10.0F;
    config.bossAppearSeconds = 0.1F;
    config.bossMoveSpeed = 0.0F;
    config.bossFireCooldown = 100.0F;
    shooter::GameModel model(config);
    shooter::GameSessionViewModel sessionViewModel(&model);
    shooter::GameSceneViewModel sceneViewModel(&sessionViewModel);
    shooter::GameHudViewModel hudViewModel(&sessionViewModel);

    sessionViewModel.advanceFrame(0.1F);

    QCOMPARE(sceneViewModel.scene()->hud.phase, shooter::GamePhase::bossFight);
    QCOMPARE(sceneViewModel.scene()->enemies.size(), 1U);
    QCOMPARE(sceneViewModel.scene()->enemies.front().type, shooter::EnemyType::boss);
    QVERIFY(hudViewModel.statusMessage()->startsWith("Boss Fight |"));
}

// 验证协作 Boss 的蓄力状态能从场景快照传递到 HUD 提示。
void SessionViewModelTests::bossChargeStateReachesHud()
{
    shooter::GameConfig config {};
    config.initialEnemySpawnDelay = 10.0F;
    config.bossAppearSeconds = 0.1F;
    config.bossFireCooldown = 100.0F;
    config.bossBurstCooldown = 100.0F;
    config.bossChargeCooldown = 0.0F;
    shooter::GameModel model(config);
    shooter::GameSessionViewModel sessionViewModel(&model);
    shooter::GameSceneViewModel sceneViewModel(&sessionViewModel);
    shooter::GameHudViewModel hudViewModel(&sessionViewModel);

    sessionViewModel.advanceFrame(0.1F);

    QVERIFY(sceneViewModel.scene()->enemies.front().isCharging);
    QVERIFY(hudViewModel.statusMessage()->startsWith("Boss Charging |"));
}

// 验证最终 Boss 技能命令会生成弹幕，并同步刷新场景和冷却 HUD。
void SessionViewModelTests::finalBossAbilityUpdatesSceneAndHud()
{
    shooter::GameModel model(finalBattleViewModelTestConfig());
    model.setPlayerPosition(shooter::PlayerId::one, {14.0F, 66.0F});
    model.setPlayerPosition(shooter::PlayerId::two, {50.0F, 40.0F});
    shooter::GameSessionViewModel sessionViewModel(&model);
    shooter::GameSceneViewModel sceneViewModel(&sessionViewModel);
    shooter::GameHudViewModel hudViewModel(&sessionViewModel);
    QSignalSpy sceneChangedSpy(&sceneViewModel, &shooter::GameSceneViewModel::sceneChanged);
    QSignalSpy statusMessageChangedSpy(&hudViewModel, &shooter::GameHudViewModel::statusMessageChanged);

    enterFinalBattle(sessionViewModel);

    QCOMPARE(sceneViewModel.scene()->hud.phase, shooter::GamePhase::finalBattle);
    const int sceneSignalsBeforeAbility = sceneChangedSpy.count();
    const int hudSignalsBeforeAbility = statusMessageChangedSpy.count();
    const int projectileCountBeforeAbility = static_cast<int>(sceneViewModel.scene()->projectiles.size());

    sessionViewModel.applyPlayerInput(
        shooter::PlayerId::one,
        shooter::PlayerInput {
            .moveX = 1.0F,
        });
    sessionViewModel.activateBossAbility(shooter::BossAbility::fanBurst);

    QVERIFY(sceneChangedSpy.count() > sceneSignalsBeforeAbility);
    QVERIFY(statusMessageChangedSpy.count() > hudSignalsBeforeAbility);
    QCOMPARE(sceneViewModel.scene()->hud.phase, shooter::GamePhase::finalBattle);
    QCOMPARE(
        static_cast<int>(sceneViewModel.scene()->projectiles.size()) - projectileCountBeforeAbility,
        finalBattleViewModelTestConfig().finalBossFanProjectileCount);
    QVERIFY(hudViewModel.statusMessage()->startsWith("Final Battle |"));
    QVERIFY(hudViewModel.statusMessage()->contains("P1 Boss F:"));
}

// 验证 HUD 初始文本包含 P2 的等级、经验和最近升级状态。
void SessionViewModelTests::hudExposesP2GrowthState()
{
    shooter::GameModel model {};
    shooter::GameSessionViewModel sessionViewModel(&model);
    shooter::GameHudViewModel hudViewModel(&sessionViewModel);

    QVERIFY(hudViewModel.statusMessage()->contains("Lv.1 XP: 0/3"));
    QVERIFY(hudViewModel.statusMessage()->contains("Upgrade: None"));
}

// 验证 Model 状态变化会经绑定信号通知场景、HUD 与暂停属性消费者。
void SessionViewModelTests::signalNotificationsReachBoundViewModels()
{
    shooter::GameModel model {};
    shooter::GameSessionViewModel sessionViewModel(&model);
    shooter::GameSceneViewModel sceneViewModel(&sessionViewModel);
    shooter::GameHudViewModel hudViewModel(&sessionViewModel);
    QSignalSpy sceneChangedSpy(&sceneViewModel, &shooter::GameSceneViewModel::sceneChanged);
    QSignalSpy statusMessageChangedSpy(&hudViewModel, &shooter::GameHudViewModel::statusMessageChanged);
    QSignalSpy pausedChangedSpy(&hudViewModel, &shooter::GameHudViewModel::pausedChanged);

    sessionViewModel.advanceFrame(0.1F);
    sessionViewModel.togglePause();

    QVERIFY(sceneChangedSpy.count() > 0);
    QVERIFY(statusMessageChangedSpy.count() > 0);
    QVERIFY(pausedChangedSpy.count() > 0);
}

QTEST_MAIN(SessionViewModelTests)

#include "ViewModelTests.moc"
