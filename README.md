# CityGame by Banana

Explore. Build. Trade. Compete. Create Your World.

An Unreal Engine 5.9 game for Windows PC. This is the first step of Phase 1: a central train station with five working shops, money, an inventory, saving, and a train ride to the coast and back.

## Play it

1. Install the [Epic Games Launcher](https://store.epicgames.com/download) and, in its Unreal Engine tab, install version 5.9. Keep "Templates & Feature Packs" ticked.
2. Install [Visual Studio 2026](https://visualstudio.microsoft.com/downloads/) with the "Game development with C++" workload.
3. Clone this repository and double-click `CityGame.uproject`. Answer Yes when Unreal offers to build the missing modules.
4. In the Content Drawer choose Add > Add Feature or Content Pack > Third Person. This adds Unreal's free animated character. Without it, the player is a plain stand-in shape.
5. Press Play.

Epic recommends Windows 11, 32 GB of memory and a DirectX 12 graphics card with 8 GB or more.

## Controls

| Action | Keyboard and mouse | Controller |
| --- | --- | --- |
| Walk, look | WASD or arrows, mouse | Sticks |
| Run | Left Shift | Press left stick |
| Jump | Space | Bottom button |
| Shop, board the train | E | Left button |
| Your things | Tab | View or Create button |
| First or third person | C | Press right stick |
| Close a panel | E, Tab, or the Close button | Right button |

## Change things

- Prices, items, shops, stops and starting money: `Config/DefaultGame.ini`, or Project Settings > Game > City Game.
- Real models instead of placeholder trees, palms, benches and train cars: `PropMeshes` in the same place.
- Start a new game: delete `Saved/SaveGames/CityGame.sav`.

## Code

`Source/CityGame` holds one module. `CityRules` has the money, inventory and travel rules, and the 15 rivals will use the same ones. `CityGameSubsystem` owns the player's state and saves it. `CityWorld`, `CityTrain` and `CityBuilder` build the scenery at run time. `CityCharacter` is the player and `CityHUD` the screen.

`Tests/Native/run.sh` checks the rules without Unreal.
