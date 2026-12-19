/* SPDX-License-Identifier: GPL-3.0-only */
// Shared integer animation functions. art28.py maps these to the same C primitives.
static int shell28(int seed, int x, int y, int gx, int gy, int sw, int sh){
  if(x>=gx-1 && x<=gx+sw && y>=gy-1 && y<=gy+sh)return 0;
  int k=(seed>>4)&7, a=absi((x&7)-4), b=absi((y&7)-4);
  return (k==1 && (x+2*y)%9==0)||(k==2 && a+b==2)||(k==3 && (y&7)==a)||
    (k==4 && a*a+b*b<3)||(k==5 && y%5==0)||(k==6 && ((x^y)&4) && !((x+y)&1))||
    (k==7 && (a==0||b==0) && a+b<3) ? 2+((x+y)>>3&1) : 0;
}
