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
struct Face { float x[4], y[4], z[4], depth; uint32_t c[4]; int key, obj; bool edge; };
// objetos del jardin: 0 gato, 1 piano, 2 margarita, 3 lirio, 4 nube
struct Item { int type; float x, z; };
inline std::vector<Item> garden() {
  return { {0,0,0}, {1,0,0}, {3,-150,-70}, {3,135,-85}, {3,150,60}, {2,-140,60}, {2,-95,95}, {2,-10,105},
           {2,75,100}, {2,40,-95}, {2,-60,-100}, {4,-150,-120}, {4,120,-130} };
}
struct Scene {
  std::vector<Face> f; float cy, sy, cp, sp, zoom;
  V off {0,0,0}; int obj = -1; float spin = 0; uint32_t (*paint)(float, float, uint32_t) = nullptr;  // manchas segun la posicion
  V view(V p) const { p.y -= 75; const float x = p.x*cy + p.z*sy, z = -p.x*sy + p.z*cy; return { x, p.y*cp - z*sp, p.y*sp + z*cp }; }
  // cols/nor: color y normal por vertice (sombreado suave); sin ellos la cara es plana
  void quad(V a, V b, V c, V d, uint32_t col, float bias = 0, int key = -1, bool edge = false, bool flat = false,
            const V* nor = nullptr, const uint32_t* cols = nullptr) {
    auto place = [&](V q) {
      if (spin != 0) { const float dx = q.x + 62, c0 = std::cos(spin), s0 = std::sin(spin), z = q.z; q.x = -62 + dx*c0 + z*s0; q.z = -dx*s0 + z*c0; }
      return view(q + off);
    };
    const V w3[4] = { a, b, c, d };
    const V p[4] = { place(a), place(b), place(c), place(d) };
    const V u = p[2]-p[0], w = p[3]-p[1];
    const V fn = { u.y*w.z-u.z*w.y, u.z*w.x-u.x*w.z, u.x*w.y-u.y*w.x };
    if (fn.x*fn.x+fn.y*fn.y+fn.z*fn.z < 1e-8f || fn.z <= 0) return;
    Face o; o.depth = bias; o.key = key; o.obj = obj; o.edge = edge;
    for (int i = 0; i < 4; ++i) {
      const V n = nor ? place(w3[i] + nor[i]) - p[i] : fn;
      const float len = std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z) + 1e-6f;
      const float lam = std::max(0.f, (-.4f*n.x + .6f*n.y + .7f*n.z) / len), rim = std::max(0.f, 1.f - std::abs(n.z)/len);
      const float light = flat ? 1.f : .64f + .44f*lam, add = flat ? 0.f : 30.f*std::pow(lam, 12.f) + 26.f*rim*rim*rim;
      const uint32_t base = cols ? cols[i] : col;
      auto ch = [&](int sh) { return (uint32_t)std::min(255.f, ((base >> sh) & 255) * light + add) << sh; };
      o.c[i] = 0xff000000u | ch(16) | ch(8) | ch(0);
      const float k = zoom * 600.f / (600.f - p[i].z);
      o.x[i] = 570 + p[i].x*k; o.y[i] = 305 - p[i].y*k; o.z[i] = p[i].z + std::max(0.f, bias)*.02f; o.depth += p[i].z * .25f;
    }
    f.push_back(o);
  }
  void ball(V c, V r, uint32_t col, float bias = 0, int lat = 12, int lon = 18, bool = false) {
    auto at = [&](int i, int j, V& n, uint32_t& k) {
      const float a = -1.5708f + 3.14159f*i/lat, b = 6.28318f*j/lon;
      const V d { std::cos(a)*std::sin(b), std::sin(a), std::cos(a)*std::cos(b) };
      n = { d.x/r.x, d.y/r.y, d.z/r.z }; n = n * (1.f / std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z));
      k = paint ? paint(a, b, col) : col;
      return V{ c.x + r.x*d.x, c.y + r.y*d.y, c.z + r.z*d.z };
    };
    for (int i = 0; i < lat; ++i) for (int j = 0; j < lon; ++j) {
      V n[4]; uint32_t k[4];
      const V p0 = at(i,j,n[0],k[0]), p1 = at(i,j+1,n[1],k[1]), p2 = at(i+1,j+1,n[2],k[2]), p3 = at(i+1,j,n[3],k[3]);
      quad(p0, p1, p2, p3, col, bias, -1, false, false, n, k);
    }
  }
  // puntos de control, medio ancho, medio grosor y color; square < 1 = seccion mas cuadrada
  struct Ring { V c; float a, b; uint32_t col; };
  void loft(const std::vector<Ring>& k, float bias, float square = 1.f, bool outline = true) {
    std::vector<Ring> r;
    for (size_t i = 0; i + 1 < k.size(); ++i) {  // curva suave (Catmull-Rom)
      const Ring &p0 = k[i ? i-1 : 0], &p1 = k[i], &p2 = k[i+1], &p3 = k[std::min(i+2, k.size()-1)];
      for (int n = 0; n < 4; ++n) {
        const float t = n/4.f, t2 = t*t, t3 = t2*t;
        const V c = (p1.c*2 + (p2.c-p0.c)*t + (p0.c*2 - p1.c*5 + p2.c*4 - p3.c)*t2 + (p1.c*3 - p0.c - p2.c*3 + p3.c)*t3) * .5f;
        r.push_back({c, p1.a + (p2.a-p1.a)*t, p1.b + (p2.b-p1.b)*t, t < .5f ? p1.col : p2.col});
      }
    }
    r.push_back(k.back());
    (void)outline;
      auto at = [&](int i, int j) {
        const V t = r[(size_t)std::min(i+1, (int)r.size()-1)].c - r[(size_t)std::max(i-1, 0)].c;
        V side { t.y, -t.x, 0 }; float l = std::sqrt(side.x*side.x + side.y*side.y);
        if (l < .35f * std::abs(t.z) + 1e-3f) { side = {1,0,0}; l = 1; }
        side = side * (1.f/l);
        V up { side.y*t.z - side.z*t.y, side.z*t.x - side.x*t.z, side.x*t.y - side.y*t.x };
        up = up * (1.f / (std::sqrt(up.x*up.x + up.y*up.y + up.z*up.z) + 1e-5f));
        const float g = 6.28318f*j/14, c0 = std::cos(g), s0 = std::sin(g);
        const float cs = std::copysign(std::pow(std::abs(c0), square), c0), sn = std::copysign(std::pow(std::abs(s0), square), s0);
        return r[(size_t)i].c + side * (r[(size_t)i].a*cs) + up * (r[(size_t)i].b*sn);
      };
      for (int i = 0; i + 1 < (int)r.size(); ++i) for (int j = 0; j < 14; ++j) {
        const V p[4] = { at(i,j), at(i+1,j), at(i+1,j+1), at(i,j+1) };
        const V m0 = r[(size_t)i].c, m1 = r[(size_t)i+1].c;
        V n[4] = { p[0]-m0, p[1]-m1, p[2]-m1, p[3]-m0 };
        const uint32_t c0 = r[(size_t)i].col, c1 = r[(size_t)i+1].col, k[4] = { c0, c1, c1, c0 };
        quad(p[0], p[1], p[2], p[3], c0, bias, -1, false, false, n, k);
      }
  }
  void cone(V c, float r, V tip, uint32_t col, float bias) {
    for (int j = 0; j < 14; ++j) {
      const float a = .4488f*j, b = .4488f*(j+1);
      quad({c.x+r*std::sin(a), c.y, c.z+r*.55f*std::cos(a)}, {c.x+r*std::sin(b), c.y, c.z+r*.55f*std::cos(b)}, tip, tip, col, bias);
    }
  }
  void slab(V a, V b, uint32_t col, float bias = 0) {
    const int n = std::max(1, (int)std::ceil((b.z - a.z) / 9.f));
    for (int i = 0; i < n; ++i) box({a.x, a.y, a.z + (b.z-a.z)*i/n}, {b.x, b.y, a.z + (b.z-a.z)*(i+1)/n}, col, bias, -1, false);
  }
  void box(V a, V b, uint32_t col, float bias = 0, int key = -1, bool edge = true) {
    auto P = [&](int i, int j, int k) { return V{ i ? b.x : a.x, j ? b.y : a.y, k ? b.z : a.z }; };
    quad(P(0,0,1),P(1,0,1),P(1,1,1),P(0,1,1), col,bias,key,edge); quad(P(1,0,0),P(0,0,0),P(0,1,0),P(1,1,0), col,bias,key,edge);
    quad(P(1,0,1),P(1,0,0),P(1,1,0),P(1,1,1), col,bias,key,edge); quad(P(0,0,0),P(0,0,1),P(0,1,1),P(0,1,0), col,bias,key,edge);
    quad(P(0,1,1),P(1,1,1),P(1,1,0),P(0,1,0), col,bias,key,edge); quad(P(0,0,0),P(1,0,0),P(1,0,1),P(0,0,1), col,bias,key,edge);
  }
};
// manchas del beagle: silla negra en el lomo, raya blanca en la frente
inline uint32_t bib(float a, float b, uint32_t col) {
  const float x = std::sin(b - .5f), y = std::sin(a);
  return std::cos(b - .5f) > 0 && x*x/.2f + (y-.05f)*(y-.05f)/.55f < 1.f ? 0xfaf4ea : col;
}
inline uint32_t saddle(float a, float b, uint32_t col) { return std::cos(b) < .35f && std::sin(a) > -.45f ? 0x2b2321 : bib(a, b, col); }
inline uint32_t blaze(float a, float b, uint32_t col) {
  const float x = std::abs(std::sin(b)*std::cos(a)), y = std::sin(a);
  if (std::cos(b) <= 0) return col;
  return x < (y > .45f ? .085f : .13f + std::max(0.f, .2f - y)*.5f) ? 0xfaf4ea : col;
}
inline void disc(Scene& s, float y, float rx, float rz, uint32_t col, float bias) {
  for (int i = 0; i < 20; ++i) {
    const float a = .31416f*i, b = .31416f*(i+1);
    s.quad({0,y,0}, {rx*std::sin(a),y,rz*std::cos(a)}, {rx*std::sin(b),y,rz*std::cos(b)}, {0,y,0}, col, bias, -1, false, true);
  }
}
inline void both(Scene& s, V a, V b, V c, V d, uint32_t col, float bias) { s.quad(a,b,c,d,col,bias); s.quad(d,c,b,a,col,bias); }
inline void flower(Scene& s, int type, float t) {
  if (type == 4) {  // nube
    const V c { std::sin(std::floor(t*8.f)/8.f*.35f + s.off.x*.02f)*9.f, 190, 0 };
    s.ball(c, {30,17,14}, 0xffffff, 0, 7, 10); s.ball(c + V{26,-4,0}, {22,13,12}, 0xf4fbff, 0, 6, 9); s.ball(c + V{-25,-5,0}, {20,12,12}, 0xf4fbff, 0, 6, 9);
    return;
  }
  const bool lily = type == 3;
  disc(s, .5f, lily ? 24.f : 11.f, lily ? 17.f : 8.f, 0x8cc95c, -15000);
  const float wt = std::floor(t*8.f)/8.f;  // viento a 8 pasos por segundo: barato
  const float w = (std::sin(wt*2.1f + s.off.x*.035f) + .4f*std::sin(wt*5.3f + s.off.z*.05f)) * (lily ? 6.f : 3.5f);
  const float h = lily ? 54.f : 20.f;
  both(s, {-2,0,0}, {2,0,0}, {w+2,h,0}, {w-2,h,0}, 0x5f9e3e, 0);
  const V c { w, h, 2 };
  const int n = lily ? 6 : 8; const float len = lily ? 36.f : 13.f, wid = lily ? 12.f : 5.f;
  for (int i = 0; i < n; ++i) {
    const float a = 6.28318f*i/n;
    auto at = [&](float r, float side, float fwd) { return c + V{ std::cos(a)*r - std::sin(a)*side, std::sin(a)*r*.85f + std::cos(a)*side, fwd + std::sin(a)*r*-.3f }; };
    const uint32_t col = lily ? (i % 2 ? 0xf7b9c8 : 0xf29ab0) : 0xffffff;
    both(s, c, at(len*.55f, wid, 5), at(len, 0, lily ? 2.f : 6.f), at(len*.55f, -wid, 5), col, 0);
    if (lily) { both(s, at(3,1.4f,8), at(len*.7f,.4f,8), at(len*.7f,-.4f,8), at(3,-1.4f,8), 0xd95a7c, 1); s.ball(at(len*.45f, 7, 13), {2.4f,2.4f,2.4f}, 0xa4561f, 3, 4, 6); }
  }
  s.ball(c + V{0,0,6}, lily ? V{6,6,5} : V{5.5f,5.5f,4}, lily ? 0xcfe08a : 0xffd45e, 4, 6, 9);
}
// anim: 0 toca, 1 baila, 2 salta, 3 duerme, 4 saluda, 5 gira, 6 rock, 7 estira, 8 amor, 9 mariposa, 10 maulla, 11 camina
inline std::vector<Face> build(float yaw, float pitch, float zoom, float t, int anim, float press, int playing, const std::vector<Item>& items, bool dog = false) {
  Scene s; s.f.reserve(9000); s.cy = std::cos(yaw); s.sy = std::sin(yaw); s.cp = std::cos(pitch); s.sp = std::sin(pitch); s.zoom = zoom;
  const uint32_t fur = dog ? 0xa8602f : 0x35313a, white = 0xf7f3ee, pink = 0xf4a9ba, ink = 0x151216;
  const float beat = t * 6.f, jump = anim == 2 ? std::max(0.f, std::sin(beat*.8f)) : 0.f;
  const float squash = anim == 7 ? -.11f*(1.f + std::sin(t*2)) : anim == 2 ? (std::sin(beat*.8f) < 0 ? -std::sin(beat*.8f)*.12f : -jump*.07f) : std::sin(t*(anim == 3 ? 1.6f : 2.4f))*.025f;
  const float hop = jump*38, sway = anim == 1 ? std::sin(beat)*10 : anim == 8 ? std::sin(t*2.5f)*12 : std::sin(t*1.3f)*1.5f, x = -62;
  const float roll = anim == 8 ? std::sin(t*2.5f)*.28f : anim == 9 ? std::sin(t*1.7f)*.3f : anim == 4 ? .16f : anim == 1 ? std::sin(beat)*.2f : anim == 3 ? .3f : std::sin(t*.9f)*.05f;
  const float bob = anim == 6 ? -std::abs(std::sin(beat*1.3f))*22 : anim == 10 ? 8.f : anim == 11 ? std::abs(std::sin(beat))*7 : anim == 1 ? std::abs(std::sin(beat))*6 : anim == 3 ? -20.f : press*std::abs(std::sin(beat))*4;
  disc(s, -2, 270, 165, 0xb9ee86, -30000);
  disc(s, -1.5f, 215, 128, 0xc6f395, -29000);
  for (size_t i = 2; i < items.size(); ++i) { s.off = {items[i].x, 0, items[i].z}; s.obj = (int)i; flower(s, items[i].type, t); }
  s.off = { items[0].x + (anim == 11 ? std::sin(t*1.5f)*55 : 0.f), 0, items[0].z }; s.obj = 0;
  disc(s, 1, 62, 42, 0x93cf62, -14000);
  s.spin = anim == 5 ? std::fmod(t*3.f, 6.28318f) : 0.f;
  s.paint = dog ? saddle : bib;
  s.ball({x+sway*.4f, 44+hop, 0}, {35*(1+squash), 46*(1-squash), 33*(1+squash)}, fur, 0, 22, 32, true);
  s.paint = nullptr;
  for (float z : {-27.f, 27.f}) {
    const float step = anim == 11 ? std::max(0.f, std::sin(beat + (z > 0 ? 3.14159f : 0.f)))*12 : 0.f;
    s.ball({x+3, 19+hop*.8f+step, z}, {26, 20, 15}, fur, 2, 9, 14, true);
    s.ball({x+28, 8+hop*.6f+step, z*1.05f}, {15, 8, 11}, white, 3, 8, 12, true);
  }
  if (!dog) {
    const float wag = std::sin(t*(anim == 3 ? .8f : 3.f)) * 16;
    s.loft({ {{x-24, 16+hop, -10}, 10, 10, fur}, {{x-58, 20+hop, -10}, 9, 9, fur}, {{x-70+wag*.3f, 46+hop, -8}, 8, 8, fur},
             {{x-62+wag*.7f, 72+hop, -8}, 7.5f, 7.5f, fur}, {{x-50+wag, 88+hop, -8}, 6.5f, 6.5f, white}, {{x-44+wag, 92+hop, -8}, 2, 2, white} }, 0);
  }
  if (dog) {  // cola de beagle: parada, con la punta blanca
    const float wag = std::sin(t*(anim == 3 ? 1.f : 9.f)) * (anim == 3 ? 3.f : 13.f), bx = x - 26, by = 24 + hop;
    s.loft({ {{bx, by, -12}, 10, 10, 0x2b2321}, {{bx-30, by+8, -12}, 8.5f, 8.5f, 0x2b2321}, {{bx-46+wag*.3f, by+34, -10}, 8, 8, 0xa8602f},
             {{bx-46+wag*.7f, by+62, -8}, 7, 7, 0xfaf4ea}, {{bx-40+wag, by+84, -8}, 2.5f, 2.5f, 0xfaf4ea} }, 0);
  }
  for (int side = 0; side < 2; ++side) {  // brazos y patitas
    const float z = side ? 20.f : -20.f, wave = std::sin(beat*1.6f + side*3.14159f);
    const float tap = anim == 3 ? 0 : anim == 2 ? jump*48 : anim == 1 ? std::max(0.f, wave)*30 : press*std::max(0.f, wave)*17;
    float low = anim == 3 ? -12.f : anim == 7 ? 75.f*(1.f + std::sin(t*2))*.5f : anim == 6 ? std::max(0.f, wave)*30 : 0.f;
    if (anim == 4 && side) low = 78 + std::sin(t*11)*10;
    if (anim == 9 && side) low = 45 + std::sin(t*5)*30;
    if (dog) s.loft({ {{x+10, 74+hop, z*1.2f}, 14, 14, 0xa8602f}, {{x+34, 66+hop+(tap+low)*.1f, z*1.15f}, 11.5f, 11.5f, 0xa8602f},
                      {{x+56, 56+hop+(tap+low)*.45f, z}, 9.5f, 9.5f, 0xfaf4ea}, {{x+74, 54+hop+(tap+low)*.93f, z}, 9, 9, 0xfaf4ea} }, 3);
    else s.loft({ {{x+12, 72+hop, z*1.2f}, 13, 13, fur}, {{x+40, 62+hop+(tap+low)*.25f, z*1.1f}, 10, 10, fur}, {{x+74, 54+hop+(tap+low)*.93f, z}, 9, 9, fur} }, 3);
    const V paw = {x+78, 53+hop+tap+low, z};
    s.ball(paw, {13, 9, 11}, white, 6, 8, 12, true);
    for (float o : {-4.f, 4.f}) s.ball(paw + V{11.5f, -1, o}, {1.6f,4,.8f}, ink, 9, 4, 6);
  }
  const V h = { x+8+sway, 126+hop*1.1f+bob-squash*60, 6 };
  auto H = [&](float dx, float dy, float dz) { return V{ h.x + dx*std::cos(roll) - dy*std::sin(roll), h.y + dx*std::sin(roll) + dy*std::cos(roll), h.z + dz }; };
  if (dog) {
    const uint32_t tan = 0xb4692f, cream = 0xfaf4ea;
    s.loft({ {{x+6+sway*.6f, 78+hop, 2}, 27, 24, tan}, {{h.x, h.y-24, 4}, 24, 22, tan} }, 1, 1.f, false);  // cuello
    s.paint = blaze; s.ball(h, {39, 39, 35}, tan, 2, 36, 84); s.paint = nullptr;
    const float flap = (anim == 6 || anim == 2) ? std::abs(std::sin(beat*1.3f))*24 : anim == 1 ? std::sin(beat)*10 : std::sin(t*1.4f)*1.5f;
    for (float d : {-1.f, 1.f})  // orejas largas, lisas y redondeadas
      s.loft({ {H(d*25, 27, 4), 5, 4, 0x9c5526}, {H(d*40, 21, 8), 11, 5.5f, 0x93501f}, {H(d*(47+flap*.3f), -2+flap*.2f, 12), 15, 5, 0x8b481c},
               {H(d*(47+flap*.7f), -28+flap*.6f, 15), 17, 5, 0x84431a}, {H(d*(43+flap), -46+flap, 17), 12, 4.5f, 0x84431a}, {H(d*(41+flap), -52+flap, 17), 2, 2, 0x84431a} }, 24);
    const bool mouth = anim == 2 || anim == 4 || (anim == 10 && std::sin(t*7) > 0) || (press > 0 && anim == 1);
    const float jaw = mouth ? -9.f : 0.f;
    s.loft({ {H(0,-24+jaw,22), 16, 8, cream}, {H(0,-26+jaw,40), 13, 7, cream}, {H(0,-25+jaw,50), 7, 4, cream} }, 27, .8f);  // mandibula
    if (mouth) { s.ball(H(0,-26,43), {10,6,7}, 0x4a1820, 30, 7, 10); s.ball(H(0,-31,48), {6,8,3}, 0xee7a90, 36, 7, 9); }
    s.loft({ {H(0,-7,22), 21, 17, cream}, {H(0,-11,38), 18, 14, cream}, {H(0,-12,50), 16, 12.5f, cream}, {H(0,-12,56), 9, 8, cream} }, 32, .72f);  // hocico
    s.ball(H(0,-4,57), {11, 7.5f, 6.5f}, 0x231b1c, 40, 10, 14);  // nariz
    for (float d : {-1.f, 1.f}) {
      s.ball(H(d*4.8f,-5.5f,62.5f), {2.6f,2.2f,1.2f}, 0x050304, 44, 5, 8);  // fosas
      s.ball(H(d*9.5f,-18,50), {8.5f,7,7}, cream, 34, 8, 11);  // belfos
      for (int i = 0; i < 3; ++i) s.ball(H(d*(7+i*3.2f), -15-(i%2)*4.f, 57-i*1.2f), {.9f,.9f,.9f}, 0x8a6650, 46, 3, 5);
      if (anim == 3 || anim == 8 || anim == 6) for (int i = -4; i <= 4; ++i) { const float u = i/4.f; s.ball(H(d*17+u*8.5f, 9-4*(1-u*u), 33), {1.8f,1.6f,2}, ink, 30, 4, 6); }
      else {
        s.ball(H(d*17, 8.5f, 30), {9, 7, 5}, 0x3a1f12, 26, 8, 12);      // contorno del ojo
        s.ball(H(d*16.8f, 8, 33), {6.8f, 5.8f, 3.5f}, 0x6b3416, 28, 8, 12);
        s.ball(H(d*16.5f, 8, 35.5f), {3.8f, 4, 2}, 0x120806, 30, 6, 9);
        s.ball(H(d*16.5f-2.2f, 10.5f, 38), {1.7f,1.7f,1}, 0xffffff, 34, 5, 7);
      }
    }
    for (float d : {-1.f, 1.f}) s.ball(H(d*27,-8,27), {7.5f,4.5f,3}, 0xe58a7e, 25, 6, 10);  // rubor
    s.ball(H(-4,-1,63), {3,1.6f,1}, 0x9a8a8c, 48, 4, 7);                                   // brillo de la nariz
    if (press > 0 && !mouth) s.ball(H(0,-25,54), {4.5f,5,2.5f}, 0xee7a90, 45, 6, 8);        // lengua
    s.loft({ {H(0,-10,60), 1, 1, 0x3a2a26}, {H(0,-19,57), 1, 1, 0x3a2a26} }, 47, 1.f, false);  // linea de la boca
  } else {
  s.ball(h, {49, 41, 40}, fur, 0, 24, 36);
  const bool open = anim == 2 || anim == 4 || anim == 9 || anim == 5 || (anim == 0 && std::fmod(t, 5.f) > 4.2f);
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
  if (anim == 2 || (anim == 10 && std::sin(t*5) > 0) || (press > 0 && anim == 1)) s.ball(H(0, -23, 39), {5, 5, 3}, 0x8a3a4c, 19, 6, 9);
  }
  {
    std::vector<Scene::Ring> c;
    for (int i = 0; i <= 12; ++i) { const float g = -1.9f + .3167f*i; c.push_back({{x+8+sway*.7f+30*std::sin(g), 89+hop+bob*.4f-6*std::cos(g), 6+31*std::cos(g)}, 4.5f, 4.5f, dog ? 0x3f8fd8u : pink}); }
    s.loft(c, 24, 1.f, false);
  }
  s.ball({x+8+sway*.7f, 79+hop+bob*.3f, 39}, {7,7,4}, 0xf3c74f, 16, 8, 10);
  s.spin = 0;
  if (anim == 9) {  // mariposa
    const V m { x + 75 + std::sin(t*1.7f)*55, 150 + std::sin(t*3.1f)*28, 45 };
    const float fl = std::abs(std::sin(t*14))*14 + 3;
    for (float d : {-1.f, 1.f}) both(s, m, m + V{d*fl,13,4}, m + V{d*fl*1.4f,0,8}, m + V{d*fl*.8f,-10,4}, 0x8fc4ff, 30);
  }
  // piano
  s.off = {items[1].x, 0, items[1].z}; s.obj = 1;
  disc(s, 1, 65, 82, 0x93cf62, -14000);
  s.slab({50,0,-55}, {76,56,55}, 0xe98fa0);
  s.slab({48,56,-57}, {78,61,57}, 0xffc3cf, 1);
  s.slab({12,31,-55}, {50,37,55}, 0x9a5f6c, -3);
  for (float z : {-52.f, 46.f}) s.box({16,0,z}, {23,31,z+6}, 0x4a3a40);
  static const int semi[] = {0,2,4,5,7,9,11,12};
  for (int i = 0; i < 8; ++i) {
    const float z = 52 - i*13.f; const int n = 60 + semi[i];
    s.box({6,37,z-12.2f}, {50, playing == n ? 40.f : 43.f, z}, playing == n ? 0xc3a6e8 : white, 2, n);
    if (i != 2 && i != 6 && i != 7) s.box({27,43,z-17.f}, {50,48,z-9.f}, playing == n+1 ? 0xa98fd0 : ink, 7, n+1);
  }
  for (float z : {-57.f, 52.f}) s.slab({10,31,z}, {50,39,z+5}, 0xf7b9c8, 1);
  std::sort(s.f.begin(), s.f.end(), [](const Face& a, const Face& b) { return a.depth < b.depth; });
  return s.f;
}
}
