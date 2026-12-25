#include "../src/orders.h"
#include <cstdio>
#include <cstdlib>

using namespace gamemaster;

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            std::fprintf(stderr, "error: line %d: %s\n", __LINE__, #condition); \
            std::exit(1);                                                       \
        }                                                                       \
    } while (false)

void walks() {
    Walk near_by;
    CHECK(near_by.next(2) == Step::Walk);  // a click close to him still moves him
    CHECK(near_by.next(1) == Step::Finished);
    Walk blocked;
    for (int i = 0; i < 3; ++i) CHECK(blocked.next(90) == Step::Walk);
    CHECK(blocked.next(90) == Step::Failed);
}
void attacks() {
    Attack close;
    CHECK(close.next(true, 10) == Step::Fight);
    CHECK(close.next(false, 10) == Step::Finished);
    Attack far_away;
    CHECK(far_away.next(true, 80) == Step::Walk);
    CHECK(far_away.next(true, 30) == Step::Walk);
    CHECK(far_away.next(true, 20) == Step::Fight);
    CHECK(far_away.next(true, 20) == Step::Finished);
    Attack gone;
    CHECK(gone.next(false, 0) == Step::Failed);
    Attack fleeing;
    for (int i = 0; i < 5; ++i) CHECK(fleeing.next(true, 60) == Step::Walk);
    CHECK(fleeing.next(true, 60) == Step::Failed);
}
void quests() {
    Quests chain;
    CHECK(chain.next({}) == Step::Collect);
    CHECK(chain.next({true, false, 0}) == Step::Work);
    CHECK(chain.next({true, false, 2, true}) == Step::Rest);
    CHECK(chain.next({true, false, 2, true}) == Step::Work);  // one rest, not an endless one
    CHECK(chain.next({true, true, 5}) == Step::TurnIn);
    CHECK(chain.next({true, false, 0}) == Step::Work);  // the next quest came with the reward
    CHECK(chain.done() == 1);
    CHECK(chain.next({true, true, 3}) == Step::TurnIn);
    CHECK(chain.next({}) == Step::Finished);
    CHECK(chain.done() == 2);

    Quests refused;
    CHECK(refused.next({}) == Step::Collect);
    CHECK(refused.next({}) == Step::Refused);

    Quests carried;  // the character already has the quest
    CHECK(carried.next({true, true, 1}) == Step::TurnIn);
    CHECK(carried.next({}) == Step::Finished);

    Quests stuck;
    CHECK(stuck.next({true, false, 1}) == Step::Work);
    for (int i = 1; i < Quests::patience; ++i) CHECK(stuck.next({true, false, 1}) == Step::Work);
    CHECK(stuck.next({true, false, 1}) == Step::Failed);
}
int main() {
    walks();
    attacks();
    quests();
    std::puts("info: orders are fine");
}
