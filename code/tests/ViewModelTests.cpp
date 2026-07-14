#include <QtTest/QtTest>

#include "model/GameModel.h"
#include "viewmodel/GameHudViewModel.h"
#include "viewmodel/GameSceneViewModel.h"
#include "viewmodel/GameSessionViewModel.h"

class SessionViewModelTests : public QObject {
    Q_OBJECT

private slots:
    void movesPlayersThroughPlayerIdCommands();
    void pauseStopsTickProgress();
    void restartResetsSceneState();
    void mouseAimControlsProjectileDirection();
    void enemySpawnUpdatesSceneSnapshot();
    void bossPhaseUpdatesSceneAndHud();
    void bossChargeStateReachesHud();
    void hudExposesP2GrowthState();
    void signalNotificationsReachBoundViewModels();
};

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

void SessionViewModelTests::hudExposesP2GrowthState()
{
    shooter::GameModel model {};
    shooter::GameSessionViewModel sessionViewModel(&model);
    shooter::GameHudViewModel hudViewModel(&sessionViewModel);

    QVERIFY(hudViewModel.statusMessage()->contains("Lv.1 XP: 0/3"));
    QVERIFY(hudViewModel.statusMessage()->contains("Upgrade: None"));
}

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
