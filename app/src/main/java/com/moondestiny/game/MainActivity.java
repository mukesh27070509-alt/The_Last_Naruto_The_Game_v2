package com.moondestiny.game;

import android.app.Activity;
import android.os.Bundle;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.opengl.GLSurfaceView;
import android.view.MotionEvent;
import android.widget.FrameLayout;
import android.widget.TextView;
import android.graphics.Color;
import android.graphics.Typeface;
import android.view.Gravity;

public class MainActivity extends Activity {
    private GameView gameView;
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN, WindowManager.LayoutParams.FLAG_FULLSCREEN);
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY |
            View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
            View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION |
            View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
        FrameLayout root = new FrameLayout(this);
        gameView = new GameView(this);
        root.addView(gameView);
        TextView title = new TextView(this);
        title.setText("MOON DESTINY  |  OPEN WORLD 0.6");
        title.setTextColor(Color.WHITE); title.setTextSize(12); title.setTypeface(Typeface.DEFAULT_BOLD);
        title.setPadding(22,18,22,18);
        FrameLayout.LayoutParams hp = new FrameLayout.LayoutParams(-2,-2,Gravity.TOP|Gravity.LEFT);
        root.addView(title,hp);
        TextView controls = new TextView(this);
        controls.setText("EXPLORE THE VILLAGE + TRAINING GROUNDS     LEFT: MOVE   RIGHT: LOOK   TAP: ATTACK");
        controls.setTextColor(Color.WHITE); controls.setTextSize(10);
        controls.setPadding(18,12,18,12);
        FrameLayout.LayoutParams cp = new FrameLayout.LayoutParams(-2,-2,Gravity.BOTTOM|Gravity.CENTER_HORIZONTAL);
        root.addView(controls,cp);
        setContentView(root);
    }
    @Override protected void onPause(){super.onPause();if(gameView!=null)gameView.onPause();}
    @Override protected void onResume(){super.onResume();if(gameView!=null)gameView.onResume();}
    private static class GameView extends GLSurfaceView {
        GameView(Activity a){super(a);setEGLContextClientVersion(3);setRenderer(new GameRenderer());setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);}
        @Override public boolean onTouchEvent(MotionEvent e){
            float x=e.getX()/Math.max(1f,getWidth()), y=e.getY()/Math.max(1f,getHeight());
            final int action=e.getActionMasked();
            queueEvent(()->NativeBridge.touch(x,y,action));return true;
        }
    }
}
