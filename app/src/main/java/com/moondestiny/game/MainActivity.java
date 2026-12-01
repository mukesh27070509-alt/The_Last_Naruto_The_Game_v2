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
import android.content.SharedPreferences;
import android.os.Handler;

public class MainActivity extends Activity {
    private GameView gameView;
    private TextView hud;
    private final Handler handler = new Handler();
    private final Runnable hudUpdater = new Runnable(){
        @Override public void run(){
            if (hud != null) {
                float[] s = NativeBridge.getState();
                int mission = (int)s[4];
                String objective = mission==0 ? "Reach the village gate" : mission==1 ? "Defeat 3 hostile ninjas ("+(int)s[5]+"/3)" : mission==2 ? "Reach the eastern forest" : "Collect 5 chakra scrolls ("+(int)s[9]+"/5)";
                if (s[7] > 0.5f) objective = "Mission complete — keep exploring";
                hud.setText("MOON DESTINY 0.8\nHP " + Math.round(s[3]*100) + "%   CHAKRA " + Math.round(s[2]*100) + "%   STA " + Math.round(s[8]*100) + "%\nSCROLLS " + (int)s[9] + "/5\n" + objective);
            }
            handler.postDelayed(this, 250);
        }
    };
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN, WindowManager.LayoutParams.FLAG_FULLSCREEN);
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY|View.SYSTEM_UI_FLAG_FULLSCREEN|View.SYSTEM_UI_FLAG_HIDE_NAVIGATION|View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN|View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION|View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
        FrameLayout root = new FrameLayout(this);
        gameView = new GameView(this);
        root.addView(gameView);
        hud = new TextView(this);
        hud.setTextColor(Color.WHITE); hud.setTextSize(12); hud.setTypeface(Typeface.DEFAULT_BOLD); hud.setShadowLayer(5,2,2,Color.BLACK);
        hud.setPadding(22,18,22,18);
        FrameLayout.LayoutParams hp = new FrameLayout.LayoutParams(-2,-2,Gravity.TOP|Gravity.LEFT); root.addView(hud,hp);
        TextView controls = new TextView(this);
        controls.setText("◯ MOVE JOYSTICK     ◯ DODGE     ◯ CHAKRA     ◯ ATTACK\n\nTouch right side to LOOK — inverted camera controls");
        controls.setTextColor(Color.WHITE); controls.setTextSize(10); controls.setShadowLayer(4,1,1,Color.BLACK); controls.setPadding(18,10,18,10);
        FrameLayout.LayoutParams cp = new FrameLayout.LayoutParams(-2,-2,Gravity.BOTTOM|Gravity.CENTER_HORIZONTAL); cp.bottomMargin=18; root.addView(controls,cp);
        setContentView(root);
        loadSave();
        handler.post(hudUpdater);
    }
    private void loadSave(){
        SharedPreferences p=getSharedPreferences("moon_destiny_save",MODE_PRIVATE);
        NativeBridge.loadState(p.getFloat("x",0),p.getFloat("z",0),p.getFloat("chakra",1),p.getFloat("hp",1),p.getInt("mission",0),p.getInt("progress",0),p.getInt("kills",0));
    }
    private void save(){
        float[] s=NativeBridge.getState();
        getSharedPreferences("moon_destiny_save",MODE_PRIVATE).edit().putFloat("x",s[0]).putFloat("z",s[1]).putFloat("chakra",s[2]).putFloat("hp",s[3]).putInt("mission",(int)s[4]).putInt("progress",(int)s[5]).putInt("kills",(int)s[6]).apply();
    }
    @Override protected void onPause(){save();handler.removeCallbacks(hudUpdater);super.onPause();if(gameView!=null)gameView.onPause();}
    @Override protected void onResume(){super.onResume();if(gameView!=null)gameView.onResume();handler.post(hudUpdater);}
    private static class GameView extends GLSurfaceView {
        GameView(Activity a){super(a);setEGLContextClientVersion(3);setRenderer(new GameRenderer());setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);}
        @Override public boolean onTouchEvent(MotionEvent e){float x=e.getX()/Math.max(1f,getWidth()),y=e.getY()/Math.max(1f,getHeight());final int action=e.getActionMasked();queueEvent(()->NativeBridge.touch(x,y,action));return true;}
    }
}
