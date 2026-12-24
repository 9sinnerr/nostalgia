// Rellena caras directamente en memoria (mucho mas rapido que usar Path por cada cara)
#pragma once
#include "Cat3D.h"
namespace raster {
inline void quad(uint32_t* buf, int w, int h, const float* x, const float* y, uint32_t col) {
  float lo = y[0], hi = y[0];
  for (int i = 1; i < 4; ++i) { lo = std::min(lo, y[i]); hi = std::max(hi, y[i]); }
  const int y0 = std::max(0, (int)std::ceil(lo - .5f)), y1 = std::min(h - 1, (int)std::floor(hi - .5f));
  for (int row = y0; row <= y1; ++row) {
    const float cy = (float)row + .5f; float a = 1e9f, b = -1e9f;
    for (int i = 0; i < 4; ++i) {
      const int j = (i + 1) & 3;
      if ((y[i] <= cy && y[j] >= cy) || (y[j] <= cy && y[i] >= cy)) {
        if (std::abs(y[j] - y[i]) < 1e-4f) continue;
        const float px = x[i] + (x[j] - x[i]) * (cy - y[i]) / (y[j] - y[i]); a = std::min(a, px); b = std::max(b, px);
      }
    }
    const int xa = std::max(0, (int)std::floor(a)), xb = std::min(w - 1, (int)std::ceil(b) - 1);
    if (xb >= xa) std::fill(buf + (size_t)row * w + xa, buf + (size_t)row * w + xb + 1, col);
  }
}
// big: buffer de doble tamano. (ox, oy): esquina del escenario. k: pixeles por unidad (ya duplicado)
inline void scene(uint32_t* big, int w, int h, const std::vector<cat3d::Face>& faces, float ox, float oy, float k) {
  std::fill(big, big + (size_t)w * h, 0u);
  for (auto& f : faces) {
    float x[4], y[4];
    for (int i = 0; i < 4; ++i) { x[i] = (f.x[i] - ox) * k; y[i] = (f.y[i] - oy) * k; }
    quad(big, w, h, x, y, f.color);
    if (f.edge) for (int i = 0; i < 4; ++i) {
      const int j = (i + 1) & 3; const float dx = x[j] - x[i], dy = y[j] - y[i], n = std::sqrt(dx*dx + dy*dy) + 1e-4f;
      const float ex = -dy / n * 1.2f, ey = dx / n * 1.2f;
      const float lx[4] = {x[i]+ex, x[j]+ex, x[j]-ex, x[i]-ex}, ly[4] = {y[i]+ey, y[j]+ey, y[j]-ey, y[i]-ey};
      quad(big, w, h, lx, ly, 0xff2a2226u);
    }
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
