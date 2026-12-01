package com.lumenstone.driverport;
public class ControllerMappingTest {
 public static void main(String[] args){
  for(float[] size:new float[][]{{3120,1440},{1440,720},{2400,1080}}){
   ControllerMapping m=new ControllerMapping(size[0],size[1]);
   for(ControllerMapping.Button b:m.buttons)if(m.hit(b.x,b.y)!=b.mask)throw new AssertionError(b.label);
   if(m.hit(m.dx,m.dy)!=0)throw new AssertionError("dead zone");
   if(m.hit(m.dx-m.r,m.dy-m.r)!=(ControllerMapping.UP|ControllerMapping.LEFT))throw new AssertionError("diagonal");
   if(m.hit(m.dx+m.r,m.dy)!=ControllerMapping.RIGHT)throw new AssertionError("steering");
   ControllerMapping.Button cross=m.buttons[6];
   int combined=m.hit(m.dx-m.r,m.dy)|m.hit(cross.x,cross.y);
   if(combined!=(ControllerMapping.LEFT|0x4000))throw new AssertionError("steer plus accelerate");
   if(m.hit(size[0]/2,size[1]/2)!=0)throw new AssertionError("unused centre");
  }
  System.out.println("PASS: every button, diagonal steering, dead zone and combined controls at three screen sizes");
 }
}
