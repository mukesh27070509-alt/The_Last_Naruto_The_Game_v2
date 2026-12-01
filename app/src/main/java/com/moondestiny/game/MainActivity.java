package com.moondestiny.game;

import android.app.Activity;
import android.os.Bundle;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.opengl.GLSurfaceView;
import android.view.MotionEvent;

public class MainActivity extends Activity {
    private GameView gameView;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN,
                WindowManager.LayoutParams.FLAG_FULLSCREEN);
        getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY |
                View.SYSTEM_UI_FLAG_FULLSCREEN |
                View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
                View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN |
                View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION |
                View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
        gameView = new GameView(this);
        setContentView(gameView);
    }

    @Override protected void onPause() { super.onPause(); if (gameView != null) gameView.onPause(); }
    @Override protected void onResume() { super.onResume(); if (gameView != null) gameView.onResume(); }

    private static class GameView extends GLSurfaceView {
        private final GameRenderer renderer;
        GameView(Activity activity) {
            super(activity);
            setEGLContextClientVersion(3);
            renderer = new GameRenderer();
            setRenderer(renderer);
            setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            float nx = e.getX() / Math.max(1f, getWidth());
            float ny = e.getY() / Math.max(1f, getHeight());
            queueEvent(() -> NativeBridge.touch(nx, ny, e.getActionMasked()));
            return true;
        }
    }
}
