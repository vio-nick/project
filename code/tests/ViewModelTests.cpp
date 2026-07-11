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
};

void SessionViewModelTests::movesP2ThroughCommands()
{
    shooter::GameModel model {};
    shooter::GameSceneViewModel sceneViewModel {};
    shooter::GameHudViewModel hudViewModel {};
    shooter::GameSessionViewModel sessionViewModel(model, sceneViewModel, hudViewModel);
    const float startX = sceneViewModel.scene().players.front().position.x;

    sessionViewModel.setMoveRightPressed(true);
    sessionViewModel.advanceFrame(0.5F);

    QVERIFY(sceneViewModel.scene().players.front().position.x > startX);
}

void SessionViewModelTests::pauseStopsTickProgress()
{
    shooter::GameModel model {};
    shooter::GameSceneViewModel sceneViewModel {};
    shooter::GameHudViewModel hudViewModel {};
    shooter::GameSessionViewModel sessionViewModel(model, sceneViewModel, hudViewModel);
    const float startTime = sceneViewModel.scene().hud.elapsedSeconds;

    sessionViewModel.togglePause();
    sessionViewModel.advanceFrame(1.0F);

    QCOMPARE(sceneViewModel.scene().hud.phase, shooter::GamePhase::paused);
    QCOMPARE(sceneViewModel.scene().hud.elapsedSeconds, startTime);
    QVERIFY(hudViewModel.paused());
}

void SessionViewModelTests::restartResetsSceneState()
{
    shooter::GameModel model {};
    shooter::GameSceneViewModel sceneViewModel {};
    shooter::GameHudViewModel hudViewModel {};
    shooter::GameSessionViewModel sessionViewModel(model, sceneViewModel, hudViewModel);
    const float initialX = sceneViewModel.scene().players.front().position.x;

    sessionViewModel.setMoveRightPressed(true);
    sessionViewModel.setFiring(true);
    sessionViewModel.advanceFrame(0.4F);
    QVERIFY(sceneViewModel.scene().players.front().position.x > initialX);
    QVERIFY(!sceneViewModel.scene().projectiles.empty());

    sessionViewModel.restart();

    QCOMPARE(sceneViewModel.scene().hud.phase, shooter::GamePhase::playing);
    QCOMPARE(sceneViewModel.scene().hud.elapsedSeconds, 0.0F);
    QCOMPARE(sceneViewModel.scene().players.front().position.x, initialX);
    QVERIFY(sceneViewModel.scene().projectiles.empty());
}

void SessionViewModelTests::mouseAimControlsProjectileDirection()
{
    shooter::GameModel model {};
    shooter::GameSceneViewModel sceneViewModel {};
    shooter::GameHudViewModel hudViewModel {};
    shooter::GameSessionViewModel sessionViewModel(model, sceneViewModel, hudViewModel);
    const auto playerPosition = sceneViewModel.scene().players.front().position;

    sessionViewModel.setAimTarget({playerPosition.x, 0.0F});
    sessionViewModel.setFiring(true);
    sessionViewModel.advanceFrame(0.05F);

    QVERIFY(!sceneViewModel.scene().projectiles.empty());
    QVERIFY(sceneViewModel.scene().projectiles.front().velocity.y < 0.0F);
}

QTEST_MAIN(SessionViewModelTests)

#include "ViewModelTests.moc"
