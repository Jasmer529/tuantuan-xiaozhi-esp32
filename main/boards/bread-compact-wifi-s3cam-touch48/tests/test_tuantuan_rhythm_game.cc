#include "../tuantuan_rhythm_game.h"

#include <cassert>

using Game = TuantuanRhythmGame;

static void Tap(Game& game, uint32_t down_ms) {
    game.OnTouchLevel(true, down_ms);
    game.OnTouchLevel(false, down_ms + 50);
}

static void AdvanceToWait(Game& game, uint32_t ready_ms, uint8_t level) {
    game.Update(ready_ms + 850);
    assert(game.stage() == Game::Stage::Demo);
    assert(game.demo_beat(ready_ms + 1100) == 1);
    game.Update(ready_ms + 850 + 500 + 420 * level);
    assert(game.stage() == Game::Stage::Wait);
}

static void TestThreeLevelsAndScore() {
    Game game;
    game.Start(0);
    AdvanceToWait(game, 0, 1);
    Tap(game, 1900);
    game.Update(2500);
    assert(game.stage() == Game::Stage::Success && game.score() == 1);

    game.Update(3700);
    assert(game.stage() == Game::Stage::Ready && game.level() == 2);
    AdvanceToWait(game, 3700, 2);
    Tap(game, 6000);
    Tap(game, 6300);
    game.Update(6900);
    assert(game.stage() == Game::Stage::Success && game.score() == 2);

    game.Update(8100);
    assert(game.stage() == Game::Stage::Ready && game.level() == 3);
    AdvanceToWait(game, 8100, 3);
    Tap(game, 10800);
    Tap(game, 11100);
    Tap(game, 11400);
    game.Update(12000);
    assert(game.stage() == Game::Stage::Success && game.score() == 3);
    game.Update(13200);
    assert(game.stage() == Game::Stage::Complete);
    game.Update(15500);
    assert(!game.Active());
}

static void TestRetryTimeoutExitAndGrace() {
    Game game;
    game.Start(0);
    AdvanceToWait(game, 0, 1);
    Tap(game, 1900);
    game.OnTouchLevel(true, 2100);
    assert(game.stage() == Game::Stage::Retry);
    assert(game.score() == 0);
    game.Update(3400);
    assert(game.stage() == Game::Stage::Demo && game.level() == 1);
    game.Update(4320);
    assert(game.stage() == Game::Stage::Wait);
    game.Update(9320);
    assert(game.stage() == Game::Stage::Timeout);
    game.Update(11020);
    assert(!game.Active());

    game.Start(12000);
    game.Exit(12100);
    assert(game.stage() == Game::Stage::Exit);
    game.Update(12800);
    assert(!game.Active());

    game.Start(0);
    AdvanceToWait(game, 0, 1);
    Tap(game, 6760);  // Press starts just before the five-second deadline.
    game.Update(7360);
    assert(game.stage() == Game::Stage::Success);
    game.Cancel();  // Voice interaction immediately takes over the display.
    assert(!game.Active());
}

int main() {
    TestThreeLevelsAndScore();
    TestRetryTimeoutExitAndGrace();
}
