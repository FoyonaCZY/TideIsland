# Tide Island / 潮汐岛

The live codebase is D:/TideIsland. All C++ source belongs in Source/TideIsland. All work/ files outside the project are discarded experiments. Do not restore old work/ files into Source. In particular, the TI*Character, TIGameMode, TIGameHUD, IslandRuntime and *Actor prototypes were superseded. They are incompatible with the active model.

The default map uses AArchipelagoMode. AIslandCaptain (APawn) owns one Tide::FSim and a camera. AHarborHUD handles 2D. Use FIslandScene to drive procedural meshes and ambient life. Never spawn secondary simulations or use competing world actors. IslandData.h and IslandSim.h are the authoritative schema. The model's implementations are split across IslandClock, IslandData, IslandSim, IslandPeople, IslandIndustry, IslandGrowth, IslandPlanning, IslandBadges and IslandEconomy.

Use BuildEditor.cmd for native builds with the local AutoSDK. Verify actual gameplay using engine screenshots and domain tests. No source control of Tools/, Saved/, Intermediate/, Builds/ or Binaries/. Game logic is in this project only. Art is original procedural geometry, using /Game/Materials/M_Clay, M_Silhouette, M_Lagoon, M_Lantern. Only Scripts/MakeMaterials.py is the current material authoring pipeline.

