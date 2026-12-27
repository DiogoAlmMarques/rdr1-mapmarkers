![MapMarkers: treasures, hideouts, Strangers, outfits and places on your map](images/mapmarkers-cover.jpg)

# MapMarkers

**A free mod for Red Dead Redemption 1 on PC that puts treasures, hideouts, Strangers, outfit pieces and places on your map.**

> **Early version (0.9 beta).** The code has been checked against the game's own scripts, but it has had little or no testing in the game yet. Back up your saves, and please report what you find.

**[Download the latest version](../../releases/latest)**

For single player, made for the Steam version of the game. Works in the normal game and in Undead Nightmare.

## What it does

Adds icons to the game's own map and minimap.

![The map around Armadillo with the markers on it](images/map-armadillo.jpg)

*Gold chest: treasure. Red skull: gang hideout. Blue question mark: Stranger. Green shirt: outfit piece. The other icons are the game's own. This is a real screenshot, cropped and brightened. The colours are in the next version; in 0.9 the icons are white.*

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

## Install

**Back up your saved games first.**

1. **Install RedHook 0.8.** It is free and this mod needs it. Get it from [the RedHook page](https://rdr2mods.com/files/file/473-redhook-scripthook) and follow the instructions there.
2. **Open your game folder**, the one with `RDR.exe` in it. In Steam: right-click the game, then *Manage* > *Browse local files*.
3. **Copy `MapMarkers.red` and `MapMarkers.ini` into that folder**, next to `RDR.exe`.

Then start the game as usual.

## Controls

| What it does | Keyboard | Controller |
|---|---|---|
| Next filter step | F9 | Click both sticks together |
| Clear the nearest marker | F10 | – |
| Bring back the last cleared marker | F11 | – |

The filter steps go in this order: everything, treasures, hideouts, Strangers, places, outfit pieces, off. After that it starts again.

## Settings

The settings are in `MapMarkers.ini`, next to `RDR.exe`. Close the game, open the file in Notepad, change what you want, save it, and start the game again.

| Setting | What it does |
|---|---|
| `Filter` | 0 everything, 1 treasures, 2 hideouts or graveyards, 3 Strangers, 4 places or towns, 5 outfit pieces, 6 off |
| `ControllerFilter` | 1 = clicking both sticks changes the filter, 0 = it doesn't |
| `KeyFilter`, `KeyFound`, `KeyUndo` | The keys, as Windows key codes (120 = F9, 121 = F10, 122 = F11) |
| `MinimapRange` | How close you have to be, in metres, before a marker also shows on the minimap |
| `HideLocked` | 1 = hide what you haven't unlocked yet (Strangers, outfit pieces and the hideouts in Mexico), 0 = show it all |

## Uninstall

Close the game and delete every file in the game folder whose name starts with `MapMarkers`. Leave RedHook in place if other mods use it.

## Questions and known limits

**Why do the icons have no names?**
The mod only adds icons. It cannot show a name next to them.

**I clicked the sticks and my character did something else too.**
Clicking the sticks may also trigger the game's normal stick actions. Use F9 on the keyboard if that bothers you.

**Why don't I see all the Strangers and outfit pieces?**
The game only offers them as the story goes on, and so does the mod. Set `HideLocked=0` in `MapMarkers.ini` to see everything.

**Are all outfit pieces on the map?**
The ones with a fixed place are. Some pieces come from bounties, from gang attacks on the road, from hideouts or from Stranger missions. Expert Hunter, Savvy Merchant and other outfits that you earn by doing things have no place to mark.

**When does a gang hideout marker go away?**
After you have spent about three minutes inside the hideout. You can also clear it yourself with F10. A hideout may be quiet until the story mission that opens it.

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
