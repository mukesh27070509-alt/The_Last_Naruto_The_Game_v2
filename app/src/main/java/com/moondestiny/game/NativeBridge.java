package com.moondestiny.game;
public class NativeBridge {
    static { System.loadLibrary("moondestiny"); }
    public static native void init();
    public static native void resize(int w,int h);
    public static native void render();
    public static native void input(float x,float y,int attack);
}
