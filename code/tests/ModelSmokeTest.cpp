#include <cstdlib>
#include <iostream>

#include "../model/GameModel.h"

namespace
{
void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}
}

int main()
{
    GameModel model;

    InputFrame previous {};
    InputFrame current {};

    require(model.snapshot().left_score == 0 && model.snapshot().right_score == 0, "Initial score should be 0:0.");
    require(model.snapshot().shuttle.attached_to_player, "Shuttle should begin attached to the server.");

    current.left_player.hit = true;
    model.update(1.0F / 60.0F, current, previous);

    require(!model.snapshot().shuttle.attached_to_player, "Player 1 hit should start the rally.");

    previous = current;
    current.left_player.hit = false;

    for (int frame = 0; frame < 900 && model.snapshot().left_score == 0; ++frame) {
        model.update(1.0F / 60.0F, current, previous);
        previous = current;
    }

    if (model.snapshot().left_score != 1) {
        std::cerr
            << "Unexpected score after untouched serve: "
            << model.snapshot().left_score
            << ":"
            << model.snapshot().right_score
            << " status="
            << model.snapshot().status_text
            << '\n';
        return 1;
    }
    require(model.snapshot().shuttle.attached_to_player, "After a point, the next server should hold the shuttle.");

    current.reset = true;
    model.update(1.0F / 60.0F, current, previous);
    require(model.snapshot().left_score == 0 && model.snapshot().right_score == 0, "Reset should clear the score.");
    require(model.snapshot().shuttle.attached_to_player, "Reset should prepare a fresh serve.");

    std::cout << "Smoke test passed.\n";
    return 0;
}
