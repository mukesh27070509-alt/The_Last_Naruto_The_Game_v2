package com.moondestiny.game;

import android.app.Activity;
import android.os.Bundle;
import android.view.MotionEvent;
import android.view.View;
import android.opengl.GLSurfaceView;

public class MainActivity extends Activity {
    private GameView gameView;
    @Override public void onCreate(Bundle b) {
        super.onCreate(b);
        gameView = new GameView(this);
        setContentView(gameView);
    }
    @Override protected void onPause() { super.onPause(); gameView.onPause(); }
    @Override protected void onResume() { super.onResume(); gameView.onResume(); }

    class GameView extends GLSurfaceView {
        GameView(Activity a) {
            super(a);
            setEGLContextClientVersion(3);
            setRenderer(new GameRenderer());
            setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            float x=e.getX()/getWidth(), y=e.getY()/getHeight();
            int action=e.getActionMasked();
            if(action==MotionEvent.ACTION_DOWN || action==MotionEvent.ACTION_MOVE) {
                float moveX=0, moveY=0;
                if(x<0.48f) { moveX=(x-0.24f)*4.2f; moveY=(y-0.78f)*-3.2f; }
                int attack=(x>0.78f && y>0.55f)?1:0;
                queueEvent(() -> NativeBridge.input(moveX, moveY, attack));
            } else if(action==MotionEvent.ACTION_UP || action==MotionEvent.ACTION_CANCEL) {
                queueEvent(() -> NativeBridge.input(0,0,0));
            }
            return true;
        }
    }
}
