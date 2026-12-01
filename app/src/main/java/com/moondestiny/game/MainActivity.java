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
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.content.Context;
import android.content.SharedPreferences;
import android.os.Handler;
import java.util.Locale;

public class MainActivity extends Activity {
    private GameView gameView;
    private ControlOverlay controls;
    private TextView hud;
    private final Handler handler = new Handler();
    private final Runnable hudUpdater = new Runnable(){
        @Override public void run(){
            if (hud != null) {
                float[] s = NativeBridge.getState();
                int mission = (int)s[4];
                String objective = mission==0 ? "Reach the village gate" : mission==1 ? "Defeat 3 hostile ninjas ("+(int)s[5]+"/3)" : mission==2 ? "Reach the eastern forest" : "Collect 5 chakra scrolls ("+(int)s[9]+"/5)";
                if (s[7] > 0.5f) objective = "Mission complete — keep exploring";
                hud.setText(String.format(Locale.US,
                        "MOON DESTINY 1.0\nHP %d%%   CHAKRA %d%%   STA %d%%\nSCROLLS %d/5\n%s",
                        Math.round(s[3]*100), Math.round(s[2]*100), Math.round(s[8]*100), (int)s[9], objective));
            }
            handler.postDelayed(this, 150);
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
        FrameLayout.LayoutParams hp = new FrameLayout.LayoutParams(-2,-2,android.view.Gravity.TOP|android.view.Gravity.LEFT);
        root.addView(hud,hp);

        controls = new ControlOverlay(this);
        root.addView(controls, new FrameLayout.LayoutParams(-1,-1));
        setContentView(root);

        loadSave();
        handler.post(hudUpdater);
    }

    private void loadSave(){
        SharedPreferences p=getSharedPreferences("moon_destiny_save",MODE_PRIVATE);
        NativeBridge.loadState(p.getFloat("x",0),p.getFloat("z",0),p.getFloat("chakra",1),p.getFloat("hp",1),p.getInt("mission",0),p.getInt("progress",0),p.getInt("kills",0),p.getFloat("stamina",1),p.getInt("scrolls",0));
    }
    private void save(){
        float[] s=NativeBridge.getState();
        getSharedPreferences("moon_destiny_save",MODE_PRIVATE).edit()
                .putFloat("x",s[0]).putFloat("z",s[1]).putFloat("chakra",s[2]).putFloat("hp",s[3])
                .putInt("mission",(int)s[4]).putInt("progress",(int)s[5]).putInt("kills",(int)s[6]).putFloat("stamina",s[8]).putInt("scrolls",(int)s[9]).apply();
    }
    @Override protected void onPause(){save();handler.removeCallbacks(hudUpdater);super.onPause();if(gameView!=null)gameView.onPause();}
    @Override protected void onResume(){super.onResume();if(gameView!=null)gameView.onResume();handler.post(hudUpdater);}

    private static class GameView extends GLSurfaceView {
        GameView(Activity a){super(a);setEGLContextClientVersion(3);setRenderer(new GameRenderer());setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);setFocusable(false);}
    }

    /** Fixed on-screen controller. The native layer receives normalized coordinates, but this overlay
     * gives the player a stable visual control scheme instead of a hidden touch region. */
    private static class ControlOverlay extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final RectF joystick = new RectF();
        private float cx, cy, radius;
        private int joystickPointer = -1;
        private float stickX, stickY;
        private int cameraPointer = -1;
        private float lastCamX, lastCamY;

        ControlOverlay(Context c){super(c);p.setTypeface(Typeface.DEFAULT_BOLD);setLayerType(View.LAYER_TYPE_SOFTWARE,null);}

        @Override protected void onDraw(Canvas c){
            super.onDraw(c);
            float w=getWidth(),h=getHeight();
            cx=w*.16f; cy=h*.80f; radius=Math.min(w,h)*.105f;
            p.setStyle(Paint.Style.FILL);p.setColor(0x33202020);c.drawCircle(cx,cy,radius,p);
            p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(4);p.setColor(0x99FFFFFF);c.drawCircle(cx,cy,radius,p);
            float dx=stickX*radius*.72f, dy=stickY*radius*.72f;
            p.setStyle(Paint.Style.FILL);p.setColor(0x88FFFFFF);c.drawCircle(cx+dx,cy+dy,radius*.38f,p);

            drawButton(c,w*.84f,h*.80f,Math.min(w,h)*.065f,0x884A90E2,"ATTACK");
            drawButton(c,w*.84f,h*.60f,Math.min(w,h)*.065f,0x887B4DE8,"CHAKRA");
            drawButton(c,w*.10f,h*.60f,Math.min(w,h)*.052f,0x8868A85C,"DODGE");
            p.setStyle(Paint.Style.FILL);p.setTextSize(Math.max(12,Math.min(w,h)*.024f));p.setColor(0xCCFFFFFF);p.setTextAlign(Paint.Align.CENTER);
            c.drawText("MOVE",cx,cy+radius+22,p);
            c.drawText("SWIPE RIGHT SIDE TO LOOK",w*.72f,h*.96f,p);
        }
        private void drawButton(Canvas c,float x,float y,float r,int color,String label){
            p.setStyle(Paint.Style.FILL);p.setColor(color);c.drawCircle(x,y,r,p);
            p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(3);p.setColor(0xCCFFFFFF);c.drawCircle(x,y,r,p);
            p.setStyle(Paint.Style.FILL);p.setTextSize(Math.max(9,r*.30f));p.setColor(Color.WHITE);p.setTextAlign(Paint.Align.CENTER);c.drawText(label,x,y+4,p);
        }
        private boolean inside(float x,float y,float tx,float ty,float r){float dx=x-tx,dy=y-ty;return dx*dx+dy*dy<=r*r;}

        @Override public boolean onTouchEvent(MotionEvent e){
            float w=getWidth(),h=getHeight(), x=e.getX(), y=e.getY();
            int a=e.getActionMasked(), idx=e.getActionIndex(), id=e.getPointerId(idx);
            if(a==MotionEvent.ACTION_DOWN){
                if(inside(x,y,w*.16f,h*.80f,radius*1.45f)){
                    joystickPointer=id;stickX=Math.max(-1f,Math.min(1f,(x-cx)/radius));stickY=Math.max(-1f,Math.min(1f,(y-cy)/radius));
                    NativeBridge.touch(.16f,.80f,0);NativeBridge.touch(.16f,.80f,2);invalidate();return true;
                }
                if(inside(x,y,w*.10f,h*.60f,Math.min(w,h)*.08f)){NativeBridge.touch(.10f,.60f,0);NativeBridge.touch(.10f,.60f,1);return true;}
                if(inside(x,y,w*.84f,h*.80f,Math.min(w,h)*.09f)){NativeBridge.touch(.84f,.80f,0);NativeBridge.touch(.84f,.80f,1);return true;}
                if(inside(x,y,w*.84f,h*.60f,Math.min(w,h)*.09f)){NativeBridge.touch(.84f,.60f,0);NativeBridge.touch(.84f,.60f,1);return true;}
                if(x>w*.42f){cameraPointer=id;lastCamX=x;lastCamY=y;NativeBridge.touch(x/w,y/h,4);return true;}
            } else if(a==MotionEvent.ACTION_MOVE){
                if(joystickPointer>=0){
                    int j=e.findPointerIndex(joystickPointer);if(j>=0){float jx=e.getX(j),jy=e.getY(j);stickX=Math.max(-1f,Math.min(1f,(jx-cx)/radius));stickY=Math.max(-1f,Math.min(1f,(jy-cy)/radius));
                        NativeBridge.touch(.16f+stickX*.12f,.80f+stickY*.12f,2);invalidate();return true;}}
                if(cameraPointer>=0){
                    int j=e.findPointerIndex(cameraPointer);if(j>=0){float nx=e.getX(j),ny=e.getY(j);NativeBridge.touch(nx/w,ny/h,2);lastCamX=nx;lastCamY=ny;return true;}
                }
            } else if(a==MotionEvent.ACTION_UP || a==MotionEvent.ACTION_CANCEL){
                if(id==joystickPointer){joystickPointer=-1;stickX=stickY=0;NativeBridge.touch(.16f,.80f,1);invalidate();return true;}
                if(id==cameraPointer){cameraPointer=-1;return true;}
            }
            return true;
        }
    }
}
