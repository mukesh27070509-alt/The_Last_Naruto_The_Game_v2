# Moon Destiny — Android custom-engine prototype (v1.1)

Moon Destiny is an original, unofficial anime-inspired open-world ninja action RPG prototype built without Unity, Unreal Engine, or Godot. It uses C++17, OpenGL ES 3.0, JNI, Android Java, CMake and Gradle.

## v1.1 — Traversal, controls and terrain refinement

### Controls
- Fixed on-screen movement joystick at the lower-left.
- Push the joystick upward to move forward.
- Push farther to sprint while stamina remains.
- Tap DODGE for a short invulnerable dodge.
- Tap ATTACK for melee when an enemy is nearby.
- Tap CHAKRA for Chakra Burst.
- Swipe the right side to look. Camera touch axes are inverted: swipe right rotates left, swipe up rotates down.
- The joystick and action buttons are now visible instead of relying on hidden touch zones.

### Terrain / traversal
- Terrain mesh increased from 48x48 to 72x72 sampling for smoother hills.
- Multi-frequency rolling terrain is retained.
- Village, road and training-field areas remain flattened.
- Player and NPCs now follow the generated ground height.
- Player movement is blocked when a single movement step attempts to climb an excessively steep procedural slope.
- Camera target follows terrain elevation instead of assuming a flat world.
- Enemy pursuit remains active.

### Save system
Persistent save/load now includes player position, HP, chakra, stamina, mission progress, defeated enemies and collected scrolls.

### Build
- Android target SDK 33 / Android 13
- Compile SDK 35
- C++17 / OpenGL ES 3.0
- ARM64 and ARMv7
- GitHub Actions APK build

Run **Build Moon Destiny Android APK** in GitHub Actions and download `Moon-Destiny-Android-1.0-debug-APK`.

## Important limitation
This remains a technical prototype. The renderer still uses procedural primitive geometry rather than production character meshes, skeletal animation, PBR texture sets, advanced collision, world streaming, voice acting, or a complete story campaign. Those require substantially more assets and engineering.

The project uses an original anime-inspired presentation. Naruto and related franchise characters/world elements are copyrighted by their respective rights holders. Do not distribute copyrighted character models, textures, music, voices, or movie assets unless you have the required rights.


## v1.1 fixes
- Walking does not consume stamina.
- Sprinting consumes stamina.
- Dodging consumes stamina.
- Both joystick axes are inverted.
- Removed the large floating terrain slabs that caused the flat/overlayed terrain visible in screenshots.
- Terrain now uses smooth sampled normals and multi-scale height variation for cleaner hills and lighting.
