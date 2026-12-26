# MT2 Game Master

Your own character in your MMORPG Tycoon 2 world. Send it around from above, let it fight and quest, or play it yourself.

> 🛟 **Need help or found a bug?** Get support at [support.doodesch.de/mmorpgtycoon2-gamemaster](https://support.doodesch.de/mmorpgtycoon2-gamemaster).

![MT2 Game Master - Your own character in your world](assets/brand/banner.jpg)

[Nexus Mods](https://www.nexusmods.com/mmorpgtycoon2/mods/40) - [GitHub releases](https://github.com/DooDesch-Mods/MMORPGTycoon2-GameMaster/releases)

## How to play

Open the **Interact** tab of the build bar and pick **Game Master**. Your first click in the world creates the character. It logs in at a start point like every subscriber.

| Click on | Your Game Master |
| --- | --- |
| The ground | Walks there |
| A monster | Goes there and fights it |
| A quest giver | Takes a quest, does it, hands it in and goes on with the next one |

The four buttons above the bar change how it plays:

| Button | Meaning |
| --- | --- |
| Send | It follows your clicks and waits for the next one |
| Play | You take control, like with **Control** on any subscriber |
| Free | It plays on its own until your next order |
| Log out | It leaves the world. The next click brings it back |

## What to expect

- It is a real character of the game. It starts at level 1, gains levels, needs rest and can die. After a respawn it goes on with its quests.
- If something attacks it, it defends itself and then goes on with your order.
- It never joins a group.
- A GM badge and its name float above it all the time.
- Visitors within 25 units stop cheating and stay polite for a while.
- It counts as one of your subscribers. It never cancels and has no closing time.

## Install

Requires Windows x64, MMORPG Tycoon 2 build 26719430 on Steam and [MT2 Mod Framework](https://www.nexusmods.com/mmorpgtycoon2/mods/25) 0.9.1 or later.

1. Install MT2 Mod Framework.
2. Install the Game Master ZIP with the [Vortex extension](https://www.nexusmods.com/site/mods/2465), or put the folder `doodesch.gamemaster` into `mods` in your Framework profile.
3. Start the game and load a world.

## Settings

Change them in the in-game Mods window. They apply at once.

| Setting | Default | Meaning |
| --- | --- | --- |
| Name of your character | Game Master | Up to 40 characters |
| Always show the name and the GM badge | on | Off: the name shows as for every subscriber |
| Visitors behave near your character | on | Turns the effect on visitors on or off |
| How far visitors notice it | 25 | 5 to 100 units |

## Co-op

The Game Master works in singleplayer worlds, not in co-op sessions. If you also use the Multiplayer mod, you need MT2 Mod Framework 0.9.5 or later.

## Saves

The character is saved with your world. Without the mod it stays in the save as a normal subscriber without the badge. Use **Log out** and save before you remove the mod if you do not want to see it any more.

## Build

```powershell
cmake -S . -B build -A x64 -DMT2FW_SOURCE=<MT2 Mod Framework source>
cmake --build build --config Release
ctest --test-dir build -C Release
python tools/package_mod.py
```

`tools/draw_badge.py` draws the badge. It needs Pillow. The buttons use icons of the game.

## License

See [LICENSE.md](LICENSE.md) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). Unofficial mod, not affiliated with VectorStorm.
