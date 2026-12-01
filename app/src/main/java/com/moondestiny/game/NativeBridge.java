package com.moondestiny.game;

final class NativeBridge {
    static { System.loadLibrary("moondestiny"); }
    static native void init();
    static native void resize(int width, int height);
    static native void render();
    static native void touch(float x, float y, int action);
    static native float[] getState();
    static native void loadState(float x, float z, float chakra, float health, int mission, int progress, int kills, float stamina, int scrolls);
}
