// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
// Optional artwork compiler. Build with c++ -std=c++17 pocket_icons.cpp -lcairo
// and redirect stdout to firmware/pocket/src/modular/ui/IconData.h.
#include <cairo/cairo.h>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <cstring>

static cairo_t* g;
constexpr int white=0xffffff, dark=0x203040;
static void color(int rgb) {
  cairo_set_operator(g,rgb<0?CAIRO_OPERATOR_CLEAR:CAIRO_OPERATOR_OVER);
  cairo_set_source_rgb(g,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.);
}
static void path(int rgb,double width,std::initializer_list<double> coords) {
  color(rgb);
  auto p=coords.begin();
  cairo_move_to(g,p[0],p[1]);
  for (p+=2;p!=coords.end();p+=2) cairo_line_to(g,p[0],p[1]);
  if (width) { cairo_set_line_width(g,width); cairo_stroke(g); }
  else cairo_fill(g);
}
static void circle(int rgb,double x,double y,double r,double width=0,double start=0,double end=360) {
  color(rgb);
  cairo_arc(g,x,y,r,start*M_PI/180,end*M_PI/180);
  if (width) { cairo_set_line_width(g,width); cairo_stroke(g); }
  else cairo_fill(g);
}
static void rays(int rgb,int n,double inner,double outer,double width) {
  for(int i=0;i<n;i++) {
    double a=i*2*M_PI/n;
    path(rgb,width,{16+inner*cos(a),16+inner*sin(a),16+outer*cos(a),16+outer*sin(a)});
  }
}
static void dock(int i) {
  switch(i) {
    case 0: // Open book with cloth binding and a ribbon.
      path(0x348aff,0,{1,7,16,10,31,7,31,26,18,28,14,28,1,26});
      path(0xfff3cc,0,{3,5,10,5,15.5,8,15.5,25,10,22,3,22});
      path(white,0,{16.5,8,22,5,29,5,29,22,22,22,16.5,25});
      for(int y:{11,15,19}) path(0xc6945b,1.3,{6.,double(y),10.,double(y),13.,double(y+1)});
      path(0xff6646,0,{22,5,26,5,26,17,24,15,22,17});
      break;
    case 1:
      circle(0x509dff,16,27,20,3.8,228,312);
      circle(0x39cfff,16,27,13,3.8,228,312);
      circle(0x76f2f2,16,27,6.4,3.6,228,312);
      circle(white,16,27,2.4);
      break;
    case 2:
      rays(0xffb42a,8,12,14,2);
      path(dark,0,{9,23,23,23,23,32,9,32});
      circle(0xffbe2e,16,14,9);
      path(0xffd04a,0,{8,18,24,18,20,24,12,24});
      circle(0xffef82,15,13,6.6);
      path(white,2,{11,14,12,11,14,10});
      path(0xc8e0f3,3,{12.5,25,19.5,25});
      path(0x91afcf,3,{14,29,18,29});
      break;
    case 3:
      for(int r:{8,13}) for(int a:{-42,138})
        circle(r==8?0xf99aff:0xb08aff,16,12,r,2.6,a,a+84);
      path(0xe7eaff,2.8,{10,29,16,13,22,29});
      path(0xb8cbff,2,{12,24,20,24});
      circle(0xff739b,16,12,3.7);
      circle(white,16,12,1.6);
      break;
    case 4:
      path(0x83d96d,0,{2,8,11,4,11,25,2,29});
      path(0x46b8ef,0,{11,4,21,8,21,29,11,25});
      path(0xc4e58a,0,{21,8,30,4,30,25,21,29});
      path(0xfff6cb,2.6,{3,21,11,14,21,23,29,17});
      path(0xff6154,0,{13,10,27,10,20,21});
      circle(0xff6154,20,9,7);
      circle(white,20,9,3);
      break;
    case 5:
      rays(0xb9cef0,8,10,13,4.8);
      circle(0xd2e3ff,16,16,12);
      circle(0x819ecc,16,16,8.2);
      circle(dark,16,16,6);
      circle(0x55c7ff,16,16,3.4);
      break;
    case 6: // Steady white light
      rays(0xd1ebff,8,11.5,14,2.8);
      circle(white,16,16,8.5);
      break;
    case 7: // Red lamp
      circle(0xff4545,16,13,10);
      path(0xff4545,0,{7,17,25,17,21,24,11,24});
      circle(0xffb3a4,16,13,6,2.5,190,258);
      path(0xff9082,2.6,{11,25,21,25});
      path(0xff9082,2.6,{13,29,19,29});
      break;
    case 8: // SOS badge
      for (double x:{2.,22.})
        path(0xffbf53,2.6,{x+7,10,x+1,10,x,11,x,15,x+1,16,x+6,16,x+7,17,x+7,21,x+6,22,x,22});
      path(0xffbf53,2.6,{14,10,18,10,19,11,19,21,18,22,14,22,13,21,13,11,14,10});
      for(double x:{2.,5.,8.,24.,27.,30.}) circle(white,x,27,0.95);
      for(double x:{10.5,15.,19.5}) path(white,1.8,{x,27,x+2,27});
      break;
    case 9: // Home
      path(0xe2f4ff,0,{5,15,16,6,27,15,27,28,20,28,20,18,12,18,12,28,5,28});
      path(0x54beff,3.5,{2,15,16,3,30,15});
      break;
    case 10: // Nearby devices
      circle(0x5ee6bf,16,16,12,2.5);
      circle(0x50b5af,16,16,7,1.8);
      path(0xb4ffdb,2,{16,16,25,7});
      circle(white,10,12,2.6);
      circle(white,19,23,2.6);
      circle(0x5ee6bf,16,16,2);
      break;
    case 11: // Quick broadcast
      path(0xffbe49,0,{3,4,29,4,29,24,13,24,6,30,6,24,3,24});
      path(dark,0,{16,6,22,6,17,13,22,13,12,23,15,15,10,15});
      break;
    case 12: // Keyboard
      path(0xc8bbff,0,{1,6,31,6,31,26,1,26});
      for (int j=0;j<2;j++) for(int k=0;k<5;k++)
        circle(dark,6+k*5,11+j*5,1.6);
      path(dark,2.8,{9,21,23,21});
      break;
  }
}
static const char* ids[]={"basics","water","fire","shelter","firstaid","food","navigation",
  "signals","weather","vehicles","home","radio","family","hygiene","goodboy","triage",""};
static void symbol(int i) {
  switch(i) {
    case 0:
      path(white,3,{8,28,8,5});
      path(white,0,{9,6,15,4,21,7,27,5,27,17,21,19,15,16,9,18}); break;
    case 1:
      path(white,0,{16,2,7,16,25,16});
      circle(white,16,19,9.5);
      circle(-1,16,19,5.5,2.4,100,170); break;
    case 2:
      path(white,0,{6,21,9,11,12,15,16,2,22,13,24,9,27,20,25,25,20,29,12,29,7,25});
      path(-1,0,{11,27,16,17,21,27,16,31}); break;
    case 3:
      path(white,3,{3,26,29,26,13,4});
      path(white,3,{3,26,19,4});
      path(white,0,{7,25,16,10,25,25});
      path(-1,0,{12,28,16,17,20,28}); break;
    case 4:
      path(white,7,{16,7,16,25});
      path(white,7,{7,16,25,16}); break;
    case 5:
      for(int x:{5,10,15}) path(white,2.5,{double(x),5,double(x),13});
      path(white,3,{5,12,10,16,15,12});
      path(white,3.5,{10,16,10,27});
      path(white,0,{20,18,21,9,26,3,26,28,22,28,22,18}); break;
    case 6:
      circle(white,16,16,12,2.6);
      path(white,0,{23,8,18,19,9,24,14,13});
      circle(-1,16,16,1.7); break;
    case 7:
      circle(white,16,16,12,4);
      circle(white,16,16,7,2);
      for(int j=0;j<4;j++) {
        cairo_translate(g,16,16); cairo_rotate(g,M_PI/2); cairo_translate(g,-16,-16);
        path(white,5,{21,11,24,8});
      } break;
    case 8:
      circle(white,9,15,6);circle(white,16,11,8);circle(white,24,16,5);
      path(white,0,{9,21,10,15,24,15,24,21});
      path(-1,0,{15,14,23,14,18,23,10,23});
      path(white,0,{16,16,20,16,17,21,21,21,12,30,14,24,11,24}); break;
    case 9:
      path(white,0,{3,24,3,16,6,7,26,7,29,16,29,24});
      path(-1,0,{7,15,9,10,23,10,25,15});
      for(int x:{8,24}) {circle(-1,x,19,2);path(white,4,{double(x),23,double(x),26});} break;
    case 10:
      path(white,3.5,{3,15,16,4,29,15});
      path(white,0,{6,15,16,7,26,15,26,28,19,28,19,19,13,19,13,28,6,28}); break;
    case 11:
      path(white,3,{10,4,10,12});
      path(white,0,{7,10,25,10,25,29,7,29});
      path(-1,3,{12,15,20,15});
      circle(-1,16,23,3.5);
      circle(white,10,10,6,2.4,282,347);
      circle(white,10,10,11,2.4,294,348); break;
    case 12:
      circle(white,11,9,5);circle(white,23,13,3.8);
      circle(white,11,25,9,0,180,360);
      circle(white,23,25,6,0,180,360); break;
    case 13:
      path(white,9,{8,23,24,23});
      circle(white,10,12,4,2.4);circle(white,20,6,3,2.2);circle(white,25,14,2);break;
    case 14:
      circle(white,6,14,3.3);circle(white,12,8,3.5);circle(white,21,8,3.5);circle(white,27,14,3.3);
      circle(white,16,20,5);circle(white,11,24,5);circle(white,21,24,5);
      path(white,0,{10,20,22,20,21,27,11,27});break;
    case 15:
      path(white,3.4,{2,17,8,17,12,5,18,27,22,13,25,17,30,17});break;
    default:
      path(white,0,{4,5,13,5,16,8,28,8,28,26,4,26});break;
  }
}
int main() {
  puts("// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.\n"
       "// SPDX-License-Identifier: MIT\n// Generated by tools/pocket_icons.cpp\n"
       "#pragma once\n#include <stdint.h>\nnamespace pocket {");
  printf("static const char* const categoryIds[]={");
  for(auto id:ids) printf("\"%s\",",id);
  puts("};");
  for(int side:{240,320}) {
    printf("#if SCR_W == %d\n",side);
    for(int mode:{0,1}) {
      int n=mode?(side==240?20:26):(side==240?30:38);
      printf("constexpr int %s=%d;\n",mode?"symbolSize":"dockSize",n);
      printf("static const %s %s[][%d]={\n",mode?"uint8_t":"uint16_t",mode?"symbols":"dockPixels",n*n);
      for (int i=0;i<(mode?int(sizeof(ids)/sizeof(ids[0])):13);i++) {
        auto surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,n,n);
        g=cairo_create(surface);
        cairo_scale(g,n/32.,n/32.);
        cairo_set_line_cap(g,CAIRO_LINE_CAP_ROUND);
        cairo_set_line_join(g,CAIRO_LINE_JOIN_ROUND);
        if (mode) symbol(i);
        else { color(dark); cairo_paint(g); dock(i); }
        cairo_surface_flush(surface);
        auto pixels=(unsigned*)cairo_image_surface_get_data(surface);
        puts("{");
        for(int j=0;j<n*n;j++) {
          unsigned p=pixels[j];
          if(mode) printf("%u,",p>>24);
          else printf("0x%04x,",((p>>8)&0xf800)|((p>>5)&0x7e0)|((p>>3)&31));
          if(j%n==n-1) puts("");
        }
        puts("},");
        cairo_destroy(g);
        cairo_surface_destroy(surface);
      }
      puts("};");
    }
    puts("#endif");
  }
  puts("}");
}
