package com.lumenstone.driverport;
final class ControllerMapping {
    static final int UP=0x10, RIGHT=0x20, DOWN=0x40, LEFT=0x80;
    static final class Button {
        final String label; final int mask, color; final float x,y,r;
        Button(String l,int m,int c,float x,float y,float r){label=l;mask=m;color=c;this.x=x;this.y=y;this.r=r;}
    }
    final float dx,dy,r; final Button[] buttons;
    ControllerMapping(float w,float h){
        r=Math.min(h*.053f,w*.026f);dx=w*.095f;dy=h*.69f;
        float fx=w*.905f,fy=h*.69f,step=r*1.65f;
        buttons=new Button[]{
            new Button("L2",0x100,0xffeeeeee,w*.065f,h*.27f,r),
            new Button("L1",0x400,0xffeeeeee,w*.145f,h*.27f,r),
            new Button("R1",0x800,0xffeeeeee,w*.855f,h*.27f,r),
            new Button("R2",0x200,0xffeeeeee,w*.935f,h*.27f,r),
            new Button("TRI",0x1000,0xff69e6b1,fx,fy-step,r),
            new Button("O",0x2000,0xffff858b,fx+step,fy,r),
            new Button("X",0x4000,0xff88bdff,fx,fy+step,r),
            new Button("SQ",0x8000,0xffef9ce5,fx-step,fy,r),
            new Button("SELECT",1,0xffeeeeee,w*.44f,h*.91f,r*.78f),
            new Button("START",8,0xffeeeeee,w*.56f,h*.91f,r*.78f)};
    }
    int hit(float x,float y){
        float a=x-dx,b=y-dy;
        if(Math.abs(a)<r*2.65f && Math.abs(b)<r*2.65f){
            int mask=0;
            if(a < -r*.48f)mask|=LEFT; if(a>r*.48f)mask|=RIGHT;
            if(b < -r*.48f)mask|=UP; if(b>r*.48f)mask|=DOWN;
            return mask;
        }
        for(Button k:buttons){float tx=x-k.x,ty=y-k.y;if(tx*tx+ty*ty<=k.r*k.r*1.2f)return k.mask;}
        return 0;
    }
}
