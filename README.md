# Moon Destiny – Android custom-engine prototype (v0.5.1)

Unofficial fan-project prototype inspired by the moon setting and broad adventure premise of *The Last: Naruto the Movie*. Not affiliated with or endorsed by the rights holders.

## v0.5.1 additions
- Third-person follow camera with swipe look control.
- Basic touch movement and attack input.
- Placeholder hero and enemy with simple approach behavior.
- Enemy health/reset loop and chakra resource simulation.
- Moonlit arena blockout, distant ruins, fog and directional diffuse/specular lighting.
- Android 13 target (API 33), OpenGL ES 3.0, C++17/JNI.
- ARM64 and ARMv7 build targets; GitHub Actions APK workflow.

## Build an APK (recommended)
1. Create a GitHub repository and upload the extracted project contents.
2. Open **Actions**.
3. Run **Build Moon Destiny Android APK**.
4. Download the `Moon-Destiny-Android-0.4-debug-APK` artifact from the successful run (the workflow artifact label is retained; app version is 0.5).
5. Extract and install `app-debug.apk`.

## Local build
Install Android Studio with JDK 17, Android SDK Platform 35, NDK and CMake 3.22.1. Open the project folder and choose **Build > Build Bundle(s) / APK(s) > Build APK(s)**.

Command line: `gradle assembleDebug` (Gradle 8.9).

## Prototype controls
- Drag in the lower-left region to move.
- Swipe the right/upper region to rotate the camera.
- Tap the lower-right region to attack when close to the enemy.

## Important scope and assets
The visible characters are deliberately generic blockout placeholders, not accurate Naruto/Hinata models. For accurate likeness and a full movie-based adaptation, use character models, textures, voices, music, and story assets that you own or are licensed to use. The current build has no official movie footage, dialogue, or ripped assets.

This is a gameplay foundation, not a finished game. It still needs proper 3D character meshes/rigs, animation state machine, collision/physics, touch UI refinement, audio, mission scripting, save/load, post-processing, optimized environment assets, QA and device profiling. The simple lighting is a starting point, not physically based photorealistic rendering.


## v0.5.1 build workflow fix
The GitHub Actions workflow now uses `android-actions/setup-android@v4`,
suppresses the long licence text, and installs the required Android platform,
build-tools, NDK, and CMake packages explicitly before running Gradle.
The APK artifact is named `Moon-Destiny-Android-0.5.1-debug-APK`.
