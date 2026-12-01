package com.moondestiny.game;

final class NativeBridge {
    static { System.loadLibrary("moondestiny"); }
    static native void init();
    static native void resize(int width, int height);
    static native void render();
    static native void touch(float x, float y, int action);
}
