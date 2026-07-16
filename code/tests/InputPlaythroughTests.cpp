#include <QtTest/QtTest>

#include <algorithm>
#include <cstring>
#include <vector>

#include <QApplication>

#include "model/GameModel.h"
#include "view/GameWidget.h"
#include "view/MainWindow.h"
#include "viewmodel/GameHudViewModel.h"
#include "viewmodel/GameSceneViewModel.h"
#include "viewmodel/GameSessionViewModel.h"

namespace {

bool visualMode = true;

constexpr int kVisualStepDelayMs = 350;

shooter::GameConfig inputTestConfig()
{
    shooter::GameConfig config {};
    config.arenaWidth = visualMode ? 960.0F : 100.0F;
    config.arenaHeight = visualMode ? 540.0F : 80.0F;
    config.playerRadius = visualMode ? 14.0F : 5.0F;
    config.playerMoveSpeed = visualMode ? 220.0F : 40.0F;
    config.playerOneAutoFireCooldown = 100.0F;
    config.playerFireCooldown = visualMode ? 0.18F : 0.01F;
    config.projectileSpeed = 420.0F;
    config.projectileLifetime = 1.0F;
    config.initialEnemySpawnDelay = 100.0F;
    config.bossHealth = 1;
    config.bossMoveSpeed = 0.0F;
    config.bossContactDamage = 0;
    config.bossFireCooldown = 100.0F;
    config.bossBurstCooldown = 100.0F;
    config.finalBossMaxHealth = 1;
    config.finalBossRadius = visualMode ? 26.0F : 8.0F;
    config.finalBossMoveSpeed = visualMode ? 250.0F : 40.0F;
    config.finalBossContactDamage = 0;
    config.finalBossFanProjectileDamage = 0;
    config.finalBossMinionContactDamage = 0;
    return config;
}

const shooter::PlayerSnapshot& player(const shooter::GameSnapshot& scene, shooter::PlayerId id)
{
    const auto found = std::find_if(scene.players.cbegin(), scene.players.cend(), [id](const shooter::PlayerSnapshot& value) {
        return value.id == id;
    });
    Q_ASSERT(found != scene.players.cend());
    return *found;
}

struct TestGame {
    TestGame()
        : model(inputTestConfig())
        , session(&model)
        , scene(&session)
        , hud(&session)
    {
        window.setScene(scene.scene());
        window.setArenaSize(scene.arenaSize());
        window.setWindowTitleProperty(hud.windowTitle());
        window.setStatusMessage(hud.statusMessage());

        QObject::connect(&window, &shooter::MainWindow::playerInputRequested, &session, &shooter::GameSessionViewModel::applyPlayerInput);
        QObject::connect(&window, &shooter::MainWindow::bossAbilityRequested, &session, &shooter::GameSessionViewModel::activateBossAbility);
        QObject::connect(&window, &shooter::MainWindow::finalDialogueContinueRequested, &session, &shooter::GameSessionViewModel::continueFinalDialogue);
        QObject::connect(&window, &shooter::MainWindow::stageSelectionRequested, &session, &shooter::GameSessionViewModel::selectStage);
        QObject::connect(&window, &shooter::MainWindow::pauseRequested, &session, &shooter::GameSessionViewModel::togglePause);
        QObject::connect(&window, &shooter::MainWindow::restartRequested, &session, &shooter::GameSessionViewModel::restart);
        QObject::connect(&scene, &shooter::GameSceneViewModel::sceneChanged, &window, &shooter::MainWindow::refreshScene);
        QObject::connect(&scene, &shooter::GameSceneViewModel::arenaSizeChanged, &window, &shooter::MainWindow::refreshArenaSize);
        QObject::connect(&hud, &shooter::GameHudViewModel::statusMessageChanged, &window, &shooter::MainWindow::refreshHud);
        QObject::connect(&hud, &shooter::GameHudViewModel::pausedChanged, &window, &shooter::MainWindow::refreshHud);

        window.resize(visualMode ? 980 : 1000, visualMode ? 590 : 820);
        window.show();
        QCoreApplication::processEvents();
        observe(800);
    }

    shooter::GameWidget* gameWidget()
    {
        return window.findChild<shooter::GameWidget*>();
    }

    void advance(float seconds = 0.1F)
    {
        session.advanceFrame(seconds);
        QCoreApplication::processEvents();
        observe();
    }

    void observe(int milliseconds = kVisualStepDelayMs)
    {
        if (visualMode) {
            QTest::qWait(milliseconds);
        }
    }

    shooter::GameModel model;
    shooter::GameSessionViewModel session;
    shooter::GameSceneViewModel scene;
    shooter::GameHudViewModel hud;
    shooter::MainWindow window;
};

void moveWithKey(TestGame& game, Qt::Key key)
{
    QTest::keyPress(&game.window, key);
    game.advance();
    QTest::keyRelease(&game.window, key);
    game.observe();
}

void clickKey(TestGame& game, Qt::Key key)
{
    QTest::keyClick(&game.window, key);
    game.observe();
}

QPoint widgetPointForArenaPosition(
    const shooter::GameWidget& widget,
    const QSizeF& arenaSize,
    const shooter::Vec2& position)
{
    const qreal scale = std::min(
        static_cast<qreal>(widget.width()) / arenaSize.width(),
        static_cast<qreal>(widget.height()) / arenaSize.height());
    const qreal left = (widget.width() - arenaSize.width() * scale) * 0.5;
    const qreal top = (widget.height() - arenaSize.height() * scale) * 0.5;
    return QPoint(
        qRound(left + position.x * scale),
        qRound(top + position.y * scale));
}

}  // namespace

class InputPlaythroughTests : public QObject {
    Q_OBJECT

private slots:
    void keyboardMovementControlsBothPlayers();
    void stagePauseRestartAndBossAbilityKeysReachTheModel();
    void mouseDrivenPvpPlaythroughReachesVictory();
};

void InputPlaythroughTests::keyboardMovementControlsBothPlayers()
{
    TestGame game;

    const auto p1Start = player(*game.scene.scene(), shooter::PlayerId::one).position;
    moveWithKey(game, Qt::Key_W);
    QVERIFY(player(*game.scene.scene(), shooter::PlayerId::one).position.y < p1Start.y);
    moveWithKey(game, Qt::Key_S);
    QVERIFY(player(*game.scene.scene(), shooter::PlayerId::one).position.y >= p1Start.y);
    moveWithKey(game, Qt::Key_A);
    QVERIFY(player(*game.scene.scene(), shooter::PlayerId::one).position.x < p1Start.x);
    moveWithKey(game, Qt::Key_D);
    QVERIFY(player(*game.scene.scene(), shooter::PlayerId::one).position.x >= p1Start.x);

    const auto p2Start = player(*game.scene.scene(), shooter::PlayerId::two).position;
    moveWithKey(game, Qt::Key_Up);
    QVERIFY(player(*game.scene.scene(), shooter::PlayerId::two).position.y < p2Start.y);
    moveWithKey(game, Qt::Key_Down);
    QVERIFY(player(*game.scene.scene(), shooter::PlayerId::two).position.y >= p2Start.y);
    moveWithKey(game, Qt::Key_Left);
    QVERIFY(player(*game.scene.scene(), shooter::PlayerId::two).position.x < p2Start.x);
    moveWithKey(game, Qt::Key_Right);
    QVERIFY(player(*game.scene.scene(), shooter::PlayerId::two).position.x >= p2Start.x);
}

void InputPlaythroughTests::stagePauseRestartAndBossAbilityKeysReachTheModel()
{
    TestGame game;

    clickKey(game, Qt::Key_2);
    QCOMPARE(game.scene.scene()->hud.phase, shooter::GamePhase::bossFight);
    QCOMPARE(game.scene.scene()->enemies.size(), 1U);

    clickKey(game, Qt::Key_1);
    QCOMPARE(game.scene.scene()->hud.phase, shooter::GamePhase::playing);
    clickKey(game, Qt::Key_P);
    QCOMPARE(game.scene.scene()->hud.phase, shooter::GamePhase::paused);
    clickKey(game, Qt::Key_P);
    QCOMPARE(game.scene.scene()->hud.phase, shooter::GamePhase::playing);

    const float playerTwoStartX = player(*game.scene.scene(), shooter::PlayerId::two).position.x;
    moveWithKey(game, Qt::Key_Right);
    QVERIFY(player(*game.scene.scene(), shooter::PlayerId::two).position.x > playerTwoStartX);
    clickKey(game, Qt::Key_R);
    QCOMPARE(game.scene.scene()->hud.phase, shooter::GamePhase::playing);
    QCOMPARE(player(*game.scene.scene(), shooter::PlayerId::two).position.x, playerTwoStartX);

    clickKey(game, Qt::Key_3);
    QCOMPARE(game.scene.scene()->hud.phase, shooter::GamePhase::finalDialogue);
    for (int line = 0; line < game.scene.scene()->hud.finalDialogueLineCount; ++line) {
        clickKey(game, Qt::Key_Space);
    }
    QCOMPARE(game.scene.scene()->hud.phase, shooter::GamePhase::finalBattle);

    clickKey(game, Qt::Key_F);
    QVERIFY(game.scene.scene()->projectiles.size() >= static_cast<std::size_t>(inputTestConfig().finalBossFanProjectileCount));
    QVERIFY(player(*game.scene.scene(), shooter::PlayerId::one).bossFanCooldownRemaining > 0.0F);

    clickKey(game, Qt::Key_G);
    QVERIFY(player(*game.scene.scene(), shooter::PlayerId::one).bossDashCooldownRemaining > 0.0F);

    clickKey(game, Qt::Key_H);
    QCOMPARE(game.scene.scene()->enemies.size(), static_cast<std::size_t>(inputTestConfig().finalBossSummonCount));
    QVERIFY(player(*game.scene.scene(), shooter::PlayerId::one).bossSummonCooldownRemaining > 0.0F);
}

void InputPlaythroughTests::mouseDrivenPvpPlaythroughReachesVictory()
{
    TestGame game;

    clickKey(game, Qt::Key_3);
    QCOMPARE(game.scene.scene()->hud.phase, shooter::GamePhase::finalDialogue);
    for (int line = 0; line < game.scene.scene()->hud.finalDialogueLineCount - 1; ++line) {
        clickKey(game, Qt::Key_Space);
    }
    clickKey(game, Qt::Key_Return);
    QCOMPARE(game.scene.scene()->hud.phase, shooter::GamePhase::finalBattle);

    shooter::GameWidget* widget = game.gameWidget();
    QVERIFY(widget != nullptr);
    QSignalSpy firingChangedSpy(widget, &shooter::GameWidget::firingChanged);
    const QPoint target = widgetPointForArenaPosition(
        *widget,
        *game.scene.arenaSize(),
        player(*game.scene.scene(), shooter::PlayerId::one).position);
    QTest::mousePress(widget, Qt::LeftButton, Qt::NoModifier, target);
    QCOMPARE(firingChangedSpy.count(), 1);
    game.observe();
    for (int frame = 0; frame < 30 && game.scene.scene()->hud.phase == shooter::GamePhase::finalBattle; ++frame) {
        game.advance(0.05F);
    }
    QTest::mouseRelease(widget, Qt::LeftButton, Qt::NoModifier, target);
    game.observe(1600);

    QCOMPARE(game.scene.scene()->hud.phase, shooter::GamePhase::victory);
    QVERIFY(!player(*game.scene.scene(), shooter::PlayerId::one).alive);
    QVERIFY(player(*game.scene.scene(), shooter::PlayerId::two).alive);
}

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);
    std::vector<char*> testArguments;
    testArguments.reserve(static_cast<std::size_t>(argc));
    testArguments.push_back(argv[0]);
    for (int index = 1; index < argc; ++index) {
        if (std::strcmp(argv[index], "--visual") == 0) {
            visualMode = true;
            continue;
        }
        if (std::strcmp(argv[index], "--headless") == 0) {
            visualMode = false;
            continue;
        }
        testArguments.push_back(argv[index]);
    }

    InputPlaythroughTests tests;
    return QTest::qExec(&tests, static_cast<int>(testArguments.size()), testArguments.data());
}

#include "InputPlaythroughTests.moc"
