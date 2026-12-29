// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once

// Original 24px line icons, centered within the existing full-width touch
// targets. Draw using panel primitives so no fonts/assets are required.
static void drawHomeGlyph(uint8_t icon, int cx, int cy, uint16_t col, L10nTft &c) {
  auto line = [&](int x1, int y1, int x2, int y2) {
    c.drawLine(cx+x1, cy+y1, cx+x2, cy+y2, col);
    c.drawLine(cx+x1+1, cy+y1, cx+x2+1, cy+y2, col);
  };
  auto dot = [&](int x, int y, int r) { c.fillCircle(cx+x, cy+y, r, col); };
  switch (icon) {
    case I_BOOK:
      line(-11,-8,-5,-9); line(-5,-9,0,-6); line(0,-6,5,-9);
      line(5,-9,10,-8); line(10,-8,10,8); line(10,8,5,7);
      line(5,7,0,10); line(0,10,-5,7); line(-5,7,-11,8);
      line(-11,8,-11,-8); line(0,-6,0,10);
      break;
    case I_WIFI:
      line(-11,-5,-6,-9); line(-6,-9,0,-10); line(0,-10,6,-9); line(6,-9,10,-5);
      line(-7,0,-3,-3); line(-3,-3,3,-3); line(3,-3,6,0);
      line(-3,4,0,2); line(0,2,3,4); dot(0,8,2);
      break;
    case I_BULB:
      line(-6,3,-8,-1); line(-8,-1,-8,-5); line(-8,-5,-4,-10);
      line(-4,-10,4,-10); line(4,-10,7,-5); line(7,-5,7,-1);
      line(7,-1,5,3); line(5,3,4,6); line(-6,3,-4,6);
      line(-4,6,4,6); line(-3,9,3,9); line(-2,11,2,11);
      break;
    case I_TOWER:
      dot(0,-6,2); line(0,-4,-7,10); line(0,-4,6,10); line(-7,10,6,10);
      line(-4,4,4,8); line(4,4,-4,8);
      line(-4,-10,-7,-6); line(-7,-6,-4,-2);
      line(4,-10,7,-6); line(7,-6,4,-2);
      line(-8,-12,-11,-6); line(-11,-6,-8,0);
      line(8,-12,10,-6); line(10,-6,8,0);
      break;
    case I_MAP:
      line(-11,-7,-4,-10); line(-4,-10,4,-6); line(4,-6,10,-9);
      line(10,-9,10,8); line(10,8,4,11); line(4,11,-4,7);
      line(-4,7,-11,10); line(-11,10,-11,-7);
      line(-4,-10,-4,7); line(4,-6,4,11);
      break;
    case I_GEAR:
      c.drawCircle(cx,cy,8,col); c.drawCircle(cx,cy,7,col);
      c.drawCircle(cx,cy,3,col); c.drawCircle(cx,cy,4,col);
      for (int i=-1;i<=1;i+=2) {
        c.fillRect(cx-2,cy+i*10-1,5,3,col);
        c.fillRect(cx+i*10-1,cy-2,3,5,col);
        for (int j=-1;j<=1;j+=2)
          c.fillRect(cx+i*7-1,cy+j*7-1,4,4,col);
      }
      break;
  }
}
