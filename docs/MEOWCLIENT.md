# MeowClient

MeowClient is a modified version of DDNet 20.4. Extract the entire archive and open `MeowClient.exe` on 64-bit Windows. Keep the `data` folder, DLLs and `DDNet-Server.exe` next to the client.

The client starts in English. Choose a nickname, then select **Continue** or **Tutorial**. You can change the language on the welcome screen or under **Settings → Language**.

If you already play DDNet, MeowClient imports your existing settings on first launch, except for the language preference. It saves changes to `settings_meow.cfg` and leaves `settings_ddnet.cfg` untouched. Maps, skins, demos and startup scripts still use your DDNet data directory. If you skip the main menu, press **Esc** in the server browser to return home.

## Home shortcuts

| Key | Action |
| --- | --- |
| Enter or P | Open the server browser |
| F | Browse favorites |
| M or click your nickname | Manage profiles and effects |
| A or click Arcade | Play Starfall |
| B or click Trails | Choose trail colors and open Effects Studio |
| C or click Assists | Configure aimbot, hook aim and auto jump |
| V or click ESP | Configure the player overlay, radar and reach guides |
| S | Open settings |
| D | Browse demos |
| E | Open the map editor |
| R | Start or stop the local server |
| J | Join the running local server |
| T | Start the tutorial |
| N | Read the news |
| Esc or Q | Open the quit confirmation |

## Starfall

Press **A** at home and start a round with **Space** or **Enter**. Move your tee with the mouse or the left and right arrow keys. You have 40 seconds and three hearts. Press **P** to pause or resume and **Esc** to return home. The game also pauses when the window loses focus or you open the console.

- Gold stars are worth 10 points each. Every four consecutive catches raise the multiplier by one, up to 5×. Missing a star breaks the chain.
- Red mines take a heart and break your chain. Catch a mint shield to turn mines into 25 points each for five seconds.
- Your personal best is saved locally. Earn bronze at 150 points, silver at 400 and gold at 800.

Starfall runs offline. You can also launch it from the console with `meow_arcade` when disconnected.

## Effects Studio

Press **B** on the home screen, choose **Settings → MeowClient → Effects Studio**, or enter `meow_settings 1` in the console. Click the preview to jump. Pick a quick look with **Sakura**, **Nebula**, **Frost** or **Sunset**, or try **Surprise me** to shuffle colors and effects. Each option can be changed independently.

| Control | Choices |
| --- | --- |
| Flying buddy | Kitten, ghost or bunny |
| Jump effects | Stars, hearts or confetti |
| Tee trail | Ribbon, stars or bubbles, lasting 80 to 600 ms |
| Trail colors | Accent, animated Rainbow, Trans flag, Pride flag, Bisexual, Pansexual, Lesbian, Nonbinary, Asexual, Genderfluid, Aurora or Sunset |
| Home animation | Petals, snow, fireflies or meteors |

For a five-stripe trans flag trail, choose **Ribbon** and click the third swatch in the top row of **Trail colors**. Hover over any swatch to see its name. **Rainbow** cycles through hues, while **Pride flag** keeps six stripes visible together. **Stars** and **Bubbles** use the same palettes, one color per particle. Clicking a swatch turns the trail on and leaves your menu accent alone.

You can turn each effect off. **Reset effects** restores the original pink ribbon and clears the buddy and jump effects. Quick looks and resets preserve your animation and background switches. Effects apply to your local player and are only visible on your screen. They are shared across your four profiles.

One more thing to try at home — pet the cat.

## In-game wheel

Hold **M**, point at a section, then release to toggle its setting. Move back to the center or press **Esc** to cancel. The nine sections control the entities overlay, dynamic camera, tee trail, buddy, input display, name plates, jump effects, FPS counter and ESP. Turning a companion or jump effect back on restores its last wheel selection for this session.

MeowClient keeps any existing binding on **M**. Search for **MeowClient wheel** under **Settings → Controls** to choose a different key. The console command is `+meow_wheel`.

## ESP & Reach

Press **V** at home or use **Settings → MeowClient → Assists → ESP & Reach**. In the console, enter `meow_settings 3`. Enable **ESP** or select **Full ESP** for all guides. **Reach only** shows just the hook and hammer. Use the **M** wheel to toggle the overlay without changing its layout.

The overlay needs the HUD. It uses only live tee positions received from the server. It turns off when you disconnect and remembers your display preferences. Only use it where server rules permit it.

- **Hook reach** shows the maximum length in tiles. When the path meets a surface or hook teleport, the gold label shows the distance to that point followed by the maximum. Green frames indicate tees within range along a clear direct path. Gold means the path is blocked, pink means outside range and gray means player hooking is unavailable for that tee.
- **Hammer** shows the strike area in front of you. It turns green when a compatible tee's center is inside. The guide works even while another weapon is selected.
- **Weapon trajectory** uses the current tuning. Gun and grenade dots show the initial flight, up to five seconds. Laser and DDNet shotgun lines end at the first surface. These estimates omit player collisions, bounces and paths beyond teleports.
- **Aim cone** displays the angle and range from Assists. It does not activate automatic aiming.
- **Radar** centers on you. Dots beyond its radius stay on the rim, and frozen tees have a blue outline. **Nearest players** limits the number of tracked tees. **Distances** adds the name when standard name plates are off. One tile is 32 world units.

## Assists

Only enable automation on servers that permit it. To try the features locally, select **Run server** at home, then **Join**. Use **C** at home, **Settings → MeowClient → Assists** in a game or `meow_settings 2` in the console.

- **Aimbot** points your weapon at a visible tee while you hold fire. You control when to shoot. It aims at the current position, so moving targets and curved projectiles can still miss.
- **Hook aim** uses the hook range and checks for blocked paths. It takes priority if you hold both fire and hook.
- **Auto jump** repeats jumps on landing while you hold jump. Release and tap again to use an air jump.

Move the cursor over the preview to try the angle and range controls. The target closest to your aim direction takes priority. The marker shows the selected tee while your cursor stays under your control.

All three assists start off and switch off on disconnect. The angle, range and marker preferences are saved. Select **Turn off all assists** or enter `meow_assists_off` in the console to disable them together.

## Profiles and appearance

Open **Settings → MeowClient**. Select **Player** to edit your nickname, clan or country, or **Tee** to change your appearance. Return to MeowClient and click **Save** in one of the four slots. Use **Apply** to switch profiles. Slots store your main player's name, clan, country, eyes, 0.6 skin and custom colors. The dummy and 0.7 skin parts stay independent.

The input display requires the in-game HUD. Turn off **MeowClient background** to use DDNet's map themes.

Open the console with **F1** and type `meow_settings` to open the panel. Use `meow_load 1` through `meow_load 4` to apply a saved profile.

## Building and testing

See the [DDNet build guide](BUILDING.md) for prerequisites. With Ninja, a C++ compiler, Rust, Python and the Vulkan tools available, run these commands from the repository root.

```sh
git submodule update --init --depth 1 ddnet-libs
cmake -S . -B build/prod -G Ninja -DCMAKE_BUILD_TYPE=Release -DCLIENT_EXECUTABLE=MeowClient -DINFORM_UPDATE=OFF -DDOWNLOAD_GTEST=ON
cmake --build build/prod --target game-client game-server testrunner
python scripts/integration_test.py build/prod meow_profiles
python scripts/integration_test.py build/prod client_can_connect
```

For an OpenGL build without Vulkan tools, add `-DVULKAN=OFF` to the CMake configuration command. Run `testrunner` from the build directory for the unit tests.

The illustration and logo were created for MeowClient with ImageGen. See `license.txt` for the original project's credits and licenses.
