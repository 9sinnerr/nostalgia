// Interfaz dibujada a mano. Todo se expresa en un lienzo de 1280 x 720.
#include "Plugin.h"
using juce::Colour; using juce::Path; using juce::Graphics;
using R = juce::Rectangle<float>; using Pt = juce::Point<float>;

namespace {
const Colour ink(0xff1d1a1c), paper(0xfffdfaf6), lilac(0xffd9c8ec), peach(0xfff9cfa3), mint(0xffc3e3cb),
  lemon(0xfffbe9a0), pink(0xfff6bcc8), sky(0xff9dbbe0), fur(0xff2b282c);
const char* tabNames[] = {"Presets", "Sonido", "Motor", "FX", "Dibujar"};
const R tabR[] = {{10,75,256,53},{266,75,247,53},{513,75,247,53},{760,75,239,53},{999,75,271,53}};
const char* engines[] = {"Teclado suave","Piano eléctrico","Nube","Campana","Cuerda","Flauta","8 bits","Coro"};
const char* rhythms[] = {"Libre","1/1","1/2","1/4","1/8","1/16"};
const char* dests[] = {"Filtro","Tono","Volumen","Paneo"};
const char* scales[] = {"Libre","Mayor","Menor","Pentatónica"};
const char* dtimes[] = {"1/8","1/8 punto","1/4","1/4 punto"};
const Colour pens[] = {ink, Colour(0xffe2607e), Colour(0xff5a86c5), Colour(0xff5fa873), Colour(0xffe7a72f)};
// pestaña (-1 = siempre), parametro, x, y, radio, etiqueta
struct Knob { int tab, id; float x, y, r; const char* label; };
const Knob knobs[] = {
 {-1,nos::attack,926,217,22,"ATAQUE"},{-1,nos::decay,1042,217,22,"DECAIMIENTO"},{-1,nos::sustain,1159,217,22,"SOSTÉN"},
 {-1,nos::cutoff,908,357,19,"CORTE"},{-1,nos::res,1038,357,19,"RES"},{-1,nos::env,1159,357,19,"ENV"},
 {-1,nos::depth,994,461,19,"PROFUND."},{-1,nos::speed,1087,461,19,"VELOCI."},{-1,nos::rhythm,1184,461,19,"RITMO"},
 {1,nos::release,380,210,34,"RELAJACIÓN"},{1,nos::volume,570,210,34,"VOLUMEN"},{1,nos::timbre,760,210,34,"TIMBRE"},
 {1,nos::detune,380,360,34,"DESAFINAR"},{1,nos::sub,570,360,34,"SUBGRAVE"},{1,nos::glide,760,360,34,"GLIDE"},
 {3,nos::wow,365,220,34,"CINTA"},{3,nos::noise,510,220,34,"VINILO"},{3,nos::drive,655,220,34,"CALIDEZ"},{3,nos::crush,790,220,34,"LOFI"}};

void text(Graphics& g, const juce::String& s, R r, float size, juce::Justification j = juce::Justification::centred, Colour c = ink) {
  g.setColour(c); g.setFont(juce::Font(juce::FontOptions("Comic Sans MS", size, juce::Font::plain))); g.drawText(s, r, j, false);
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
void box(Graphics& g, R r, Colour fill, float corner = 8.f) { Path p; p.addRoundedRectangle(r, corner); g.setColour(fill); g.fillPath(p); sketch(g, p); }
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
    setResizable(true, true);
    setResizeLimits(640, 360, 1920, 1080);
    getConstrainer()->setFixedAspectRatio(16.0 / 9.0);
    setSize(1152, 648);
    startTimerHz(30);
  }
  ~NostalgiaEditor() override { release(); }

  void paint(Graphics& g) override {
    g.addTransform(juce::AffineTransform::scale(scale()));
    g.fillAll(paper);
    box(g, {8,8,1264,704}, paper);
    drawHeader(g);
    drawPresets(g);
    if (tab == 1) box(g, {292,140,560,330}, peach.withAlpha(.18f));
    else if (tab == 2) drawEngine(g);
    else if (tab == 3) drawFx(g);
    else drawScene(g);
    drawAnimation(g);
    drawRight(g);
    for (auto& k : knobs) if (k.tab < 0 || k.tab == tab) drawKnob(g, k);
    drawFooter(g);
    if (toastTicks > 0) { box(g, {420,620,440,36}, lemon); text(g, toast, {420,620,440,36}, 17); }
  }

  void mouseDown(const juce::MouseEvent& e) override {
    const Pt m = e.position / scale(); const float x = m.x, y = m.y;
    auto hit = [&](float a, float b, float w, float h) { return R(a, b, w, h).contains(m); };
    for (int i = 0; i < 5; ++i) if (tabR[i].contains(m)) { tab = i; repaint(); return; }
    if (hit(770,20,45,45)) pr.toggleFavourite(pr.presetName(pr.currentPreset()));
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
    else if (hit(306,518,445,90)) { for (int i = 0; i < 4; ++i) if (hit(thumbX[i],518,103,87)) setAnim(i); }
    else if (hit(327,615,52,28)) setAnim(0);
    else if (hit(437,615,52,28)) setAnim((anim() + 3) % 4);
    else if (hit(552,615,52,28)) setAnim((anim() + 1) % 4);
    else if (hit(770,545,60,32)) pr.state.state.setProperty("animOn", !animOn(), nullptr);
    else if (hit(775,595,53,45)) tab = 4;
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
    repaint();
  }

  void mouseDrag(const juce::MouseEvent& e) override {
    const Pt m = e.position / scale();
    if (drawing) addPoint(m);
    else if (sliding) slide(m.x);
    else if (dragId >= 0) {
      auto* p = pr.param(dragId); const auto range = p->getNormalisableRange();
      p->setValueNotifyingHost(p->convertTo0to1(range.snapToLegalValue(juce::jlimit(range.start, range.end, dragStart + (dragY - m.y) / 150.f * (range.end - range.start)))));
    }
    else if (playing >= 0) { const int n = pianoNote(m); if (n >= 0 && n != playing) { pr.keys.noteOff(1, playing, 0); playing = n; pr.keys.noteOn(1, n, .8f); } }
    repaint();
  }
  void mouseUp(const juce::MouseEvent&) override { release(); }
  void mouseDoubleClick(const juce::MouseEvent& e) override {
    const Pt m = e.position / scale();
    for (auto& k : knobs) if ((k.tab < 0 || k.tab == tab) && m.getDistanceFrom({k.x, k.y}) < k.r + 8) {
      auto* p = pr.param(k.id); p->setValueNotifyingHost(p->getDefaultValue()); }
  }
  void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override {
    const Pt m = e.position / scale(); const int dir = w.deltaY > 0 ? 1 : -1;
    if (R(20,145,263,300).contains(m)) first = juce::jlimit(0, pr.numPresets() - 5, first - dir);
    for (auto& k : knobs) if ((k.tab < 0 || k.tab == tab) && m.getDistanceFrom({k.x, k.y}) < k.r + 8)
      pr.set(k.id, pr.get(k.id) + dir * (k.id == nos::rhythm ? 1.f : 3.f));
    repaint();
  }

private:
  NostalgiaProcessor& pr;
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
    if (dragId >= 0) pr.param(dragId)->endChangeGesture();
    if (playing >= 0) pr.keys.noteOff(1, playing, 0);
    if (drawing) pr.state.state.setProperty("draw", pr.state.state.getProperty("draw").toString() + stroke + ";", nullptr);
    dragId = playing = -1; sliding = drawing = false;
  }
  void addPoint(Pt m) {
    if (stroke.length() < 4000) stroke << " " << juce::roundToInt(juce::jlimit(294.f, 850.f, m.x)) << " " << juce::roundToInt(juce::jlimit(182.f, 468.f, m.y));
  }
  void timerCallback() override {
    if (animOn()) t += 1.f / 30.f;
    press = pr.voices > 0 && animOn() ? 1.f : 0.f;
    if (toastTicks > 0) --toastTicks;
    if (confirmTicks > 0) --confirmTicks;
    const int cur = pr.currentPreset();
    if (cur != lastPreset) { lastPreset = cur; if (cur < first || cur > first + 4) first = juce::jlimit(0, pr.numPresets() - 5, cur); }
    first = juce::jlimit(0, pr.numPresets() - 5, first);
    repaint();
  }

  void presetMenu() {
    juce::PopupMenu menu;
    for (const char* cat : {"Ambient", "R&B", "Nostalgia", "Experimental"}) {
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

  static R engineR(int i) { return { 310.f + (i % 4) * 132.f, 178.f + (i / 4) * 52.f, 124, 42 }; }
  bool engineClick(Pt m) {
    for (int i = 0; i < 8; ++i) if (engineR(i).contains(m)) { pr.set(nos::engine, (float)i); return true; }
    for (int i = 0; i < 4; ++i) if (R(310.f + i * 132, 315, 124, 36).contains(m)) { pr.set(nos::scale, (float)i); return true; }
    if (R(310,385,160,42).contains(m)) toggle(nos::chord);
    else if (R(490,385,160,42).contains(m)) toggle(nos::mono);
    else if (R(670,385,160,42).contains(m)) pr.set(nos::octave, pr.get(nos::octave) >= 2 ? -2.f : pr.get(nos::octave) + 1);
    else return false;
    return true;
  }
  void button(Graphics& g, R r, const juce::String& s, bool on) { box(g, r, on ? lilac : paper); text(g, s, r, 16); }

  void drawHeader(Graphics& g) {
    box(g, {14,14,96,58}, lilac); cat(g, 62, 46, .3f, 0, 0, 0);
    text(g, "Nostalgia", {130,14,240,58}, 46, juce::Justification::centredLeft); noteIcon(g, 368, 44, 30); noteIcon(g, 406, 40, 30);
    heart(g, 792, 42, 36, pr.isFavourite(pr.presetName(pr.currentPreset())));
    g.setColour(ink); g.drawLine(1163, 48, 1187, 48, 3); g.drawLine(1216, 30, 1240, 55, 3); g.drawLine(1240, 30, 1216, 55, 3);
    const Colour cols[] = {lilac, peach, mint, lemon, pink};
    for (int i = 0; i < 5; ++i) {
      box(g, tabR[i], cols[i].withAlpha(i == tab ? 1.f : .6f), 2);
      text(g, tabNames[i], tabR[i], i == tab ? 27.f : 23.f);
    }
  }
  void drawPresets(Graphics& g) {
    box(g, {20,145,263,380}, lilac.withAlpha(.25f));
    text(g, "PRESETS", {36,150,120,34}, 20, juce::Justification::centredLeft); heart(g, 152, 167, 18, true);
    box(g, {30,195,241,41}, paper); text(g, pr.presetName(pr.currentPreset()), {62,195,180,41}, 18, juce::Justification::centredLeft); noteIcon(g, 48, 214, 20);
    Path tri; tri.addTriangle(244, 210, 262, 210, 253, 222); g.setColour(ink); g.fillPath(tri);
    box(g, {30,248,242,198}, paper);
    for (int row = 0; row < 5; ++row) {
      const int i = first + row; if (i >= pr.numPresets()) break;
      const float y = 252 + row * 37.f;
      if (i == pr.currentPreset()) { g.setColour(lilac); g.fillRect(33.f, y, 236.f, 36.f); }
      noteIcon(g, 48, y + 18, 20); text(g, pr.presetName(i), {62,y,180,36}, 17, juce::Justification::centredLeft);
      if (pr.isFavourite(pr.presetName(i))) heart(g, 254, y + 18, 14, true);
    }
    box(g, {35,460,60,55}, paper); box(g, {50,472,30,31}, lilac, 2); g.setColour(ink); g.drawRect(56.f, 472.f, 18.f, 11.f, 2.f); g.drawRect(55.f, 489.f, 20.f, 14.f, 2.f);
    box(g, {113,460,60,55}, confirmTicks > 0 ? pink : paper); box(g, {131,477,24,28}, paper, 3); g.drawLine(127, 474, 159, 474, 3); g.drawLine(138, 469, 148, 469, 3);
    Path ring; ring.addEllipse(193, 460, 55, 55); sketch(g, ring);
    Path arc; arc.addCentredArc(220.5f, 487.5f, 13, 13, 0, .6f, 2.7f, true); arc.addCentredArc(220.5f, 487.5f, 13, 13, 0, 3.7f, 5.9f, true); sketch(g, arc, 3);
  }
  void drawScene(Graphics& g) {
    auto cloud = [&](float x, float y, Colour c) { Path p; p.addEllipse(x, y + 15, 60, 35); p.addEllipse(x + 25, y, 55, 45); p.addEllipse(x + 55, y + 14, 55, 36); g.setColour(c); g.strokePath(p, juce::PathStrokeType(2)); };
    cloud(305, 175, Colour(0xffa98fd0)); cloud(718, 180, Colour(0xffe58a9e));
    juce::Random rnd(3); g.setColour(sky);
    for (int i = 0; i < 60; ++i) { const float x = 330 + rnd.nextFloat() * 450; g.drawLine(x, 430 + rnd.nextFloat() * 30, x + 40, 425 + rnd.nextFloat() * 30, 1.5f); }
    cat(g, 470, 240, 1.f, anim(), t, press);
    if (press > 0 || anim() == 1) { noteIcon(g, 645, 185 + std::sin(t * 4) * 8, 46); noteIcon(g, 690, 235 + std::cos(t * 3) * 8, 26); }
    if (anim() == 3) text(g, "z z Z", {590,170,120,40}, 30);
    {
      Graphics::ScopedSaveState save(g); g.addTransform(pianoT());
      Path body; body.addRoundedRectangle(-10, -28, 220, 112, 8); crayon(g, body, pink, Colour(0xffe58a9e)); sketch(g, body);
      for (int i = 0; i < 10; ++i) { box(g, {i * 20.f, 14, 20, 62}, playing == whiteNote(i) ? lemon : paper, 2); }
      for (int i = 0; i < 9; ++i) if (hasBlack(i)) { g.setColour(playing == whiteNote(i) + 1 ? Colour(0xffa98fd0) : ink); g.fillRect(i * 20.f + 13, 14.f, 13.f, 38.f); }
    }
    if (tab == 4) {
      for (int i = 0; i < 5; ++i) { g.setColour(pens[i]); g.fillEllipse(304.f + i * 36, 148, 24, 24); if (i == pen) { g.setColour(ink); g.drawEllipse(301.f + i * 36, 145, 30, 30, 2); } }
      button(g, {755,145,90,30}, "Borrar", false);
    }
    auto lines = juce::StringArray::fromTokens(pr.state.state.getProperty("draw").toString(), ";", "");
    if (drawing) lines.add(stroke);
    for (auto& line : lines) {
      auto n = juce::StringArray::fromTokens(line, " ", "");
      if (n.size() < 3) continue;
      Path p; p.startNewSubPath(n[1].getFloatValue(), n[2].getFloatValue());
      for (int i = 1; i + 1 < n.size(); i += 2) p.lineTo(n[i].getFloatValue() + .1f, n[i + 1].getFloatValue());
      g.setColour(pens[juce::jlimit(0, 4, n[0].getIntValue())]); g.strokePath(p, juce::PathStrokeType(4, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
  }
  static juce::AffineTransform pianoT() { return juce::AffineTransform::rotation(.33f).translated(578, 325); }
  static int whiteNote(int i) { static const int s[] = {0,2,4,5,7,9,11,12,14,16}; return 60 + s[i]; }
  static bool hasBlack(int i) { return i % 7 != 2 && i % 7 != 6; }
  int pianoNote(Pt m) const {
    float x = m.x, y = m.y; pianoT().inverted().transformPoint(x, y);
    if (x < 0 || x >= 200 || y < 14 || y > 76) return -1;
    for (int i = 0; i < 9; ++i) if (hasBlack(i) && y < 52 && x >= i * 20 + 13 && x < i * 20 + 26) return whiteNote(i) + 1;
    return whiteNote((int)(x / 20));
  }
  void drawEngine(Graphics& g) {
    box(g, {292,140,560,330}, mint.withAlpha(.25f));
    text(g, "Motor de sonido", {310,145,300,30}, 19, juce::Justification::centredLeft);
    for (int i = 0; i < 8; ++i) button(g, engineR(i), U(engines[i]), i == (int)pr.get(nos::engine));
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
    const float v = pr.get(k.id);
    const float norm = pr.param(k.id)->convertTo0to1(v), a = -2.35f + norm * 4.7f;
    Path c; c.addEllipse(k.x - k.r, k.y - k.r, k.r * 2, k.r * 2); g.setColour(paper); g.fillPath(c); sketch(g, c);
    g.setColour(ink); g.drawLine(k.x, k.y, k.x + std::sin(a) * k.r * .85f, k.y - std::cos(a) * k.r * .85f, 3);
    text(g, U(k.label), {k.x - 70, k.y - k.r - 24, 140, 18}, k.r > 25 ? 17.f : 14.f);
    text(g, k.id == nos::rhythm ? juce::String(rhythms[(int)v]) : juce::String((int)v) + "%", {k.x - 50, k.y + k.r + 2, 100, 18}, 15);
  }
  void drawAnimation(Graphics& g) {
    box(g, {296,478,545,172}, pink.withAlpha(.3f));
    text(g, U("DIBUJAR / ANIMACIÓN"), {312,483,300,30}, 19, juce::Justification::centredLeft);
    for (int i = 0; i < 4; ++i) {
      box(g, {thumbX[i],518,103,87}, i == anim() ? lilac : paper);
      cat(g, thumbX[i] + 52, 550, .32f, i, i == anim() ? t : .4f, 0);
    }
    text(g, "z z", {690,522,50,20}, 15); noteIcon(g, 497, 535, 18);
    for (int i = 0; i < 3; ++i) {
      const float x = i == 0 ? 327.f : i == 1 ? 437.f : 552.f, d = i == 2 ? 1.f : -1.f;
      box(g, {x,615,52,28}, paper);
      g.setColour(ink); g.drawArrow({x + 26 - d * 13, 629, x + 26 + d * 13, 629}, 2.5f, 10, 9);
    }
    text(g, animOn() ? "ON" : "OFF", {770,518,58,24}, 17);
    box(g, {773,547,53,28}, animOn() ? pink : paper, 14); g.setColour(paper); g.fillEllipse(animOn() ? 800.f : 776.f, 550, 22, 22); g.setColour(ink); g.drawEllipse(animOn() ? 800.f : 776.f, 550, 22, 22, 2);
    box(g, {775,595,53,45}, tab == 4 ? pink : paper); g.setColour(ink); g.drawLine(790, 630, 813, 606, 6); g.drawLine(786, 634, 792, 628, 2);
  }
  void drawRight(Graphics& g) {
    for (R r : { R(861,140,397,128), R(861,277,397,115), R(861,402,397,119), R(861,530,397,122) }) box(g, r, lilac.withAlpha(.18f));
    const auto left = juce::Justification::centredLeft;
    text(g, "SONIDO", {876,143,120,28}, 18, left);
    text(g, "VOL " + juce::String((int)pr.get(nos::volume)), {1140,143,82,28}, 17); heart(g, 1232, 157, 18, true);
    text(g, "FILTRO", {876,281,90,28}, 18, left); heart(g, 968, 296, 18, true);
    text(g, "TIPO", {1110,281,70,18}, 14); text(g, pr.get(nos::ftype) > .5f ? "Paso Alto" : "Paso Bajo", {1105,299,80,18}, 14);
    const bool hp = pr.get(nos::ftype) > .5f;
    box(g, {1192,287,50,22}, hp ? pink : fur, 11); g.setColour(paper); g.fillEllipse(hp ? 1222.f : 1195.f, 289, 18, 18);
    text(g, U("MODULACIÓN"), {874,406,170,28}, 18, left);
    box(g, {1049,409,193,28}, paper); text(g, juce::String("LFO > ") + dests[(int)pr.get(nos::lfodest)], {1056,409,180,28}, 16, left);
    Path wave; wave.startNewSubPath(872, 468);
    const float ys[] = {468,455,490,436,498,448,478,462,468};
    for (int i = 0; i < 9; ++i) wave.lineTo(872 + i * 9.f, ys[i]);
    sketch(g, wave);
    text(g, "EFECTOS", {874,533,150,24}, 18, left);
    const int fx[] = {nos::reverb, nos::chorus, nos::delay}; const char* names[] = {"REVERB","CHORUS","RETARDO"}; const Colour cols[] = {lilac, mint, peach};
    for (int i = 0; i < 3; ++i) {
      const float y = 569 + i * 30.f, v = pr.get(fx[i]);
      text(g, names[i], {874,y - 12,90,24}, 15, left);
      box(g, {964,y - 6,218,12}, paper, 6); g.setColour(cols[i]); g.fillRoundedRectangle(965, y - 5, 216 * v / 100, 10, 5);
      Path dot; dot.addEllipse(964 + 218 * v / 100 - 9, y - 9, 18, 18); g.setColour(paper); g.fillPath(dot); sketch(g, dot);
      text(g, juce::String((int)v) + "%", {1190,y - 12,60,24}, 15);
    }
  }
  void drawFooter(Graphics& g) {
    g.setColour(ink); g.drawLine(8, 660, 1272, 660, 2);
    for (float x : {168.f, 285.f, 990.f, 1190.f}) g.drawLine(x, 672, x, 702, 1.5f);
    const auto left = juce::Justification::centredLeft;
    text(g, "VOZ: " + juce::String(pr.voices.load()) + " / " + juce::String(nos::Synth::VOICES), {28,668,140,40}, 20, left);
    text(g, pr.get(nos::mono) > .5f ? "MONO" : "POLY", {190,668,90,40}, 20);
    text(g, "TONO: " + juce::MidiMessage::getMidiNoteName(pr.lastNote, true, true, 5), {305,668,180,40}, 20, left);
    text(g, "FS: " + juce::String((int)pr.getSampleRate()) + " Hz", {820,668,170,40}, 20, left);
    text(g, "BUF: " + juce::String(pr.blockSize.load()), {1030,668,150,40}, 20, left);
    heart(g, 1230, 689, 30, pr.get(nos::chord) > .5f);
  }
};

juce::AudioProcessorEditor* NostalgiaProcessor::createEditor() { return new NostalgiaEditor(*this); }
