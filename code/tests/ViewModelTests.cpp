#include <algorithm>

#include <QtTest/QtTest>

#include "viewmodel/GameViewModel.h"

class ViewModelTests : public QObject {
    Q_OBJECT

private slots:
    void movesPlayersThroughCommands();
    void oppositeDirectionReleaseKeepsRemainingDirection();
    void pauseStopsTickProgress();
    void restartResetsState();
    void mouseAimControlsSurvivorProjectileDirection();
    void contactDamageUpdatesSnapshot();
};

void ViewModelTests::movesPlayersThroughCommands()
{
    shooter::GameViewModel viewModel {};
    const float startX = viewModel.snapshot().players.front().position.x;

    viewModel.setMovementPressed(shooter::PlayerId::one, 1.0F, 0.0F, true);
    viewModel.tick(0.5F);

    QVERIFY(viewModel.snapshot().players.front().position.x > startX);
}

void ViewModelTests::oppositeDirectionReleaseKeepsRemainingDirection()
{
    shooter::GameConfig config {};
    config.enableSecondPlayer = false;
    config.spawnIntervalBase = 999.0F;
    config.spawnIntervalFloor = 999.0F;
    config.survivalDuration = 999.0F;

    shooter::GameViewModel viewModel(config);
    const float startY = viewModel.snapshot().players.front().position.y;

    viewModel.setMovementPressed(shooter::PlayerId::one, 0.0F, -1.0F, true);
    viewModel.setMovementPressed(shooter::PlayerId::one, 0.0F, 1.0F, true);
    viewModel.tick(0.1F);
    QCOMPARE(viewModel.snapshot().players.front().position.y, startY);

    viewModel.setMovementPressed(shooter::PlayerId::one, 0.0F, 1.0F, false);
    viewModel.tick(0.2F);

    QVERIFY(viewModel.snapshot().players.front().position.y < startY);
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
    const float initialX = viewModel.snapshot().players.front().position.x;
    viewModel.setMovementPressed(shooter::PlayerId::one, 1.0F, 0.0F, true);
    viewModel.tick(0.5F);
    QVERIFY(viewModel.snapshot().players.front().position.x > initialX);

    viewModel.restart();

    QCOMPARE(viewModel.snapshot().hud.phase, shooter::GamePhase::playing);
    QCOMPARE(viewModel.snapshot().players.front().position.x, initialX);
    QCOMPARE(viewModel.snapshot().hud.elapsedSeconds, 0.0F);
}

void ViewModelTests::mouseAimControlsSurvivorProjectileDirection()
{
    shooter::GameViewModel viewModel {};
    QVERIFY(viewModel.snapshot().projectiles.empty());

    viewModel.setAimTarget(shooter::PlayerId::two, {viewModel.snapshot().players[1].position.x, 0.0F});
    viewModel.setFiring(shooter::PlayerId::two, true);
    viewModel.tick(0.1F);

    QVERIFY(!viewModel.snapshot().projectiles.empty());
    const auto projectileIt = std::find_if(
        viewModel.snapshot().projectiles.begin(),
        viewModel.snapshot().projectiles.end(),
        [](const shooter::ProjectileSnapshot& projectile) { return projectile.owner == shooter::PlayerId::two; });
    QVERIFY(projectileIt != viewModel.snapshot().projectiles.end());
    QVERIFY(projectileIt->velocity.y < 0.0F);
}

void ViewModelTests::contactDamageUpdatesSnapshot()
{
    shooter::GameConfig config {};
    config.enableSecondPlayer = false;
    config.arenaWidth = 160.0F;
    config.arenaHeight = 100.0F;
    config.spawnIntervalBase = 0.01F;
    config.spawnIntervalFloor = 0.01F;
    config.spawnDifficultyRamp = 0.0F;
    config.warriorMoveSpeed = 220.0F;
    config.playerMoveSpeed = 0.0F;
    config.survivalDuration = 999.0F;
    config.warriorContactDamage = 2;
    config.playerInvulnerabilitySeconds = 0.1F;

    shooter::GameViewModel viewModel(config);
    const int initialHealth = viewModel.snapshot().players.front().health;

    for (int i = 0; i < 80 && viewModel.snapshot().players.front().health == initialHealth; ++i) {
        viewModel.tick(0.05F);
    }

    QVERIFY(viewModel.snapshot().players.front().health < initialHealth);
}

QTEST_MAIN(ViewModelTests)

#include "ViewModelTests.moc"
