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
  void generate() {
    static const char* const pat[5][3] = {
      {"x...x.x.x...x...", "x..x..x.x.......", "x.x.x...x......."},
      {"x..x..x...x.x...", "..x.x..x..x.....", "x..x..x.x.x.x..."},
      {"x.x.x.xxx.x.x.xx", "xx.xx.x.xx.xx.x.", "x.x.xxx.x.x.xxx."},
      {"x.......x.......", "x...........x...", "x.....x........."},
      {"x..x...x..x...x.", "...x..x..x..x...", "x.x..x....x.x..."}};
    static const int progs[6][4] = {{0,5,2,6},{0,3,4,0},{5,6,0,0},{0,5,3,4},{3,4,2,5},{0,6,5,4}};
    const int pr = rnd(6); for (int i = 0; i < 4; ++i) chord[i] = progs[pr][i];
    notes.clear(); int prev = 7 + chord[0] % 3;
    std::vector<Note> motif;
    for (int bar = 0; bar < 4; ++bar) {
      if (bar == 2) { for (auto n : motif) { n.step += 32; if (n.step % 4 == 0) n.deg = nearest(n.deg, 2); notes.push_back(n); } continue; }
      const std::string p = pat[style][bar == 0 ? 0 : bar == 1 ? 1 : 2];
      for (int i = 0; i < 16; ++i) {
        if (p[(size_t)i] != 'x') continue;
        int len = 1; while (i + len < 16 && p[(size_t)(i + len)] != 'x' && len < (style == 3 ? 8 : 4)) ++len;
        static const int jumps[] = {-2,-1,-1,1,1,2,0};
        int d = std::clamp(prev + jumps[rnd(7)] + (prev > 11 ? -1 : prev < 4 ? 1 : 0), 0, 14);
        if (i % 4 == 0) d = nearest(d, bar);
        if (bar == 3 && i + len >= 16) d = nearest(7, bar);
        notes.push_back({bar * 16 + i, len, d}); prev = d;
        if (bar == 0) motif.push_back(notes.back());
      }
    }
  }
  void setChord(int bar, int c) { chord[bar] = c; for (auto& n : notes) if (n.step / 16 == bar && n.step % 4 == 0) n.deg = nearest(n.deg, bar); }
  std::string save() const {
    std::ostringstream o; o << root << ' ' << (int)minor << ' ' << style; for (int c : chord) o << ' ' << c;
    for (auto& n : notes) o << ' ' << n.step << ' ' << n.len << ' ' << n.deg; return o.str();
  }
  void load(const std::string& s) {
    std::istringstream in(s); int mi = 1; if (!(in >> root >> mi >> style >> chord[0] >> chord[1] >> chord[2] >> chord[3])) return;
    minor = mi != 0; root = std::clamp(root, 0, 11); style = std::clamp(style, 0, 4); for (int& c : chord) c = std::clamp(c, 0, 6);
    notes.clear(); Note n; while (in >> n.step >> n.len >> n.deg && notes.size() < 190) notes.push_back({std::clamp(n.step,0,63), std::clamp(n.len,1,16), std::clamp(n.deg,0,14)});
  }
};
}
