// What the Game Master does next, without any call into the game.
#pragma once
#include <cmath>

namespace gamemaster {
enum class Order { None, Move, Attack, Quest };
enum class Step { Finished, Refused, Failed, Walk, Fight, Rest, Collect, Work, TurnIn };

inline float flat_distance(const float* a, const float* b) { return std::hypot(a[0] - b[0], a[2] - b[2]); }

// Walks to a place. The game ends a walk early when something interrupts it, so a walk starts up to three times.
class Walk {
public:
    static constexpr float arrived = 6;
    Step next(float distance) {
        if (tries && distance <= arrived) return Step::Finished;
        return tries++ < 3 ? Step::Walk : Step::Failed;
    }

private:
    int tries = 0;
};

// Comes close to a monster and fights it once. The monster can move, so the way there has several legs.
class Attack {
public:
    static constexpr float reach = 25;
    Step next(bool target_alive, float distance) {
        if (!target_alive) return fought || legs ? Step::Finished : Step::Failed;
        if (fought) return Step::Finished;
        if (distance > reach) return legs++ < 5 ? Step::Walk : Step::Failed;
        fought = true;
        return Step::Fight;
    }

private:
    int legs = 0;
    bool fought = false;
};

// Does the quests of one quest giver, one after the other, until there is none left for this character.
struct QuestState {
    bool open = false;      // the character carries a quest of this quest giver
    bool complete = false;  // and only has to hand it in
    int progress = 0;
    bool weak = false;      // needs a rest before the next fight
};
class Quests {
public:
    static constexpr int patience = 4;
    int done() const { return finished; }
    Step next(const QuestState& now) {
        if (last == Step::TurnIn && !now.complete) ++finished, stalls = 0;
        if (now.weak && last != Step::Rest) return last = Step::Rest;
        if (!now.open) {
            // Handing in a quest also takes the next one, so without a quest there is none left.
            if (asked || finished) return finished ? Step::Finished : Step::Refused;
            asked = true;
            return last = Step::Collect;
        }
        if (now.progress != progress) stalls = 0;
        progress = now.progress;
        if (++stalls > patience) return Step::Failed;
        return last = now.complete ? Step::TurnIn : Step::Work;
    }

private:
    Step last = Step::Finished;
    int finished = 0, progress = -1, stalls = 0;
    bool asked = false;
};
}
