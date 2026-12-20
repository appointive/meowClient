# MeowClient

MeowClient is a modified version of DDNet 20.4. Extract the entire archive and open `MeowClient.exe` on 64-bit Windows. Keep the `data` folder, DLLs and `DDNet-Server.exe` next to the client.

The client starts in English. Choose a nickname, then select **Continue** or **Tutorial**. You can change the language on the welcome screen or under **Settings → Language**.

If you already play DDNet, MeowClient imports your existing settings on first launch, except for the language preference. It saves changes to `settings_meow.cfg` and leaves `settings_ddnet.cfg` untouched. Maps, skins, demos and startup scripts still use your DDNet data directory. If you skip the main menu, press **Esc** in the server browser to return home.

## Home shortcuts

| Key | Action |
| --- | --- |
| Enter or P | Open the server browser |
| F | Browse favorites |
| M or click your nickname | Manage profiles, appearance and Discord |
| A or click Arcade | Play Starfall |
| B or click Trails | Choose trail colors and open Trails & effects |
| Y or click Title | Create a title above your tee |
| C or click Assists | Manage assists and find your gap assist key |
| V or click ESP | Configure the player overlay and reach guides |
| G or click Minimap | Choose map position, size, zoom and layers |
| K or click Quick guide | Search settings by topic |
| S | Open settings |
| D | Browse demos |
| E | Open the map editor |
| R | Start or stop the local server |
| J | Join the running local server |
| T | Start the tutorial |
| N | Read the news |
| Esc or Q | Open the quit confirmation |

## Finding a setting

Press **K** at home or **Ctrl+F** in any MeowClient settings tab to open **Quick guide**. Start typing, then click a topic or press **Enter** to open the first result. Try **rainbow**, **hook**, **zoom**, or French keywords such as **traînée**, **portée** and **carte**. Clear the search to see all topics again.

## Player title

Press **Y** at home or open **Settings → MeowClient → Title**. Type up to 24 characters or click a suggestion to use it. The preview shows a sample until you choose a title. **Show title** hides or restores your text. **Badge** adds a dark background with a strip of the palette's original colors.

Select **Trans flag**, **Pride flag**, **Rainbow** or another palette. For a custom gradient, click the two color squares under the palettes. Use **Still** for a fixed gradient, **Flow** to move colors across the letters, or **Cycle** to change the whole title together. Adjust **Speed** and **Text size** while watching the preview.

Your title appears only on your screen, even if your own nameplate is hidden. It is shared across your local profiles and does not change your name, clan or trail. The console shortcut is `meow_settings 6`.

## Weapons and pointer

The **no_v4** game pack adds pink weapons, pickups, flags and crosshairs. To change it, press **K** at home and choose **Weapons & items**, or go to **Settings → Assets → Game**. Select **default** for the original artwork. MeowClient keeps any game pack you have already selected.

The ghost pointer appears in menus and selection wheels. Click with the upper-left edge of its head. To use the original arrow, open **Settings → MeowClient → Profiles** and turn off **Ghost cursor**. This leaves your weapon crosshair unchanged.

## Emoticons

MeowClient uses the **redgirl** pack of 16 emoticons unless you have already selected another pack. Hold **Left Shift** in a game, point at an icon on the outer ring and release. Press **Esc** to cancel.

To switch packs, press **K** at home and choose **Emoticons**, or open **Settings → Assets → Emoticons**. Select **default** for the original icons or **redgirl** to switch back. Each player sees the artwork from their own pack.

## Starfall

Press **A** at home and start a round with **Space** or **Enter**. Move your tee with the mouse or the left and right arrow keys. You have 40 seconds and three hearts. Press **P** to pause or resume and **Esc** to return home. The game also pauses when the window loses focus or you open the console.

- Gold stars are worth 10 points each. Every four consecutive catches raise the multiplier by one, up to 5×. Missing a star breaks the chain.
- Red mines take a heart and break your chain. Catch a mint shield to turn mines into 25 points each for five seconds.
- Your personal best is saved locally. Earn bronze at 150 points, silver at 400 and gold at 800.

Starfall runs offline. You can also launch it from the console with `meow_arcade` when disconnected.

## Trails & effects

Press **B** on the home screen, choose **Settings → MeowClient → Trails & effects**, or enter `meow_settings 1` in the console. Click the preview to jump. Pick a quick look with **Sakura**, **Nebula**, **Frost** or **Sunset**, or try **Surprise me** to shuffle colors and effects. Each option can be changed independently.

| Control | Choices |
| --- | --- |
| Flying pet | Kitten, ghost or bunny |
| Jump effects | Stars, hearts or confetti |
| Trail shape | Ribbon, stars or bubbles, lasting 80 to 600 ms |
| Trail colors | Accent, animated Rainbow, Trans flag, Pride flag, Bisexual, Pansexual, Lesbian, Nonbinary, Asexual, Genderfluid, Aurora or Sunset |
| Home animation | Petals, snow, fireflies or meteors |

For a five-stripe trans flag trail, choose **Ribbon** and click the third swatch in the top row of **Trail colors**. Hover over any swatch to see its name. **Rainbow** cycles through hues, while **Pride flag** keeps six stripes visible together. **Stars** and **Bubbles** use the same palettes, one color per particle. Clicking a swatch turns the trail on and leaves your menu accent alone.

You can turn each effect off. **Reset effects** restores the original pink ribbon and clears the pet and jump effects. Quick looks and resets preserve your animation and background switches. Effects apply to your local player and are only visible on your screen. They are shared across your four profiles.

One more thing to try at home — pet the cat.

## In-game wheel

Hold **M**, point at a section, read the description below the wheel, then release to toggle its setting. Move back to the center or press **Esc** to cancel. The nine sections control the entities overlay, dynamic camera, tee trail, pet, input display, name plates, jump effects, FPS counter and ESP. Turning a companion or jump effect back on restores its last wheel selection for this session.

MeowClient keeps any existing binding on **M**. Search for **MeowClient wheel** under **Settings → Controls** to choose a different key. The console command is `+meow_wheel`.

## ESP & Reach

Press **V** at home or use **Settings → MeowClient → ESP & Reach**. In the console, enter `meow_settings 3`. Enable **Show player and reach guides** or select **Full ESP** for all guides. **Reach only** shows just the hook and hammer. Use the **M** wheel to toggle the overlay without changing its layout.

The overlay needs the HUD. It uses only live tee positions received from the server. It turns off when you disconnect and remembers your display preferences. Only use it where server rules permit it.

- **Hook** shows the maximum length in tiles. The bar beneath **HOOK** shows how much of that range is clear. A gold label gives the distance to the first surface or hook teleport followed by the maximum. Green frames indicate tees within range along a clear direct path. Gold means the path is blocked, pink means outside range and gray means player hooking is unavailable for that tee.
- **Hammer** shows the strike area in front of you. It turns green when a compatible tee's center is inside. The guide works even while another weapon is selected.
- **Weapon path** uses the current tuning. Dots show the initial flight of a gun shot, grenade or the center pellet of a vanilla shotgun for up to five seconds. Laser and DDNet shotgun lines end at the first surface. These estimates omit player collisions, bounces and paths beyond teleports.
- **Aim cone** displays the angle and range from Assists. It does not activate automatic aiming.
- **Player limit** sets the number of nearby tees tracked by both ESP and the minimap. With **Target marker** on, the selected tee keeps a slot even in a crowd. **Distances** shows the range in tiles, **LOCK** for the selected tee and **FROZEN** for frozen tees. Names appear when standard name plates are off. Labels move or hide to avoid covering other labels, tees and the minimap. One tile is 32 world units.

## Minimap

Press **G** at home or use **Settings → MeowClient → Minimap**. The console shortcut is `meow_settings 4`. Choose **This session** to show the map until you disconnect, **With ESP** to follow the ESP switch or **Off** to hide the map. **Full ESP** selects **With ESP** and **Reach only** selects **Off**.

The white arrow shows your aim. Nearby tees use the hook colors above. A blue ring marks a frozen tee. Edge arrows point toward tees outside the minimap. The player count excludes you. The map uses the server's visible player data and the static game and front layers. Moving doors and other dynamic obstacles can differ from the display.

Use **Map size** to resize the panel and **View width** to adjust the number of tiles across it. A smaller width zooms in. The scale bar and grid each cover five tiles. The settings preview uses a sample course. Your layout is saved when you exit.

## Assists

Only enable automation on servers that permit it. To try the features locally, select **Start local server** at home, then **Join local server**. Use **C** at home, **Settings → MeowClient → Assists** in a game or `meow_settings 2` in the console.

- **Aimbot** assists while you hold fire. You decide when to shoot. It estimates where a visible tee will move and compensates for projectile speed and drop. The hammer requires contact range. Laser and DDNet shotgun use a direct beam up to the server’s laser reach.
- **Hook aim** has three modes. **Off** keeps manual control. **Single** predicts one hook per press. **Sticky** keeps trying to hook the same tee while you hold the button.
- **Auto jump** repeats jumps on landing while you hold jump. Release and tap again to use an air jump.

Move the cursor over the preview to try the angle and range controls. The tee closest to your aim direction takes priority. A two-degree margin keeps the lock steady when targets cross. For a first shot, both the tee and the corrected direction must be inside your aim angle. Release the button to clear the lock. The marker shows the selected tee while your cursor stays under your control. With ESP and a weapon or hook guide on, a white diamond shows the predicted point of contact when it lies outside the target frame.

Prediction assumes the last movement direction continues. Sudden turns, jumps, other players, teleports and network delays can still cause misses. The client checks direct paths and does not plan ricochets.

All three assists start off and switch off on disconnect. The angle, range and marker preferences are saved. Select **Turn off all assists** or enter `meow_assists_off` in the console to disable them together.

### Sticky hook

Select **Assists → Hook aim → Sticky** or enter `meow_hook_aim 2` in the console. Point near a visible tee in range and hold hook. The initial angle picks your target. You can then move the cursor freely. Release hook to stop, or release and press again to pick a different tee. Enable **ESP → Distances** and **Target marker** to see **STICKY** on the selected tee. **WAITING** means the next launch is on hold.

- The client holds the current attachment until the game releases it. It then resets the hook and aims for the same player again, even if they have moved outside the original aim cone. Each launch still needs a clear path, a visible tee and sufficient reach.
- If someone crosses the path, the client tries a small adjustment within the target’s hit radius. It waits if the path stays blocked. If the target disappears or changes to an incompatible team, release and press again.
- A manual launch with no selected tee stays manual. Catching a wall or a different tee ends automatic retries without dropping that attachment. You can still aim a weapon separately while the hook is attached.

Server settings determine hook length, speed and duration. There is a gap between attachments while the hook travels. Use `meow_hook_aim 1` for Single or `meow_hook_aim 0` to switch it off.

### Gap assist

Aim toward a vertical opening and **hold G in game**. The client looks up to six tiles sideways and eight rows above or below you for a passage one to four tiles wide. It steers left or right and brakes as you approach the center. Blue brackets mark the opening and turn green once you are centered. You handle jumps and hooks. Release **G** to take back control or change your target. If the HUD says **No gap nearby**, your movement stays manual.

This is a centering aid for straight passages. High speed, other players, moving obstacles and special tiles can affect the result. It cannot navigate a whole course. If **G** already has a binding, MeowClient keeps it. Check **Assists → Gap assist** for your key or rebind **Gap assist (hold)** under **Settings → Controls → Movement**. The console command is `+meow_gap`.

## Discord Rich Presence

Open the Discord desktop app, press **M** at home and turn on **Rich Presence** under **Profiles → Discord**. The switch is off by default. When connected, the activity shows MeowClient, elapsed time and what you are doing in the menus, Starfall, the editor, a demo or a game. Discord's own activity visibility settings still apply.

Turn on **Share public map and player count** to include those details for listed servers only. The client never adds a server address, invite link or player name to the activity. Switch off Rich Presence to clear it. If Discord is unavailable, the client retries automatically.

The default Discord application is DDNet. For a custom application, use `meow_discord_app_id` followed by its numeric application ID in the console. Upload the artwork under `meow_logo` in that application. Restore the default with `meow_discord_app_id ""`. No token or client secret is needed.

## Profiles and appearance

Open **Settings → MeowClient → Profiles**. Select **Edit player** to edit your nickname, clan or country, or **Edit tee** to change your appearance. Return to MeowClient and click **Save current** in an empty slot or **Replace** to overwrite a saved profile. Use **Apply** to switch profiles. Slots store your main player's name, clan, country, eyes, 0.6 skin and custom colors. The dummy and 0.7 skin parts stay independent.

The input display requires the in-game HUD. Turn off **Custom background** to use DDNet's map themes.

Open the console with **F1** and type `meow_settings` to open the panel. Use `meow_load 1` through `meow_load 4` to apply a saved profile.

## Building and testing

See the [DDNet build guide](BUILDING.md) for prerequisites. With Ninja, a C++ compiler, Rust, Python and the Vulkan tools available, run these commands from the repository root.

```sh
git submodule update --init --depth 1 ddnet-libs
cmake -S . -B build/prod -G Ninja -DCMAKE_BUILD_TYPE=Release -DCLIENT_EXECUTABLE=MeowClient -DINFORM_UPDATE=OFF -DDOWNLOAD_GTEST=ON -DDISCORD=ON
cmake --build build/prod --target game-client game-server testrunner
python scripts/integration_test.py build/prod meow_profiles
python scripts/integration_test.py build/prod client_can_connect
```

Keep the bundled Discord Game SDK library next to the executable when building with Discord enabled. For an OpenGL build without Vulkan tools, add `-DVULKAN=OFF` to the CMake configuration command. Run `testrunner` from the build directory for the unit tests.

The illustration and logo were created for MeowClient with ImageGen. See `license.txt` for the original project's credits and licenses.
