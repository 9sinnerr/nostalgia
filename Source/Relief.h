// Relieve 3D sobre el dibujo del menu: se calcula una sola vez al cargar (pixeles 0xAARRGGBB)
#pragma once
#include <vector>
#include <algorithm>
#include <cstdint>
namespace relief {
inline uint32_t shade(uint32_t p, int d) {
  auto c = [&](int s) { return (uint32_t)std::clamp((int)((p >> s) & 255) + d, 0, 255) << s; };
  return (p & 0xff000000u) | c(16) | c(8) | c(0);
}
inline void apply(uint32_t* px, int w, int h, bool dark) {
  std::vector<uint8_t> ink((size_t)w * h);
  for (size_t i = 0; i < ink.size(); ++i) {
    const int l = (int)(((px[i] >> 16) & 255) + ((px[i] >> 8) & 255) + (px[i] & 255)) / 3;
    ink[i] = dark ? l > 165 : l < 130;
  }
  const std::vector<uint32_t> src(px, px + (size_t)w * h);
  auto at = [&](int x, int y) { return x >= 0 && y >= 0 && x < w && y < h && ink[(size_t)y * w + x]; };
  // letras, iconos y lineas: sombra abajo a la derecha, brillo arriba a la izquierda
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    const size_t i = (size_t)y * w + x;
    if (ink[i]) continue;
    if (at(x-1, y-1) || at(x-2, y-2)) px[i] = shade(src[i], dark ? -28 : -55);
    else if (at(x-3, y-3)) px[i] = shade(src[i], dark ? -14 : -25);
    else if (at(x+1, y+1)) px[i] = shade(src[i], dark ? 30 : 40);
  }
  // paneles y botones: sombra proyectada y bisel
  static const int r[][4] = {{20,145,263,380},{861,140,397,128},{861,277,397,115},{861,402,397,119},{861,530,397,122},{296,478,545,172},
    {10,76,256,50},{266,76,247,50},{513,76,247,50},{760,76,239,50},{999,76,271,50},{30,195,241,41},{35,460,60,55},{113,460,60,55},{1049,409,193,28},{775,595,53,45}};
  auto add = [&](int x, int y, int d) { if (x >= 0 && y >= 0 && x < w && y < h && !ink[(size_t)y * w + x]) px[(size_t)y * w + x] = shade(px[(size_t)y * w + x], d); };
  for (auto& q : r) {
    const int x0 = q[0]*w/1280, y0 = q[1]*h/720, x1 = x0 + q[2]*w/1280, y1 = y0 + q[3]*h/720;
    for (int k = 1; k <= 7; ++k) {  // sombra suave
      const int d = -(8 - k) * (dark ? 5 : 7);
      for (int x = x0 + 6; x <= x1 + k; ++x) add(x, y1 + k, d);
      for (int y = y0 + 6; y < y1 + k; ++y) add(x1 + k, y, d);
    }
    for (int k = 2; k <= 5; ++k) {  // bisel interior
      for (int x = x0 + k; x < x1 - k; ++x) { add(x, y0 + k, (6 - k) * 8); add(x, y1 - k, -(6 - k) * 9); }
      for (int y = y0 + k + 1; y < y1 - k; ++y) { add(x0 + k, y, (6 - k) * 8); add(x1 - k, y, -(6 - k) * 9); }
    }
  }
}
}
