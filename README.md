# Shinobi Arena v0.3 — Custom C++ OpenGL ES Android Prototype

A phone-friendly Android 3D fighting prototype built without Unity, Unreal, Godot, or another game engine. The app uses Java for the Android shell and touch controls, JNI, C++17, OpenGL ES 3.0, Android NDK, CMake, Gradle, and GitHub Actions for cloud APK builds.

## What's new in v0.3

- Four selectable original shinobi archetypes: **Storm Runner**, **Crimson Guard**, **Azure Sage**, and **Eclipse Vessel**.
- Each archetype has a distinct low-poly silhouette detail set, color palette, movement speed, melee damage, chakra cost, and special-attack range/power.
- Roster button cycles through all four characters and displays the selected character and role.
- Chakra regenerates gradually during combat.
- Reset button restores player/enemy positions, health, chakra, and combat state for another training round.
- Keeps the v0.2 custom OpenGL ES renderer, toon lighting, arena, touch movement, jump, dash, combo attack, and basic enemy pursuit/attack AI.
- GitHub Actions workflow now publishes an artifact named `Shinobi-Arena-v3-debug-APK`.

## Controls

- Direction buttons: move.
- ATTACK: three-step melee combo.
- SKILL: character-specific chakra technique.
- DASH: short burst movement.
- JUMP: jump.
- ROSTER: switch between the four original archetypes.
- RESET: restart the training encounter.

## Important scope note

This is still an **early playable prototype**, not a complete game or an official *Boruto: Two Blue Vortex* adaptation. Fighters are procedural low-poly shapes assembled from cubes, not rigged character models. It does not yet include manga characters, licensed art/audio, a story campaign, skeletal animation, robust physics/collision, boss encounters, save/load, or a production HUD with health/chakra bars. The four archetypes are original placeholders intended to establish the character-selection and combat-stat systems. Add only assets you own or are licensed to use.

## Build the APK using only an Android phone

The phone is used to upload the source; GitHub's cloud runner compiles the APK. You do not need a PC or laptop.

1. Create a GitHub account and a new repository. A public repository makes the source visible to everyone; choose private if preferred.
2. Download and extract `Two_Blue_Vortex_Custom_Engine_v3.zip` on your phone.
3. Install Termux from F-Droid: https://f-droid.org/packages/com.termux/
4. Open Termux and run these commands (adjust the ZIP/folder name only if your file manager renamed it):

   ```sh
   termux-setup-storage
   pkg update
   pkg install git unzip
   cd ~/storage/downloads
   unzip Two_Blue_Vortex_Custom_Engine_v3.zip
   cd Two_Blue_Vortex_Custom_Engine_v3
   git init
   git add .
   git commit -m "Shinobi Arena custom engine v0.3"
   git branch -M main
   git remote add origin https://github.com/YOUR_USERNAME/YOUR_REPOSITORY.git
   git push -u origin main
   ```

5. When Git asks for credentials, use your GitHub username and a fine-grained Personal Access Token with access to this repository and Contents read/write permission. Treat the token like a password; never paste it into chat or commit it to the project.
6. Open your repository in the phone browser, select **Actions**, and open **Build custom Android 3D APK**. A push to `main` starts a build automatically; you can also select **Run workflow**.
7. When the run succeeds, download the artifact **Shinobi-Arena-v3-debug-APK**.
8. Extract the artifact ZIP and install `app-debug.apk`. Android may ask you to allow installation from your browser or file manager.

## Cloud build configuration

- Java 17
- Gradle 8.9
- Android SDK platform/build tools 35
- Android NDK 27.2.12479018
- CMake 3.22.1
- ABIs: `arm64-v8a` and `armeabi-v7a`

## Build validation

The source and workflow are packaged, but this version has **not been compiled or tested on a physical Android device here**. If GitHub Actions fails, open the failed run and share the first relevant error lines (remove tokens/passwords). I can then patch the source.

## Next milestone ideas (v0.4)

Combat hit detection and facing, enemy telegraphs and stagger states, attack animations, projectile/particle effects, improved camera tracking, on-screen health/chakra meters, and more reliable frame timing.
