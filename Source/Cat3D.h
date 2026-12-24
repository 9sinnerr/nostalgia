// Gato y piano en 3D (C++ puro). Devuelve caras ya proyectadas, de atras hacia delante.
#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>
namespace cat3d {
struct V { float x, y, z; };
inline V operator-(V a, V b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
inline V operator+(V a, V b) { return {a.x+b.x, a.y+b.y, a.z+b.z}; }
struct Face { float x[4], y[4], depth; uint32_t color; int key; bool edge; };
struct Scene {
  std::vector<Face> f; float cy, sy, cp, sp, zoom;
  V view(V p) const {  // gira alrededor del centro de la escena
    p.y -= 75; const float x = p.x*cy + p.z*sy, z = -p.x*sy + p.z*cy;
    return { x, p.y*cp - z*sp, p.y*sp + z*cp };
  }
  void quad(V a, V b, V c, V d, uint32_t col, float bias = 0, int key = -1, bool edge = false) {
    const V p[4] = { view(a), view(b), view(c), view(d) };
    const V u = p[2]-p[0], w = p[3]-p[1];
    V n = { u.y*w.z-u.z*w.y, u.z*w.x-u.x*w.z, u.x*w.y-u.y*w.x };
    const float len = std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
    if (len < 1e-4f || n.z <= 0) return;  // cara trasera
    const float light = .68f + .36f * std::max(0.f, (-.35f*n.x + .55f*n.y + .75f*n.z) / len);
    Face o; o.depth = bias; o.key = key; o.edge = edge;
    for (int i = 0; i < 4; ++i) {
      const float k = zoom * 600.f / (600.f - p[i].z);
      o.x[i] = 570 + p[i].x*k; o.y[i] = 305 - p[i].y*k; o.depth += p[i].z * .25f;
    }
    auto ch = [&](int s) { return (uint32_t)std::min(255.f, ((col >> s) & 255) * light) << s; };
    o.color = 0xff000000u | ch(16) | ch(8) | ch(0);
    f.push_back(o);
  }
  void ball(V c, V r, uint32_t col, float bias = 0, int lat = 9, int lon = 14) {
    auto at = [&](int i, int j) {
      const float a = -1.5708f + 3.14159f*i/lat, b = 6.28318f*j/lon;
      return V{ c.x + r.x*std::cos(a)*std::sin(b), c.y + r.y*std::sin(a), c.z + r.z*std::cos(a)*std::cos(b) };
    };
    for (int i = 0; i < lat; ++i) for (int j = 0; j < lon; ++j)
      quad(at(i,j), at(i,j+1), at(i+1,j+1), at(i+1,j), (i+j)%3 ? col : col + 0x050505, bias);
  }
  void cone(V c, float r, V tip, uint32_t col, float bias) {
    for (int j = 0; j < 12; ++j) {
      const float a = .5236f*j, b = .5236f*(j+1);
      quad({c.x+r*std::sin(a), c.y, c.z+r*.6f*std::cos(a)}, {c.x+r*std::sin(b), c.y, c.z+r*.6f*std::cos(b)}, tip, tip, col, bias);
    }
  }
  void box(V a, V b, uint32_t col, float bias = 0, int key = -1) {
    auto P = [&](int i, int j, int k) { return V{ i ? b.x : a.x, j ? b.y : a.y, k ? b.z : a.z }; };
    quad(P(0,0,1),P(1,0,1),P(1,1,1),P(0,1,1), col,bias,key,true); quad(P(1,0,0),P(0,0,0),P(0,1,0),P(1,1,0), col,bias,key,true);
    quad(P(1,0,1),P(1,0,0),P(1,1,0),P(1,1,1), col,bias,key,true); quad(P(0,0,0),P(0,0,1),P(0,1,1),P(0,1,0), col,bias,key,true);
    quad(P(0,1,1),P(1,1,1),P(1,1,0),P(0,1,0), col,bias,key,true); quad(P(0,0,0),P(1,0,0),P(1,0,1),P(0,0,1), col,bias,key,true);
  }
};
// anim: 0 toca, 1 baila, 2 salta, 3 duerme. press: 1 si hay notas sonando.
inline std::vector<Face> build(float yaw, float pitch, float zoom, float t, int anim, float press, int playing) {
  Scene s; s.cy = std::cos(yaw); s.sy = std::sin(yaw); s.cp = std::cos(pitch); s.sp = std::sin(pitch); s.zoom = zoom;
  const uint32_t fur = 0x343036, white = 0xf4f0ea, pink = 0xf2a7b8, ink = 0x171518;
  const float hop = anim == 2 ? std::abs(std::sin(t*4))*24 : std::sin(t*2)*1.2f;
  const float sway = anim == 1 ? std::sin(t*5)*9 : 0, nod = anim == 3 ? -16.f : 0.f;
  const float x = -62;
  s.ball({x, 45+hop, 0}, {36, 48, 34}, fur);
  s.ball({x+22, 48+hop, 8}, {17, 30, 22}, fur, 1);
  for (float z : {-28.f, 28.f}) { s.ball({x+4, 18+hop, z}, {27, 19, 15}, fur, 2); s.ball({x+28, 8+hop, z}, {14, 8, 11}, white, 3); }
  for (int i = 0; i < 12; ++i) {  // cola
    const float a = i/11.f;
    s.ball({x-30-std::sin(a*2.6f)*38, 14+hop+a*a*70, -8+std::sin(t*3)*a*14}, {9,9,9}, fur, 0, 6, 8);
  }
  for (int side = 0; side < 2; ++side) {  // brazos y patitas
    const float z = side ? 20.f : -20.f;
    const float tap = press * std::abs(std::sin(t*14 + side*1.57f)) * 12;
    for (int i = 0; i < 7; ++i) { const float a = i/7.f; s.ball({x+16+a*58, 72+hop-a*18+tap*a, z}, {11,10,10}, fur, 2+a, 6, 8); }
    s.ball({x+76, 53+hop+tap, z}, {13, 9, 11}, white, 6);
  }
  const V h = { x+8+sway, 124+hop+nod, 6 };
  s.ball(h, {47, 39, 39}, fur, 0, 12, 18);
  for (float d : {-1.f, 1.f}) {
    s.cone({h.x+d*28, h.y+24, h.z}, 19, {h.x+d*40, h.y+66, h.z}, fur, 1);
    s.cone({h.x+d*29, h.y+31, h.z+9}, 9, {h.x+d*37, h.y+57, h.z+8}, pink, 9);
    for (int i = -3; i <= 3; ++i) {  // ojos cerrados
      const float u = i/3.f; s.ball({h.x+d*19+u*10, h.y+2+(anim == 2 ? 5 : -5)*(1-u*u), h.z+37}, {2.4f,2.2f,2}, white, 14, 4, 6);
    }
    for (int w = 0; w < 2; ++w) for (int i = 0; i < 6; ++i)
      s.ball({h.x+d*(30+i*5.f), h.y-10-w*7+i*(w ? -.8f : .6f), h.z+34-i*1.5f}, {3,.8f,.8f}, 0xd8d4d0, 12, 3, 5);
    s.ball({h.x+d*5, h.y-18, h.z+38}, {4,1.8f,2}, white, 15, 4, 8);
  }
  s.ball({h.x, h.y-11, h.z+39}, {6,4,4}, pink, 16, 5, 8);
  for (int i = 0; i < 18; ++i) { const float a = .349f*i; s.ball({x+8+sway*.5f+31*std::sin(a), 89+hop+nod*.3f, 5+29*std::cos(a)}, {7,5,7}, pink, 5, 4, 6); }
  s.ball({x+8+sway*.5f, 80+hop, 37}, {7,7,4}, 0xe8607c, 14, 6, 8);
  // piano
  s.box({50,0,-66}, {92,66,66}, 0xe98fa0);
  s.box({10,30,-66}, {48,38,66}, 0x8a5560);
  for (float z : {-62.f, 54.f}) s.box({14,0,z}, {24,30,z+8}, 0x3a3236);
  static const int semi[] = {0,2,4,5,7,9,11,12};
  for (int i = 0; i < 8; ++i) {
    const float z = 62 - i*15.5f; const int n = 60 + semi[i];
    s.box({10,38,z-14.6f}, {48,44,z}, playing == n ? 0xc3a6e8 : white, 2, n);
    if (i != 2 && i != 6 && i != 7) s.box({24,44,z-20.f}, {48,50,z-11.f}, playing == n+1 ? 0xa98fd0 : ink, 7, n+1);
  }
  for (float z : {-72.f, 64.f}) s.box({8,30,z}, {92,45,z+8}, 0xf2a7b8, 3);
  std::sort(s.f.begin(), s.f.end(), [](const Face& a, const Face& b) { return a.depth < b.depth; });
  return s.f;
}
}
