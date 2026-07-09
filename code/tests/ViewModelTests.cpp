#include <QtTest/QtTest>

#include "viewmodel/GameViewModel.h"

class ViewModelTests : public QObject {
    Q_OBJECT

private slots:
    void movesPlayersThroughCommands();
    void pauseStopsTickProgress();
    void restartResetsState();
    void firingCreatesProjectiles();
};

void ViewModelTests::movesPlayersThroughCommands()
{
    shooter::GameViewModel viewModel {};
    const float startX = viewModel.snapshot().players.front().position.x;

    viewModel.setMovementPressed(shooter::PlayerId::one, 1.0F, 0.0F, true);
    viewModel.tick(0.5F);

    QVERIFY(viewModel.snapshot().players.front().position.x > startX);
}

void ViewModelTests::pauseStopsTickProgress()
{
    shooter::GameViewModel viewModel {};
    const float startTime = viewModel.snapshot().hud.elapsedSeconds;

    viewModel.togglePause();
    viewModel.tick(1.0F);

    QCOMPARE(viewModel.snapshot().hud.phase, shooter::GamePhase::paused);
    QCOMPARE(viewModel.snapshot().hud.elapsedSeconds, startTime);
}

void ViewModelTests::restartResetsState()
{
    shooter::GameViewModel viewModel {};
    viewModel.setMovementPressed(shooter::PlayerId::one, 1.0F, 0.0F, true);
    viewModel.tick(0.5F);
    QVERIFY(viewModel.snapshot().players.front().position.x > 200.0F);

    viewModel.restart();

    QCOMPARE(viewModel.snapshot().hud.phase, shooter::GamePhase::playing);
    QCOMPARE(viewModel.snapshot().players.front().position.x, 200.0F);
    QCOMPARE(viewModel.snapshot().hud.elapsedSeconds, 0.0F);
}

void ViewModelTests::firingCreatesProjectiles()
{
    shooter::GameViewModel viewModel {};
    QVERIFY(viewModel.snapshot().projectiles.empty());

    viewModel.setFiring(shooter::PlayerId::one, true);
    viewModel.tick(0.1F);

    QVERIFY(!viewModel.snapshot().projectiles.empty());
}

QTEST_MAIN(ViewModelTests)

#include "ViewModelTests.moc"
