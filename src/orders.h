// What the Game Master does next, without any call into the game.
#pragma once
#include <cmath>

namespace gamemaster {
enum class Order { None, Move, Attack, Quest };
enum class Step { Finished, Refused, Failed, Walk, Fight, Rest, Collect, Work, TurnIn };

inline float flat_distance(const float* a, const float* b) { return std::hypot(a[0] - b[0], a[2] - b[2]); }

// How far something stands from a click: from the point on the ground, or from the line between the camera and that
// point, because a click on a body meets the ground behind it.
inline float click_distance(const float* who, const float* eye, const float* ground) {
    const float waist[3] = {who[0], who[1] + 1, who[2]};
    float along = 0, length = 0;
    for (int i = 0; i < 3; ++i) {
        const float way = ground[i] - eye[i];
        along += (waist[i] - eye[i]) * way;
        length += way * way;
    }
    const float part = length > 0 ? std::fmin(std::fmax(along / length, 0.0f), 1.0f) : 1;
    float square = 0;
    for (int i = 0; i < 3; ++i) {
        const float gap = waist[i] - (eye[i] + (ground[i] - eye[i]) * part);
        square += gap * gap;
    }
    return std::fmin(std::sqrt(square), flat_distance(who, ground));
}

// Walks to a place. The game ends a walk early when something interrupts it, so a walk starts up to three times.
class Walk {
public:
    static constexpr float arrived = 6, close_enough = 30;
    Step next(float distance) {
        if (tries && distance <= arrived) return Step::Finished;
        if (tries++ < 3) return Step::Walk;
        return distance <= close_enough ? Step::Finished : Step::Failed;  // the point can be inside a building
    }

private:
    int tries = 0;
};

// Comes close to a monster and fights it until it is dead. The monster can move, so the way there has several legs, and
// the game can end a fight early, so a fight starts up to three times.
class Attack {
public:
    static constexpr float reach = 25;
    bool has_fought() const { return fights > 0; }
    // Visitors hunt the same monsters. When they are faster, he takes another one near by.
    bool may_replace() { return !fights && replaced++ < 5; }
    Step next(bool target_alive, float distance) {
        if (!target_alive) return fights ? Step::Finished : Step::Failed;
        if (distance > reach) return legs++ < 5 ? Step::Walk : Step::Failed;
        return fights++ < 3 ? Step::Fight : Step::Failed;
    }

private:
    int legs = 0, replaced = 0, fights = 0;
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
