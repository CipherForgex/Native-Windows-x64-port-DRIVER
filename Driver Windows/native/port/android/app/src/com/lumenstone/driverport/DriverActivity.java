package com.lumenstone.driverport;
import org.libsdl.app.SDLActivity;
import android.os.Bundle;
import android.view.View;
import android.view.MotionEvent;
import android.view.WindowManager;
import android.widget.FrameLayout;
import android.graphics.PixelFormat;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Color;
import android.graphics.Typeface;

public class DriverActivity extends SDLActivity {
    private ControllerView controller;
    private FrameLayout presentation;
    private boolean presentationAttached, resumed;
    private static native void setTouchButtons(int mask);
    @Override protected String[] getLibraries() { return new String[]{"SDL2", "driver"}; }
    @Override protected String[] getArguments() { return new String[]{getFilesDir().getAbsolutePath()+"/pcdata", getIntent().getBooleanExtra("skipIntro", false) ? "--skip-intro" : ""}; }
    @Override public void onCreate(Bundle state){
        super.onCreate(state);
        getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        presentation=new FrameLayout(this);
        presentation.setBackgroundColor(Color.TRANSPARENT);
        controller=new ControllerView();
        presentation.addView(controller,new FrameLayout.LayoutParams(-1,-1));
    }
    /* A separate attached application surface prevents SDL's SurfaceView transparent
       region from erasing controls outside the 4:3 game viewport. It cannot take
       focus from SDL and requires no system overlay permission. */
    private void showPresentation(){
        if(!resumed||presentationAttached||isFinishing()||presentation==null)return;
        View decor=getWindow().getDecorView();
        if(decor.getWindowToken()==null){decor.post(new Runnable(){public void run(){showPresentation();}});return;}
        WindowManager.LayoutParams params=new WindowManager.LayoutParams(
            -1,-1,WindowManager.LayoutParams.TYPE_APPLICATION_PANEL,
            WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE|
            WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL|
            WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN|
            WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS|
            WindowManager.LayoutParams.FLAG_FULLSCREEN|
            WindowManager.LayoutParams.FLAG_HARDWARE_ACCELERATED,
            PixelFormat.TRANSLUCENT);
        params.token=decor.getWindowToken();
        params.gravity=android.view.Gravity.TOP|android.view.Gravity.LEFT;
        params.layoutInDisplayCutoutMode=WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
        if(android.os.Build.VERSION.SDK_INT>=30)params.setFitInsetsTypes(0);
        params.setTitle("Driver touch controls");
        presentation.setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN|View.SYSTEM_UI_FLAG_HIDE_NAVIGATION|
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY|View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN|View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        getWindowManager().addView(presentation,params);
        presentationAttached=true;
    }
    private void hidePresentation(){
        if(controller!=null)controller.release();
        if(presentationAttached){getWindowManager().removeViewImmediate(presentation);presentationAttached=false;}
    }
    @Override public void onResume(){
        super.onResume();resumed=true;
        getWindow().getDecorView().post(new Runnable(){public void run(){showPresentation();}});
    }
    @Override public void onPause(){resumed=false;hidePresentation();super.onPause();}
    @Override public void onDestroy(){resumed=false;hidePresentation();super.onDestroy();}
    final class ControllerView extends View {
        final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
        ControllerMapping layout; int held;
        ControllerView(){super(DriverActivity.this);setFocusable(false);setLayerType(View.LAYER_TYPE_HARDWARE,null);setBackgroundColor(0x01000000);setContentDescription("Driver touch controller");}
        @Override protected void onSizeChanged(int w,int h,int ow,int oh){release();layout=new ControllerMapping(w,h);}
        void release(){held=0;setTouchButtons(0);invalidate();}
        @Override public boolean onTouchEvent(MotionEvent event){
            int action=event.getActionMasked();
            if(action==MotionEvent.ACTION_CANCEL || action==MotionEvent.ACTION_UP){release();return true;}
            if(layout==null)return true;
            int mask=0;
            for(int i=0;i<event.getPointerCount();i++){
                if(action==MotionEvent.ACTION_POINTER_UP && i==event.getActionIndex())continue;
                mask|=layout.hit(event.getX(i),event.getY(i));
            }
            if(mask!=held){held=mask;setTouchButtons(mask);invalidate();}
            return true;
        }
        void circle(Canvas c,String text,int bit,int color,float x,float y,float r){
            boolean down=(held&bit)!=0;
            paint.setStyle(Paint.Style.FILL);paint.setColor(down?0xbb43688c:0x66202b38);c.drawCircle(x,y,r,paint);
            paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(Math.max(2,r*.035f));paint.setColor(down?0xffe7f4ff:0x99dce7f2);c.drawCircle(x,y,r,paint);
            paint.setStyle(Paint.Style.FILL);paint.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));paint.setTextAlign(Paint.Align.CENTER);paint.setColor(color);
            paint.setTextSize(r*(text.length()>3?.37f:text.length()>1?.55f:.78f));
            c.drawText(text,x,y-(paint.ascent()+paint.descent())/2,paint);
        }
        @Override protected void onDraw(Canvas c){
            if(layout==null)return;
            float r=layout.r,s=r*1.6f;
            circle(c,"^",ControllerMapping.UP,Color.WHITE,layout.dx,layout.dy-s,r);
            circle(c,"v",ControllerMapping.DOWN,Color.WHITE,layout.dx,layout.dy+s,r);
            circle(c,"<",ControllerMapping.LEFT,Color.WHITE,layout.dx-s,layout.dy,r);
            circle(c,">",ControllerMapping.RIGHT,Color.WHITE,layout.dx+s,layout.dy,r);
            for(ControllerMapping.Button b:layout.buttons)circle(c,b.label,b.mask,b.color,b.x,b.y,b.r);
            // Keep the controller surface current while SDL changes its viewport.
            postInvalidateOnAnimation();
        }
    }
}
