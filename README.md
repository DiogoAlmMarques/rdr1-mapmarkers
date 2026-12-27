![MapMarkers and HorseLoot: two free mods for Red Dead Redemption 1 on PC](images/banner.png)

# MapMarkers & HorseLoot

**Two small, free mods for Red Dead Redemption 1 on PC: one puts useful icons on your map, the other loots for you while you ride.**

> **Early version (0.9 beta).** The code has been checked against the game's own scripts, but the mods have had little or no testing in the game yet. HorseLoot is the more experimental of the two. Back up your saves, and please report what you find.

**[Download the latest version](../../releases/latest)**

Use both, or just the one you want. Each works alone. They are for single player and were made for the Steam version of the game.

## What they do

### MapMarkers

Adds icons to the game's own map and minimap.

![Illustration of the four marker types and the order of the filter steps](images/markers.png)

| | Normal game | Undead Nightmare |
|---|---|---|
| Treasures | 9 | 5 |
| Gang hideouts | 7 | – |
| Graveyards | – | Yes |
| Strangers | Yes | Yes |
| Named places | About 50 | Towns and forts |
| Outfit pieces | 27 pieces at 18 places | – |

- The two sets never mix. You only see the one for the game you are playing.
- You choose what to see: everything, treasures, hideouts, Strangers, places, outfit pieces, or nothing.
- **It looks at your own game.** Strangers and outfit pieces you already have are left out, and the ones you haven't unlocked yet stay hidden until the game offers them.
- **Outfit pieces:** when you get close, the mod tells you what to do there, such as "Bollard Twins: win at horseshoes".
- A marker goes away by itself:
  - **Treasure:** when you dig it up.
  - **Stranger:** when you finish the first part. After that the game itself shows you where to go.
  - **Outfit piece:** when you have every piece from that place.
  - **Hideout or graveyard:** after about three minutes there.
  - **Place or town:** when you get there.
- You can also clear the nearest marker by hand, and bring it back.

### HorseLoot

Loots bodies and picks plants while you ride, without pressing anything.

![Illustration in three steps: ride past, it's looted, keep riding](images/horseloot.png)

- Ride past a body or a plant and the mod asks the game to take it for you.
- The game may not allow that from the saddle. Then stop next to it: your character hops off, uses the game's own looting, and gets back on.
- It does nothing while a weapon is drawn or during a fight.
- The game itself hands out the loot, so you get what you would normally get.
- It works on people and the undead, not on animals.

*The pictures on this page are illustrations, not screenshots.*

## Install

**Back up your saved games first.**

1. **Install RedHook 0.8.** It is free, and both mods need it. Get it from [the RedHook page](https://rdr2mods.com/files/file/473-redhook-scripthook) and follow the instructions there.
2. **Open your game folder**, the one with `RDR.exe` in it. In Steam: right-click the game, then *Manage* > *Browse local files*.
3. **Copy the mod files into that folder**, next to `RDR.exe`:
   - MapMarkers: `MapMarkers.red` and `MapMarkers.ini`
   - HorseLoot: `HorseLoot.red` and `HorseLoot.ini`

Then start the game as usual.

## Controls

| What it does | Keyboard | Controller |
|---|---|---|
| **MapMarkers:** next filter step | F9 | Click both sticks together |
| **MapMarkers:** clear the nearest marker | F10 | – |
| **MapMarkers:** bring back the last cleared marker | F11 | – |
| **HorseLoot:** switch on or off | F7 | Hold both sticks in for about a second |

The filter steps go in this order: everything, treasures, hideouts, Strangers, places, outfit pieces, off. After that it starts again.

## Settings

Each mod has its own settings file next to `RDR.exe`. Close the game, open the file in Notepad, change what you want, save it, and start the game again.

**MapMarkers.ini**

| Setting | What it does |
|---|---|
| `Filter` | 0 everything, 1 treasures, 2 hideouts or graveyards, 3 Strangers, 4 places or towns, 5 outfit pieces, 6 off |
| `ControllerFilter` | 1 = clicking both sticks changes the filter, 0 = it doesn't |
| `KeyFilter`, `KeyFound`, `KeyUndo` | The keys, as Windows key codes (120 = F9, 121 = F10, 122 = F11) |
| `MinimapRange` | How close you have to be, in metres, before a marker also shows on the minimap |
| `HideLocked` | 1 = hide what you haven't unlocked yet (Strangers, outfit pieces and the hideouts in Mexico), 0 = show it all |

**HorseLoot.ini**

| Setting | What it does |
|---|---|
| `Enabled` | 1 = on, 0 = off |
| `HopOffWhenStopped` | 1 = hop off when you stop next to something, 0 = only loot from the saddle |
| `ControllerToggle` | 1 = holding both sticks switches it on or off, 0 = it doesn't |
| `KeyToggle` | The key, as a Windows key code (118 = F7) |
| `RangeCentimetres` | How far away it looks (450 = 4.5 metres) |

## Uninstall

Close the game and delete the mod's files from the game folder:

- MapMarkers: every file whose name starts with `MapMarkers`
- HorseLoot: every file whose name starts with `HorseLoot`

Leave RedHook in place if other mods use it.

## Questions and known limits

**Why do the icons have no names?**
The mod only adds icons. It cannot show a name next to them.

**I clicked the sticks and my character did something else too.**
Clicking the sticks may also trigger the game's normal stick actions. Use F9 and F7 on the keyboard if that bothers you.

**Why don't I see all the Strangers and outfit pieces?**
The game only offers them as the story goes on, and so does the mod. Set `HideLocked=0` in `MapMarkers.ini` to see everything.

**Are all outfit pieces on the map?**
The ones with a fixed place are. Some pieces come from bounties, from gang attacks on the road, from hideouts or from Stranger missions. Expert Hunter, Savvy Merchant and other outfits that you earn by doing things have no place to mark.

**When does a gang hideout marker go away?**
After you have spent about three minutes inside the hideout. You can also clear it yourself with F10. A hideout may be quiet until the story mission that opens it.

**Nothing got looted when I rode past.**
Check that HorseLoot is switched on (F7) and stop next to the body or plant with your weapon put away. If it still does nothing, please report it with the `HorseLoot.log` file: this is the part that needs testing most.

**Can I still earn achievements?**
Unknown. This has not been tested.

**Are all the markers exactly right?**
They were checked against the game's own scripts, and a treasure marker moves onto the exact spot when you get close. A few named places are approximate.

**Does it work online or with other versions of the game?**
The mods are for single player only and were made for the Steam version. Other versions may not work.

**Something is wrong. How do I report it?**
Open an issue on this page. Say what you were doing and attach the mod's `.log` file, which is in the game folder. Have a look through the file before you post it.

## Build from source

Only needed if you want to change the mods yourself.

1. Install Visual Studio 2022 Build Tools with the *Desktop development with C++* workload.
2. Get the MIT-licensed [RedHook SDK](https://github.com/K3rhos/RedHookSDK) by K3rhos.
3. Run `powershell -ExecutionPolicy Bypass -File build.ps1 -Sdk path\to\RedHookSDK`. The finished mods are in the `out` folder.

## Credits

- **K3rhos** for RedHook and the RedHook SDK
- **Foxxyyy** for MagicRDR, used for script research
- Mods by **Diogo Marques**, with code and pictures made with the help of AI

## Licence

[MIT](LICENSE). RedHook is a separate download with its own terms.

This project is not affiliated with Rockstar Games or Take-Two. All trademarks belong to their owners. No game files are included.
