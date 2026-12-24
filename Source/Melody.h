// Generador de melodias (C++ puro): 4 compases de 16 pasos, notas como grados de la escala
#pragma once
#include <vector>
#include <string>
#include <sstream>
#include <cstdlib>
#include <algorithm>
#include <cstdint>
namespace mel {
struct Note { int step, len, deg; };
static const char* const styles[] = {"Nostálgica", "Plugg", "Rage", "Ambient", "PluggNB"};
struct Melody {
  int chord[4] = {0,5,2,6}, root = 0, style = 0; bool minor = true; uint32_t seed = 7; std::vector<Note> notes;
  int rnd(int n) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (int)(seed % (uint32_t)n); }
  int semi(int d) const { static const int M[] = {0,2,4,5,7,9,11}, m[] = {0,2,3,5,7,8,10}; return (minor ? m : M)[d % 7] + 12 * (d / 7); }
  int pitch(int deg) const { return 60 + root + semi(deg); }
  int chordPitch(int bar, int k) const { return 48 + root + semi(chord[bar] + 2 * k); }
  std::string chordName(int bar) const {
    static const char* const n[] = {"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"};
    const int c = chord[bar], third = semi(c + 2) - semi(c), fifth = semi(c + 4) - semi(c);
    return std::string(n[(root + semi(c)) % 12]) + (fifth == 6 ? "dim" : third == 3 ? "m" : "");
  }
  bool inChord(int deg, int bar) const { const int d = (deg - chord[bar] + 70) % 7; return d == 0 || d == 2 || d == 4; }
  int nearest(int deg, int bar) const { for (int o : {0,-1,1,-2,2,-3,3}) if (deg + o >= 0 && deg + o <= 14 && inChord(deg + o, bar)) return deg + o; return deg; }
  // crea muchas candidatas y se queda con la que mejor "canta"
  void generate() {
    int best = -100000; std::vector<Note> keep; int keepChord[4] = {0,5,2,6};
    for (int i = 0; i < 300; ++i) {
      compose(); const int sc = score();
      if (sc > best) { best = sc; keep = notes; std::copy(chord, chord + 4, keepChord); }
    }
    notes = keep; std::copy(keepChord, keepChord + 4, chord);
  }
  int score() const {
    int sc = 0, lo = 14, hi = 0, peaks = 0, rep = 0, prevLeap = 0;
    for (size_t i = 0; i < notes.size(); ++i) {
      const int d = notes[i].deg; lo = std::min(lo, d); hi = std::max(hi, d);
      if (notes[i].step % 4 == 0) sc += inChord(d, notes[i].step / 16) ? 3 : -6;
      if (i == 0) continue;
      const int mv = d - notes[i - 1].deg, a = std::abs(mv);
      sc += a == 1 ? 4 : a == 2 ? 2 : a == 0 ? 0 : a <= 4 ? -1 : -10;
      rep = a == 0 ? rep + 1 : 0; if (rep > 1) sc -= 5;
      if (prevLeap > 2) sc += mv < 0 && a <= 2 ? 5 : -4;
      if (prevLeap < -2) sc += mv > 0 && a <= 2 ? 5 : -4;
      prevLeap = mv;
    }
    for (auto& n : notes) peaks += n.deg == hi;
    sc -= 4 * std::abs(peaks - 2) + 6 * std::abs((hi - lo) - 6);
    if (!notes.empty() && notes.back().deg % 7 == 0) sc += 15;
    return sc * 20 / (int)std::max((size_t)10, notes.size());
  }
  void compose() {
    static const char* const pat[5][4] = {
      {"x...x.x.x.......", "x.....x.x...x...", "x..x..x.x.......", "..x.x.x.x......."},
      {"x..x..x...x.x...", "x..x..x.x.x.....", "..x..x..x..x....", "x.x...x..x..x..."},
      {"x.x.x.x.x..x..x.", "x..x.x.xx..x.x..", "xx.x..x.xx.x....", "x.xx.x..x.xx.x.."},
      {"x.......x.......", "x.....x.....x...", "x...........x...", "x.........x....."},
      {"x..x...x..x.....", "...x..x..x..x...", "x.x..x....x.....", "x...x..x.x......"}};
    static const int minorP[6][4] = {{0,5,2,6},{0,3,5,4},{5,6,0,0},{3,0,5,6},{0,6,5,6},{5,2,6,0}};
    static const int majorP[6][4] = {{0,4,5,3},{5,3,0,4},{3,4,2,5},{0,5,1,4},{0,2,3,4},{3,0,4,5}};
    const int pr = rnd(6); for (int i = 0; i < 4; ++i) chord[i] = minor ? minorP[pr][i] : majorP[pr][i];
    notes.clear();
    const std::string a = pat[style][rnd(4)], b = pat[style][rnd(4)];
    int prev = nearest(6 + rnd(4), 0); std::vector<Note> motif;
    auto bar = [&](int bn, const std::string& p) {
      for (int i = 0; i < 16; ++i) {
        if (p[(size_t)i] != 'x') continue;
        int len = 1; while (i + len < 16 && p[(size_t)(i + len)] != 'x' && len < (style == 3 ? 8 : 4)) ++len;
        static const int moves[] = {-1,-1,-1,1,1,1,-2,2,0,3,-3};
        int d = std::clamp(prev + moves[rnd(11)], 3, 13);
        if (i % 4 == 0) d = nearest(d, bn);
        notes.push_back({bn * 16 + i, len, d}); prev = d;
      }
    };
    bar(0, a); motif = notes;
    bar(1, b);
    // compas 3: repite el motivo, movido junto con el acorde
    int shift = chord[2] - chord[0]; if (shift > 3) shift -= 7; if (shift < -3) shift += 7;
    for (auto n : motif) { n.step += 32; n.deg = std::clamp(n.deg + shift, 3, 13); if (n.step % 4 == 0) n.deg = nearest(n.deg, 2); notes.push_back(n); prev = n.deg; }
    bar(3, b);
    // final: nota larga que descansa en la tonica
    while (!notes.empty() && notes.back().step > 60) notes.pop_back();
    auto& last = notes.back(); last.deg = last.deg > 10 ? 14 : last.deg > 3 ? 7 : 0; last.len = 64 - last.step;
  }
  void setChord(int bar, int c) { chord[bar] = c; for (auto& n : notes) if (n.step / 16 == bar && n.step % 4 == 0) n.deg = nearest(n.deg, bar); }
  std::string save() const {
    std::ostringstream o; o << root << ' ' << (int)minor << ' ' << style; for (int c : chord) o << ' ' << c;
    for (auto& n : notes) o << ' ' << n.step << ' ' << n.len << ' ' << n.deg;
    return o.str();
  }
  void load(const std::string& s) {
    std::istringstream in(s); int mi = 1; if (!(in >> root >> mi >> style >> chord[0] >> chord[1] >> chord[2] >> chord[3])) return;
    minor = mi != 0; root = std::clamp(root, 0, 11); style = std::clamp(style, 0, 4); for (int& c : chord) c = std::clamp(c, 0, 6);
    notes.clear(); Note n; while (in >> n.step >> n.len >> n.deg && notes.size() < 190) notes.push_back({std::clamp(n.step,0,63), std::clamp(n.len,1,16), std::clamp(n.deg,0,14)});
  }
};
}
