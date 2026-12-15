package cn.southcircuit.gesturetest;
import android.app.Instrumentation;
import android.os.SystemClock;
import android.view.MotionEvent;
import android.view.InputDevice;
// Android test for the local Campus emulator. Two simultaneous contacts handed to
// Android's input dispatcher, with a continuous clockwise then anticlockwise arc.
public final class Gesture45 extends Instrumentation {
    android.os.Bundle params;
    final MotionEvent.PointerCoords[] c=new MotionEvent.PointerCoords[2];
    final MotionEvent.PointerProperties[] p=new MotionEvent.PointerProperties[2];
    long start;
    float w,h,k,x,y;
    void init(float width,float height){
        w=width; h=height; k=Math.min(w/1440f,h/810f);
        float pad=(w-1440*k)/2;
        float left=Float.parseFloat(params.getString("left","0"));
        float top=Float.parseFloat(params.getString("top","0"));
        x=left+194*k+.20f*pad;y=top+621*k+(h-810*k)/2;
        for(int i=0;i<2;i++){
            c[i]=new MotionEvent.PointerCoords();
            c[i].pressure=1; c[i].size=.11f;
            p[i]=new MotionEvent.PointerProperties();p[i].id=i;p[i].toolType=MotionEvent.TOOL_TYPE_FINGER;
        }
        c[0].x=left+1298*k+1.8f*pad;c[0].y=top+647*k+(h-810*k)/2;
    }
    void emit(int action,int count,double degrees){
        c[1].x=x+113*k*(float)Math.sin(Math.toRadians(degrees));
        c[1].y=y-113*k*(float)Math.cos(Math.toRadians(degrees));
        MotionEvent e=MotionEvent.obtain(start,SystemClock.uptimeMillis(),action,count,p,c,0,0,1,1,0,0,InputDevice.SOURCE_TOUCHSCREEN,0);
        if (!getUiAutomation().injectInputEvent(e,false)) throw new IllegalStateException("dispatch failed");
        e.recycle();
    }
    void drive(){
        start=SystemClock.uptimeMillis();
        emit(MotionEvent.ACTION_DOWN,1,0);
        SystemClock.sleep(600);
        // Start on the left beside the angle wrap. Clockwise 64 degrees then back past start.
        emit(MotionEvent.ACTION_POINTER_DOWN | (1<<8),2,-108);
        for(int i=0;i<=32;i++){emit(MotionEvent.ACTION_MOVE,2,-108+i*2);SystemClock.sleep(18);}
        SystemClock.sleep(600);
        for(int i=0;i<=64;i++){emit(MotionEvent.ACTION_MOVE,2,-44-i*2);SystemClock.sleep(18);}
        SystemClock.sleep(580);
        emit(MotionEvent.ACTION_POINTER_UP | (1<<8),2,-172);
        SystemClock.sleep(440);
        emit(MotionEvent.ACTION_UP,1,0);
        System.out.println("Gesture completed");
    }
    @Override public void onCreate(android.os.Bundle args){params=args; start();}
    @Override public void onStart(){
        android.os.Bundle status=new android.os.Bundle();
        try {
            if(!"cn.southcircuit.campus".contentEquals(getUiAutomation().getRootInActiveWindow().getPackageName()))
                throw new IllegalStateException("Horizon missing focus");
            init(Float.parseFloat(params.getString("width")),Float.parseFloat(params.getString("height")));
            drive();
            status.putString("stream","PASS wheel gesture");
            finish(android.app.Activity.RESULT_OK,status);
        } catch(Throwable t){
            status.putString("stream",t.toString());
            finish(android.app.Activity.RESULT_CANCELED,status);
        }
    }
}
