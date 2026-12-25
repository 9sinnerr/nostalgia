// Rasterizador propio: profundidad por pixel, sombreado suave y contorno de caricatura
#pragma once
#include "Cat3D.h"
namespace raster {
struct P { float x, y, z, r, g, b; };
inline void triangle(uint32_t* img, float* depth, int w, int h, const P& a, const P& b, const P& c) {
  const float det = (b.x-a.x)*(c.y-a.y) - (c.x-a.x)*(b.y-a.y);
  if (std::abs(det) < 1e-3f) return;
  const float inv = 1.f / det;
  auto grad = [&](float va, float vb, float vc, float& dx, float& dy) {
    dx = ((vb-va)*(c.y-a.y) - (vc-va)*(b.y-a.y)) * inv; dy = ((vc-va)*(b.x-a.x) - (vb-va)*(c.x-a.x)) * inv; };
  float zx, zy, rx, ry, gx, gy, bx, by;
  grad(a.z,b.z,c.z,zx,zy); grad(a.r,b.r,c.r,rx,ry); grad(a.g,b.g,c.g,gx,gy); grad(a.b,b.b,c.b,bx,by);
  const float lo = std::min({a.y,b.y,c.y}), hi = std::max({a.y,b.y,c.y});
  const P* v[3] = {&a,&b,&c};
  for (int row = std::max(0, (int)std::ceil(lo-.5f)); row <= std::min(h-1, (int)std::floor(hi-.5f)); ++row) {
    const float y = row + .5f; float x0 = 1e9f, x1 = -1e9f;
    for (int i = 0; i < 3; ++i) {
      const P &p = *v[i], &q = *v[(i+1)%3];
      if (std::abs(q.y-p.y) > 1e-5f && y >= std::min(p.y,q.y) && y <= std::max(p.y,q.y)) {
        const float x = p.x + (q.x-p.x)*(y-p.y)/(q.y-p.y); x0 = std::min(x0,x); x1 = std::max(x1,x); }
    }
    const int xa = std::max(0, (int)std::ceil(x0-.51f)), xb = std::min(w-1, (int)std::floor(x1-.49f));
    if (xb < xa) continue;
    const float dx = xa + .5f - a.x, dy = y - a.y;
    float z = a.z+zx*dx+zy*dy, r = a.r+rx*dx+ry*dy, g = a.g+gx*dx+gy*dy, bl = a.b+bx*dx+by*dy;
    for (int x = xa, i = row*w+xa; x <= xb; ++x, ++i, z += zx, r += rx, g += gx, bl += bx)
      if (z > depth[i]) {
        depth[i] = z;
        auto u = [](float f) { return (uint32_t)(f < 0 ? 0 : f > 255 ? 255 : f); };
        img[i] = 0xff000000u | (u(r) << 16) | (u(g) << 8) | u(bl);
      }
  }
}
inline void quad(uint32_t* img, float* depth, int w, int h, const P* p) { triangle(img,depth,w,h,p[0],p[1],p[2]); triangle(img,depth,w,h,p[0],p[2],p[3]); }
inline void scene(uint32_t* img, int w, int h, const std::vector<cat3d::Face>& faces, float ox, float oy, float k) {
  static std::vector<float> depth, baseDepth;
  static std::vector<uint32_t> baseImg;
  static double baseKey = 0;
  auto draw = [&](const cat3d::Face& f) {
    P p[4];
    for (int i = 0; i < 4; ++i) p[i] = { (f.x[i]-ox)*k, (f.y[i]-oy)*k, f.z[i], (float)((f.c[i]>>16)&255), (float)((f.c[i]>>8)&255), (float)(f.c[i]&255) };
    quad(img, depth.data(), w, h, p);
    if (f.edge) for (int i = 0; i < 4; ++i) {
      const P &a = p[i], &b = p[(i+1)&3];
      const float dx = b.x-a.x, dy = b.y-a.y, n = std::sqrt(dx*dx+dy*dy) + 1e-4f, ex = -dy/n*1.1f, ey = dx/n*1.1f;
      const P l[4] = { {a.x+ex,a.y+ey,a.z+.7f,42,34,38}, {b.x+ex,b.y+ey,b.z+.7f,42,34,38}, {b.x-ex,b.y-ey,b.z+.7f,42,34,38}, {a.x-ex,a.y-ey,a.z+.7f,42,34,38} };
      quad(img, depth.data(), w, h, l);
    }
  };
  // el escenario (todo menos el animal) solo se redibuja cuando cambia
  double key = w * 3.0 + h * 7.0 + k;
  for (auto& f : faces) if (f.obj != 0) key = key * 1.0000137 + f.x[0] + f.y[0] * 1.7 + f.x[2] * .3 + (f.c[0] & 0xffff) * .001;
  if (key != baseKey || baseImg.size() != (size_t)w*h) {
    depth.assign((size_t)w*h, -1e9f);
    std::fill(img, img + (size_t)w*h, 0u);
    for (auto& f : faces) if (f.obj != 0) draw(f);
    baseImg.assign(img, img + (size_t)w*h); baseDepth = depth; baseKey = key;
  } else {
    depth = baseDepth; std::copy(baseImg.begin(), baseImg.end(), img);
  }
  for (auto& f : faces) if (f.obj == 0) draw(f);
  // contorno: oscurece donde hay un salto de profundidad
  const float jump = 11.f;
  for (int y = 2; y < h-2; ++y)
    for (int x = 2, i = y*w+2; x < w-2; ++x, ++i) {
      const float d = depth[(size_t)i] + jump;
      if (depth[(size_t)i] < -1e8f) continue;
      if (depth[(size_t)i-2] > d || depth[(size_t)i+2] > d || depth[(size_t)(i-2*w)] > d || depth[(size_t)(i+2*w)] > d) img[i] = 0xff1c151bu;
    }
}
// promedia bloques de 2x2 (suavizado de bordes)
inline void half(const uint32_t* a, const uint32_t* b, uint32_t* out, int w) {
  for (int x = 0; x < w; ++x) {
    const uint32_t p = a[2*x], q = a[2*x+1], r = b[2*x], s = b[2*x+1];
    const uint32_t lo = ((p & 0xff00ffu) + (q & 0xff00ffu) + (r & 0xff00ffu) + (s & 0xff00ffu)) >> 2;
    const uint32_t hi = (((p >> 8) & 0xff00ffu) + ((q >> 8) & 0xff00ffu) + ((r >> 8) & 0xff00ffu) + ((s >> 8) & 0xff00ffu)) >> 2;
    out[x] = (lo & 0xff00ffu) | ((hi & 0xff00ffu) << 8);
  }
}
}
