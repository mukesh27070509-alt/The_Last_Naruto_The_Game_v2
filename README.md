# Moon Destiny — Android custom-engine prototype (v0.9)

Moon Destiny is an original, unofficial anime-inspired open-world ninja action RPG prototype built without Unity, Unreal Engine, or Godot. It uses C++17, OpenGL ES 3.0, JNI, Android Java, CMake and Gradle.

## v0.9 — Wilderness & traversal upgrade

This release continues the v0.7 gameplay foundation and expands the playable world toward a connected open-world structure.

### New in v0.9
- Eastern wilderness / Forest of Death-style exploration zone.
- Bridge and river crossing landmark.
- 5 collectible chakra scrolls.
- New fourth mission stage: collect all 5 scrolls.
- Sprint system using stamina.
- Dodge movement with short invulnerability window.
- Stamina HUD.
- Scroll counter HUD.
- Additional NPC landmarks.
- More trees and environmental geometry outside the village.
- Mission progression now flows: village gate → defeat 3 enemies → eastern forest → collect 5 scrolls.
- Persistent save/load remains enabled for player position, HP, chakra, mission progress and defeated enemies.
- Version code 9 / version name 0.9.
- Android 13 target (API 33), OpenGL ES 3.0, C++17, ARM64 and ARMv7.
- GitHub Actions workflow retained for cloud APK compilation.

## Controls

- Drag in the lower-left region to move.
- Hold/drag farther on the movement control to sprint while stamina remains.
- Tap the top-left region to dodge.
- Swipe the right/upper region to rotate the camera.
- Tap the lower-right region for melee attack when an enemy is nearby.
- Tap the upper-right region for Chakra Burst when enough chakra is available.

## Build APK with GitHub Actions

1. Create or open your GitHub repository.
2. Upload the contents of this folder, including `.github`.
3. Open **Actions**.
4. Select **Build Moon Destiny Android APK**.
5. Run the workflow.
6. Download the artifact named `Moon-Destiny-Android-0.9-debug-APK`.
7. Install `app-debug.apk` on a compatible Android device.

## Important limitation

This remains a technical prototype, not a finished AAA/open-world game. The renderer still uses procedural primitive geometry rather than production 3D character meshes, skeletal animation, PBR texture sets, world streaming, advanced collision, voice acting, or a complete story campaign. Those require substantially more assets and engineering.

The project uses an original anime-inspired presentation. Naruto and related franchise characters/world elements are copyrighted by their respective rights holders. Do not distribute copyrighted character models, textures, music, voices, or movie assets unless you have the required rights.

## Technical files

- Native renderer: `app/src/main/cpp/native_engine.cpp`
- Android activity/touch UI: `app/src/main/java/com/moondestiny/game/MainActivity.java`
- Native build: `app/src/main/cpp/CMakeLists.txt`
- GitHub APK workflow: `.github/workflows/android-apk.yml`
- Package ID: `com.moondestiny.game`


## v0.9 controls and terrain refinement
- Dedicated left virtual joystick zone replaces the old free-form movement touch area.
- Touch camera controls are inverted horizontally and vertically.
- Dodge direction is inverted to match the new touch-control orientation.
- Added procedural terrain mesh with rolling hills, valleys, flatter village roads and a flatter eastern training field.
- Fixed native state export so stamina and scroll count reach the Java HUD correctly.
