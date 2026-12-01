# Moon Destiny — Android custom-engine prototype (v0.7)

An original, unofficial anime-inspired open-world ninja action RPG prototype built without a commercial game engine. It uses C++17, OpenGL ES 3.0, JNI, Android Java, CMake and Gradle.

## v0.7 — Gameplay foundation upgrade
- Expanded v0.6 open-world village blockout retained.
- Multiple hostile enemy encounters with different sizes/types.
- Melee attack now targets the nearest enemy in range.
- Chakra Burst ability in the upper-right touch region; damages nearby enemies.
- Three-step mission flow: reach the gate, defeat three hostile ninjas, then reach the eastern training field.
- Mission markers in the world and live Android HUD for HP, chakra and objectives.
- Day/night lighting cycle.
- Basic enemy pursuit and contact damage.
- Persistent save/load using Android SharedPreferences for player position, HP, chakra and mission progress.
- Updated versionCode/versionName to 8 / 0.7.
- Android 13 target (API 33), OpenGL ES 3.0, C++17, ARM64 and ARMv7.
- GitHub Actions workflow retained for cloud APK compilation.

## Build APK with GitHub Actions
1. Create a GitHub repository and upload the contents of this folder, including the hidden `.github` folder.
2. Open the **Actions** tab.
3. Select **Build Moon Destiny Android APK** and run it, or push a commit to `main`/`master`.
4. Download the artifact named `Moon-Destiny-Android-0.7-debug-APK`.
5. Install `app-debug.apk` on an Android device.

## Controls
- Drag in the lower-left screen region to move.
- Swipe the right/upper region to rotate the camera.
- Tap the lower-right region to perform a melee attack when an enemy is nearby.
- Tap the upper-right region to trigger Chakra Burst when enough chakra is available.

## What is still not a finished full game
This release is still a playable technical prototype. It does not contain production-quality 3D character meshes, skeletal animation, detailed textures, voiced dialogue, a complete Naruto story campaign, streaming world cells, advanced collision, inventory/equipment, or console-quality graphics. Those require a much larger asset and engineering pipeline.

Use only character models, textures, music, voices and story assets that you own or are licensed to use. Naruto and related franchise elements are the property of their respective rights holders; this project is not affiliated with or endorsed by them.

## Technical notes
- Native renderer: `app/src/main/cpp/native_engine.cpp`
- Android activity and touch input: `app/src/main/java/com/moondestiny/game/`
- Native build: `app/src/main/cpp/CMakeLists.txt`
- Cloud APK workflow: `.github/workflows/android-apk.yml`
- Package ID: `com.moondestiny.game`
