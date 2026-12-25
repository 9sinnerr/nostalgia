// Interfaz dibujada a mano. Todo se expresa en un lienzo de 1280 x 720.
#include "Plugin.h"
#include "BinaryData.h"
#include "Raster.h"
#include "Relief.h"
using juce::Colour; using juce::Path; using juce::Graphics;
using R = juce::Rectangle<float>; using Pt = juce::Point<float>;

namespace {
Colour ink(0xff1d1a1c), paper(0xfffdfaf6), lilac(0xffd9c8ec), peach(0xfff9cfa3), mint(0xffc3e3cb),
  lemon(0xfffbe9a0), pink(0xfff6bcc8), sky(0xff9dbbe0), fur(0xff2b282c);
const char* tabNames[] = {"Presets", "Sonido", "Motor", "FX", "Dibujar"};
const R tabR[] = {{10,75,256,53},{266,75,247,53},{513,75,247,53},{760,75,239,53},{999,75,271,53}};
const char* engines[] = {"Teclado","Piano eléc.","Nube","Campana","Cuerda","Flauta","8 bits","Coro","808","Plugg","Voz","Vocoder"};
const char* rhythms[] = {"Libre","1/1","1/2","1/4","1/8","1/16"};
const char* dests[] = {"Filtro","Tono","Volumen","Paneo"};
const char* scales[] = {"Libre","Mayor","Menor","Pentatónica"};
const char* dtimes[] = {"1/8","1/8 punto","1/4","1/4 punto"};
Colour pens[] = {ink, Colour(0xffe2607e), Colour(0xff5a86c5), Colour(0xff5fa873), Colour(0xffe7a72f)};
// version nocturna de un color: invierte la luminosidad y conserva el tono
Colour night(Colour c) {
  const float r = c.getFloatRed(), g = c.getFloatGreen(), b = c.getFloatBlue();
  const float l = (juce::jmax(r, g, b) + juce::jmin(r, g, b)) * .5f, d = .13f + (1.f - l) * .8f - l;
  return Colour::fromFloatRGBA(juce::jlimit(0.f, 1.f, r + d), juce::jlimit(0.f, 1.f, g + d), juce::jlimit(0.f, 1.f, b + d), c.getFloatAlpha());
}
void useColours(bool dark) {
  auto pick = [dark](juce::uint32 v) { return dark ? night(Colour(v)) : Colour(v); };
  ink = pick(0xff4a2433); paper = pick(0xfffff9f4); lilac = pick(0xffd8f5b8); peach = pick(0xffffd9a8);
  mint = pick(0xffbfe8f7); lemon = pick(0xfffff0a0); pink = pick(0xfff7b5c4); pens[0] = ink;
}
// pestaña (-1 = siempre), parametro, x, y, radio, etiqueta
struct Knob { int tab, id; float x, y, r; const char* label; };
const Knob knobs[] = {
 {-1,nos::attack,925,217,22,"ATAQUE"},{-1,nos::decay,1042,217,22,"DECAIMIENTO"},{-1,nos::sustain,1159,217,22,"SOSTÉN"},
 {-1,nos::cutoff,908,356,19,"CORTE"},{-1,nos::res,1038,356,19,"RES"},{-1,nos::env,1159,356,19,"ENV"},
 {-1,nos::depth,994,461,19,"PROFUND."},{-1,nos::speed,1088,461,19,"VELOCI."},{-1,nos::rhythm,1184,461,19,"RITMO"},
 {1,nos::release,380,210,34,"RELAJACIÓN"},{1,nos::volume,570,210,34,"VOLUMEN"},{1,nos::timbre,760,210,34,"TIMBRE"},
 {1,nos::detune,380,360,34,"DESAFINAR"},{1,nos::sub,570,360,34,"SUBGRAVE"},{1,nos::glide,760,360,34,"GLIDE"},
 {3,nos::wow,365,220,34,"CINTA"},{3,nos::noise,510,220,34,"VINILO"},{3,nos::drive,655,220,34,"CALIDEZ"},{3,nos::crush,790,220,34,"LOFI"}};

juce::Typeface::Ptr typeface() {
  static const auto face = juce::Typeface::createSystemTypefaceFor(BinaryData::fuente_ttf, BinaryData::fuente_ttfSize);
  return face;
}
void text(Graphics& g, const juce::String& s, R r, float size, juce::Justification j = juce::Justification::centred, Colour c = ink) {
  g.setFont(juce::Font(juce::FontOptions(typeface()).withHeight(size)));
  g.setColour(juce::Colours::black.withAlpha(.2f)); g.drawText(s, r.translated(1.3f, 1.8f), j, false);
  g.setColour(c); g.drawText(s, r, j, false);
}
void crayon(Graphics& g, const Path& p, Colour fill, Colour stroke) {
  g.setColour(fill); g.fillPath(p);
  Graphics::ScopedSaveState save(g); g.reduceClipRegion(p);
  auto b = p.getBounds(); juce::Random r(7); g.setColour(stroke);
  for (float x = b.getX() - b.getHeight(); x < b.getRight(); x += 6.f)
    g.drawLine(x + r.nextFloat() * 4, b.getBottom(), x + b.getHeight() + r.nextFloat() * 4, b.getY(), 1.3f);
}
void sketch(Graphics& g, const Path& p, float w = 2.f) {
  g.setColour(ink); g.strokePath(p, juce::PathStrokeType(w));
  g.setColour(ink.withAlpha(.35f)); g.strokePath(p, juce::PathStrokeType(1.f), juce::AffineTransform::translation(1.3f, -.9f));
}
void box(Graphics& g, R r, Colour fill, float corner = 8.f) {
  Path p; p.addRoundedRectangle(r, corner);
  if (fill.getFloatAlpha() > .9f) {
    g.setColour(juce::Colours::black.withAlpha(.22f)); g.fillRoundedRectangle(r.translated(2.5f, 4), corner);
    g.setGradientFill(juce::ColourGradient(fill.brighter(.25f), r.getX(), r.getY(), fill.darker(.12f), r.getX(), r.getBottom(), false));
  } else g.setColour(fill);
  g.fillPath(p);
  if (fill.getFloatAlpha() > .9f && r.getHeight() > 16) {
    g.setColour(juce::Colours::white.withAlpha(.45f)); g.fillRoundedRectangle(r.getX() + 4, r.getY() + 2.5f, r.getWidth() - 8, 3, 1.5f);
  }
  sketch(g, p);
}
// esfera brillante y perilla con volumen
void orb(Graphics& g, float x, float y, float r, Colour c) {
  g.setColour(juce::Colours::black.withAlpha(.28f)); g.fillEllipse(x - r + 2, y - r + 4, r * 2, r * 2);
  g.setGradientFill(juce::ColourGradient(c.brighter(.7f), x - r * .45f, y - r * .55f, c.darker(.3f), x + r * .8f, y + r, true));
  g.fillEllipse(x - r, y - r, r * 2, r * 2);
  g.setColour(ink.withAlpha(.8f)); g.drawEllipse(x - r, y - r, r * 2, r * 2, 1.6f);
}
void heart(Graphics& g, float x, float y, float s, bool full) {
  Path p; p.startNewSubPath(x, y + s * .45f);
  p.cubicTo(x - s * .9f, y - s * .15f, x - s * .35f, y - s * .7f, x, y - s * .2f);
  p.cubicTo(x + s * .35f, y - s * .7f, x + s * .9f, y - s * .15f, x, y + s * .45f);
  g.setColour(full ? Colour(0xffee8aa0) : paper); g.fillPath(p); sketch(g, p);
}
void noteIcon(Graphics& g, float x, float y, float s) {
  g.setColour(ink); g.fillEllipse(x - s * .45f, y + s * .2f, s * .5f, s * .38f);
  g.drawLine(x + s * .02f, y + s * .36f, x + s * .02f, y - s * .5f, 2.f); g.drawLine(x, y - s * .5f, x + s * .35f, y - s * .28f, 2.5f);
}
// gato: x,y = centro de la cabeza; pose 0 toca, 1 baila, 2 salta, 3 duerme
void cat(Graphics& g, float x, float y, float s, int pose, float t, float press) {
  Graphics::ScopedSaveState save(g);
  float dy = pose == 2 ? -std::abs(std::sin(t * 4)) * 18 : std::sin(t * 2) * 2;
  float tilt = pose == 1 ? std::sin(t * 5) * .15f : pose == 3 ? .3f : 0.f;
  g.addTransform(juce::AffineTransform::rotation(tilt, 0, 90).scaled(s).translated(x, y + dy * s));
  Path tail; tail.startNewSubPath(-55, 150); tail.cubicTo(-140, 170, -135, 60, -95 + std::sin(t * 3) * 10, 75);
  g.setColour(fur); g.strokePath(tail, juce::PathStrokeType(17, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
  Path body; body.addEllipse(-65, 40, 125, 140); crayon(g, body, fur, Colour(0xff55505a)); sketch(g, body);
  Path ears; ears.addTriangle(-68, -10, -62, -88, -14, -48); ears.addTriangle(68, -10, 62, -88, 14, -48); g.setColour(fur); g.fillPath(ears);
  Path in; in.addTriangle(-56, -35, -56, -70, -30, -48); in.addTriangle(56, -35, 56, -70, 30, -48); g.setColour(pink); g.fillPath(in);
  Path head; head.addEllipse(-72, -58, 144, 118); crayon(g, head, fur, Colour(0xff55505a));
  g.setColour(paper);
  for (float side : {-1.f, 1.f}) {
    Path eye; eye.startNewSubPath(side * 40 - 14, -2); eye.quadraticTo(side * 40, pose == 2 ? -18.f : 12.f, side * 40 + 14, -2); g.strokePath(eye, juce::PathStrokeType(3));
    for (int i = 0; i < 3; ++i) g.drawLine(side * 48, 14.f + i * 7, side * 92, 8.f + i * 11, 1.2f);
  }
  Path mouth; mouth.startNewSubPath(-13, 26); mouth.quadraticTo(-6, 36, 0, 25); mouth.quadraticTo(6, 36, 13, 26); g.strokePath(mouth, juce::PathStrokeType(2));
  g.setColour(pink); g.fillEllipse(-6, 16, 12, 8);
  g.fillRoundedRectangle(-48, 55, 96, 13, 6); heart(g, 0, 80, 20, true);
  for (int i = 0; i < 2; ++i) {
    float py = 108 + i * 26.f + press * (i == 0 ? std::abs(std::sin(t * 18)) : std::abs(std::cos(t * 18))) * 12;
    g.setColour(fur); g.drawLine(10, 95.f + i * 20, 70, py, 22);
    Path paw; paw.addEllipse(58, py - 12, 34, 24); g.setColour(paper); g.fillPath(paw); sketch(g, paw);
  }
}
}

class NostalgiaEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
  explicit NostalgiaEditor(NostalgiaProcessor& proc) : AudioProcessorEditor(proc), pr(proc) {
    look.setDefaultSansSerifTypeface(typeface());
    setLookAndFeel(&look);
    setOpaque(true);
    setResizable(true, true);
    setResizeLimits(640, 360, 1920, 1080);
    getConstrainer()->setFixedAspectRatio(16.0 / 9.0);
    loadTheme();
    loadGarden();
    setSize(1152, 648);
    startTimerHz(30);
  }
  ~NostalgiaEditor() override { release(); setLookAndFeel(nullptr); }

  void paint(Graphics& g) override {
    useColours(dark);
    ps = g.getInternalContext().getPhysicalPixelScaleFactor();
    const int w = juce::roundToInt(getWidth() * ps), h = juce::roundToInt(getHeight() * ps);
    if (dirty || base.getWidth() != w || base.getHeight() != h) {
      base = juce::Image(juce::Image::RGB, w, h, true);
      Graphics bg(base); bg.addTransform(juce::AffineTransform::scale(ps)); paintBase(bg); dirty = false;
    }
    g.drawImage(base, getLocalBounds().toFloat());
    g.addTransform(juce::AffineTransform::scale(scale()));
    if (tab == 0) drawCat(g);
    else if (tab == 5 && pr.playStep >= 0) { g.setColour(Colour(0xffe2607e)); g.fillRect(296 + pr.playStep * 8.625f, 184.f, 3.f, 240.f); }
  }
  void paintBase(Graphics& g) {
    if (!wallpaper.isValid()) { g.addTransform(juce::AffineTransform::scale(scale())); drawUI(g); return; }
    // con imagen propia: la interfaz va encima y el color "papel" se vuelve translucido
    juce::Image layer(juce::Image::ARGB, getWidth(), getHeight(), true, juce::SoftwareImageType());
    { Graphics lg(layer); lg.addTransform(juce::AffineTransform::scale(scale())); drawUI(lg); }
    {
      juce::Image::BitmapData data(layer, juce::Image::BitmapData::readWrite);
      // hueco = fondo entre paneles (imagen casi completa); dentro de paneles, mas opaco para leer
      const float gap = strength == 0 ? .65f : strength == 1 ? .35f : .08f, panel = strength == 0 ? .9f : strength == 1 ? .75f : .55f;
      const juce::Rectangle<float> panels[] = {{8,8,1264,118},{20,145,263,380},{296,478,545,172},{861,140,397,512},{8,662,1264,50}};
      const float k = 1.f / scale();
      for (int y = 0; y < data.height; ++y)
        for (int x = 0; x < data.width; ++x) {
          auto* px = reinterpret_cast<juce::PixelARGB*>(data.getPixelPointer(x, y));
          const int light = (px->getRed() + px->getGreen() + px->getBlue()) / 3;
          if (dark ? light > 90 : light < 205) continue;
          bool in = false; for (auto& r : panels) in |= r.contains(x * k, y * k);
          px->multiplyAlpha(in ? panel : gap);
        }
    }
    g.drawImage(wallpaper, getLocalBounds().toFloat(), juce::RectanglePlacement::fillDestination);
    g.drawImageAt(layer, 0, 0);
  }
  void drawUI(Graphics& g) {
    g.drawImage(dark ? artDark : artLight, R(0, 0, 1280, 720));
    drawHeader(g);
    drawPresets(g);
    if (tab == 1 || tab == 2 || tab == 3) { g.setColour(paper); g.fillRect(288.f, 134.f, 566.f, 340.f); }
    if (tab == 1) box(g, {292,140,560,330}, peach.withAlpha(.18f));
    else if (tab == 2) drawEngine(g);
    else if (tab == 3) drawFx(g);
    else if (tab == 4) drawCanvas(g);
    else if (tab == 5) drawMelody(g);
    else drawScene(g);
    if (!folded) drawAnimation(g);
    else {
      g.setColour(paper); g.fillRect(292.f, big() ? 612.f : 476.f, 556.f, big() ? 44.f : 178.f);
      button(g, {296, big() ? 616.f : 478.f, 545, 34}, U("Mostrar animaciones  +"), false);
    }
    drawRight(g);
    for (auto& k : knobs) if (k.tab < 0 || k.tab == tab) drawKnob(g, k);
    drawFooter(g);
    if (toastTicks > 0) { box(g, {420,620,440,36}, lemon); text(g, toast, {420,620,440,36}, 17); }
  }

  void mouseDown(const juce::MouseEvent& e) override {
    const Pt m = e.position / scale(); const float x = m.x, y = m.y;
    auto hit = [&](float a, float b, float w, float h) { return R(a, b, w, h).contains(m); };
    for (int i = 0; i < 5; ++i) if (tabR[i].contains(m)) { tab = i; refresh(); return; }
    if (hit(560,22,170,42)) { tab = 5; refresh(); return; }
    if (!folded && hit(798,480,40,30)) { folded = true; refresh(); return; }
    if (folded && hit(296, big() ? 616.f : 478.f, 545, 34)) { folded = false; refresh(); return; }
    if (folded && hit(296,516,545,135) && !big()) return;
    if (tab == 5 && hit(288,134,566,340)) { melodyDown(m, e.mods.isPopupMenu()); refresh(); return; }
    if (tab == 0 && gardenDown(m, e.mods.isPopupMenu())) { refresh(); return; }
    if (hit(880,22,120,42)) themeMenu();
    else if (hit(770,20,45,45)) pr.toggleFavourite(pr.presetName(pr.currentPreset()));
    else if (hit(1155,25,40,35)) setSize(getWidth() > 800 ? 704 : 1152, getWidth() > 800 ? 396 : 648);
    else if (hit(1205,20,45,45)) { pr.panicRequest = true; say("Silencio"); }
    else if (hit(30,195,241,41)) presetMenu();
    else if (hit(30,250,242,190)) pr.loadPreset(first + (int)((y - 252) / 37));
    else if (hit(35,460,60,55)) { pr.savePreset(); say("Guardado: " + pr.presetName(pr.currentPreset())); }
    else if (hit(113,460,60,55)) {
      if (pr.currentPreset() < nos::numFactory) say(U("Los sonidos de fábrica no se borran"));
      else if (confirmTicks > 0) { pr.deletePreset(); confirmTicks = 0; say("Borrado"); }
      else { confirmTicks = 90; say("Toca otra vez para borrar"); }
    }
    else if (hit(193,460,55,55)) { pr.randomize(); say(U("Variación al azar")); }
    else if (hit(1155,143,100,28)) startDrag(nos::volume, y);
    else if (hit(1190,285,56,26)) toggle(nos::ftype);
    else if (hit(1049,409,193,28)) choiceMenu(nos::lfodest, dests, 4);
    else if (y > 555 && y < 645 && x > 955 && x < 1192) {
      const int id = y < 584 ? nos::reverb : y < 614 ? nos::chorus : nos::delay;
      startDrag(id, y); sliding = true; slide(x);
    }
    else if (!folded && hit(690,482,104,24)) autoAnim = !autoAnim;
    else if (!folded && hit(300,510,468,110)) { for (int i = 0; i < 12; ++i) if (animButton(i).contains(m)) { autoAnim = false; setAnim(i); } }
    else if (!folded && hit(770,545,60,32)) pr.state.state.setProperty("animOn", !animOn(), nullptr);
    else if (!folded && hit(775,595,53,45)) tab = 4;
    else if (hit(10,662,180,45)) say(juce::String(pr.voices.load()) + " voces sonando");
    else if (hit(190,662,90,45)) toggle(nos::mono);
    else if (hit(290,662,190,45)) pr.set(nos::octave, pr.get(nos::octave) >= 2 ? -2.f : pr.get(nos::octave) + 1);
    else if (hit(1205,662,50,45)) { toggle(nos::chord); say(pr.get(nos::chord) > .5f ? "Acordes activados" : "Acordes apagados"); }
    else if (tab == 2 && engineClick(m)) {}
    else if (tab == 3 && hit(340,350,470,40)) pr.set(nos::dtime, (float)juce::jlimit(0, 3, (int)((x - 340) / 118)));
    else if (tab == 4 && hit(292,140,560,330)) {
      if (y < 180 && x < 500) pen = juce::jlimit(0, 4, (int)((x - 300) / 36));
      else if (y < 180 && x > 750) pr.state.state.setProperty("draw", "", nullptr);
      else { drawing = true; stroke = juce::String(pen); addPoint(m); }
    }
    else if (tab == 0 && pianoNote(m) >= 0) { playing = pianoNote(m); pr.keys.noteOn(1, playing, .8f); }
        else for (auto& k : knobs) if ((k.tab < 0 || k.tab == tab) && m.getDistanceFrom({k.x, k.y}) < k.r + 8) { startDrag(k.id, y); break; }
    refresh();
  }

  void mouseDrag(const juce::MouseEvent& e) override {
    const Pt m = e.position / scale();
    if (midiArmed) { if (e.getDistanceFromDragStart() > 6) { midiArmed = false; dragMidi(); } }
    else if (dragNote >= 0) moveNote(m);
    else if (grabbed >= 0) moveObject(m);
    else if (orbiting) {
      yaw += (m.x - last.x) * .012f; pitch = juce::jlimit(-.1f, 1.2f, pitch + (m.y - last.y) * .008f); last = m;
    }
    else if (drawing) addPoint(m);
    else if (sliding) slide(m.x);
    else if (dragId >= 0) {
      auto* p = pr.param(dragId); const auto range = p->getNormalisableRange();
      p->setValueNotifyingHost(p->convertTo0to1(range.snapToLegalValue(juce::jlimit(range.start, range.end, dragStart + (dragY - m.y) / 150.f * (range.end - range.start)))));
    }
    else if (playing >= 0) { const int n = pianoNote(m); if (n >= 0 && n != playing) { pr.keys.noteOff(1, playing, 0); playing = n; pr.keys.noteOn(1, n, .8f); } }
    if (orbiting || grabbed >= 0) repaintStage();
    else refresh();
  }
  void mouseUp(const juce::MouseEvent&) override { release(); }
  void mouseDoubleClick(const juce::MouseEvent& e) override {
    const Pt m = e.position / scale();
    if (tab == 0 && stage().contains(m)) { yaw = .12f; pitch = .46f; zoom = 1.2f; }
    for (auto& k : knobs) if ((k.tab < 0 || k.tab == tab) && m.getDistanceFrom({k.x, k.y}) < k.r + 8) {
      auto* p = pr.param(k.id); p->setValueNotifyingHost(p->getDefaultValue()); }
  }
  void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override {
    const Pt m = e.position / scale(); const int dir = w.deltaY > 0 ? 1 : -1;
    if (tab == 0 && stage().contains(m)) zoom = juce::jlimit(.8f, 2.2f, zoom + dir * .1f);
    if (R(20,145,263,300).contains(m)) first = juce::jlimit(0, pr.numPresets() - 5, first - dir);
    for (auto& k : knobs) if ((k.tab < 0 || k.tab == tab) && m.getDistanceFrom({k.x, k.y}) < k.r + 8)
      pr.set(k.id, pr.get(k.id) + dir * (k.id == nos::rhythm ? 1.f : 3.f));
    refresh();
  }

private:
  NostalgiaProcessor& pr;
  juce::LookAndFeel_V4 look;
  bool dark = false; int strength = 1;
  juce::Image wallpaper, artDark, artLight;
  std::unique_ptr<juce::FileChooser> chooser;

  static juce::File themeFolder() {
    auto f = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Nostalgia");
    f.createDirectory(); return f;
  }
  void loadTheme() {
    const auto v = juce::StringArray::fromTokens(themeFolder().getChildFile("tema.txt").loadFileAsString(), " ", "");
    dark = v[0] == "1"; strength = v.size() > 1 ? v[1].getIntValue() : 2;
    wallpaper = juce::ImageFileFormat::loadFrom(themeFolder().getChildFile("fondo_usuario"));
    // fondo oscuro a partir del dibujo; el logo y las miniaturas se quedan claros
    artLight = embossed(false);
    artDark = embossed(true);
  }
  juce::Image embossed(bool night_) const {
    juce::Image out(juce::Image::ARGB, art.getWidth(), art.getHeight(), true, juce::SoftwareImageType());
    { Graphics g(out); g.drawImageAt(art, 0, 0); }
    {
      juce::Image::BitmapData data(out, juce::Image::BitmapData::readWrite);
      std::vector<uint32_t> px((size_t)data.width * data.height);
      for (int y = 0; y < data.height; ++y) {
        auto* line = reinterpret_cast<uint32_t*>(data.getLinePointer(y));
        for (int x = 0; x < data.width; ++x)
          px[(size_t)y * data.width + x] = night_ && !juce::Rectangle<int>(14, 14, 98, 60).contains(x, y) ? night(Colour(line[x])).getARGB() : line[x];
      }
      relief::apply(px.data(), data.width, data.height, night_);
      for (int y = 0; y < data.height; ++y)
        std::copy_n(px.data() + (size_t)y * data.width, data.width, reinterpret_cast<uint32_t*>(data.getLinePointer(y)));
    }
    return out;
  }
  void saveTheme() { themeFolder().getChildFile("tema.txt").replaceWithText(juce::String(dark ? 1 : 0) + " " + juce::String(strength)); refresh(); }
  void themeMenu() {
    juce::PopupMenu menu;
    menu.addItem(1, "Claro", true, !dark); menu.addItem(2, "Oscuro", true, dark);
    menu.addSeparator();
    menu.addItem(3, "Subir mi imagen...");
    menu.addItem(4, "Quitar mi imagen", wallpaper.isValid());
    menu.addItem(5, "Imagen: suave", wallpaper.isValid(), strength == 0);
    menu.addItem(6, "Imagen: media", wallpaper.isValid(), strength == 1);
    menu.addItem(7, "Imagen: fuerte", wallpaper.isValid(), strength == 2);
    juce::Component::SafePointer<NostalgiaEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withParentComponent(this), [safe](int r) {
      if (safe == nullptr || r == 0) return;
      if (r <= 2) safe->dark = r == 2;
      else if (r == 3) safe->chooseImage();
      else if (r == 4) { safe->wallpaper = {}; themeFolder().getChildFile("fondo_usuario").deleteFile(); }
      else safe->strength = r - 5;
      safe->saveTheme();
    });
  }
  void chooseImage() {
    chooser = std::make_unique<juce::FileChooser>("Elige una imagen", juce::File(), "*.png;*.jpg;*.jpeg");
    juce::Component::SafePointer<NostalgiaEditor> safe(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe](const juce::FileChooser& fc) {
      const auto file = fc.getResult();
      if (safe == nullptr || !file.existsAsFile()) return;
      const auto img = juce::ImageFileFormat::loadFrom(file);
      if (!img.isValid()) { safe->say("No pude abrir esa imagen"); return; }
      file.copyFileTo(themeFolder().getChildFile("fondo_usuario"));
      safe->wallpaper = img; safe->refresh();
    });
  }
  std::vector<cat3d::Face> faces;
  std::vector<uint32_t> ss;
  std::vector<cat3d::Item> items; int grabbed = -1; bool autoAnim = false;
  juce::Image base, catImage;
  bool dirty = true, fresh = false, moved = false; int tick = 0, footer = 0, shownStep = -1; float ps = 1; double signature = 0;
  bool folded = false, midiArmed = false; int dragNote = -1, grab = 0;
  float yaw = .12f, pitch = .46f, zoom = 1.2f; bool orbiting = false; Pt last;
  const juce::Image art = juce::ImageCache::getFromMemory(BinaryData::fondo_png, BinaryData::fondo_pngSize);
  int tab = 0, first = 0, lastPreset = -1, dragId = -1, playing = -1, pen = 0, toastTicks = 0, confirmTicks = 0;
  float dragY = 0, dragStart = 0, t = 0, press = 0; bool sliding = false, drawing = false;
  juce::String toast, stroke;
  const float thumbX[4] = {306, 416, 529, 646};

  float scale() const { return (float)getWidth() / 1280.f; }
  int anim() const { return (int)pr.state.state.getProperty("anim", 0); }
  bool animOn() const { return (bool)pr.state.state.getProperty("animOn", true); }
  void setAnim(int a) { pr.state.state.setProperty("anim", a, nullptr); }
  void say(const juce::String& s) { toast = s; toastTicks = 60; }
  void toggle(int id) { pr.set(id, pr.get(id) > .5f ? 0.f : 1.f); }
  void startDrag(int id, float y) { dragId = id; dragY = y; dragStart = pr.get(id); pr.param(id)->beginChangeGesture(); }
  void slide(float x) { pr.set(dragId, juce::jlimit(0.f, 100.f, (x - 964) / 218.f * 100.f)); }
  void release() {
    if (grabbed >= 0) saveGarden();
    grabbed = -1;
    if (dragNote >= 0 && !fresh && !moved && dragNote < (int)pr.melody.notes.size())  // clic sin arrastrar: quitar
      editMelody([&] { pr.melody.notes.erase(pr.melody.notes.begin() + dragNote); });
    dragNote = -1;
    if (dragId >= 0) pr.param(dragId)->endChangeGesture();
    if (playing >= 0) pr.keys.noteOff(1, playing, 0);
    if (drawing) pr.state.state.setProperty("draw", pr.state.state.getProperty("draw").toString() + stroke + ";", nullptr);
    dragId = playing = -1; sliding = drawing = orbiting = midiArmed = false;
    dragNote = -1;
  }
  void addPoint(Pt m) {
    if (stroke.length() < 4000) stroke << " " << juce::roundToInt(juce::jlimit(294.f, 850.f, m.x)) << " " << juce::roundToInt(juce::jlimit(182.f, 468.f, m.y));
  }
  void refresh() { dirty = true; repaint(); }
  void repaintStage() { repaint((stage() * scale()).getSmallestIntegerContainer()); }
  void timerCallback() override {
    if (animOn()) t += 1.f / 30.f;
    if (autoAnim && tick % 180 == 179) setAnim((anim() + 1) % 12);
    press = pr.voices > 0 && animOn() ? 1.f : 0.f;
    if (toastTicks > 0) --toastTicks;
    if (confirmTicks > 0) --confirmTicks;
    const int cur = pr.currentPreset();
    if (cur != lastPreset) { lastPreset = cur; if (cur < first || cur > first + 4) first = juce::jlimit(0, pr.numPresets() - 5, cur); }
    first = juce::jlimit(0, pr.numPresets() - 5, first);
    double sig = cur + 1000.0 * (toastTicks > 0) + 2000.0 * (confirmTicks > 0) + 4000.0 * anim() + 16000.0 * animOn() + 32000.0 * pr.melPlaying;
    for (int i = 0; i < nos::COUNT; ++i) sig = sig * 1.0001 + pr.get(i);
    if (++tick % 8 == 0) footer = pr.voices * 1000 + pr.lastNote;
    sig += footer * 7.0;
    if (sig != signature) { signature = sig; refresh(); return; }
    if (tab == 0 && animOn() && (pr.voices > 0 || anim() != 0 || tick % 2 == 0)) repaintStage();
    else if (tab == 5 && pr.playStep != shownStep) { shownStep = pr.playStep; repaint((roll() * scale()).getSmallestIntegerContainer()); }
  }

  void presetMenu() {
    juce::PopupMenu menu;
    for (const char* cat : {"Ambient", "R&B", "Nostalgia", "Experimental", "Plugg", "PluggNB", "Rage", "Bleood", "808 y Bajos", "Vocal", "Vintage"}) {
      juce::PopupMenu sub;
      for (int i = 0; i < nos::numFactory; ++i) if (juce::String(nos::factory[i].cat) == cat) sub.addItem(i + 1, pr.presetName(i), true, i == pr.currentPreset());
      menu.addSubMenu(cat, sub);
    }
    juce::PopupMenu mine, favs;
    for (int i = 0; i < pr.numPresets(); ++i) {
      if (i >= nos::numFactory) mine.addItem(i + 1, pr.presetName(i));
      if (pr.isFavourite(pr.presetName(i))) favs.addItem(i + 1, pr.presetName(i));
    }
    menu.addSubMenu("Mis sonidos", mine, mine.getNumItems() > 0);
    menu.addSubMenu("Favoritos", favs, favs.getNumItems() > 0);
    juce::Component::SafePointer<NostalgiaEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withParentComponent(this), [safe](int r) { if (safe != nullptr && r > 0) safe->pr.loadPreset(r - 1); });
  }
  void choiceMenu(int id, const char** names, int n) {
    juce::PopupMenu menu;
    for (int i = 0; i < n; ++i) menu.addItem(i + 1, names[i], true, i == (int)pr.get(id));
    juce::Component::SafePointer<NostalgiaEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withParentComponent(this), [safe, id](int r) { if (safe != nullptr && r > 0) safe->pr.set(id, (float)(r - 1)); });
  }

  static R engineR(int i) { return { 308.f + (i % 6) * 89.f, 178.f + (i / 6) * 52.f, 85, 42 }; }
  bool engineClick(Pt m) {
    for (int i = 0; i < 12; ++i) if (engineR(i).contains(m)) { pr.set(nos::engine, (float)i); return true; }
    for (int i = 0; i < 4; ++i) if (R(310.f + i * 132, 315, 124, 36).contains(m)) { pr.set(nos::scale, (float)i); return true; }
    if (R(310,385,160,42).contains(m)) toggle(nos::chord);
    else if (R(490,385,160,42).contains(m)) toggle(nos::mono);
    else if (R(670,385,160,42).contains(m)) pr.set(nos::octave, pr.get(nos::octave) >= 2 ? -2.f : pr.get(nos::octave) + 1);
    else return false;
    return true;
  }
  void button(Graphics& g, R r, const juce::String& s, bool on) { box(g, r, on ? lilac : paper); text(g, s, r, 16); }

  // borra una zona del dibujo para escribir encima el valor actual
  void patch(Graphics& g, float cx, float cy, float w, float h, const juce::String& v, float size) {
    R r(cx - w / 2, cy - h / 2, w, h);
    g.setColour(paper); g.fillRect(r); text(g, v, r, size);
  }
  void drawHeader(Graphics& g) {
    button(g, {880,24,120,38}, "Tema", false);
    button(g, {560,24,170,38}, U("Melodías"), tab == 5);
    if (!pr.isFavourite(pr.presetName(pr.currentPreset()))) heart(g, 792, 42, 36, false);
    if (tab > 0 && tab < 5) { g.setColour(ink); g.fillRoundedRectangle(tabR[tab].getX() + 14, 122, tabR[tab].getWidth() - 28, 5, 2.5f); }
  }
  void drawPresets(Graphics& g) {
    patch(g, 140, 216, 160, 26, {}, 18);
    text(g, pr.presetName(pr.currentPreset()), {66,203,164,26}, 18, juce::Justification::centredLeft);
    g.setColour(paper); g.fillRect(33.f, 251.f, 236.f, 192.f);
    for (int row = 0; row < 5; ++row) {
      const int i = first + row; if (i >= pr.numPresets()) break;
      const float y = 252 + row * 37.f;
      if (i == pr.currentPreset()) { g.setColour(lilac); g.fillRect(33.f, y, 236.f, 36.f); }
      noteIcon(g, 48, y + 18, 20); text(g, pr.presetName(i), {62,y,180,36}, 17, juce::Justification::centredLeft);
      if (pr.isFavourite(pr.presetName(i))) heart(g, 254, y + 18, 14, true);
    }
    if (confirmTicks > 0) { g.setColour(pink.withAlpha(.5f)); g.fillRoundedRectangle(113, 460, 60, 55, 8); }
  }
  int pianoNote(Pt m) const {  // la cara visible mas cercana bajo el raton
    for (auto it = faces.rbegin(); it != faces.rend(); ++it) {
      Path p = facePath(*it);
      if (p.contains(m)) return it->key;
    }
    return -1;
  }
  static Path facePath(const cat3d::Face& f) {
    Path p; p.startNewSubPath(f.x[0], f.y[0]);
    for (int i = 1; i < 4; ++i) p.lineTo(f.x[i], f.y[i]);
    p.closeSubPath(); return p;
  }
  bool big() const { return folded && tab == 0; }
  R stage() const { return { 288, 134, 566, big() ? 476.f : 340.f }; }
  float down() const { return big() ? 70.f : 0.f; }
  void drawScene(Graphics& g) {  // cielo
    g.setGradientFill(juce::ColourGradient(Colour(dark ? 0xff1d1b3d : 0xff8fdcf7), 0, 134, Colour(dark ? 0xff5a4a7d : 0xfffde3ea), 0, stage().getBottom(), false));
    g.fillRoundedRectangle(stage().reduced(4), 16);
    Path p; p.addRoundedRectangle(stage().reduced(4), 16); sketch(g, p);
  }
  static R gardenButton(int i) { return { 298.f + i * 98, 144, 92, 24 }; }
  bool isDog() const { return (bool)pr.state.state.getProperty("dog", false); }
  void loadGarden() {
    items.clear();
    for (auto& part : juce::StringArray::fromTokens(pr.state.state.getProperty("garden").toString(), ";", "")) {
      auto v = juce::StringArray::fromTokens(part, " ", "");
      if (v.size() == 3 && items.size() < 40) items.push_back({ juce::jlimit(0, 4, v[0].getIntValue()), v[1].getFloatValue(), v[2].getFloatValue() });
    }
    if (items.size() < 2 || items[0].type != 0 || items[1].type != 1) items = cat3d::garden();
  }
  void saveGarden() {
    juce::String s;
    for (auto& it : items) s << it.type << " " << it.x << " " << it.z << ";";
    pr.state.state.setProperty("garden", s, nullptr);
  }
  int objectAt(Pt m) const {
    for (auto it = faces.rbegin(); it != faces.rend(); ++it) if (facePath(*it).contains(m)) return it->obj;
    return -1;
  }
  bool gardenDown(Pt m, bool right) {
    if (!stage().contains(m)) return false;
    for (int i = 0; i < 4; ++i) if (gardenButton(i).contains(m)) {
      if (i == 3) pr.state.state.setProperty("dog", !isDog(), nullptr);
      else if (i == 2) { items = cat3d::garden(); yaw = .12f; pitch = .46f; zoom = 1.2f; }
      else if (items.size() < 40) {
        auto& r = juce::Random::getSystemRandom();
        items.push_back({ i == 0 ? 2 : 3, r.nextFloat() * 280 - 140, r.nextFloat() * 80 + 50 });
      }
      saveGarden(); return true;
    }
    if (pianoNote(m) >= 0) return false;
    last = m; grabbed = objectAt(m);
    if (right) { if (grabbed >= 2) { items.erase(items.begin() + grabbed); saveGarden(); } grabbed = -1; return true; }
    if (grabbed < 0) orbiting = true;
    return true;
  }
  void moveObject(Pt m) {
    if (grabbed < 0 || grabbed >= (int)items.size()) return;
    const float z = zoom * (big() ? 1.3f : 1.f), dx = (m.x - last.x) / z, dz = (m.y - last.y) / (z * juce::jmax(.3f, std::sin(pitch)));
    auto& it = items[(size_t)grabbed];
    it.x = juce::jlimit(-230.f, 230.f, it.x + dx * std::cos(yaw) - dz * std::sin(yaw));
    it.z = juce::jlimit(-170.f, 170.f, it.z + dx * std::sin(yaw) + dz * std::cos(yaw));
    last = m;
  }
  void drawCat(Graphics& g) {
    faces = cat3d::build(yaw, pitch, zoom * (big() ? 1.3f : 1.f), t, anim(), press, playing, items, isDog());
    for (auto& f : faces) for (float& y : f.y) y += down();
    const R st = stage();
    const float k = juce::jmin(1.25f, scale() * ps);
    const int w = juce::roundToInt(st.getWidth() * k), h = juce::roundToInt(st.getHeight() * k);
    ss.resize((size_t)w * h * 4);
    raster::scene(ss.data(), w * 2, h * 2, faces, st.getX(), st.getY(), k * 2);
    if (catImage.getWidth() != w || catImage.getHeight() != h) catImage = juce::Image(juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
    {
      juce::Image::BitmapData data(catImage, juce::Image::BitmapData::writeOnly);
      for (int y = 0; y < h; ++y)
        raster::half(ss.data() + (size_t)y * 4 * w, ss.data() + (size_t)(y * 2 + 1) * 2 * w, reinterpret_cast<uint32_t*>(data.getLinePointer(y)), w);
    }
    g.drawImage(catImage, st);
    const char* const names[] = {"+ Margarita", "+ Lirio", "Reiniciar", isDog() ? "Ver gato" : "Ver perro"};
    for (int i = 0; i < 4; ++i) { g.setColour(paper.withAlpha(.88f)); g.fillRoundedRectangle(gardenButton(i), 8); text(g, names[i], gardenButton(i), 14); }
    text(g, U("Arrastra objetos para moverlos · arrastra el cielo para girar · clic derecho quita flores"), {292, stage().getBottom() - 22, 558, 16}, 11);
    if (animOn() && (pr.voices > 0 || anim() == 1 || anim() == 10))
      for (int i = 0; i < 5; ++i) {
        const float ph = std::fmod(t * .45f + i / 5.f, 1.f);
        noteIcon(g, 640 + i * 36.f + std::sin(t * 3 + i) * 10, 300 - ph * 140, 30 - ph * 14);
      }
    if (animOn() && anim() == 3) for (int i = 0; i < 3; ++i) {
      const float ph = std::fmod(t * .3f + i / 3.f, 1.f);
      text(g, "z", {560 + ph * 70, 220 - ph * 80 + down(), 40, 40}, 18 + ph * 22);
    }
    if (animOn() && (anim() == 2 || anim() == 8)) for (int i = 0; i < 6; ++i)
      heart(g, 330.f + i * 95, 260 - std::fmod(t * 60 + i * 37, 110.f), 16, true);
  }
  void drawCanvas(Graphics& g) {
    g.setColour(paper); g.fillRect(288.f, 134.f, 566.f, 340.f);
    g.setColour(juce::Colours::white); g.fillRoundedRectangle(292, 140, 560, 330, 8);
    Path border; border.addRoundedRectangle(292.f, 140.f, 560.f, 330.f, 8.f); sketch(g, border);
    for (int i = 0; i < 5; ++i) { g.setColour(penColour(i)); g.fillEllipse(304.f + i * 36, 148, 24, 24); if (i == pen) g.drawEllipse(301.f + i * 36, 145, 30, 30, 2); }
    g.setColour(Colour(0xffeeeaf0)); g.fillRoundedRectangle(755, 145, 90, 30, 8); text(g, "Borrar", {755,145,90,30}, 16, juce::Justification::centred, Colour(0xff1d1a1c));
    auto lines = juce::StringArray::fromTokens(pr.state.state.getProperty("draw").toString(), ";", "");
    if (drawing) lines.add(stroke);
    for (auto& line : lines) {
      auto n = juce::StringArray::fromTokens(line, " ", "");
      if (n.size() < 3) continue;
      Path p; p.startNewSubPath(n[1].getFloatValue(), n[2].getFloatValue());
      for (int i = 1; i + 1 < n.size(); i += 2) p.lineTo(n[i].getFloatValue() + .1f, n[i + 1].getFloatValue());
      g.setColour(penColour(juce::jlimit(0, 4, n[0].getIntValue()))); g.strokePath(p, juce::PathStrokeType(4, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
  }
  static Colour penColour(int i) {
    static const juce::uint32 c[] = {0xff1d1a1c, 0xffe2607e, 0xff5a86c5, 0xff5fa873, 0xffe7a72f}; return Colour(c[i]);
  }

  // ---- melodias: rejilla de 64 pasos x 15 notas ----
  static R roll() { return { 296, 184, 552, 240 }; }
  static R noteR(const mel::Note& n) { return { 296 + n.step * 8.625f, 184 + (14 - n.deg) * 16.f, n.len * 8.625f - 1, 15 }; }
  static R foot(int i) { return { 296.f + i * 92.5f, 430, 89, 36 }; }
  void drawMelody(Graphics& g) {
    g.setColour(paper); g.fillRect(288.f, 134.f, 566.f, 340.f);
    auto& m = pr.melody;
    for (int b = 0; b < 4; ++b) button(g, {296.f + b * 76, 142, 72, 34}, juce::String(m.chordName(b)), false);
    button(g, {604,142,116,34}, U(mel::styles[m.style]), false);
    button(g, {724,142,124,34}, "Generar", true);
    for (int d = 0; d <= 14; ++d) { g.setColour(d % 7 == 0 ? lilac.withAlpha(.6f) : lilac.withAlpha(d % 2 ? .12f : .25f)); g.fillRect(296.f, 184 + (14 - d) * 16.f, 552.f, 15.f); }
    g.setColour(ink.withAlpha(.3f)); for (int s = 0; s <= 64; s += 4) g.drawLine(296 + s * 8.625f, 184, 296 + s * 8.625f, 424, s % 16 == 0 ? 2.f : .6f);
    for (auto& n : m.notes) { g.setColour(pink); g.fillRoundedRectangle(noteR(n), 4); g.setColour(ink); g.drawRoundedRectangle(noteR(n), 4, 1.4f); }
    static const char* const roots[] = {"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"};
    button(g, foot(0), pr.melPlaying ? "Parar" : "Tocar", pr.melPlaying.load());
    button(g, foot(1), pr.melBacking ? U("Acordes sí") : U("Acordes no"), pr.melBacking.load());
    button(g, foot(2), juce::String("Tono ") + roots[m.root], false);
    button(g, foot(3), m.minor ? "Menor" : "Mayor", false);
    button(g, foot(4), "Vaciar", false);
    button(g, foot(5), "MIDI >", false);
  }
  void melodyDown(Pt m, bool right) {
    auto& md = pr.melody;
    for (int b = 0; b < 4; ++b) if (R(296.f + b * 76, 142, 72, 34).contains(m)) { chordMenu(b); return; }
    if (R(604,142,116,34).contains(m)) { choose(mel::styles, 5, md.style, [](NostalgiaEditor& e, int i) { e.editMelody([&] { e.pr.melody.style = i; e.pr.melody.generate(); }); }); return; }
    if (R(724,142,124,34).contains(m)) editMelody([&] { md.generate(); });
    else if (foot(0).contains(m)) pr.melPlaying = !pr.melPlaying;
    else if (foot(1).contains(m)) pr.melBacking = !pr.melBacking;
    else if (foot(2).contains(m)) editMelody([&] { md.root = (md.root + 1) % 12; });
    else if (foot(3).contains(m)) editMelody([&] { md.minor = !md.minor; });
    else if (foot(4).contains(m)) editMelody([&] { md.notes.clear(); });
    else if (foot(5).contains(m)) midiArmed = true;
    else if (roll().contains(m)) {
      int hitNote = -1;
      for (int i = 0; i < (int)md.notes.size(); ++i) if (noteR(md.notes[(size_t)i]).contains(m)) hitNote = i;
      if (right) { if (hitNote >= 0) editMelody([&] { md.notes.erase(md.notes.begin() + hitNote); }); return; }
      fresh = false; moved = false;
      if (hitNote < 0 && md.notes.size() < 190) {
        fresh = true;
        editMelody([&] { md.notes.push_back({ juce::jlimit(0, 63, (int)((m.x - 296) / 8.625f)), 2, juce::jlimit(0, 14, 14 - (int)((m.y - 184) / 16)) }); });
        hitNote = (int)md.notes.size() - 1;
      }
      dragNote = hitNote;
      if (dragNote >= 0) grab = (int)((m.x - 296) / 8.625f) - md.notes[(size_t)dragNote].step;
    }
  }
  void moveNote(Pt m) {
    if (dragNote < 0 || dragNote >= (int)pr.melody.notes.size()) return;
    const int step = juce::jlimit(0, 63, (int)((m.x - 296) / 8.625f) - grab), deg = juce::jlimit(0, 14, 14 - (int)std::floor((m.y - 184) / 16));
    auto& n = pr.melody.notes[(size_t)dragNote];
    if (n.step != step || n.deg != deg) moved = true, editMelody([&] { n.step = step; n.deg = deg; });
  }
  template <typename Fn> void editMelody(Fn fn) {
    { const juce::SpinLock::ScopedLockType lock(pr.melLock); fn(); }
    pr.melFlush = true; refresh();
  }
  void chordMenu(int bar) {
    juce::PopupMenu menu; const int old = pr.melody.chord[bar];
    for (int c = 0; c < 7; ++c) { pr.melody.chord[bar] = c; menu.addItem(c + 1, juce::String(pr.melody.chordName(bar)), true, c == old); }
    pr.melody.chord[bar] = old;
    juce::Component::SafePointer<NostalgiaEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withParentComponent(this), [safe, bar](int r) {
      if (safe != nullptr && r > 0) safe->editMelody([&] { safe->pr.melody.setChord(bar, r - 1); });
    });
  }
  void choose(const char* const* names, int n, int current, std::function<void(NostalgiaEditor&, int)> done) {
    juce::PopupMenu menu;
    for (int i = 0; i < n; ++i) menu.addItem(i + 1, U(names[i]), true, i == current);
    juce::Component::SafePointer<NostalgiaEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withParentComponent(this), [safe, done](int r) { if (safe != nullptr && r > 0) done(*safe, r - 1); });
  }
  void dragMidi() {
    juce::MidiMessageSequence seq;
    auto add = [&](int pitch, int step, int len, int vel) {
      seq.addEvent(juce::MidiMessage::noteOn(1, pitch, (juce::uint8)vel), step * 24.0);
      seq.addEvent(juce::MidiMessage::noteOff(1, pitch), (step + len) * 24.0 - 1);
    };
    for (auto& n : pr.melody.notes) add(pr.melody.pitch(n.deg), n.step, n.len, 100);
    if (pr.melBacking) for (int b = 0; b < 4; ++b) for (int k = 0; k < 3; ++k) add(pr.melody.chordPitch(b, k), b * 16, 16, 64);
    seq.sort(); seq.updateMatchedPairs();
    juce::MidiFile file; file.setTicksPerQuarterNote(96); file.addTrack(seq);
    const auto out = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("nostalgia-melodia.mid");
    out.deleteFile();
    { juce::FileOutputStream stream(out); if (!stream.openedOk()) return; file.writeTo(stream); }
    juce::DragAndDropContainer::performExternalDragDropOfFiles({ out.getFullPathName() }, false, this);
  }

  void drawEngine(Graphics& g) {
    box(g, {292,140,560,330}, mint.withAlpha(.25f));
    text(g, "Motor de sonido", {310,145,300,30}, 19, juce::Justification::centredLeft);
    for (int i = 0; i < 12; ++i) button(g, engineR(i), U(engines[i]), i == (int)pr.get(nos::engine));
    text(g, "Escala (en Do)", {310,282,300,30}, 19, juce::Justification::centredLeft);
    for (int i = 0; i < 4; ++i) button(g, {310.f + i * 132, 315, 124, 36}, U(scales[i]), i == (int)pr.get(nos::scale));
    button(g, {310,385,160,42}, "Acordes", pr.get(nos::chord) > .5f);
    button(g, {490,385,160,42}, "Mono", pr.get(nos::mono) > .5f);
    button(g, {670,385,160,42}, "Octava " + juce::String((int)pr.get(nos::octave)), pr.get(nos::octave) != 0);
  }
  void drawFx(Graphics& g) {
    box(g, {292,140,560,330}, lemon.withAlpha(.25f));
    text(g, "Tiempo del retardo", {340,310,300,30}, 19, juce::Justification::centredLeft);
    for (int i = 0; i < 4; ++i) button(g, {340.f + i * 118, 350, 112, 40}, dtimes[i], i == (int)pr.get(nos::dtime));
  }
  void drawKnob(Graphics& g, const Knob& k) {
    const float v = pr.get(k.id), norm = pr.param(k.id)->convertTo0to1(v), a = -2.35f + norm * 4.7f;
    const juce::String value = k.id == nos::rhythm ? juce::String(rhythms[(int)v]) : juce::String((int)v) + "%";
    if (k.tab < 0) {
      if (k.id == nos::cutoff) patch(g, 957, 356, 46, 22, value, 17);
      else if (k.id == nos::env) patch(g, 1209, 356, 46, 22, value, 17);
      else if (k.id == nos::res) patch(g, k.x, 383, 50, 16, value, 16);
      else if (k.r > 20) patch(g, k.id == nos::sustain ? 1167.f : k.x, 253, 54, 18, value, 16);
      else patch(g, k.x, 510, 62, 16, value, 15);
    } else {
      text(g, U(k.label), {k.x - 70, k.y - k.r - 26, 140, 18}, 17);
      text(g, value, {k.x - 50, k.y + k.r + 6, 100, 18}, 15);
    }
    // arco de valor, aro, tapa y marcador
    Path track, fill; track.addCentredArc(k.x, k.y, k.r + 4, k.r + 4, 0, -2.35f, 2.35f, true); fill.addCentredArc(k.x, k.y, k.r + 4, k.r + 4, 0, -2.35f, a, true);
    g.setColour(ink.withAlpha(.18f)); g.strokePath(track, juce::PathStrokeType(3.5f));
    g.setColour(Colour(0xffee7f9b)); g.strokePath(fill, juce::PathStrokeType(3.5f));
    orb(g, k.x, k.y, k.r, pink);
    orb(g, k.x, k.y - 1, k.r * .68f, paper);
    orb(g, k.x + std::sin(a) * k.r * .45f, k.y - 1 - std::cos(a) * k.r * .45f, k.r * .14f + 1, ink);
  }
  static R animButton(int i) { return { 304.f + (i % 4) * 115, 512.f + (i / 4) * 34, 110, 30 }; }
  void drawAnimation(Graphics& g) {
    button(g, {802,482,32,24}, "-", false);
    button(g, {690,482,104,24}, autoAnim ? U("Auto sí") : U("Auto no"), autoAnim);
    const char* const names[] = {"Tocar","Bailar","Saltar","Dormir","Saludar","Girar","Rock","Estirarse","Amor","Mariposa","Maullar","Caminar"};
    for (int i = 0; i < 12; ++i) button(g, animButton(i), names[i], i == anim());
    if (!animOn()) {
      box(g, {773,547,53,28}, paper, 14); g.setColour(ink); g.drawEllipse(776, 550, 22, 22, 2);
      patch(g, 792, 530, 44, 22, "OFF", 17);
    }
  }
  void drawRight(Graphics& g) {
    text(g, juce::String((int)pr.get(nos::volume)), {1140,145,48,24}, 16, juce::Justification::centredRight);
    if (pr.get(nos::ftype) > .5f) {
      patch(g, 1150, 309, 76, 18, "Paso Alto", 14);
      box(g, {1192,287,50,22}, pink, 11); g.setColour(paper); g.fillEllipse(1222, 289, 18, 18);
    }
    patch(g, 1135, 423, 164, 19, juce::String("LFO > ") + dests[(int)pr.get(nos::lfodest)], 16);
    const int fx[] = {nos::reverb, nos::chorus, nos::delay}; const Colour cols[] = {lilac, mint, peach};
    for (int i = 0; i < 3; ++i) {
      const float y = 569 + i * 30.f, v = pr.get(fx[i]);
      g.setColour(paper); g.fillRect(960.f, y - 11, 228.f, 22.f);
      g.setColour(paper.darker(.18f)); g.fillRoundedRectangle(964, y - 6, 218, 12, 6);  // ranura hundida
      g.setColour(juce::Colours::black.withAlpha(.2f)); g.fillRoundedRectangle(967, y - 5, 212, 4, 2);
      g.setGradientFill(juce::ColourGradient(cols[i].brighter(.4f), 0, y - 5, cols[i].darker(.25f), 0, y + 5, false)); g.fillRoundedRectangle(965, y - 4, 216 * v / 100, 9, 4);
      g.setColour(ink); g.drawRoundedRectangle(964, y - 6, 218, 12, 6, 1.5f);
      orb(g, 964 + 218 * v / 100, y, 10, paper);
      patch(g, 1215, y, 46, 20, juce::String((int)v) + "%", 16);
    }
  }
  void drawFooter(Graphics& g) {
    patch(g, 92, 688, 140, 28, "VOZ: " + juce::String(pr.voices.load()) + " / " + juce::String(nos::Synth::VOICES), 20);
    patch(g, 232, 688, 70, 28, pr.get(nos::mono) > .5f ? "MONO" : "POLY", 20);
    patch(g, 375, 688, 150, 28, "TONO: " + juce::MidiMessage::getMidiNoteName(pr.lastNote, true, true, 5), 20);
    patch(g, 915, 688, 160, 28, "FS: " + juce::String((int)pr.getSampleRate()) + " Hz", 20);
    patch(g, 1100, 688, 110, 28, "BUF: " + juce::String(pr.blockSize.load()), 20);
    if (pr.get(nos::chord) > .5f) heart(g, 1225, 688, 34, true);
  }
};

juce::AudioProcessorEditor* NostalgiaProcessor::createEditor() { return new NostalgiaEditor(*this); }
