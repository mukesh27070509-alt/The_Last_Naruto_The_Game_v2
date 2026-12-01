# Moon Destiny – Android custom-engine starter (v0.4)

A C++17 / OpenGL ES 3.0 Android game starter inspired by the broad premise and moon setting of *The Last: Naruto the Movie*. This is an unofficial fan-project scaffold, not an official Naruto product.

## What's in v0.4
- Native C++ renderer through JNI and OpenGL ES 3.0.
- Android Java activity with landscape immersive mode.
- Procedural placeholder scene, moonlit lighting, fog and simple touch movement.
- ARM64 (`arm64-v8a`) and ARMv7 (`armeabi-v7a`) APK build targets.
- GitHub Actions workflow for cloud APK builds.
- Android 13-compatible target SDK 33; compile SDK 35.

## Easiest build: GitHub Actions
1. Create a new GitHub repository.
2. Extract this ZIP and upload/commit all files to the repository root.
3. Open **Actions** in the repository.
4. Select **Build Moon Destiny Android APK**.
5. Press **Run workflow** (or push to `main`/`master`).
6. Open the completed workflow run, scroll to **Artifacts**, and download `Moon-Destiny-Android-0.4-debug-APK`.
7. Extract the artifact ZIP; install `app-debug.apk` on an Android 13 device.

## Local build with Android Studio
1. Install Android Studio, Android SDK Platform 35, NDK, and CMake 3.22.1.
2. Open the extracted project folder in Android Studio.
3. Let Gradle sync finish.
4. Select **Build > Build Bundle(s) / APK(s) > Build APK(s)**.
5. APK output: `app/build/outputs/apk/debug/app-debug.apk`.

Command-line alternative (requires Gradle 8.9 and Android SDK):
```bash
gradle assembleDebug
```

## Controls in this prototype
- Touch and drag on the left half: move the placeholder hero.
- Touch and drag on the right half: adjust the prototype camera/player offset.

## Important asset note
The included hero is a procedural blockout placeholder, not Naruto or any other copyrighted character. To achieve accurate character likeness, import character meshes, textures, rigs, and animations that you own or are licensed to use. A production character pipeline should use glTF 2.0 assets, skeletal animation, PBR textures, normal maps, and LODs.

## Current limitations
This is a compiling-oriented starter prototype, not a finished game. It does not yet contain movie dialogue, full story missions, AI enemies, save data, audio, advanced post-processing, skeletal animation, or production-quality character/environment assets. Test the APK on physical devices and profile GPU/thermal performance before expanding the graphics settings.
