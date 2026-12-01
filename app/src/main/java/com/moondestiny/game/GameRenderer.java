package com.moondestiny.game;
import android.opengl.GLES30;
import android.opengl.GLSurfaceView;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;
public class GameRenderer implements GLSurfaceView.Renderer {
    public void onSurfaceCreated(GL10 gl, EGLConfig c) { NativeBridge.init(); }
    public void onSurfaceChanged(GL10 gl, int w, int h) { NativeBridge.resize(w,h); }
    public void onDrawFrame(GL10 gl) { NativeBridge.render(); }
}
