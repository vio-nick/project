#include <QtTest/QtTest>

#include "model/GameModel.h"
#include "viewmodel/GameHudViewModel.h"
#include "viewmodel/GameSceneViewModel.h"
#include "viewmodel/GameSessionViewModel.h"

class SessionViewModelTests : public QObject {
    Q_OBJECT

private slots:
    void movesP2ThroughCommands();
    void pauseStopsTickProgress();
    void restartResetsSceneState();
    void mouseAimControlsProjectileDirection();
    void enemySpawnUpdatesSceneSnapshot();
    void signalNotificationsReachBoundViewModels();
};

void SessionViewModelTests::movesP2ThroughCommands()
{
    shooter::GameModel model {};
    shooter::GameSessionViewModel sessionViewModel(&model);
    shooter::GameSceneViewModel sceneViewModel(&sessionViewModel);
    shooter::GameHudViewModel hudViewModel(&sessionViewModel);
    const float startX = sceneViewModel.scene()->players.front().position.x;

    const shooter::PlayerInput input {
        .moveX = 1.0F,
    };
    sessionViewModel.applyPlayerInput(input);
    sessionViewModel.advanceFrame(0.5F);

    QVERIFY(sceneViewModel.scene()->players.front().position.x > startX);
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
    const float initialX = sceneViewModel.scene()->players.front().position.x;

    const shooter::PlayerInput input {
        .moveX = 1.0F,
        .firing = true,
    };
    sessionViewModel.applyPlayerInput(input);
    sessionViewModel.advanceFrame(0.4F);
    QVERIFY(sceneViewModel.scene()->players.front().position.x > initialX);
    QVERIFY(!sceneViewModel.scene()->projectiles.empty());

    sessionViewModel.restart();

    QCOMPARE(sceneViewModel.scene()->hud.phase, shooter::GamePhase::playing);
    QCOMPARE(sceneViewModel.scene()->hud.elapsedSeconds, 0.0F);
    QCOMPARE(sceneViewModel.scene()->players.front().position.x, initialX);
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
    sessionViewModel.applyPlayerInput(input);
    sessionViewModel.advanceFrame(0.05F);

    QVERIFY(!sceneViewModel.scene()->projectiles.empty());
    QVERIFY(sceneViewModel.scene()->projectiles.front().velocity.y < 0.0F);
}

void SessionViewModelTests::enemySpawnUpdatesSceneSnapshot()
{
    shooter::GameModel model {};
    shooter::GameSessionViewModel sessionViewModel(&model);
    shooter::GameSceneViewModel sceneViewModel(&sessionViewModel);

    sessionViewModel.advanceFrame(1.0F);

    QVERIFY(!sceneViewModel.scene()->enemies.empty());
    QCOMPARE(sceneViewModel.scene()->hud.enemyCount, 1);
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
