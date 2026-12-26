// Layout and functions of MT2.exe, Steam build 26719430, and small helpers around them.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace gamemaster::game {
inline uintptr_t image = 0;

// functions
constexpr uintptr_t current_map = 0xb40190, can_log_in = 0x3343a0, start_region = 0x331430, region_at = 0x32ea20;
constexpr uintptr_t create_subscriber = 0x2f27e0, make_character = 0x2ed610, log_in = 0x2eadd0, log_out = 0x2edc30;
constexpr uintptr_t take_control = 0xd5cf0, release_control = 0xd43c0;
constexpr uintptr_t label_shown = 0x3ecb60, update_label = 0x3ec5c0;
constexpr uintptr_t badge_kinds = 0xb3e120, make_badge_kind = 0x259590, make_badge = 0x295580, scene_of = 0x50dcf0;
constexpr uintptr_t brain_tick = 0x399520, brain_event = 0x399330, drop_invalid = 0x398600, clear_actions = 0x398520, insert_action = 0x3980d0;
constexpr uintptr_t new_action = 0x1d9e0, end_action = 0xcfc6a0, append_action = 0xb6b280, start_action = 0x37ce80;
constexpr uintptr_t allocate = 0xa0d230, release = 0x1270520, allocate_array = 0xa0d280, release_array = 0xa0be40;
constexpr uintptr_t make_link = 0x3b5550, set_link = 0x3b5040, get_link = 0x3b52e0, set_giver = 0x3e2d70;
constexpr uintptr_t characters_near = 0x87dcf0, target_of = 0x3a2420, set_threat = 0x896630, is_weak = 0x3a4320, stop_moving = 0x3b8250, leave_party = 0x3eb1e0, revive = 0x3e9b70;
constexpr uintptr_t quest_row = 0x3e6570, quest_complete = 0x4e21e0;
constexpr uintptr_t make_text = 0xa21c10, drop_arguments = 0x11be4a0, drop_string = 0x11c8b80, float_text = 0x3b9030, assign_string = 0x11cb680;
// end

constexpr uintptr_t subscribers = 0x13eb690, player = 0x13eb9f0, classes = 0x13eb9e0, text_color = 0x1651ba0, white = 0x1651bb0;
constexpr uintptr_t toon_class = 0x174b230, monster_class = 0x16c6b10, boss_class = 0x17493e0, brain_class = 0x1704100, character_array = 0x174de80;
constexpr uintptr_t giver_link_class = 0x1700180;
constexpr uintptr_t label_slot = toon_class + 0x290, tick_slot = brain_class + 0x98, event_slot = brain_class + 0xa0;

enum Subscriber : size_t {
    sub_id = 0x20, sub_mood = 0x24, sub_tags = 0x54, sub_usual_start = 0x64, sub_usual_end = 0x68, sub_best_behaviour = 0x70, sub_toon = 0x80, sub_brain = 0x88,
    sub_days = 0x9c, sub_leaving = 0xc8, sub_start = 0x118, sub_end = 0x11c,
};
constexpr size_t list_data = 0x40, list_count = 0x48, class_count = 0x70;
enum Tag : uint32_t { toxic = 2, frustrated = 8, cheater = 0x10, tantrum = 0x20, guest = 0x40, best_behaviour = 0x200 };

enum Character : size_t {
    name = 0x38, position = 0x110, shard = 0x170, region = 0x178, detailed = 0x1c0, stuck = 0x26c, label_on = 0x368, travel_flags = 0x478, on_teleporter = 0x479,
    on_flight = 0x47d, on_vehicle = 0x47e, waiting = 0x47f, dead = 0x4ac, body = 0x6f0, controlled = 0x6c1, controlled_2 = 0x6c2, threats = 0x6c8, logged_in = 0x825,
    label_name = 0x828, alive_state = 0x848, cheat = 0x84c, party = 0x950, in_queue = 0x9ec, logging_out = 0x9ed, badge = 0xa68,
};
constexpr size_t monster_leader = 0x8b0;
enum Giver : size_t { giver_state = 0x834, giver_kind = 0x838 };
constexpr int giver_gone = 2, gives_quests = 2;
enum Region : size_t { region_characters = 0x7c8, region_givers = 0x998 };
enum Row : size_t { row_progress = 0x58, row_quest = 0x98, row_link = 0xa0, row_count = 0xa8 };

enum Brain : size_t { brain_toon = 0x18, brain_handlers = 0x30, brain_actions = 0x120, brain_list = 0x128, brain_count = 0x130, brain_inserted = 0x138 };
enum ActionField : size_t { action_place = 4, action_target = 0x60, action_giver = 0x90, action_quest = 0xb0, action_quest_link = 0xb8, action_size = 0x130 };
enum class Action : int { GoTo = 0, GetQuest = 7, DoQuest = 8, TurnInQuest = 9, Fight = 0xd, Rest = 0xe, LogOut = 0x15, Party = 0x1a, FormParty = 0x1b };
constexpr size_t handler_update = 0x20;
constexpr int event_attacked = 4;
constexpr size_t badge_instances = 0x58;

struct Vec3 {
    float x = 0, y = 0, z = 0;
};
// The part of a libstdc++ std::string that a function reads from a const reference.
struct String {
    const char* data;
    size_t size;
    char local[16]{};
    explicit String(std::string_view text) : data(text.data()), size(text.size()) {}
    String(const String&) = delete;
};
// vsArray of character pointers.
struct Characters {
    uintptr_t vtable;
    void** data;
    int32_t count, capacity;
};
// Weak pointer of the game to a quest giver; the block says if it still exists.
struct GiverLink {
    uintptr_t vtable = 0;
    void* object = nullptr;
    void** block = nullptr;
    void* get() const { return block && *block ? object : nullptr; }
};
struct alignas(16) Link {
    unsigned char bytes[0x18]{};
};

template <class T> T& at(void* object, size_t offset) { return *reinterpret_cast<T*>(static_cast<char*>(object) + offset); }
template <class R, class... A> R call(uintptr_t rva, A... arguments) { return reinterpret_cast<R (*)(A...)>(image + rva)(arguments...); }
inline bool is(void* object, uintptr_t vtable) { return at<uintptr_t>(object, 0) == image + vtable; }
}
