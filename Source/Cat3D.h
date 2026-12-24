// Gato y piano en 3D (C++ puro). Devuelve caras proyectadas, de atras hacia delante.
#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>
namespace cat3d {
struct V { float x, y, z; };
inline V operator-(V a, V b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
inline V operator+(V a, V b) { return {a.x+b.x, a.y+b.y, a.z+b.z}; }
inline V operator*(V a, float k) { return {a.x*k, a.y*k, a.z*k}; }
struct Face { float x[4], y[4], depth; uint32_t color; int key; bool edge; };
struct Scene {
  std::vector<Face> f; float cy, sy, cp, sp, zoom;
  V view(V p) const { p.y -= 75; const float x = p.x*cy + p.z*sy, z = -p.x*sy + p.z*cy; return { x, p.y*cp - z*sp, p.y*sp + z*cp }; }
  void quad(V a, V b, V c, V d, uint32_t col, float bias = 0, int key = -1, bool edge = false, bool flat = false) {
    const V p[4] = { view(a), view(b), view(c), view(d) };
    const V u = p[2]-p[0], w = p[3]-p[1];
    const V n = { u.y*w.z-u.z*w.y, u.z*w.x-u.x*w.z, u.x*w.y-u.y*w.x };
    const float len = std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
    if (len < 1e-4f || n.z <= 0) return;
    const float lam = std::max(0.f, (-.4f*n.x + .6f*n.y + .7f*n.z) / len);
    const float light = flat ? 1.f : .72f + .34f*lam, shine = flat ? 0.f : 38.f * std::pow(lam, 8.f);
    Face o; o.depth = bias; o.key = key; o.edge = edge;
    for (int i = 0; i < 4; ++i) {
      const float k = zoom * 600.f / (600.f - p[i].z);
      o.x[i] = 570 + p[i].x*k; o.y[i] = 305 - p[i].y*k; o.depth += p[i].z * .25f;
    }
    auto ch = [&](int s) { return (uint32_t)std::min(255.f, ((col >> s) & 255) * light + shine) << s; };
    o.color = 0xff000000u | ch(16) | ch(8) | ch(0);
    f.push_back(o);
  }
  // outline: una "cascara" oscura detras de todo dibuja el contorno de crayon
  void ball(V c, V r, uint32_t col, float bias = 0, int lat = 12, int lon = 18, bool outline = false) {
    for (int pass = outline ? 0 : 1; pass < 2; ++pass) {
      const V s = pass ? r : r + V{2.6f,2.6f,2.6f};
      const int la = pass ? lat : 7, lo = pass ? lon : 12;
      auto at = [&](int i, int j) {
        const float a = -1.5708f + 3.14159f*i/la, b = 6.28318f*j/lo;
        return V{ c.x + s.x*std::cos(a)*std::sin(b), c.y + s.y*std::sin(a), c.z + s.z*std::cos(a)*std::cos(b) };
      };
      for (int i = 0; i < la; ++i) for (int j = 0; j < lo; ++j)
        quad(at(i,j), at(i,j+1), at(i+1,j+1), at(i+1,j), pass ? col : 0x0e0b10, pass ? bias : -10000.f, -1, false, !pass);
    }
  }
  void cone(V c, float r, V tip, uint32_t col, float bias) {
    for (int j = 0; j < 14; ++j) {
      const float a = .4488f*j, b = .4488f*(j+1);
      quad({c.x+r*std::sin(a), c.y, c.z+r*.55f*std::cos(a)}, {c.x+r*std::sin(b), c.y, c.z+r*.55f*std::cos(b)}, tip, tip, col, bias);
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
  const uint32_t fur = 0x35313a, white = 0xf7f3ee, pink = 0xf4a9ba, ink = 0x151216;
  const float beat = t * 6.f, jump = anim == 2 ? std::max(0.f, std::sin(beat*.8f)) : 0.f;
  const float squash = anim == 2 ? (std::sin(beat*.8f) < 0 ? -std::sin(beat*.8f)*.12f : -jump*.07f) : std::sin(t*(anim == 3 ? 1.6f : 2.4f))*.025f;
  const float hop = jump*38, sway = anim == 1 ? std::sin(beat)*10 : std::sin(t*1.3f)*1.5f, x = -62;
  const float roll = anim == 1 ? std::sin(beat)*.2f : anim == 3 ? .3f : std::sin(t*.9f)*.05f;
  const float bob = anim == 1 ? std::abs(std::sin(beat))*6 : anim == 3 ? -20.f : press*std::abs(std::sin(beat))*4;
  s.ball({x+sway*.4f, 44+hop, 0}, {35*(1+squash), 46*(1-squash), 33*(1+squash)}, fur, 0, 12, 18, true);
  s.ball({x+sway*.5f+17, 47+hop, 10}, {21, 30*(1-squash), 24}, white, 4);
  for (float z : {-27.f, 27.f}) {
    s.ball({x+3, 19+hop*.8f, z}, {26, 20, 15}, fur, 2, 9, 14, true);
    s.ball({x+28, 8+hop*.6f, z*1.05f}, {15, 8, 11}, white, 3, 8, 12, true);
  }
  for (int i = 0; i < 26; ++i) {  // cola
    const float a = i/25.f, wag = std::sin(t*(anim == 3 ? .8f : 3.f) - a*2.5f) * a * 18;
    s.ball({x-28-std::sin(a*2.7f)*40, 14+hop+a*a*78, -8+wag}, {10-a*3,10-a*3,10-a*3}, i > 22 ? white : fur, 0, 6, 9, true);
  }
  for (int side = 0; side < 2; ++side) {  // brazos y patitas
    const float z = side ? 20.f : -20.f, wave = std::sin(beat*1.6f + side*3.14159f);
    const float tap = anim == 3 ? 0 : anim == 2 ? jump*48 : anim == 1 ? std::max(0.f, wave)*30 : press*std::max(0.f, wave)*17;
    const float low = anim == 3 ? -12.f : 0.f;
    for (int i = 0; i < 12; ++i) { const float a = i/12.f, r = 12 - a*3; s.ball({x+14+a*60, 70+hop-a*16+(tap+low)*a*a, z*(1.15f-a*.15f)}, {r,r,r}, fur, 2+a, 6, 9, true); }
    const V paw = {x+78, 53+hop+tap+low, z};
    s.ball(paw, {13, 9, 11}, white, 6, 8, 12, true);
    for (float o : {-4.f, 4.f}) s.ball(paw + V{11.5f, -1, o}, {1.6f,4,.8f}, ink, 9, 4, 6);
  }
  const V h = { x+8+sway, 126+hop*1.1f+bob-squash*60, 6 };
  auto H = [&](float dx, float dy, float dz) { return V{ h.x + dx*std::cos(roll) - dy*std::sin(roll), h.y + dx*std::sin(roll) + dy*std::cos(roll), h.z + dz }; };
  s.ball(h, {49, 41, 40}, fur, 0, 16, 24, true);
  const bool open = anim == 2 || (anim == 0 && std::fmod(t, 5.f) > 4.2f);
  const float twitch = std::fmod(t, 3.f) < .25f ? 5.f : 0.f;
  for (float d : {-1.f, 1.f}) {
    s.cone(H(d*29, 24, 0), 21, H(d*(43 + (d > 0 ? twitch : 0)), 70, 0), fur, 1);
    s.cone(H(d*30, 33, 10), 10, H(d*39, 60, 9), pink, 9);
    s.ball(H(d*25, -13, 31), {10, 6, 5}, 0xc98392, 8, 6, 10);  // mejillas
    if (open) {
      s.ball(H(d*19, 3, 36), {9, 11, 6}, 0xf2d46b, 14, 8, 12);
      s.ball(H(d*19, 3, 41), {5, 8, 3}, ink, 15, 7, 10);
      s.ball(H(d*19-2, 7, 44), {2.2f, 2.2f, 1}, 0xffffff, 17, 5, 7);
    } else for (int i = -4; i <= 4; ++i) { const float u = i/4.f; s.ball(H(d*19+u*10, 2-5*(1-u*u), 38), {2,1.9f,2}, white, 14, 4, 6); }
    for (int w = 0; w < 3; ++w) for (int i = 0; i < 9; ++i)
      s.ball(H(d*(32+i*3.6f), -9-w*6+i*(.9f - w*.9f), 34-i), {2.4f,.6f,.6f}, 0xe6e2de, 12, 3, 5);
    s.ball(H(d*5.5f, -16, 37), {7.5f, 6, 5}, white, 13, 7, 10);  // hocico
  }
  s.ball(H(0, -9, 43), {5.5f, 3.8f, 3.5f}, pink, 18, 6, 9);
  if (anim == 2 || (press > 0 && anim == 1)) s.ball(H(0, -23, 39), {5, 5, 3}, 0x8a3a4c, 19, 6, 9);
  for (int i = 0; i < 26; ++i) { const float a = .2417f*i; s.ball({x+8+sway*.7f+31*std::sin(a), 89+hop+bob*.4f, 5+29*std::cos(a)}, {6,4.5f,6}, pink, 5, 5, 7); }
  s.ball({x+8+sway*.7f, 79+hop+bob*.3f, 39}, {7,7,4}, 0xf3c74f, 16, 8, 10);
  // piano
  s.box({50,0,-66}, {92,66,66}, 0xe98fa0);
  s.box({52,66,-62}, {90,70,62}, 0xf6b9c6, 1);
  s.box({10,30,-66}, {48,38,66}, 0x8a5560);
  for (float z : {-62.f, 54.f}) s.box({14,0,z}, {24,30,z+8}, 0x3a3236);
  static const int semi[] = {0,2,4,5,7,9,11,12};
  for (int i = 0; i < 8; ++i) {
    const float z = 62 - i*15.5f; const int n = 60 + semi[i];
    s.box({10,38,z-14.6f}, {48, playing == n ? 41.f : 44.f, z}, playing == n ? 0xc3a6e8 : white, 2, n);
    if (i != 2 && i != 6 && i != 7) s.box({24,44,z-20.f}, {48,50,z-11.f}, playing == n+1 ? 0xa98fd0 : ink, 7, n+1);
  }
  for (float z : {-72.f, 64.f}) s.box({8,30,z}, {92,45,z+8}, 0xf2a7b8, 3);
  std::sort(s.f.begin(), s.f.end(), [](const Face& a, const Face& b) { return a.depth < b.depth; });
  return s.f;
}
}
