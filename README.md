# Moon Destiny — Android custom-engine prototype (v0.6)

An original, unofficial anime-inspired open-world ninja action RPG prototype built without a commercial game engine. It uses C++17, OpenGL ES 3.0, JNI, Android Java, CMake and Gradle.

## v0.6 — Open-world foundation
- Expanded traversable area with a broad village plaza and central roads.
- Procedurally assembled village buildings, gate, street lamps and tree-lined outskirts.
- Distant Hokage-mountain-inspired landmark relief.
- Eastern training field with practice posts and a pond.
- Additional roaming placeholder NPCs and a simple hostile encounter.
- Larger movement bounds to explore the blockout world.
- Android 13 target (API 33), OpenGL ES 3.0, C++17, ARM64 and ARMv7.
- GitHub Actions workflow using Android SDK setup v4.

## Build APK with GitHub Actions
1. Create a GitHub repository and upload the contents of this folder (including the hidden `.github` folder).
2. Open the repository's **Actions** tab.
3. Select **Build Moon Destiny Android APK** and run it, or push a commit to `main`/`master`.
4. When the run succeeds, open its summary and download `Moon-Destiny-Android-0.6-debug-APK`.
5. Extract the artifact and install `app-debug.apk` on an Android device.

## Controls
- Drag in the lower-left screen region to move.
- Swipe the right/upper region to rotate the camera.
- Tap the lower-right region to attack when close to an enemy.

## Current limitations
This is an early open-world blockout, not a finished or production-ready game. Buildings, trees, characters and landmarks are simple primitive meshes. There are no final Naruto character models, detailed terrain textures, animation rigs, quest scripting, collision system, minimap, save/load, voice acting, music, or finished combat progression yet. Region boundaries are currently broad movement limits rather than streaming world cells. Performance and gameplay have not been tested on a physical Android device.

Use only character models, textures, music, voices and story assets that you own or are licensed to use. Naruto and related franchise elements are the property of their respective rights holders; this project is not affiliated with or endorsed by them.

## Technical notes
- Native renderer: `app/src/main/cpp/native_engine.cpp`
- Android activity and touch input: `app/src/main/java/com/moondestiny/game/`
- Native build: `app/src/main/cpp/CMakeLists.txt`
- Cloud APK workflow: `.github/workflows/android-apk.yml`
- Package ID: `com.moondestiny.game`
