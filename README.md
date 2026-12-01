# Moon Destiny Android v0.7 — Hidden Leaf Village

A standalone Android project using a custom C++17 / OpenGL ES 3.0 renderer (no Unity, Unreal, or Godot).

## v0.7 features
- Landscape Android game shell using Java + GLSurfaceView + JNI
- Procedurally drawn village blockout: avenue, plaza, rows of buildings, Hokage tower landmark
- Training area, pond, practice posts, and tree-lined perimeter
- Basic touch movement input and attack feedback
- GitHub Actions workflow to build a debug APK
- Android target SDK 33; compile SDK 35

## Build in GitHub
1. Upload the complete folder contents to a GitHub repository (include `.github/workflows/android.yml`).
2. Push to `main` or `master`, or choose Actions → Build Moon Destiny Android APK → Run workflow.
3. Download the artifact `Moon-Destiny-Android-0.7-debug-APK`.

## Controls
- Touch/drag on the left half of the screen to move the placeholder player.
- Touch/drag on the lower-right area for attack feedback.

## Important status
This is a playable-engine foundation / greybox milestone, not a finished Naruto game. Models, animation, audio, proper collision, quests, save data, and licensed character assets are not included yet. The APK must be built and tested through GitHub Actions and on a device. Use licensed or original assets for distribution.
