// Motor de sonido de Nostalgia (C++ puro, sin JUCE)
#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>

// id, nombre, min, max, paso, valor inicial
#define NOS_PARAMS(X) \
 X(engine,"Motor",0,11,1,1) X(attack,"Ataque",0,100,1,5) X(decay,"Decaimiento",0,100,1,55) X(sustain,"Sosten",0,100,1,60) \
 X(release,"Relajacion",0,100,1,40) X(volume,"Volumen",0,100,1,70) X(cutoff,"Corte",0,100,1,70) X(res,"Resonancia",0,100,1,20) \
 X(env,"Envolvente filtro",0,100,1,20) X(ftype,"Tipo filtro",0,1,1,0) X(lfodest,"Destino LFO",0,3,1,0) X(depth,"Profundidad",0,100,1,20) \
 X(speed,"Velocidad",0,100,1,35) X(rhythm,"Ritmo",0,5,1,0) X(reverb,"Reverb",0,100,1,35) X(chorus,"Chorus",0,100,1,20) \
 X(delay,"Retardo",0,100,1,15) X(timbre,"Timbre",0,100,1,40) X(detune,"Desafinacion",0,100,1,15) X(sub,"Subgrave",0,100,1,0) \
 X(glide,"Glide",0,100,1,0) X(wow,"Cinta",0,100,1,10) X(noise,"Vinilo",0,100,1,0) X(drive,"Calidez",0,100,1,10) \
 X(crush,"LoFi",0,100,1,0) X(dtime,"Tiempo retardo",0,3,1,1) X(mono,"Mono",0,1,1,0) X(octave,"Octava",-2,2,1,0) \
 X(scale,"Escala",0,3,1,0) X(chord,"Acordes",0,1,1,0)

namespace nos {
#define NOS_ENUM(id,n,a,b,s,d) id,
enum P { NOS_PARAMS(NOS_ENUM) COUNT };
#undef NOS_ENUM
constexpr float TAU = 6.28318530718f;

struct Line {  // retardo con lectura interpolada
  std::vector<float> b; int w = 0;
  void init(int n) { b.assign((size_t)n + 4, 0.f); w = 0; }
  void push(float x) { b[(size_t)w] = x; w = (w + 1) % (int)b.size(); }
  float read(float d) const {
    float r = (float)w - std::clamp(d, 1.f, (float)b.size() - 3.f); if (r < 0) r += (float)b.size();
    int i = (int)r % (int)b.size(); float f = r - std::floor(r);
    return b[(size_t)i] + f * (b[(size_t)((i + 1) % (int)b.size())] - b[(size_t)i]);
  }
};

struct Voice {
  bool on = false, held = false, pedal = false; int key = -1, note = 60, stage = 0; uint32_t age = 0;
  float vel = 0, env = 0, fenv = 0, freq = 440, target = 440, ph[4] = {0,0,0,0}, ic1 = 0, ic2 = 0, t = 0, pan = 0;
  float z1[3] = {0,0,0}, z2[3] = {0,0,0};
  std::vector<float> ks; int ki = 0; float klp = 0;
};

class Synth {
public:
  static constexpr int VOICES = 16;
  float p[COUNT] = {}; double bpm = 120.0;
  Synth() {
#define NOS_DEF(id,n,a,b,s,d) p[id] = d;
    NOS_PARAMS(NOS_DEF)
#undef NOS_DEF
    prepare(44100.0);
  }
  void prepare(double rate) {
    sr = (float)rate;
    for (auto& v : voices) { v = Voice(); v.ks.assign((size_t)(sr / 20.f) + 4, 0.f); }
    for (int c = 0; c < 2; ++c) {
      cho[c].init((int)(sr * .06f)); echo[c].init((int)(sr * 2.5f)); damp[c] = 0;
      static const int comb[4] = {1557, 1617, 1491, 1422}, ap[2] = {556, 225};
      for (int i = 0; i < 4; ++i) { cl[c][i] = (int)((comb[i] + c * 23) * sr / 44100.f); cb[c][i].init(cl[c][i]); cs[c][i] = 0; }
      for (int i = 0; i < 2; ++i) { al[c][i] = (int)((ap[i] + c * 23) * sr / 44100.f); ab[c][i].init(al[c][i]); }
    }
    delaySmooth = sr * .4f; gain = 0; held = 0;
  }
  void noteOn(int key, float vel) {
    int n = snap(std::clamp(key + 12 * (int)p[octave], 0, 127));
    static const int major[] = {0,2,4,5,7,9,11};
    if (p[chord] > .5f) {
      bool minor = p[scale] == 2 || (p[scale] != 0 && std::find(major, major + 7, (n + 3) % 12) != major + 7 && std::find(major, major + 7, (n + 4) % 12) == major + 7);
      for (int off : {0, minor ? 3 : 4, 7, minor ? 10 : 11}) start(key, snap(n + off), vel * .7f);
    } else start(key, n, vel);
  }
  void noteOnRaw(int key, int note, float vel) { start(key, note, vel); }
  void noteOff(int key) { for (auto& v : voices) if (v.on && v.key == key && v.held) { v.held = false; if (sustainPedal) v.pedal = true; else v.stage = 2; } }
  void pedal(bool down) { sustainPedal = down; if (!down) for (auto& v : voices) if (v.pedal) { v.pedal = false; v.stage = 2; } }
  void bend(float semis) { bendRatio = std::pow(2.f, semis / 12.f); }
  void panic() { sustainPedal = false; prepare(sr); }
  int active() const { int n = 0; for (auto& v : voices) n += v.on; return n; }

  void render(float* L, float* R, int count) {
    static const float beats[] = {0, 4, 2, 1, .5f, .25f}, dbeats[] = {.5f, .75f, 1.f, 1.5f};
    const int r = (int)p[rhythm];
    const float lfoHz = r == 0 ? .05f + std::pow(p[speed] / 100.f, 2.f) * 12.f : (float)(bpm / 60.0) / beats[r];
    const float atk = secs(p[attack], 4.f), dec = secs(p[decay], 6.f), rel = secs(p[release], 8.f);
    const float aInc = 1.f / (atk * sr), dK = 1.f - std::exp(-4.f / (dec * sr)), rK = 1.f - std::exp(-5.f / (rel * sr));
    const float gl = 1.f - std::exp(-1.f / ((.001f + p[glide] * .004f) * sr));
    const float dTarget = std::min((float)(60.0 / bpm) * dbeats[(int)p[dtime]], 2.4f) * sr;
    const float fb = .25f + p[delay] * .004f, verb = p[reverb] / 100.f, ch = p[chorus] / 100.f, wowAmt = p[wow] / 100.f;
    for (int s = 0; s < count; ++s) {
      lfoPh = wrap(lfoPh + lfoHz / sr); wowPh = wrap(wowPh + .55f / sr); choPh = wrap(choPh + .8f / sr);
      const float lfo = std::sin(TAU * lfoPh) * p[depth] / 100.f;
      const int dest = (int)p[lfodest];
      float mixL = 0, mixR = 0;
      for (auto& v : voices) {
        if (!v.on) continue;
        if (v.stage == 0) { v.env += aInc; if (v.env >= 1) { v.env = 1; v.stage = 1; } }
        else if (v.stage == 1) v.env += (p[sustain] / 100.f - v.env) * dK;
        else v.env -= v.env * rK;
        if (v.env < .0004f && v.stage != 0) { v.on = false; continue; }
        v.fenv += (0.f - v.fenv) * dK; v.freq += (v.target - v.freq) * gl; v.t += 1.f / sr;
        const float f = v.freq * bendRatio * (dest == 1 ? 1.f + lfo * .03f : 1.f);
        float x = osc(v, f);
        if (p[sub] > 0) { v.ph[3] = wrap(v.ph[3] + f * .5f / sr); x += std::sin(TAU * v.ph[3]) * p[sub] * .008f; }
        float oct = p[cutoff] * .1f + v.fenv * p[env] * .05f + (dest == 0 ? lfo * 2.5f : 0.f);
        const float fc = std::clamp(20.f * std::pow(2.f, oct), 20.f, sr * .45f);
        const float g = std::tan(3.14159265f * fc / sr), k = 2.f - p[res] * .0185f;
        const float a1 = 1.f / (1.f + g * (g + k)), v3 = x - v.ic2, v1 = a1 * v.ic1 + g * a1 * v3, v2 = v.ic2 + g * v1;
        v.ic1 = 2 * v1 - v.ic1; v.ic2 = 2 * v2 - v.ic2;
        const float y = (p[ftype] > .5f ? x - k * v1 - v2 : v2) * v.env * v.vel * .28f;
        const float pan = std::clamp(v.pan + (dest == 3 ? lfo : 0.f), -1.f, 1.f);
        mixL += y * (1.f - std::max(0.f, pan)); mixR += y * (1.f + std::min(0.f, pan));
      }
      if (dest == 2) { const float tr = 1.f - std::abs(p[depth]) / 200.f + lfo * .5f; mixL *= tr; mixR *= tr; }
      // crujido de vinilo: solo suena mientras hay notas y se apaga suavemente
      held += ((active() ? 1.f : 0.f) - held) * .0002f;
      if (p[noise] > 0) { float n = rnd() * .006f; if (rnd() > .9993f) n += rnd() * .15f; n *= p[noise] / 100.f * held; mixL += n; mixR += n; }
      delaySmooth += (dTarget - delaySmooth) * .0001f;
      float io[2] = {mixL, mixR};
      for (int c = 0; c < 2; ++c) {
        float x = io[c];
        const float d = 1.f + p[drive] * .03f; x = std::tanh(x * d) / std::sqrt(d);
        if (p[crush] > 0) { if (c == 0) holdN += 1.f; if (holdN >= 1.f + p[crush] * .12f) { hold[c] = x; if (c == 1) holdN = 0; } const float q = std::pow(2.f, 12.f - p[crush] * .06f); x = std::round(hold[c] * q) / q; }
        cho[c].push(x);
        const float wobble = sr * (.012f + .004f * wowAmt * std::sin(TAU * wowPh));
        const float w = cho[c].read(sr * (.016f + .006f * std::sin(TAU * (choPh + c * .25f))));
        if (wowAmt > 0) x = cho[c].read(wobble);
        x += w * ch * .8f;
        const float e = echo[c].read(delaySmooth);
        damp[c] += (e - damp[c]) * .35f;
        echo[c].push(x + damp[c] * fb);
        x += e * p[delay] / 100.f;
        float wet = 0;
        for (int i = 0; i < 4; ++i) { const float o = cb[c][i].read((float)cl[c][i]); cs[c][i] += (o - cs[c][i]) * .6f; cb[c][i].push(x * .25f + cs[c][i] * (.78f + verb * .18f)); wet += o; }
        for (int i = 0; i < 2; ++i) { const float o = ab[c][i].read((float)al[c][i]); const float in = wet + o * .5f; ab[c][i].push(in); wet = o - in * .5f; }
        io[c] = x * (1.f - verb * .4f) + wet * verb * .7f;
      }
      gain += (std::pow(p[volume] / 100.f, 2.f) * 1.8f - gain) * .002f;
      L[s] = std::tanh(io[0] * gain); R[s] = std::tanh(io[1] * gain);
    }
  }
private:
  Voice voices[VOICES]; Line cho[2], echo[2], cb[2][4], ab[2][2];
  int cl[2][4], al[2][2]; float cs[2][4], damp[2], hold[2] = {0,0};
  float sr = 44100, lfoPh = 0, wowPh = 0, choPh = 0, delaySmooth = 0, gain = 0, held = 0, holdN = 0, bendRatio = 1, lastFreq = 0;
  bool sustainPedal = false; uint32_t clock = 0, seed = 1234567;
  float rnd() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (float)(seed & 0xffffff) / 8388608.f - 1.f; }
  static float wrap(float x) { return x - std::floor(x); }
  static float secs(float v, float max) { return .003f + std::pow(v / 100.f, 2.5f) * max; }
  int snap(int n) const {
    static const int masks[] = {0xFFF, 0xAB5, 0x5AD, 0x295};  // libre, mayor, menor, pentatonica (en Do)
    const int m = masks[(int)p[scale]];
    while (!(m & (1 << (n % 12)))) --n;
    return std::max(n, 0);
  }
  void start(int key, int note, float vel) {
    Voice* v = nullptr;
    if (p[mono] > .5f && p[chord] < .5f) v = &voices[0];
    if (!v) for (auto& c : voices) if (!c.on) { v = &c; break; }
    if (!v) v = &*std::min_element(voices, voices + VOICES, [](const Voice& a, const Voice& b) { return a.age < b.age; });
    const float f = 440.f * std::pow(2.f, (note - 69) / 12.f);
    const bool was = v->on;
    v->on = v->held = true; v->pedal = false; v->key = key; v->note = note; v->vel = .25f + .75f * vel; v->stage = 0; v->age = ++clock;
    v->target = f; v->freq = (p[glide] > 0 && lastFreq > 0) ? lastFreq : f; lastFreq = f;
    if (!was) { v->env = 0; v->ic1 = v->ic2 = 0; for (float& x : v->ph) x = 0; for (int i = 0; i < 3; ++i) v->z1[i] = v->z2[i] = 0; }
    v->fenv = 1; v->t = 0; v->pan = rnd() * .3f;
    if ((int)p[engine] == 4) {  // cuerda pulsada
      const int n = std::clamp((int)(sr / f), 2, (int)v->ks.size() - 1);
      float lp = 0; for (int i = 0; i < n; ++i) { lp += (rnd() - lp) * (.2f + p[timbre] * .008f); v->ks[(size_t)i] = lp; }
      v->ki = 0; v->klp = 0;
    }
  }
  float osc(Voice& v, float f) {
    const float tm = p[timbre] / 100.f, dt = p[detune] * .00018f, inc = f / sr;
    auto adv = [&](int i, float ratio) { v.ph[i] = wrap(v.ph[i] + inc * ratio); return v.ph[i]; };
    auto sine = [](float ph) { return std::sin(TAU * ph); };
    switch ((int)p[engine]) {
      case 0: { const float a = adv(0, 1), b = adv(1, 1 + dt); return .6f * sine(a) + .4f * sine(b) + tm * (.3f * sine(2 * a) + .15f * sine(3 * b)); }
      case 1: { const float m = adv(1, 1), c = adv(0, 1), d = adv(2, 1 + dt); const float i = (.08f + tm * .4f) * (.3f + std::exp(-v.t * 3.f));
                return .6f * sine(c + i * sine(m)) + .4f * sine(d + i * .5f * sine(m)); }
      case 2: { float s = 0; const float r[3] = {1 - dt - .003f, 1, 1 + dt + .003f};
                for (int k = 0; k < 3; ++k) { const float ph = adv(k, r[k]), step = inc * r[k]; float saw = 2 * ph - 1;
                  if (ph < step) { const float t = ph / step; saw -= t + t - t * t - 1; }
                  else if (ph > 1 - step) { const float t = (ph - 1) / step; saw -= t * t + t + t + 1; }
                  s += saw; }
                return s * (.25f + tm * .2f); }
      case 3: { const float m = adv(1, 3.5f + dt), c = adv(0, 1), h = adv(2, 2.0f + dt); return .7f * sine(c + (.05f + tm * .35f) * std::exp(-v.t * 1.5f) * sine(m)) + .2f * sine(h) * std::exp(-v.t * 2.f); }
      case 4: { const int n = std::clamp((int)(sr / v.target), 2, (int)v.ks.size() - 1); const float o = v.ks[(size_t)v.ki];
                const int nx = (v.ki + 1) % n; v.ks[(size_t)v.ki] = (o + v.ks[(size_t)nx]) * .4985f; v.ki = nx; return o * 1.8f; }
      case 5: { const float a = adv(0, 1 + .004f * sine(adv(1, 5.f / std::max(f, 1.f))));
                v.klp += (rnd() - v.klp) * std::min(1.f, inc * 6.f); return (1 - 4 * std::abs(a - .5f)) * .7f + v.klp * tm * .8f; }
      case 6: { const float a = adv(0, 1), b = adv(1, 1 + dt), w = .5f - tm * .38f; return ((a < w ? .3f : -.3f) + (b < w ? .2f : -.2f)) - (w - .5f) * -.5f; }
      case 8: { v.ph[0] = wrap(v.ph[0] + inc * .25f * (1.f + 3.f * std::exp(-v.t * 35.f))); const float d = 1.f + tm * 6.f; return std::tanh(std::sin(TAU * v.ph[0]) * d) / std::tanh(d) * 1.3f; }
      case 9: { const float m = adv(1, 2.f + dt), c = adv(0, 1), q = adv(2, 1 + dt * 2); return .7f * sine(c + (.05f + tm * .3f) * std::exp(-v.t * 9.f) * sine(m)) + (q < .5f ? .18f : -.18f) * std::exp(-v.t * 4.f); }
      case 10: case 11: {  // voz y vocoder: sierra filtrada por tres formantes
        static const float vow[5][3] = {{800,1150,2900},{400,1600,2700},{300,2200,3000},{450,800,2830},{325,700,2530}};
        const bool talk = (int)p[engine] == 11;
        const float vib = 1.f + .006f * sine(adv(2, 5.2f / std::max(f, 1.f)));
        float src = (2.f * adv(0, vib) - 1.f) + (2.f * adv(1, vib * (1.f + dt)) - 1.f);
        if (talk) src = src * .6f + (v.ph[0] < .5f ? .7f : -.7f) + rnd() * .08f;
        const float pos = talk ? std::fmod(v.t * (2.f + tm * 6.f), 5.f) : tm * 3.999f;
        const int i0 = (int)pos % 5, i1 = (i0 + 1) % 5; const float fr = pos - std::floor(pos);
        float out = 0;
        for (int k = 0; k < 3; ++k) {
          const float fc = vow[i0][k] + (vow[i1][k] - vow[i0][k]) * fr, g = std::tan(3.14159265f * fc / sr), q = talk ? .07f : .11f;
          const float a1 = 1.f / (1.f + g * (g + q)), v3 = src - v.z2[k], v1 = a1 * v.z1[k] + g * a1 * v3, v2 = v.z2[k] + g * v1;
          v.z1[k] = 2 * v1 - v.z1[k]; v.z2[k] = 2 * v2 - v.z2[k];
          out += q * v1 * (k == 0 ? 1.f : k == 1 ? .7f : .35f);
        }
        return out * 1.3f;
      }
      default: { const float a = adv(0, 1), b = adv(1, 1 + dt + .002f), c = adv(2, 1 - dt - .002f); float s = 0;
                 for (int h = 1; h <= 6; ++h) { const float d = (h * f - (500.f + tm * 700.f)) / 300.f; const float amp = (h == 1 ? .5f : 0.f) + std::exp(-d * d) / std::sqrt((float)h);
                   s += amp * (sine(h * a) + sine(h * b) + sine(h * c)); }
                 return s * .22f; }
    }
  }
};
} // namespace nos
