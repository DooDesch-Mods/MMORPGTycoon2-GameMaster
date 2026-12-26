// The player's own Game Master: a real subscriber of the game that follows the orders of the player
// instead of the plans that the game makes for its subscribers.
#include "mt2fw/plugin.h"
#include "game.h"
#include "orders.h"
#include "pins.h"
#include <windows.h>
#include <bcrypt.h>
#include <algorithm>
#include <deque>
#include <filesystem>
#include <iterator>
#include <mutex>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <nlohmann/json.hpp>

namespace gamemaster {
namespace {
using Json = nlohmann::json;
using game::at;
using game::call;
using game::Vec3;
constexpr const char* mod_id = "doodesch.gamemaster";
constexpr const char* tool_id = "gamemaster";
constexpr const char* badge_name = "badge-gamemaster";
constexpr float pick_radius = 5, search_radius = 20, next_prey = 60, above_name = 3.4f;
constexpr float behave_seconds = 30;
constexpr float badge_size = 0.7f;  // as large as the badge of Twitch viewers
constexpr uint64_t check_interval = 250, watch_interval = 1000, login_interval = 5000, party_pause = 5000, shout_interval = 30000;

const MT2FW_Host* host = nullptr;
uint64_t tokens[4]{};
bool prepared = false, hooked = false, world_open = false, saved_read = false;
bool files_mounted = false, badge_failed = false;
int badge_kind = -1;  // the badge belongs to the lists of one world
std::string last_failure;

struct Settings {
    std::string name = "Game Master";
    bool badge = true, watch = true;
    float range = 25;
} settings;

// What belongs to the saved world.
struct Saved {
    int id = -1;
    bool online = false, free = false;
    bool operator==(const Saved&) const = default;
} saved, stored;

// The brain of the character runs in the update of the world and everything else before or after it, so
// both sides use these values without a lock.
void* subscriber = nullptr;
void* toon = nullptr;
void* brain = nullptr;
struct {
    Order kind = Order::None;
    bool fresh = false;  // the character still does what it did before
    Vec3 place;
    game::Link target;
    game::GiverLink giver;
    Walk walk;
    Attack attack;
    Quests quests;
} order;
bool links_ready = false;
uint64_t next_check = 0, next_watch = 0, next_login = 0, next_shout = 0, no_party_until = 0;
int caught = 0;  // cheaters since the last time he said so

std::mutex message_gate;
std::deque<std::pair<const char*, std::string>> messages;
struct Words {
    std::string text;
    bool warning = false;
};
std::deque<Words> words;  // what the character says next

Json request(const char* operation, const Json& arguments) {
    static std::vector<char> output(4 * 1024 * 1024);
    const auto encoded = arguments.dump();
    const auto length = host->request(host->context, operation, encoded.c_str(), output.data(), output.size());
    if (!length || length > output.size()) throw std::runtime_error(std::string("No framework response for ") + operation);
    const auto response = Json::parse(output.data(), output.data() + length - 1);
    if (!response.value("ok", false)) throw std::runtime_error(std::string(operation) + ": " + response.value("error", std::string("failed")));
    return response.at("result");
}
void log(const char* level, const std::string& message) {
    try {
        request("log", {{"level", level}, {"message", message}});
    } catch (const std::exception& error) {
        OutputDebugStringA(("error: Game Master: " + message + "; log failed: " + error.what() + "\n").c_str());
    }
}
// A cause that repeats every update is written once.
void failure(const std::string& cause) {
    if (cause == last_failure) return;
    last_failure = cause;
    log("error", cause);
}
void notify(const std::string& text) {
    try {
        request("ui.notify", {{"text", text}, {"seconds", 5}});
    } catch (const std::exception& error) {
        log("warn", "Notice not shown: " + text + "; " + error.what());
    }
}
// The brain can run on another thread than the framework, which takes messages in its own update only.
void later(const char* level, std::string message) {
    const std::lock_guard lock(message_gate);
    if (messages.size() < 64) messages.emplace_back(level, std::move(message));
}
void say(std::string text, bool warning = false) {
    const std::lock_guard lock(message_gate);
    if (words.size() < 4) words.push_back({std::move(text), warning});
}

std::string_view text_at(void* object, size_t offset) { return {at<const char*>(object, offset), at<size_t>(object, offset + 8)}; }
// The game removes the body of a character that logs out, and everything that belongs to its name with it.
bool has_body(void* who) { return at<void*>(who, game::body) != nullptr; }

// ---- Actions of the character

bool elsewhere(void* who) {
    for (const size_t flag : {game::travel_flags, game::on_teleporter, game::on_flight, game::on_vehicle, game::waiting, game::stuck, game::dead, game::controlled, game::controlled_2})
        if (at<uint8_t>(who, flag)) return true;
    return !at<uint8_t>(who, game::logged_in) || at<int32_t>(who, game::alive_state) != 0;
}
void* current_action(void* mind) {
    if (void* const inserted = at<void*>(mind, game::brain_inserted)) return inserted;
    return at<int32_t>(mind, game::brain_count) > 0 ? at<void**>(mind, game::brain_list)[0] : nullptr;
}
void* handler_of(void* mind, void* action) { return at<void*>(mind, game::brain_handlers + size_t(at<int32_t>(action, 0)) * 8); }
void* make_action(game::Action type) {
    void* const action = call<void*>(game::allocate, size_t(game::action_size));
    call<void*>(game::new_action, action, int(type));
    return action;
}
void drop_actions() {
    if (void* const inserted = std::exchange(at<void*>(brain, game::brain_inserted), nullptr)) {
        call<void>(game::end_action, inserted);
        call<void>(game::release, inserted, size_t(game::action_size));
    }
    call<void>(game::clear_actions, brain);
}
void start(void* action) {
    call<void>(game::append_action, static_cast<char*>(brain) + game::brain_actions, action);
    call<void>(game::start_action, handler_of(brain, action), action);
}
void walk_to(const Vec3& place) {
    void* const action = make_action(game::Action::GoTo);
    at<Vec3>(action, game::action_place) = place;
    start(action);
}
void* make_fight(void* target) {
    void* const action = make_action(game::Action::Fight);
    call<void*>(game::set_link, static_cast<char*>(action) + game::action_target, target);
    return action;
}
// Fights a monster that the player chose. The game ends a new fight with a monster that already fights another visitor,
// unless the monster is on the character's own list of opponents.
void attack(void* target) {
    void* const rival = call<void*>(game::target_of, target);
    void* const threats = at<void*>(toon, game::threats);
    if (rival && rival != toon && threats && !call<void*>(game::target_of, toon)) {
        call<void>(game::set_threat, threats, target, 1.0f);
        later("info", "He joins the fight of " + std::string(text_at(rival, game::name)) + " with " + std::string(text_at(target, game::name)));
    }
    start(make_fight(target));
}
void visit(game::Action type, void* giver) {
    void* const action = make_action(type);
    call<void>(game::set_giver, static_cast<char*>(action) + game::action_giver, giver);
    start(action);
}
void* open_quest(void* row) {
    void** const link = row ? at<void**>(row, game::row_link) : nullptr;
    return link && *link ? at<void*>(row, game::row_quest) : nullptr;
}
void do_quest(void* row) {
    void* const action = make_action(game::Action::DoQuest);
    auto* const link = at<void**>(row, game::row_link);
    at<void*>(action, game::action_quest) = at<void*>(row, game::row_quest);
    at<void**>(action, game::action_quest_link) = link;
    InterlockedIncrement(reinterpret_cast<volatile LONG*>(link + 1));
    start(action);
}

// ---- Orders

void forget_targets() {
    if (!links_ready) return;
    call<void*>(game::set_link, &order.target, static_cast<void*>(nullptr));
    call<void>(game::set_giver, &order.giver, static_cast<void*>(nullptr));
}
void give(Order kind, const Vec3& place = {}, void* target = nullptr) {
    if (!links_ready) {
        call<void*>(game::make_link, &order.target, static_cast<void*>(nullptr));
        order.giver.vtable = game::image + game::giver_link_class;
        links_ready = true;
    }
    call<void*>(game::set_link, &order.target, kind == Order::Attack ? target : nullptr);
    call<void>(game::set_giver, &order.giver, kind == Order::Quest ? target : nullptr);
    order.kind = kind;
    order.place = place;
    order.walk = {};
    order.attack = {};
    order.quests = {};
    order.fresh = true;
}
void finish(const char* text) {
    order.kind = Order::None;
    if (text) {
        say(text);
        later("info", std::string("Order ended: ") + text);
    }
}
// A pet is a monster that a visitor leads. Bosses have no leader.
bool is_pet(void* monster) {
    if (!game::is(monster, game::monster_class)) return false;
    void* const leader = call<void*>(game::get_link, static_cast<char*>(monster) + game::monster_leader);
    return leader && game::is(leader, game::toon_class);
}
// Calls a function for each living monster within a distance of a place. Pets do not count.
template <class F> void each_monster(void* region, const Vec3& place, float radius, F use) {
    game::Characters found{game::image + game::character_array, call<void**>(game::allocate_array, size_t(0x20)), 0, 4};
    call<void>(game::characters_near, static_cast<char*>(region) + game::region_characters, &found, &place, radius);
    for (int i = 0; i < found.count; ++i) {
        void* const who = found.data[i];
        if ((game::is(who, game::monster_class) || game::is(who, game::boss_class)) && !at<uint8_t>(who, game::dead) && !is_pet(who)) use(who);
    }
    call<void>(game::release_array, found.data);
}
// The next monster for an attack whose target died by another hand.
void* replace_target() {
    void* const region = at<void*>(toon, game::region);
    if (!region || !order.attack.may_replace()) return nullptr;
    void* next = nullptr;
    float nearest = next_prey;
    each_monster(region, order.place, next_prey, [&](void* monster) {
        const auto distance = flat_distance(&at<Vec3>(monster, game::position).x, &order.place.x);
        if (distance <= nearest) nearest = distance, next = monster;
    });
    if (next) {
        call<void*>(game::set_link, &order.target, next);
        later("info", "The target died before he came, next target: " + std::string(text_at(next, game::name)));
    }
    return next;
}
float distance_to(const Vec3& place) { return flat_distance(&at<Vec3>(toon, game::position).x, &place.x); }
void next_step() {
    switch (order.kind) {
    case Order::None:
        return;
    case Order::Move:
        switch (order.walk.next(distance_to(order.place))) {
        case Step::Walk: return walk_to(order.place);
        case Step::Finished: return finish(nullptr);
        default:
            later("info", "The way ended " + std::to_string(int(distance_to(order.place))) + " away from the goal");
            return finish("I can't get there.");
        }
    case Order::Attack: {
        void* target = call<void*>(game::get_link, &order.target);
        if (target && at<uint8_t>(target, game::dead)) target = nullptr;
        if (!target && !order.attack.has_fought()) target = replace_target();
        const bool alive = target != nullptr;
        if (alive) order.place = at<Vec3>(target, game::position);
        switch (order.attack.next(alive, alive ? distance_to(at<Vec3>(target, game::position)) : 0)) {
        case Step::Walk: return walk_to(at<Vec3>(target, game::position));
        case Step::Fight: return attack(target);
        case Step::Finished: return finish("Done!");
        default: return finish(alive ? "It got away." : "It is gone.");
        }
    }
    case Order::Quest: {
        void* const giver = order.giver.get();
        if (!giver) return finish("The quest giver is gone.");
        void* const row = call<void*>(game::quest_row, toon, giver);
        QuestState now;
        now.weak = call<bool>(game::is_weak, toon, static_cast<int*>(nullptr));
        if (open_quest(row)) {
            now.open = true;
            now.complete = call<bool>(game::quest_complete, static_cast<char*>(row) + game::row_progress);
            now.progress = at<int32_t>(row, game::row_count);
        }
        switch (order.quests.next(now)) {
        case Step::Rest: return start(make_action(game::Action::Rest));
        case Step::Collect: return visit(game::Action::GetQuest, giver);
        case Step::Work: return do_quest(row);
        case Step::TurnIn: return visit(game::Action::TurnInQuest, giver);
        case Step::Finished: return finish(order.quests.done() == 1 ? "Quest done!" : "All quests done!");
        case Step::Refused: return finish("No quest for my level here.");
        default: return finish("I can't finish this quest.");
        }
    }
    }
}

// ---- Functions that the game calls through its tables

using ShowLabel = void (*)(void*, bool);
using Tick = void (*)(void*, float);
using Event = bool (*)(void*, int*);
void on_show_label(void* who, bool shown);
void on_tick(void* mind, float seconds);
bool on_event(void* mind, int* event);
struct Slot {
    uintptr_t place, games;
    void* own;
    void* before = nullptr;  // the function of the game, or the one of another mod in front of it
    bool in_use = false;
};
Slot slots[] = {
    {game::label_slot, game::label_shown, reinterpret_cast<void*>(&on_show_label)},
    {game::tick_slot, game::brain_tick, reinterpret_cast<void*>(&on_tick)},
    {game::event_slot, game::brain_event, reinterpret_cast<void*>(&on_event)},
};
ShowLabel games_show_label() { return reinterpret_cast<ShowLabel>(slots[0].before); }
Tick games_tick() { return reinterpret_cast<Tick>(slots[1].before); }
Event games_event() { return reinterpret_cast<Event>(slots[2].before); }

// The name of the Game Master stands above the character all the time, not only while it is selected. The game also
// hides the name after it removed the body; a name that stays on then would stand on nothing.
void on_show_label(void* who, bool shown) { games_show_label()(who, shown || (who == toon && settings.badge && has_body(who))); }

void on_tick(void* mind, float seconds) {
    if (mind != brain || !toon) return games_tick()(mind, seconds);
    if (at<void*>(toon, game::party) && !at<uint8_t>(toon, game::on_flight) && !at<uint8_t>(toon, game::on_vehicle)) call<void>(game::leave_party, toon);
    if (order.kind == Order::Attack && at<uint8_t>(toon, game::dead)) {
        finish(nullptr);
        later("info", "The Game Master died, the attack is over");
    }
    if (elsewhere(toon)) return games_tick()(mind, seconds);
    if (std::exchange(order.fresh, false)) {
        drop_actions();
        call<void>(game::stop_moving, toon);
    }
    if (saved.free) {
        if (void* const action = current_action(brain)) {
            const auto type = game::Action(at<int32_t>(action, 0));
            if (type == game::Action::Party || type == game::Action::FormParty) {
                drop_actions();
                call<void>(game::stop_moving, toon);
                no_party_until = GetTickCount64() + party_pause;
            }
        }
        // Looking for a group again at once would repeat the same plan in every update.
        if (GetTickCount64() >= no_party_until) return games_tick()(mind, seconds);
        return;
    }
    call<void>(game::drop_invalid, brain);
    if (!current_action(brain)) next_step();
    if (void* const action = current_action(brain)) {
        void* const handler = handler_of(brain, action);
        (*reinterpret_cast<void (***)(void*, float)>(handler))[game::handler_update / 8](handler, seconds);
    }
}
// The game makes a new plan for a character that is attacked. This one defends itself and then goes on with its order.
bool on_event(void* mind, int* event) {
    if (mind != brain || !toon || saved.free || *event != game::event_attacked || elsewhere(toon)) return games_event()(mind, event);
    void* const action = current_action(brain);
    if (action && game::Action(at<int32_t>(action, 0)) == game::Action::Fight) return games_event()(mind, event);
    void* const attacker = call<void*>(game::target_of, toon);
    if (!attacker) return true;
    call<void>(game::stop_moving, toon);
    if (action) call<void>(game::insert_action, brain, make_fight(attacker));
    else start(make_fight(attacker));
    return true;
}

std::string sha256(const void* data, size_t length) {
    unsigned char hash[32]{};
    const auto status = BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, static_cast<PUCHAR>(const_cast<void*>(data)), ULONG(length), hash, sizeof hash);
    if (status < 0) throw std::runtime_error("SHA-256 failed: " + std::to_string(status));
    std::string text;
    for (const auto byte : hash) {
        text += "0123456789abcdef"[byte >> 4];
        text += "0123456789abcdef"[byte & 15];
    }
    return text;
}
// The file of the running game, laid out as in memory. Other mods put hooks into the functions in memory, so only the
// file tells which build this is.
class GameFile {
public:
    GameFile() {
        wchar_t path[1024]{};
        if (!GetModuleFileNameW(nullptr, path, 1023)) fail("name");
        file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (file == INVALID_HANDLE_VALUE) fail("open");
        section = CreateFileMappingW(file, nullptr, PAGE_READONLY | SEC_IMAGE_NO_EXECUTE, 0, 0, nullptr);
        if (!section) fail("map");
        view = static_cast<const char*>(MapViewOfFile(section, FILE_MAP_READ, 0, 0, 0));
        if (!view) fail("view");
    }
    ~GameFile() { close(); }
    GameFile(const GameFile&) = delete;
    const char* at(uintptr_t rva) const { return view + rva; }

private:
    void close() {
        if (view) UnmapViewOfFile(view);
        if (section) CloseHandle(section);
        if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    }
    [[noreturn]] void fail(const char* step) {
        const auto code = GetLastError();
        close();
        throw std::runtime_error(std::string("MT2.exe can't be read (") + step + "): " + std::to_string(code));
    }
    HANDLE file = INVALID_HANDLE_VALUE, section = nullptr;
    const char* view = nullptr;
};
void prepare() {
    const GameFile file;
    for (const auto& pin : game::pins)
        if (sha256(file.at(pin.rva), pin.length) != pin.sha256) throw std::runtime_error("This MT2.exe build is not supported. The Game Master stays away");
    prepared = true;
}
bool of_another_mod(void* function) {
    HMODULE owner = nullptr;
    return GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, static_cast<LPCWSTR>(function), &owner) &&
           reinterpret_cast<uintptr_t>(owner) != game::image;
}
void write(void** place, void* function) {
    DWORD old = 0;
    if (!VirtualProtect(place, sizeof *place, PAGE_READWRITE, &old)) throw std::runtime_error("The characters of the game are write protected: " + std::to_string(GetLastError()));
    InterlockedExchangePointer(place, function);
    if (!VirtualProtect(place, sizeof *place, old, &old)) log("warn", "A table of the game stays writable: " + std::to_string(GetLastError()));
}
// Puts a function into a table of the game. The function of another mod that is there already stays behind it.
void put_in(Slot& slot) {
    if (slot.in_use) return;
    auto* const place = reinterpret_cast<void**>(game::image + slot.place);
    void* const before = *place;
    if (before != reinterpret_cast<void*>(game::image + slot.games) && !of_another_mod(before)) throw std::runtime_error("The characters of the game have an unknown function");
    slot.before = before;
    write(place, slot.own);
    slot.in_use = true;
}
// A function that another mod has put itself in front of stays, because that mod still calls it.
void take_out(Slot& slot) {
    if (!slot.in_use) return;
    auto* const place = reinterpret_cast<void**>(game::image + slot.place);
    if (*place != slot.own) return log("warn", "Another mod uses the characters of the game too. A function of the Game Master stays without effect");
    write(place, slot.before);
    slot.in_use = false;
}
void uninstall() {
    if (!hooked) return;
    subscriber = toon = brain = nullptr;
    for (auto& slot : slots) {
        try {
            take_out(slot);
        } catch (const std::exception& error) {
            failure(error.what());
        }
    }
    hooked = false;
    log("info", "The Game Master is off");
}
void install() {
    if (!prepared) prepare();
    try {
        for (auto& slot : slots) put_in(slot);
    } catch (...) {
        for (auto& slot : slots) take_out(slot);
        throw;
    }
    hooked = true;
    log("info", "The Game Master is ready");
}

// ---- The character in the world

bool singleplayer() { return request("patches.status", Json::object()).at("authority").at("api.time.set").at("allowed").get<bool>(); }
void* map() { return call<void*>(game::current_map); }
void* find_subscriber(int id) {
    void* const list = *reinterpret_cast<void**>(game::image + game::subscribers);
    if (!list || id < 0) return nullptr;
    void** const rows = at<void**>(list, game::list_data);
    for (int i = 0, count = at<int32_t>(list, game::list_count); i < count; ++i)
        if (at<int32_t>(rows[i], game::sub_id) == id) return rows[i];
    return nullptr;
}
bool find_character() {
    subscriber = find_subscriber(saved.id);
    toon = subscriber ? at<void*>(subscriber, game::sub_toon) : nullptr;
    brain = subscriber ? at<void*>(subscriber, game::sub_brain) : nullptr;
    if (toon && brain && game::is(toon, game::toon_class) && game::is(brain, game::brain_class)) return true;
    subscriber = toon = brain = nullptr;
    return false;
}
bool online() { return toon && at<uint8_t>(toon, game::logged_in) && !at<uint8_t>(toon, game::logging_out); }
bool is_controlled() { return toon && (at<uint8_t>(toon, game::controlled) || at<uint8_t>(toon, game::controlled_2)); }
bool can_log_in() { return call<bool>(game::can_log_in, map()); }

bool create_character() {
    void* const list = *reinterpret_cast<void**>(game::image + game::subscribers);
    if (!list) throw std::runtime_error("The world has no list of subscribers");
    void* const made = call<void*>(game::create_subscriber, list);
    at<uint32_t>(made, game::sub_tags) |= game::guest;
    const game::String name(settings.name);
    if (!call<bool>(game::make_character, made, call<void*>(game::start_region, map()), &name)) throw std::runtime_error("The game made no character for the Game Master");
    saved.id = at<int32_t>(made, game::sub_id);
    log("info", "Created the Game Master as subscriber " + std::to_string(saved.id));
    return find_character();
}
// The planner of the game sends subscribers home after their usual hours and lets unhappy ones cancel. This one stays.
void keep_employed() {
    at<int32_t>(subscriber, game::sub_mood) = std::max(0, at<int32_t>(subscriber, game::sub_mood));
    at<uint8_t>(subscriber, game::sub_leaving) = 0;
    at<uint32_t>(subscriber, game::sub_days) |= 0x7f;
    at<int32_t>(subscriber, game::sub_start) = at<int32_t>(subscriber, game::sub_usual_start) = 0;
    at<int32_t>(subscriber, game::sub_end) = at<int32_t>(subscriber, game::sub_usual_end) = 23;
    auto& tags = at<uint32_t>(subscriber, game::sub_tags);
    tags = (tags | game::guest) & ~uint32_t(game::toxic | game::frustrated | game::cheater | game::tantrum);
    at<int32_t>(toon, game::cheat) = 0;
}
void rename() {
    if (settings.name.empty() || text_at(toon, game::name) == settings.name) return;
    const game::String name(settings.name);
    for (const size_t field : {game::name, game::label_name}) call<void*>(game::assign_string, static_cast<void*>(static_cast<char*>(toon) + field), &name);
    if (has_body(toon)) call<void>(game::update_label, toon);
}
template <class F> F game_files(const char* name) {
    const auto physfs = GetModuleHandleW(L"libphysfs.dll");
    const auto found = physfs ? reinterpret_cast<F>(GetProcAddress(physfs, name)) : nullptr;
    if (!found) throw std::runtime_error(std::string("The game has no ") + name);
    return found;
}
std::filesystem::path mod_folder() {
    HMODULE self = nullptr;
    wchar_t path[1024]{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&mod_folder), &self) ||
        !GetModuleFileNameW(self, path, 1023))
        throw std::runtime_error("Mod folder unknown: " + std::to_string(GetLastError()));
    return std::filesystem::path(path).parent_path();
}
// The badge beside the name uses the place that the game has for the badge of Twitch viewers. The game moves it with
// the name, hides it with the name and removes it with the character.
void show_badge() {
    auto& badge = at<void*>(toon, game::badge);
    if (!settings.badge || badge_failed || badge || !has_body(toon) || !at<uint8_t>(toon, game::detailed) || !at<void*>(toon, game::shard)) return;
    try {
        if (!files_mounted) {
            const auto folder = (mod_folder() / "data").generic_u8string();
            if (!game_files<int (*)(const char*, const char*, int)>("PHYSFS_mount")(reinterpret_cast<const char*>(folder.c_str()), nullptr, 1))
                throw std::runtime_error("The game did not open the pictures of this mod");
            files_mounted = true;
        }
        if (!game_files<int (*)(const char*)>("PHYSFS_exists")("materials/badge-gamemaster.mat")) throw std::runtime_error("Missing file materials/badge-gamemaster.mat");
        void* const kinds = call<void*>(game::badge_kinds);
        const game::String name(badge_name);
        if (badge_kind < 0) badge_kind = call<int>(game::make_badge_kind, &name, badge_size, badge_size);
        badge = call<void*>(game::make_badge, at<void*>(kinds, game::badge_instances), badge_kind, call<void*>(game::scene_of, at<void*>(toon, game::shard)), 0);
        call<void>(game::update_label, toon);
        log("info", "The GM badge is shown");
    } catch (const std::exception& error) {
        badge_failed = true;
        log("error", std::string("No GM badge: ") + error.what());
    }
}
void speak(const std::string& text, bool warning) {
    if (!online() || !has_body(toon)) return log("debug", "Not said: " + text);
    alignas(16) unsigned char words_of_game[0x80]{};
    call<void*>(game::make_text, static_cast<void*>(words_of_game), text.c_str());
    auto place = at<Vec3>(toon, game::position);
    place.y += above_name;
    call<void>(game::float_text, toon, static_cast<void*>(words_of_game), &place, *reinterpret_cast<void**>(game::image + (warning ? game::text_color : game::white)), 1);
    call<void>(game::drop_arguments, static_cast<void*>(words_of_game + 0x20));
    call<void>(game::drop_string, static_cast<void*>(words_of_game));
}
// Visitors who see a Game Master near them stop cheating and are as well-behaved as after a warning.
void watch_visitors(uint64_t now) {
    if (!settings.watch || !online()) return;
    void* const list = *reinterpret_cast<void**>(game::image + game::subscribers);
    void** const rows = at<void**>(list, game::list_data);
    void* const shard = at<void*>(toon, game::shard);
    const auto here = at<Vec3>(toon, game::position);
    for (int i = 0, count = at<int32_t>(list, game::list_count); i < count; ++i) {
        void* const visitor = at<void*>(rows[i], game::sub_toon);
        if (!visitor || visitor == toon || !at<uint8_t>(visitor, game::logged_in) || at<void*>(visitor, game::shard) != shard) continue;
        if (flat_distance(&at<Vec3>(visitor, game::position).x, &here.x) > settings.range) continue;
        auto& left = at<float>(rows[i], game::sub_best_behaviour);
        auto& tags = at<uint32_t>(rows[i], game::sub_tags);
        left = tags & game::best_behaviour ? std::max(left, behave_seconds) : behave_seconds;
        tags |= game::best_behaviour;
        caught += std::exchange(at<int32_t>(visitor, game::cheat), 0) != 0;
    }
    if (caught && now >= next_shout) {
        next_shout = now + shout_interval;
        say("I saw that!", true);
        log("info", "Visitors who stopped cheating near the Game Master: " + std::to_string(std::exchange(caught, 0)));
    }
}
void keep_online(uint64_t now) {
    if (!saved.online || online() || at<uint8_t>(toon, game::in_queue) || at<uint8_t>(toon, game::logging_out) || now < next_login) return;
    next_login = now + login_interval;
    if (!can_log_in()) return;
    // When the game finds no graveyard for a dead character, it logs the character out as it is.
    if (at<int32_t>(toon, game::alive_state) != 0) {
        call<void>(game::revive, toon);
        log("info", "The Game Master found no graveyard and comes back to life");
    }
    call<void>(game::log_in, subscriber);
    log("info", at<uint8_t>(toon, game::logged_in) ? "The Game Master logged in" : "The Game Master waits in the login queue");
}

// ---- The tool in the build bar

void choose(const char* choice) { request("tools.update", {{"id", tool_id}, {"changes", {{"choice", choice}}}}); }
Vec3 camera(const Vec3& otherwise) {
    try {
        const auto view = request("camera.get", Json::object());
        return {view.at("x").get<float>(), view.at("y").get<float>(), view.at("z").get<float>()};
    } catch (const std::exception& error) {
        log("warn", std::string("A click counts on the ground only: ") + error.what());
        return otherwise;
    }
}
// The monster or quest giver that a click means. The nearest one to the click counts.
std::pair<Order, void*> pick(const Vec3& place) {
    std::pair<Order, void*> result{Order::Move, nullptr};
    float nearest = pick_radius;
    void* const region = call<void*>(game::region_at, map(), &place, static_cast<void*>(nullptr));
    if (!region) return result;
    const auto eye = camera(place);
    const auto consider = [&](void* who, Order kind) {
        const auto distance = click_distance(&at<Vec3>(who, game::position).x, &eye.x, &place.x);
        if (distance <= nearest) nearest = distance, result = {kind, who};
    };
    each_monster(region, place, search_radius, [&](void* monster) { consider(monster, Order::Attack); });
    if (void* const givers = at<void*>(region, game::region_givers)) {
        void** const rows = at<void**>(givers, game::list_data);
        for (int i = 0, count = at<int32_t>(givers, game::list_count); i < count; ++i)
            if (at<int32_t>(rows[i], game::giver_kind) == game::gives_quests && at<int32_t>(rows[i], game::giver_state) != game::giver_gone) consider(rows[i], Order::Quest);
    }
    return result;
}
// Nothing here may call the game before this says yes: in a co-op session or an unknown build the mod is off.
bool available() {
    if (!singleplayer()) {
        uninstall();
        notify("Your Game Master works in singleplayer worlds only.");
        return false;
    }
    if (hooked && saved_read) return true;
    notify("Your Game Master is not available in this world.");
    return false;
}
// The game makes no character in a world without a class, but it keeps the subscriber.
bool has_classes() {
    void* const list = *reinterpret_cast<void**>(game::image + game::classes);
    return list && at<int32_t>(list, game::class_count) > 0;
}
// Makes sure that there is a character to give orders to.
bool call_in() {
    if (find_character() && online()) return true;
    if (!can_log_in() && !(toon && at<uint8_t>(toon, game::in_queue))) {
        notify("Your Game Master can't log in: the game is offline, the server is full or there is no start point.");
        return false;
    }
    if (!toon && !has_classes()) {
        notify("Your Game Master needs a class: this world has none yet.");
        return false;
    }
    if (!toon && !create_character()) throw std::runtime_error("The new Game Master is not in the list of subscribers");
    saved.online = true;
    next_login = 0;
    keep_employed();
    keep_online(GetTickCount64());
    if (!online()) notify("Your Game Master waits in the login queue.");
    return true;
}
void send_to(const Vec3& place) {
    const auto [kind, target] = pick(place);
    if (!call_in()) return;
    saved.free = false;
    give(kind, place, target);
    log("info", kind == Order::Attack ? "Order: attack " + std::string(text_at(target, game::name)) : kind == Order::Quest ? "Order: quests of " + std::string(text_at(target, game::name)) : std::string("Order: walk"));
    say(kind == Order::Attack ? "Attack!" : kind == Order::Quest ? "A quest!" : "On my way!");
    choose("send");
}
void play() {
    if (!call_in()) return choose("send");
    void* const player = *reinterpret_cast<void**>(game::image + game::player);
    if (!online() || !player) return choose("send");
    saved.free = false;
    give(Order::None);
    choose("send");
    call<void>(game::take_control, player, toon);
    log("info", "The player controls the Game Master");
}
void set_free() {
    if (!call_in()) return choose("send");
    give(Order::None);
    saved.free = true;
    say("Time to play!");
}
void leave() {
    saved.online = saved.free = false;
    choose("send");
    if (!find_character() || !(online() || at<uint8_t>(toon, game::in_queue))) return notify("Your Game Master is not logged in.");
    if (void* const player = *reinterpret_cast<void**>(game::image + game::player); player && is_controlled()) call<void>(game::release_control, player, toon);
    give(Order::None);
    call<void>(game::log_out, subscriber);
    log("info", "The Game Master logged out");
}
void MT2FW_CALL on_tool(void*, const char* data, size_t length) {
    try {
        const auto event = Json::parse(data, data + length);
        const auto action = event.at("action").get<std::string>();
        const auto choice = event.value("choice", std::string("send"));
        if (!world_open) return log("debug", "Tool ignored without a world: " + action);
        if (action != "click" && action != "choice") return;
        if (action == "choice" && choice == "send" && !saved.free) return;
        if (!available()) {
            if (choice != "send") choose("send");
            return;
        }
        if (action == "click") send_to({event.at("x").get<float>(), event.at("y").get<float>(), event.at("z").get<float>()});
        else if (choice == "play") play();
        else if (choice == "free") set_free();
        else if (choice == "leave") leave();
        else {
            saved.free = false;
            give(Order::None);
        }
    } catch (const std::exception& error) {
        log("error", std::string("Build bar: ") + error.what());
    }
}
void add_tool() {
    Json choices = Json::array();
    const auto add = [&](const char* id, const char* english, const char* german, const char* icon) {
        choices.push_back({{"id", id}, {"name", {{"english", english}, {"german", german}}}, {"icon", icon}});
    };
    // The icons of the game itself, "Play" with the one of its own tool Control.
    add("send", "Send", "Schicken", "icon-path");
    add("play", "Play", "Spielen", "icon-mindcontrol");
    add("free", "Free", "Frei", "icon-player_thoughts");
    add("leave", "Log out", "Abmelden", "icon-exit");
    request("tools.add", {{"id", tool_id}, {"name", "Game Master"},
                          {"description", {{"english", "Your own character in this world. Click the ground to send it there, a monster to attack it or a quest giver to do its quests."},
                                           {"german", "Dein eigener Charakter in dieser Welt. Klicke auf den Boden, um ihn zu schicken, auf ein Monster zum Angreifen oder auf einen Questgeber für seine Quests."}}},
                          {"icon", "icon-person"}, {"tab", "Interact"}, {"radius", 1.5}, {"sounds", true}, {"choices", choices}});
}

// ---- Settings, saved data and events of the framework

void define(const char* key, Json schema) { request("config.define", {{"key", key}, {"schema", std::move(schema)}}); }
void read_settings() {
    Settings next;
    next.name = request("config.get", {{"key", "name"}}).get<std::string>();
    if (size_t end = 40; next.name.size() > end) {
        while (end && (next.name[end] & 0xc0) == 0x80) --end;  // never half a letter
        next.name.resize(end);
    }
    next.badge = request("config.get", {{"key", "badge"}}).get<bool>();
    next.watch = request("config.get", {{"key", "watch"}}).get<bool>();
    next.range = request("config.get", {{"key", "range"}}).get<float>();
    settings = std::move(next);
}
void read_saved() {
    const auto row = request("storage.get", {{"key", "character"}, {"default", Json::object()}, {"scope", "world"}});
    saved = {row.value("id", -1), row.value("online", false), row.value("free", false)};
    stored = saved;
    saved_read = true;
    if (saved.id >= 0) log("info", find_character() ? "Found the Game Master of this world" : "The Game Master of this world is gone, the next click makes a new one");
    choose(saved.free ? "free" : "send");
}
void write_saved() {
    if (saved == stored) return;
    request("storage.set", {{"key", "character"}, {"value", {{"id", saved.id}, {"online", saved.online}, {"free", saved.free}}}, {"scope", "world"}});
    stored = saved;
}
void flush() {
    std::deque<std::pair<const char*, std::string>> pending;
    std::deque<Words> spoken;
    {
        const std::lock_guard lock(message_gate);
        pending.swap(messages);
        if (!words.empty()) spoken.push_back(std::move(words.back()));  // the newest one counts
        words.clear();
    }
    for (const auto& [level, text] : pending) log(level, text);
    if (hooked) for (const auto& [text, warning] : spoken) speak(text, warning);
}
void MT2FW_CALL on_update(void*, const char*, size_t) {
    const auto now = GetTickCount64();
    try {
        if (!world_open) return;
        if (now >= next_check) {
            next_check = now + check_interval;
            if (!singleplayer()) return uninstall();
            if (!hooked) install();
            read_settings();
            if (!saved_read) read_saved();
            if (find_character()) {
                keep_employed();
                rename();
                keep_online(now);
                show_badge();
                if (settings.badge && online() && has_body(toon) && !at<uint8_t>(toon, game::label_on)) on_show_label(toon, true);
                if (now >= next_watch) {
                    next_watch = now + watch_interval;
                    watch_visitors(now);
                }
            }
            write_saved();
        }
        flush();
        last_failure.clear();
    } catch (const std::exception& error) {
        next_check = now + 5000;
        failure(error.what());
    }
}
void MT2FW_CALL on_world_ready(void*, const char*, size_t) {
    world_open = true;
    next_check = next_watch = next_login = next_shout = no_party_until = 0;
    caught = 0;
}
void MT2FW_CALL on_world_leave(void*, const char*, size_t) {
    world_open = saved_read = badge_failed = false;
    badge_kind = -1;
    forget_targets();
    order.kind = Order::None;
    order.fresh = false;
    saved = stored = {};
    uninstall();
    const std::lock_guard lock(message_gate);
    words.clear();
}
void unsubscribe() {
    for (auto& token : tokens)
        if (token) host->unsubscribe(host->context, std::exchange(token, 0));
}
}
}

extern "C" MT2FW_EXPORT int MT2FW_CALL MT2FW_PluginQuery(MT2FW_PluginInfo* info) {
    if (!info || info->size < sizeof *info || info->abi_version != MT2FW_ABI_VERSION) return 0;
    info->id = gamemaster::mod_id;
    info->version = GAMEMASTER_VERSION;
    return 1;
}
extern "C" MT2FW_EXPORT int MT2FW_CALL MT2FW_PluginLoad(const MT2FW_Host* api) {
    using namespace gamemaster;
    if (!api || api->size < sizeof *api || api->abi_version != MT2FW_ABI_VERSION) return 0;
    host = api;
    game::image = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    try {
        define("name", {{"type", "string"}, {"default", "Game Master"}, {"label", "Name of your character"}});
        define("badge", {{"type", "boolean"}, {"default", true}, {"label", "Always show the name and the GM badge"}});
        define("watch", {{"type", "boolean"}, {"default", true}, {"label", "Visitors behave near your character"}});
        define("range", {{"type", "integer"}, {"default", 25}, {"min", 5}, {"max", 100}, {"label", "How far visitors notice it"}});
        add_tool();
        tokens[0] = host->subscribe(host->context, "update", on_update, nullptr);
        tokens[1] = host->subscribe(host->context, "world_ready", on_world_ready, nullptr);
        tokens[2] = host->subscribe(host->context, "world_leave", on_world_leave, nullptr);
        tokens[3] = host->subscribe(host->context, "tool", on_tool, nullptr);
        if (std::any_of(std::begin(tokens), std::end(tokens), [](uint64_t token) { return !token; })) throw std::runtime_error("Event subscription failed");
        return 1;
    } catch (const std::exception& error) {
        failure(std::string("Load: ") + error.what());
        unsubscribe();
        host = nullptr;
        return 0;
    }
}
extern "C" MT2FW_EXPORT void MT2FW_CALL MT2FW_PluginShutdown() {
    using namespace gamemaster;
    if (!host) return;
    unsubscribe();
    uninstall();
    host = nullptr;
}
