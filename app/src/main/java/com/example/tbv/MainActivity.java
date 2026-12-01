package com.example.tbv;

import android.app.Activity;
import android.os.Bundle;
import android.graphics.Color;
import android.graphics.Typeface;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.opengl.GLSurfaceView;

public class MainActivity extends Activity {
    private Renderer renderer;
    private TextView status;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_STABLE |
            View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN);
        FrameLayout root = new FrameLayout(this);
        GameView game = new GameView(this);
        renderer = game.renderer;
        root.addView(game);

        LinearLayout top = new LinearLayout(this);
        top.setOrientation(LinearLayout.VERTICAL);
        top.setPadding(20, 12, 20, 4);
        TextView title = label("SHINOBI ARENA  //  CUSTOM OPENGL ENGINE", 17, Color.rgb(185,225,255));
        status = label("MISSION 01  •  TRAINING GROUND", 13, Color.WHITE);
        top.addView(title); top.addView(status);
        FrameLayout.LayoutParams tp = new FrameLayout.LayoutParams(-1, -2, Gravity.TOP);
        root.addView(top, tp);

        LinearLayout controls = new LinearLayout(this);
        controls.setGravity(Gravity.CENTER_VERTICAL);
        controls.setPadding(18, 4, 18, 18);
        controls.setOrientation(LinearLayout.HORIZONTAL);

        LinearLayout move = new LinearLayout(this);
        move.setOrientation(LinearLayout.VERTICAL);
        move.setGravity(Gravity.CENTER);
        Button up = control("▲"), left = control("◀"), down = control("▼"), right = control("▶");
        LinearLayout middle = new LinearLayout(this);
        middle.addView(left); middle.addView(right);
        move.addView(up); move.addView(middle); move.addView(down);
        controls.addView(move, new LinearLayout.LayoutParams(0, -2, 1));

        LinearLayout actions = new LinearLayout(this);
        actions.setGravity(Gravity.CENTER);
        Button attack = control("ATTACK"), skill = control("SKILL"), dash = control("DASH"), jump = control("JUMP"), swap = control("ROSTER"), reset = control("RESET");
        actions.addView(attack); actions.addView(skill); actions.addView(dash); actions.addView(jump); actions.addView(swap); actions.addView(reset);
        controls.addView(actions, new LinearLayout.LayoutParams(0, -2, 2));
        FrameLayout.LayoutParams cp = new FrameLayout.LayoutParams(-1, -2, Gravity.BOTTOM);
        root.addView(controls, cp);

        bindMove(up,0,-1); bindMove(down,0,1); bindMove(left,-1,0); bindMove(right,1,0);
        attack.setOnClickListener(v -> { renderer.action(1); status.setText("MELEE COMBO"); });
        skill.setOnClickListener(v -> { renderer.action(2); status.setText("CHAKRA TECHNIQUE"); });
        dash.setOnClickListener(v -> renderer.action(3));
        jump.setOnClickListener(v -> renderer.action(4));
        swap.setOnClickListener(v -> { renderer.action(5); status.setText("SELECTED: " + renderer.rosterName() + "  •  " + renderer.rosterRole()); });
        reset.setOnClickListener(v -> { renderer.action(6); status.setText("TRAINING RESET  •  HP / CHAKRA RESTORED"); });

        setContentView(root);
    }

    private TextView label(String text, int size, int color) {
        TextView t = new TextView(this); t.setText(text); t.setTextSize(size);
        t.setTextColor(color); t.setTypeface(Typeface.DEFAULT_BOLD); return t;
    }
    private Button control(String text) {
        Button b = new Button(this); b.setText(text); b.setTextSize(11);
        b.setTextColor(Color.WHITE); b.setAllCaps(false);
        b.setBackgroundTintList(android.content.res.ColorStateList.valueOf(Color.argb(190,25,48,72)));
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(-2, 58);
        p.setMargins(3,3,3,3); b.setLayoutParams(p); return b;
    }
    private void bindMove(Button b, float x, float y) {
        b.setOnTouchListener((v,e) -> {
            if(e.getAction()==MotionEvent.ACTION_DOWN) renderer.move(x,y);
            else if(e.getAction()==MotionEvent.ACTION_UP || e.getAction()==MotionEvent.ACTION_CANCEL) renderer.move(0,0);
            return true;
        });
    }

    @Override protected void onPause() { super.onPause(); if(renderer!=null) renderer.pause(); }
    @Override protected void onResume() { super.onResume(); if(renderer!=null) renderer.resume(); }

    private static class GameView extends GLSurfaceView {
        final Renderer renderer;
        GameView(Activity a) {
            super(a); setEGLContextClientVersion(3);
            renderer = new Renderer(this); setRenderer(renderer);
            setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
        }
    }

    private static class Renderer implements GLSurfaceView.Renderer {
        static { System.loadLibrary("tbv_engine"); }
        private final GLSurfaceView view;
        private int rosterIndex = 0;
        private final String[] roster = {"Storm Runner", "Crimson Guard", "Azure Sage", "Eclipse Vessel"};
        private final String[] roles = {"Fast • balanced technique", "Power • heavy strikes", "Range • efficient skill", "Agile • high burst"};
        Renderer(GLSurfaceView v) { view=v; }
        public void onSurfaceCreated(javax.microedition.khronos.opengles.GL10 gl, javax.microedition.khronos.egl.EGLConfig cfg) { nativeInit(); }
        public void onSurfaceChanged(javax.microedition.khronos.opengles.GL10 gl,int w,int h) { nativeResize(w,h); }
        public void onDrawFrame(javax.microedition.khronos.opengles.GL10 gl) { nativeFrame(); }
        void move(float x,float y) { view.queueEvent(() -> nativeMove(x,y)); }
        void action(int a) { view.queueEvent(() -> nativeAction(a)); if(a==5) rosterIndex=(rosterIndex+1)%roster.length; }
        String rosterName() { return roster[rosterIndex]; }
        String rosterRole() { return roles[rosterIndex]; }
        void pause() { view.onPause(); }
        void resume() { view.onResume(); }
        private static native void nativeInit();
        private static native void nativeResize(int w,int h);
        private static native void nativeFrame();
        private static native void nativeMove(float x,float y);
        private static native void nativeAction(int action);
    }
}
