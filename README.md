![MapMarkers: treasures, hideouts, Strangers, outfits and places on your map](images/mapmarkers-cover.jpg)

# MapMarkers

**A free mod for Red Dead Redemption 1 on PC that puts treasures, hideouts, Strangers, outfit pieces and places on your map.**

> **Beta, version 0.9.13.** Being tested in the game right now.
> - **Seen working in the normal game:** the markers, their colours, the view when zoomed all the way out, the controller filter, and the extra page in the map's filter list.
> - **New and not confirmed yet:** treasures, places and hideouts you already did being left out, showing only the treasure you have the map for, and the arrow in the filter list.
> - **Not tested yet:** Undead Nightmare. It now follows your progress the same way the normal game does, but nobody has tried it in the game.
>
> Back up your saves, and please report what you find.

**[Download the latest version](../../releases/latest)**

For single player, made for the Steam version of the game. Works in the normal game and in Undead Nightmare.

## What it does

Adds icons to the game's own map and minimap.

![The map around Armadillo with the markers on it](images/map-armadillo.jpg)

*Gold chest: treasure. Red skull: gang hideout. Blue question mark: Stranger. Green shirt: outfit piece. Orange dots are named places, and pink marks the wanted posters. The other icons are the game's own. This is a real screenshot, cropped and brightened.*

| | Normal game | Undead Nightmare |
|---|---|---|
| Treasures | 9 | 5 |
| Gang hideouts | 7 | – |
| Graveyards | – | Yes |
| Strangers | Yes | Yes |
| Named places | About 50 | Towns and forts |
| Outfit pieces | 27 pieces at 18 places | – |
| Posters | 8 wanted posters | 2 missing person posters |

- The two sets never mix. You only see the one for the game you are playing.
- You choose what to see: everything, treasures, hideouts, Strangers, places, outfit pieces, wanted posters, or nothing.
- **Only the treasure you have the map for is shown.** Each chest holds the map to the next treasure, so there is one at a time.
- **It looks at your own game.** Strangers and outfit pieces you already have are left out, and the ones you haven't unlocked yet stay hidden until the game offers them.
- **Every marker says what to do there** when you point at it on the map, such as "Walton's Gang: do a horsebreaking job" or "dig here, the next map is inside".
- A marker goes away by itself when you really have the thing:
  - **Treasure:** when you dig it up. The ones you dug up before installing the mod are left out too.
  - **Stranger:** when you finish the first part. After that the game itself shows you where to go.
  - **Outfit piece:** when you have every piece from that place.
  - **Wanted poster:** when the board is empty. It comes back later.
  - **Place:** when the game counts it as discovered. Places you found before installing the mod are left out too. In Undead Nightmare this is about the towns.
  - **Gang hideout:** while the game counts it as cleared. It comes back when the gang does.
  - **Graveyard (Undead Nightmare):** when you have cleared it once.
  - **Missing person poster (Undead Nightmare):** when the board is empty. It comes back later.
- You can also clear the nearest marker by hand, and bring it back.

## Install

**Back up your saved games first.**

1. **Install RedHook 0.8.** It is free and this mod needs it. Get it from [the RedHook page](https://rdr2mods.com/files/file/473-redhook-scripthook) and follow the instructions there.
2. **Open your game folder**, the one with `RDR.exe` in it. In Steam: right-click the game, then *Manage* > *Browse local files*.
3. **Copy `MapMarkers.red` and `MapMarkers.ini` into that folder**, next to `RDR.exe`.

Then start the game as usual.

## Controls

| What it does | Keyboard | Controller |
|---|---|---|
| Choose what to show | In the map's own filter list | In the map's own filter list |
| Next filter step | F9 | Click both sticks together |
| Clear the nearest marker | F10 | - |
| Bring back the last cleared marker | F11 | - |

**The filter list:** open the map, show the filter, and move past the last row, where the arrow is. A second page opens with treasures, hideouts, Strangers, places, outfit pieces, wanted posters and a switch for all of them. Move past either end to go back. The mod only adds this page to the version of the game it knows, and leaves the list alone otherwise.

**The filter steps** go in this order: everything, treasures, hideouts, Strangers, places, outfit pieces, wanted posters, off.

## Settings

The settings are in `MapMarkers.ini`, next to `RDR.exe`. Close the game, open the file in Notepad, change what you want, save it, and start the game again.

| Setting | What it does |
|---|---|
| `Shown` | What is shown, added together: 1 treasures, 2 hideouts or graveyards, 4 Strangers, 8 places or towns, 16 outfit pieces, 32 wanted posters (63 = everything) |
| `ClearVisited` | 1 = places you have discovered and hideouts you have cleared go away, 0 = they stay |
| `ControllerFilter` | 1 = clicking both sticks changes the filter, 0 = it doesn't |
| `KeyFilter`, `KeyFound`, `KeyUndo` | The keys, as Windows key codes (120 = F9, 121 = F10, 122 = F11) |
| `MinimapRange` | How close you have to be, in metres, before a marker also shows on the minimap |
| `HideLocked` | 1 = hide what you haven't unlocked yet (treasures without their map, Strangers, outfit pieces, wanted posters and the hideouts in Mexico), 0 = show it all |

## Uninstall

Close the game and delete every file in the game folder whose name starts with `MapMarkers`. Leave RedHook in place if other mods use it.

## Questions and known limits

**A crash message appears when I close the game.**
That comes from RedHook 0.8 itself, which can fail in the game's launcher while everything is shutting down. It happens after the game has closed. This mod cannot fix it from the outside.

**I clicked the sticks and my character did something else too.**
Clicking the sticks may also trigger the game's normal stick actions. Use F9 on the keyboard if that bothers you.

**Why don't I see all the Strangers and outfit pieces?**
The game only offers them as the story goes on, and so does the mod. Set `HideLocked=0` in `MapMarkers.ini` to see everything.

**Why is there no treasure on my map?**
You don't have a treasure map yet. The first one comes from a chance meeting on the road: help a treasure hunter who is being robbed. That can happen in different places, so it can't be marked. After that, every chest holds the next map.

**Are all outfit pieces on the map?**
The ones with a fixed place are. Some pieces come from bounties, from gang attacks on the road, from hideouts or from Stranger missions. Expert Hunter, Savvy Merchant and other outfits that you earn by doing things have no place to mark.

**When does a gang hideout marker go away?**
While the game counts it as cleared. It comes back when the gang does. A hideout may be quiet until the story mission that opens it.

**There is nothing at an outfit marker.**
Many pieces are a reward, not an object. The label says what to do, such as winning at horseshoes or doing a job there.

**Are all the markers exactly right?**
They were checked against the game's own scripts, and a treasure marker moves onto the exact spot when you get close. A few named places are approximate.

**Can I still earn achievements?**
Unknown. This has not been tested.

**Does it work online or with other versions of the game?**
It is for single player only and was made for the Steam version. Other versions may not work.

**Something is wrong. How do I report it?**
Open an issue on this page. Say what you were doing and attach `MapMarkers.log`, which is in the game folder. Have a look through the file before you post it.

## See also

[HorseLoot](https://github.com/DiogoAlmMarques/rdr1-horseloot): the other mod in this pair. They work well together, and each works alone.

## Build from source

Only needed if you want to change the mod yourself.

1. Install Visual Studio 2022 Build Tools with the *Desktop development with C++* workload.
2. Get the MIT-licensed [RedHook SDK](https://github.com/K3rhos/RedHookSDK) by K3rhos.
3. Run `powershell -ExecutionPolicy Bypass -File build.ps1 -Sdk path\to\RedHookSDK`. The finished mod is in the `out` folder.

## Credits

- **K3rhos** for RedHook and the RedHook SDK
- **Foxxyyy** for MagicRDR, used for script research
- Mod by **Diogo Marques**, with code and pictures made with the help of AI

## Licence

[MIT](LICENSE). RedHook is a separate download with its own terms.

This project is not affiliated with Rockstar Games or Take-Two. All trademarks belong to their owners. No game files are included.
