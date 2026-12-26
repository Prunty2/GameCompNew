#include "Helm.h"

#include "Chart.h"
#include "Voyage.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Math/Box2D.h"

#include <cmath>

UTexture2D* MakeChartPaper() {
  TArray64<FColor> pixels;
  pixels.SetNumUninitialized(SoundChart::columns * SoundChart::rows);
  SoundChart::render(pixels.GetData());
  const TConstArrayView64<uint8> bytes(reinterpret_cast<const uint8*>(pixels.GetData()), pixels.Num() * sizeof(FColor));
  return UTexture2D::CreateTransient(SoundChart::columns, SoundChart::rows, PF_B8G8R8A8, NAME_None, bytes);
}

namespace HelmUI {
using namespace Fshing;
using Vec = FVector2D;
using Tint = FLinearColor;

FString nameOf(const char* s) { return UTF8_TO_TCHAR(s); }
Vec xy(Point p) { return {p.x, p.y}; }
Vec direction(double degrees) {
  const double a = FMath::DegreesToRadians(degrees);
  return {std::cos(a), std::sin(a)};
}

Tint paint(uint8 r, uint8 g, uint8 b) { return Tint::FromSRGBColor(FColor(r, g, b)); }
const Tint Midnight = paint(5, 24, 34);
const Tint Bronze = paint(166, 94, 35);
const Tint Signal = paint(255, 130, 93);
const Tint Paper = paint(255, 247, 218);

FString bearingText(double yaw) {
  return FString::Printf(TEXT("%03d°"), (FMath::RoundToInt32(yaw + 90) % 360 + 360) % 360);
}

FString sounding(Point p) {
  return FString::Printf(TEXT("%.1f m"), FMath::Max(0., surveyDepth(p.x, p.y)));
}

FString orderText(Order order) {
  return FString::Printf(TEXT("%d %s"), order.quantity, *nameOf(species[order.kind]));
}

// Chart courses lead to surveyed anchors. World markers follow the actual
// floating buoys, including the deflection when a hull passes close.
Point chartTarget(const Voyage& voyage) {
  const Point target = voyage.target();
  if (voyage.mode == Mode::Sail) {
    for (int i = 0; i < static_cast<int>(UE_ARRAY_COUNT(grounds)); ++i) {
      if ((xy(voyage.buoyPosition(i)) - xy(target)).Size() < .1) return grounds[i].pos;
    }
  }
  return target;
}

// Use Canvas's own glyph metrics, including its DPI and typeface selection.
struct FHelmLabel final : FCanvasTextStringViewItem {
  using FCanvasTextStringViewItem::FCanvasTextStringViewItem;
  using FCanvasTextStringViewItem::GetTextSize;
};

struct FHelm {
  UCanvas& canvas;
  const Voyage& v;
  const double scale, w, h;
  const bool contrast;
  const Tint ink, ivory, brass, mist, hairline;
  FCanvasTriangleItem shapes;

  FHelm(UCanvas& surface, const Voyage& voyage, bool high)
    : canvas(surface), v(voyage), scale(FMath::Min(canvas.ClipX / 1200., canvas.ClipY / 760.)),
      w(canvas.ClipX / scale), h(canvas.ClipY / scale), contrast(high),
      ink(high ? Tint::Black : Midnight), ivory(high ? Tint::White : paint(255, 244, 217)),
      brass(high ? paint(255, 227, 94) : paint(255, 186, 82)),
      mist(high ? Tint::White : paint(179, 209, 210)),
      hairline(mist.CopyWithNewOpacity(high ? .7f : .28f)),
      shapes(FCanvasUVTri{}, FCanvasTileItem(Vec::ZeroVector, Vec::UnitVector, Tint::White).Texture) {
    shapes.BlendMode = SE_BLEND_Translucent;
    shapes.TriangleList.Reset();
  }

  // Keep adjacent linework and fills in a single white-texture Canvas batch.
  void flush() {
    if (shapes.TriangleList.Num()) {
      canvas.DrawItem(shapes);
      shapes.TriangleList.Reset();
    }
  }

  void tri(Vec a, Vec b, Vec c, Tint ca, Tint cb, Tint cc) {
    auto& t = shapes.TriangleList.AddDefaulted_GetRef();
    t.V0_Pos = a * scale; t.V0_Color = ca;
    t.V1_Pos = b * scale; t.V1_Color = cb;
    t.V2_Pos = c * scale; t.V2_Color = cc;
  }

  void triangle(Vec a, Vec b, Vec c, Tint color) { tri(a, b, c, color, color, color); }

  void stroke(Vec a, Vec b, Tint color, double width = 1) {
    Vec n = Vec(a.Y - b.Y, b.X - a.X).GetSafeNormal() * (.5 * FMath::Max(1. / scale, width));
    triangle(a - n, b - n, a + n, color);
    triangle(a + n, b - n, b + n, color);
  }

  void wash(double x, double y, double width, double height, Tint top, Tint bottom) {
    Vec a(x, y), b(x + width, y), c(x + width, y + height), d(x, y + height);
    tri(a, b, c, top, top, bottom);
    tri(a, c, d, top, bottom, bottom);
  }

  void plate(double x, double y, double width, double height, Tint color, double r = 8) {
    if (width <= 0 || height <= 0) return;
    r = FMath::Min(r, .5 * FMath::Min(width, height));
    if (r <= 0) return wash(x, y, width, height, color, color);
    Vec center(x + width / 2, y + height / 2);
    Vec previous(x, y + height - r);
    const int steps = r > 20 ? 18 : 5;
    for (int k = 0; k < 4; ++k) {
      Vec corner(x + (k == 0 || k == 3 ? r : width - r), y + (k < 2 ? r : height - r));
      for (int i = 0; i <= steps; ++i) {
        Vec p = corner + direction(180 + 90 * k + i * 90. / steps) * r;
        triangle(center, previous, p, color);
        previous = p;
      }
    }
  }

  void disc(Vec p, double r, Tint color) { plate(p.X - r, p.Y - r, r * 2, r * 2, color, r); }

  void panel(double x, double y, double width, double height, double r = 10) {
    plate(x, y + 3, width, height, Midnight.CopyWithNewOpacity(.28f), r);
    plate(x, y, width, height, hairline, r);
    plate(x + 1, y + 1, width - 2, height - 2, ink.CopyWithNewOpacity(contrast ? 1.f : .94f), r - 1);
  }

  FSlateFontInfo font(double size, bool bold) const {
    return FSlateFontInfo(UEngine::GetMediumFont(), static_cast<float>(size * .75 * scale / canvas.Canvas->GetDPIScale()),
      bold ? FName(TEXT("Bold")) : FName(TEXT("Regular")));
  }

  double widthOf(FStringView text, double size, bool bold = true) const {
    const float dpi = canvas.Canvas->GetDPIScale();
    FHelmLabel item(Vec::ZeroVector, text, font(size, bold), ivory);
    return item.GetTextSize(dpi).X / scale;
  }

  // Anchor is left (0), centred (.5) or right (1). Y is always the optical midline.
  void label(FStringView text, double x, double y, double size, Tint color,
             double anchor = 0, double maxWidth = 0, bool bold = true) {
    if (text.IsEmpty()) return;
    flush();
    const float dpi = canvas.Canvas->GetDPIScale();
    FHelmLabel item(Vec::ZeroVector, text, font(size, bold), color);
    Vec extent = item.GetTextSize(dpi);
    if (maxWidth > 0 && extent.X > maxWidth * scale) {
      const double fit = maxWidth * scale / extent.X;
      item.Scale = Vec(fit, fit);
      extent *= fit;
    }
    item.Position = Vec(std::round(x * scale - extent.X * anchor), std::round(y * scale - extent.Y / 2)) / dpi;
    canvas.DrawItem(item);
  }

  void rose(Vec p, double r) {
    for (int k = 0; k < 8; ++k) {
      const Vec axis = direction(45 * k);
      const Vec tip = p + axis * (k % 2 ? r * .52 : r);
      const Vec side(-axis.Y * .14 * r, axis.X * .14 * r);
      triangle(p, tip, p + side, k == 6 ? brass : ivory);
      triangle(p, p - side, tip, k == 6 ? Bronze : mist.CopyWithNewOpacity(.58f));
    }
    disc(p, r * .10, ink);
  }

  void key(FStringView text, double x, double y, double width) {
    plate(x, y - 12, width, 25, hairline, 5);
    plate(x + 1, y - 11, width - 2, 21, ink, 4);
    label(text, x + width / 2, y - 1, 13, ivory, .5, width - 6);
  }

  void hint(FStringView keys, FStringView action, double x, double y, double keyWidth = 30) {
    key(keys, x, y, keyWidth);
    label(action, x + keyWidth + 8, y, 15, ivory);
  }

  void command(FStringView keys, FStringView text, double y, Tint fill) {
    const double kw = FMath::Max(30., widthOf(keys, 13) + 16);
    const double width = kw + FMath::Min(430., widthOf(text, 19)) + 47;
    const double x = (w - width) / 2;
    plate(x, y - 21, width, 48, Bronze, 12);
    plate(x, y - 24, width, 47, fill, 12);
    key(keys, x + 13, y, kw);
    label(text, x + 24 + kw, y, 19, ink, 0, 430);
  }

  void meter(double x, double y, double width, double fraction, Tint color) {
    plate(x, y, width, 7, mist.CopyWithNewOpacity(.16f), 3.5);
    plate(x, y, width * FMath::Clamp(fraction, 0., 1.), 7, color, 3.5);
  }

  FString hold() const { return FString::Printf(TEXT("Hold   %d / %d"), v.count(), v.capacity()); }

  void catchIcon(Vec p, Tint color) {
    triangle(p + Vec(-8, 0), p + Vec(-17, -8), p + Vec(-17, 8), color);
    plate(p.X - 9, p.Y - 7, 24, 14, color, 7);
    triangle(p + Vec(-5, -5), p + Vec(-3, -11), p + Vec(6, -5), color);
    disc(p + Vec(9, -1), 2, color == ink ? brass : ink);
  }

  void gearIcon(Vec p, int kind, Tint fg, Tint bg) {
    if (kind == 0) {
      // Hook eye, shank and barb.
      disc(p + Vec(9, -14), 5, fg);
      disc(p + Vec(9, -14), 2, bg);
      stroke(p + Vec(9, -10), p + Vec(9, 5), fg, 3);
      for (int a = 0; a < 180; a += 15)
        stroke(p + Vec(0, 5) + direction(a) * 9, p + Vec(0, 5) + direction(a + 15) * 9, fg, 3);
      triangle(p + Vec(-11, 6), p + Vec(-10, -6), p + Vec(-4, 2), fg);
    } else if (kind == 1) {
      disc(p, 15, fg);
      disc(p, 12, bg);
      for (int a = 0; a < 360; a += 60) disc(p + direction(a) * 8, 2.5, fg);
      stroke(p, p + Vec(14, 13), fg, 3);
      disc(p, 4, fg);
      disc(p + Vec(14, 13), 4, fg);
    } else if (kind == 2) {
      for (int a = -90; a < 270; a += 120) {
        const Vec tip = p + direction(a) * 12;
        disc(tip, 6, fg);
        triangle(p, tip + direction(a + 90) * 6, tip - direction(a + 90) * 6, fg);
      }
      disc(p, 5, fg);
      disc(p, 2, bg);
    } else {
      plate(p.X - 17, p.Y - 13, 34, 26, fg, 3);
      plate(p.X - 14, p.Y - 10, 28, 20, bg, 1);
      for (int side : {-1, 1})
        stroke(p + Vec(-14, side * 10), p + Vec(14, -side * 10), fg, 3);
    }
  }

  void opening(UTexture2D* logo);
  void pause(bool muted, bool reduced);
  void navigation(bool muted);
  void instruments();
  void markers();
  void compass(Vec center);
  void chart(UTexture2D* paper, bool prices);
  void chartLegend(Vec at, bool prices);
  void drawPort(int index, Vec origin, double zoom);
  void chartFrame(Vec top, Vec bottom, double zoom);
  void counter();
  void fishing();
};

void FHelm::opening(UTexture2D* logo) {
  const double cx = w / 2, cy = h * .205;
  wash(0, 0, w, h * .54, ink.CopyWithNewOpacity(contrast ? .95f : .68f), ink.CopyWithNewOpacity(0));
  wash(0, h * .68, w, h * .32, ink.CopyWithNewOpacity(0), ink.CopyWithNewOpacity(.82f));

#if WITH_EDITOR
  if (logo && logo->IsDefaultTexture()) logo = nullptr;
#endif
  if (logo && logo->GetResource() && logo->GetSizeX() > 0 && logo->GetSizeY() > 0) {
    // The original 1536 x 1024 wordmark has generous transparent margins.
    const double aspect = double(logo->GetSizeX()) / logo->GetSizeY();
    const bool padded = FMath::IsNearlyEqual(aspect, 1.5, .04);
    const Vec uv = padded ? Vec(.14, .30) : Vec::ZeroVector;
    const Vec span = padded ? Vec(.75, .42) : Vec::UnitVector;
    const Vec size(438, 438 * span.Y / (span.X * aspect));
    const Vec origin = Vec(cx, cy) - size / 2;
    flush();
    canvas.K2_DrawTexture(logo, (origin + Vec(0, 5)) * scale, size * scale, uv, span, ink.CopyWithNewOpacity(.68f));
    canvas.K2_DrawTexture(logo, origin * scale, size * scale, uv, span);
  } else {
    label(TEXT("FSHING"), cx, cy, 108, ivory, .5);
  }

  const double sub = cy + 107;
  for (int side : {-1, 1}) {
    stroke({cx + side * 113., sub}, {cx + side * 189., sub}, ivory, 1.3);
    rose({cx + side * 201., sub}, 8);
  }
  label(TEXT("T H E    S O U N D"), cx, sub + 2, 21, ink, .5, 198);
  label(TEXT("T H E    S O U N D"), cx, sub, 21, ivory, .5, 198);
  command(TEXT("ENTER / LMB"), TEXT("Set sail"), h - 82, brass);
}

void FHelm::pause(bool muted, bool reduced) {
  const double cx = w / 2, y = h / 2 - 215, left = cx - 320;
  plate(0, 0, w, h, ink.CopyWithNewOpacity(.54f), 0);
  panel(cx - 360, y, 720, 430, 18);
  rose({left + 18, y + 51}, 20);
  label(TEXT("Paused"), left + 55, y + 51, 32, ivory);
  label(TEXT("CONTROLS"), cx + 40, y + 54, 15, brass);
  stroke({cx, y + 34}, {cx, y + 312}, hairline);
  auto setting = [&](double at, FStringView shortcut, FStringView title, bool enabled) {
    hint(shortcut, title, left, y + at);
    const double x = cx - 85;
    plate(x, y + at - 11, 44, 22, enabled ? brass : hairline, 11);
    disc({x + (enabled ? 33 : 11), y + at}, 8, enabled ? ink : ivory);
    label(enabled ? TEXT("On") : TEXT("Off"), x - 10, y + at, 14, ivory, 1);
  };
  setting(129, TEXT("M"), TEXT("Mute"), muted);
  setting(201, TEXT("H"), TEXT("High contrast"), contrast);
  setting(273, TEXT("R"), TEXT("Reduced motion"), reduced);
  if (v.mode == Mode::Sail) {
    hint(TEXT("W / S"), TEXT("Thrust / reverse"), cx + 40, y + 105, 64);
    hint(TEXT("A / D"), TEXT("Steer  /  rudder dot"), cx + 40, y + 149, 64);
    hint(TEXT("SPACE"), TEXT("Brake"), cx + 40, y + 193, 64);
    hint(TEXT("SHIFT"), TEXT("Boost  /  outer arc"), cx + 40, y + 237, 64);
    hint(TEXT("RMB"), TEXT("Orbit camera"), cx + 40, y + 281, 64);
  } else if (v.mode == Mode::Walk) {
    hint(TEXT("W / S"), TEXT("Inland / pier"), cx + 40, y + 129, 64);
    hint(TEXT("A / D"), TEXT("Walk across"), cx + 40, y + 177, 64);
    hint(TEXT("SHIFT"), TEXT("Sprint"), cx + 40, y + 225, 64);
    hint(TEXT("E"), TEXT("Interact"), cx + 40, y + 273, 64);
  } else if (v.mode == Mode::Dive || v.mode == Mode::Fight) {
    hint(TEXT("WASD"), TEXT("Steer hook"), cx + 40, y + 129, 64);
    hint(TEXT("SPACE / LMB"), TEXT("Reel during lulls"), cx + 40, y + 181, 105);
    hint(TEXT("A / D"), TEXT("Counter the pull"), cx + 40, y + 233, 64);
    hint(TEXT("ESC"), TEXT("Leave"), cx + 40, y + 285, 64);
  } else {
    hint(TEXT("W / S"), TEXT("Select"), cx + 40, y + 129, 64);
    hint(TEXT("E"), TEXT("Confirm"), cx + 40, y + 201, 64);
    hint(TEXT("ESC"), TEXT("Back"), cx + 40, y + 273, 64);
  }
  stroke({left, y + 337}, {cx + 320, y + 337}, hairline);
  hint(TEXT("Q"), TEXT("Quit"), left, y + 382);
  command(TEXT("P / ESC"), TEXT("Resume"), y + 382, brass);
}

void FHelm::compass(Vec center) {
  // Heading-up dial. On the north-up chart +X is east and +Y is south.
  disc(center, 67, ink.CopyWithNewOpacity(contrast ? 1.f : .94f));
  disc(center, 63, brass);
  disc(center, 61.5, ink);
  const double bearing = v.yaw + 90;
  const TCHAR* cardinal[] = {TEXT("N"), TEXT("E"), TEXT("S"), TEXT("W")};
  for (int i = 0; i < 48; ++i) {
    Vec d = direction(i * 7.5 - bearing - 90);
    stroke(center + d * (i % 3 ? 55 : 51), center + d * 59, i % 3 ? hairline : mist, 1.5);
  }
  for (int i = 0; i < 4; ++i) {
    Vec p = center + direction(90. * i - bearing - 90) * 41;
    label(cardinal[i], p.X, p.Y, 13, i == 0 ? brass : ivory, .5);
  }
  const Vec target = xy(v.target()) - xy(v.boat);
  if (target.Size() > 1) {
    Vec d = target.GetSafeNormal().GetRotated(-bearing);
    Vec n(-d.Y * 7, d.X * 7);
    triangle(center + d * 67, center + d * 50 + n, center + d * 50 - n, brass);
  }
  const Vec p = center + Vec(0, -62);
  triangle(p, p + Vec(-5, -9), p + Vec(5, -9), ivory);
  label(FString::Printf(TEXT("%.1f"), v.groundSpeed() * 1.943844), center.X, center.Y - 6, 23, ivory, .5, 57);
  label(v.speed < -.05 ? TEXT("REV KT") : TEXT("KT"), center.X, center.Y + 15, 11, brass, .5);
}

void FHelm::instruments() {
  const Vec center(102, h - 102);
  compass(center);
  // Outer charge arc and a sliding rudder index share the compass bezel.
  for (int i = 0; i < 36; ++i) {
    const double a = 36 + 3. * i;
    stroke(center + direction(a) * 73, center + direction(a + 2.5) * 73, ink, 9);
    if (i < v.charge * 36)
      stroke(center + direction(a) * 73, center + direction(a + 2.5) * 73, v.boosting ? ivory : brass, 5);
  }
  const double x = center.X + 40 * v.rudder;
  stroke({center.X - 41, h - 18}, {center.X + 41, h - 18}, ink, 5);
  disc({x, h - 18}, 6, ink);
  disc({x, h - 18}, 4, ivory);
  if (v.groundSpeed() > slowSpeed) {
    plate(180, h - 119, 132, 35, ink, 17);
    label(FString::Printf(TEXT("Stop  %.1f m"), v.stoppingDistance()), 246, h - 102, 16, ivory, .5);
  }
}

void FHelm::navigation(bool muted) {
  const bool sail = v.mode == Mode::Sail;
  const FString objective = nameOf(v.objective());
  const double logWidth = FMath::Min(425., widthOf(objective, 18)) + 72;
  plate(24, 24, logWidth, 46, ink, 23);
  rose({49, 47}, 16);
  label(objective, 76, 47, 18, ivory, 0, logWidth - 69);
  const double corner = w - 24;
  plate(corner - 214, 24, 214, 46, ink, 23);
  catchIcon({corner - 185, 47}, v.count() == v.capacity() ? brass : ivory);
  label(FString::Printf(TEXT("%d/%d"), v.count(), v.capacity()), corner - 160, 47, 17, ivory);
  hint(TEXT("TAB"), TEXT("Chart"), corner - 109, 47, 42);
  if (muted) {
    plate(corner - 104, 78, 104, 37, ink, 18);
    hint(TEXT("M"), TEXT("Muted"), corner - 95, 97);
  }

  markers();

  if (sail) {
    instruments();
  } else {
    plate(24, h - 70, 174, 46, ink, 23);
    label(FString::Printf(TEXT("%d shells"), v.gold), 111, h - 47, 18, brass, .5, 150);
  }
  plate(corner - 104, h - 65, 104, 41, ink, 20);
  hint(TEXT("P"), TEXT("Pause"), corner - 94, h - 44);

  FString prompt = nameOf(v.prompt());
  const bool brake = sail && v.groundSpeed() > slowSpeed;
  const Vec velocity = Vec(v.speed, v.sway).GetRotated(v.yaw);
  // Leaving a mooring or passing a buoy can still be inside its trigger.
  // Only suggest braking while closing on that particular interaction.
  if (brake && !prompt.IsEmpty()) {
    const int berth = v.nearbyPort(), site = v.nearbyGround();
    if (berth >= 0 || site >= 0) {
      const Point mark = berth >= 0 ? ports[berth].mooring() : v.buoyPosition(site);
      if (Vec::DotProduct(velocity, xy(mark) - xy(v.boat)) <= 0) prompt.Reset();
    }
  }
  if (sail && std::abs(v.rudder) > .2 && v.groundSpeed() < .2 && std::abs(v.throttle) < .05) {
    command(TEXT("W / S"), TEXT("Use thrust to turn"), h - 65, brass);
  } else if (sail && !brake && v.nearbyPort() == 0 && !v.sold && !v.count() && !v.gear[0]) {
    if (v.groundSpeed() < .2) command(TEXT("WASD"), TEXT("Sail"), h - 65, brass);
    plate(24, 78, 145, 37, ink, 18);
    hint(TEXT("E"), TEXT("Go ashore"), 36, 97);
  } else if (!sail && v.port != 2 && v.walker.x > 7) {
    command(TEXT("S"), TEXT("Return to stalls"), h - 121, brass);
  } else if (!prompt.IsEmpty() && !(v.cue == Cue::Complete && v.noticeTime > 0)) {
    const int ground = sail ? v.nearbyGround() : -1;
    const bool castLocked = ground >= 0 && (v.count() >= v.capacity() ||
      grounds[ground].line > v.gear[0] || (ground == 3 && v.rig == 0));
    const bool console = v.action() == Action::Winch;
    const bool winchLocked = console && (v.gear[0] < 2 || v.rig == 1 || v.rig == 3);
    if (!brake && (castLocked || winchLocked)) {
      const double width = widthOf(prompt, 18) + 40;
      const double row = console ? 139 : h-121;
      panel((w - width) / 2, row - 22, width, 44);
      label(prompt, w / 2, row, 18, brass, .5);
    } else {
      command(brake ? TEXT("SPACE") : TEXT("E"), prompt, console ? 139 : h - (sail ? 65 : 121), brass);
    }
  } else if (brake) {
    // Account for lateral slip before suggesting a stop on approach.
    const Vec delta = xy(v.target()) - xy(v.boat);
    const double closing = Vec::DotProduct(velocity, delta.GetSafeNormal());
    if (closing > .85 * v.groundSpeed() && delta.Size() <= v.stoppingDistance() + .4 * closing + 5)
      command(TEXT("SPACE"), TEXT("Brake on approach"), h - 65, brass);
  }
  if (v.noticeTime > 0 && v.cue != Cue::Dock && nameOf(v.notice) != prompt) {
    FString notice = nameOf(v.notice);
    if (v.cue == Cue::Land) notice = TEXT("Landed   /   ") + notice;
    const double width = FMath::Min(518., widthOf(notice, 18) + 40);
    const double row = !sail && v.port == 2 ? (v.cue == Cue::Complete ? 139 : 204) : h-185;
    panel((w - width) / 2, row - 22, width, 44);
    label(notice, w / 2, row, 18, v.cue == Cue::Denied ? Signal : ivory, .5, width - 24);
  }
}

void FHelm::markers() {
  struct FPlace {
    Vec screen;
    FString name;
    double range;
    bool goal;
  };
  const bool sail = v.mode == Mode::Sail;
  const Port& dock = ports[v.port];
  const Vec origin = xy(sail ? v.boat : dock.world(v.walker));
  const Vec goal = xy(v.target());
  TArray<FPlace, TInlineAllocator<8>> places;
  auto add = [&](Point p, const char* name, double z) {
    const double range = (xy(p) - origin).Size();
    const bool primary = (xy(p) - goal).Size() < .1;
    if (range < (sail ? 6 : 2) || (sail && !primary && range > 67)) return;
    const FVector projection = canvas.Project(FVector(p.x * 100, p.y * 100, z));
    if (projection.Z <= 0) return;
    const Vec at = Vec(projection.X, projection.Y) / scale;
    if (at.X < 30 || at.X > w - 30 || at.Y < 173 || at.Y > h - 210) return;
    places.Add(FPlace{at, nameOf(name), range, primary});
  };
  if (sail) {
    for (int i = 0; i < static_cast<int>(UE_ARRAY_COUNT(grounds)); ++i)
      add(v.buoyPosition(i), grounds[i].name, 155);
    for (const auto& harbor : ports) add(harbor.mooring(), harbor.name, 300);
  } else {
    // Local landmarks correspond to the counters and the end of the boarding pier.
    add(dock.world({-15, 0}), "Boat", 260);
    if (v.port == 2) {
      if (v.action() != Action::Winch) add(dock.world({6, 0}), "Winch", 360);
    } else {
      for (double y : {-5., 5.}) {
        const Point stall = dock.world({6, y});
        if ((xy(stall) - origin).Size() > 16) {
          add(stall, y < 0 ? "Market" : "Gear", 305);
        } else if ((xy(stall) - goal).Size() < .1 && (xy(stall) - origin).Size() > 2.6) {
          const FVector anchor = canvas.Project(FVector(stall.x*100, stall.y*100, 230));
          const Vec p = Vec(anchor.X, anchor.Y) / scale;
          if (anchor.Z > 0 && p.Y > 140 && p.Y < h-176) {
            disc(p, 12, ink);
            disc(p, 9, brass);
            disc(p, 4, ink);
          }
        }
      }
    }
  }
  places.Sort([](const FPlace& a, const FPlace& b) {
    return a.goal == b.goal ? a.range < b.range : a.goal;
  });

  TArray<FBox2D, TInlineAllocator<2>> occupied;
  for (const FPlace& place : places) {
    const Vec p = place.screen;
    const FString distance = FString::Printf(TEXT("%.0f m"), place.range);
    const bool named = !sail || !place.goal;
    const double width = (named ? widthOf(place.name, 16) + 15 : 0) + widthOf(distance, 15) + 30;
    const double x = FMath::Clamp(p.X - width / 2, 17., w - width - 17);
    const FBox2D bounds(Vec(x - 6, p.Y - 65), Vec(x + width + 6, p.Y + 9));
    if (occupied.Num() && occupied[0].Intersect(bounds)) continue;
    occupied.Add(bounds);
    Tint accent = place.goal ? brass : ivory;
    stroke(p, p - Vec(0, 30), ink, 4);
    stroke(p, p - Vec(0, 30), accent, 2);
    disc(p, 7, ink);
    disc(p, 5, accent);
    disc(p, 2, ink);
    plate(x, p.Y - 61, width, 34, place.goal ? brass : ink, 17);
    if (named) label(place.name, x + 15, p.Y - 44, 16, place.goal ? ink : ivory);
    label(distance, x + width - 15, p.Y - 44, 15, place.goal ? ink : mist, 1);
    if (sail || occupied.Num() == 2) break;
  }
}

void FHelm::chartFrame(Vec top, Vec bottom, double zoom) {
  const Tint grid = ink.CopyWithNewOpacity(contrast ? .34f : .17f);
  const Vec origin = top - Vec(SoundChart::west, SoundChart::north) * zoom;
  // Small stands of firs on the wooded headlands, in faded green ink.
  constexpr Point stands[] = {{-142, -64}, {-144, 48}, {-118, 88}, {-36, -119},
                              {74, -122}, {146, -104}, {140, -48}, {134, 66}};
  const Tint green = paint(42, 78, 62).CopyWithNewOpacity(.72f);
  for (Point stand : stands) {
    if (surveyDepth(stand.x, stand.y) > -4) continue;
    const Vec p = origin + xy(stand) * zoom;
    for (int i : {-1, 0, 1}) {
      const Vec root = p + Vec(i * 9, i * 2);
      const Vec tip = root - Vec(0, i == 0 ? 18 : 13);
      stroke(root, tip, green);
      for (int sign : {-1, 1}) {
        stroke(tip, tip + Vec(sign * 3, 7), green, 1.5);
        stroke(root - Vec(0, 10), root + Vec(sign * 4, -3), green, 1.5);
      }
    }
  }
  for (int i = -16; i <= 16; ++i) {
    const Vec p = origin + Vec(i, i) * (10 * zoom);
    const bool major = i % 5 == 0;
    const int tick = major ? 10 : 4;
    if (major) stroke({p.X, top.Y}, {p.X, bottom.Y}, grid);
    for (double edge : {top.Y, bottom.Y})
      stroke({p.X, edge}, {p.X, edge + (edge == top.Y ? tick : -tick)}, ink);
    if (p.Y < top.Y + 8 || p.Y > bottom.Y - 8) continue;
    if (major) stroke({top.X, p.Y}, {bottom.X, p.Y}, grid);
    for (double edge : {top.X, bottom.X})
      stroke({edge, p.Y}, {edge + (edge == top.X ? tick : -tick), p.Y}, ink);
  }

  // Compass card, with a split north point and longer marks at 15 degrees.
  const Vec roseAt = top + Vec(69, 70);
  disc(roseAt, 52, ink);
  disc(roseAt, 50.5, Paper);
  for (int i = 0; i < 72; ++i) {
    const Vec d = direction(i * 5);
    stroke(roseAt + d * (i % 3 ? 46 : 43), roseAt + d * 49, ink, i % 3 ? 1 : 1.5);
  }
  for (int i = 0; i < 16; ++i) {
    const Vec d = direction(i * 22.5 - 90);
    const Vec tip = roseAt + d * (i % 2 ? 14 : i % 4 ? 23 : 29);
    const Vec side = Vec(-d.Y, d.X) * (i % 2 ? 1.75 : 3.8);
    triangle(roseAt, tip, roseAt + side, i == 0 ? Bronze : ink);
    triangle(roseAt, tip, roseAt - side, i == 0 ? brass : paint(115, 151, 146));
  }
  disc(roseAt, 5, ink);
  disc(roseAt, 3, brass);
  const TCHAR* cardinals[] = {TEXT("N"), TEXT("E"), TEXT("S"), TEXT("W")};
  for (int i = 0; i < 4; ++i) {
    const Vec p = roseAt + direction(i * 90 - 90) * 36;
    label(cardinals[i], p.X, p.Y, 13, i ? ink : Bronze, .5);
  }

  const Vec bar(top.X + 31, bottom.Y - 26);
  plate(bar.X - 15, bar.Y - 25, 50 * zoom + 38, 39, Paper, 2);
  plate(bar.X - 1, bar.Y - 1, 50 * zoom + 2, 8, ink, 0);
  for (int i : {1, 3}) plate(bar.X + i * 10 * zoom, bar.Y, 10 * zoom, 6, Paper, 0);
  label(TEXT("0"), bar.X, bar.Y - 12, 13, ink, .5);
  label(TEXT("50 m"), bar.X + 50 * zoom, bar.Y - 12, 13, ink, .5);

  const Vec keyAt(bottom.X - 239, bottom.Y - 26);
  plate(keyAt.X - 11, keyAt.Y - 16, 238, 31, Paper, 2);
  label(TEXT("Depth (m)"), keyAt.X, keyAt.Y, 14, ink);
  for (int i = 0; i < 4; ++i) {
    const double x = keyAt.X + 76 + i * 36;
    const auto tone = SoundChart::bands[i * 2];
    plate(x, keyAt.Y - 7, 14, 14, ink, 0);
    plate(x + 1, keyAt.Y - 6, 12, 12, paint(uint8(tone.r), uint8(tone.g), uint8(tone.b)), 0);
    label(FString::FromInt(i * 4), x + 17, keyAt.Y, 13, ink);
  }
}

void FHelm::drawPort(int index, Vec origin, double zoom) {
  const Port& dock = ports[index];
  auto at = [&](double x, double y) { return origin + xy(dock.world({x, y})) * zoom; };
  auto box = [&](double x, double y, double length, double width, Tint fill) {
    const Vec a = at(x - length / 2, y), b = at(x + length / 2, y);
    stroke(a, b, ink, width * zoom);
    const Vec step = (b - a).GetSafeNormal();
    stroke(a + step, b - step, fill, width * zoom - 2);
  };
  // port.py uses a 24 m square deck and a 16 m finger pier on all three sites.
  const Tint timber = paint(216, 167, 103), slate = paint(80, 105, 110), oxide = paint(177, 70, 43);
  box(12, 0, 24, 24, index == 2 ? slate : timber);
  box(-8, 0, 16, 4.8, Paper);
  for (int j = 0; j <= 5; ++j) {
    const double x = -15.7 + j * 3.1;
    stroke(at(x, -3), at(x, 3), ink, 1.2);
  }
  if (index == 2) {
    // Jacket piles, production floor and the braced steel derrick.
    box(15.5, 0, 16, 23, Paper);
    for (double x : {9., 22.}) for (double y : {-10., 10.}) disc(at(x, y), 3, ink);
    const Vec p = at(19, 0);
    for (int side : {-1, 1}) {
      stroke(p + Vec(12 * side, 2), p + Vec(3 * side, -35), ink, 4);
      for (int k = 0; k < 3; ++k) {
        stroke(p + Vec(side * (11 - 3 * k), -k * 11),
               p + Vec(-side * (8 - 3 * k), -k * 11 - 11), ink, 1.6);
      }
    }
    stroke(p + Vec(-17, 2), p + Vec(17, 2), ink, 5);
    stroke(p + Vec(-6, -35), p + Vec(6, -35), ink, 4);
    disc(p + Vec(0, -39), 3, v.rig ? brass : oxide);
    return;
  }
  for (int side : {-1, 1}) {
    box(11.4, 5 * side, 7, 6.5, side < 0 ? oxide : slate);
    stroke(at(8, 5 * side), at(14.8, 5 * side), Paper);
    box(19.5, 7.6 * side, 6.5, 5.8, side < 0 ? slate : oxide);
  }
  box(19, 0, 6, 5, Paper);
  if (index == 0) {
    // Brindle's timber crane.
    const Vec p = at(7.4, -11.1);
    stroke(p, p + Vec(0, -24), ink, 5);
    stroke(p + Vec(0, -5), p + Vec(18, -24), ink, 3);
    stroke(p + Vec(-6, -20), p + Vec(22, -26), ink, 4);
    stroke(p + Vec(19, -25), p + Vec(19, -11), ink, 1.5);
    disc(p + Vec(19, -10), 2.6, ink);
  } else {
    // Gloam's red-banded light on the seaward edge of the quay.
    const Vec p = at(4.85, 13.05);
    stroke(p + Vec(0, -1), p + Vec(0, -30), ink, 15);
    stroke(p + Vec(0, -3), p + Vec(0, -28), Paper, 11);
    for (int i : {8, 19}) stroke(p + Vec(-5.5, -i), p + Vec(5.5, -i), oxide, 5);
    stroke(p + Vec(-10, -29), p + Vec(10, -29), ink, 4);
    disc(p + Vec(0, -35), 6, ink);
    disc(p + Vec(0, -35), 4, brass);
    triangle(p + Vec(-8, -39), p + Vec(8, -39), p + Vec(0, -45), oxide);
    for (int s : {-1, 1}) {
      triangle(p + Vec(9 * s, -35), p + Vec(26 * s, -40), p + Vec(26 * s, -30),
               Paper.CopyWithNewOpacity(.84f));
    }
  }
}

void FHelm::chart(UTexture2D* paper, bool prices) {
  constexpr double zoom = 2.2;
  const Vec top(w / 2 - 541, h / 2 - 330);
  const Vec size(SoundChart::width * zoom, SoundChart::height * zoom);
  const Vec origin = top - Vec(SoundChart::west, SoundChart::north) * zoom;
  auto plot = [&](Point p) { return origin + xy(p) * zoom; };
  plate(0, 0, w, h, ink.CopyWithNewOpacity(.62f), 0);
  panel(top.X - 22, top.Y - 22, 1126, 704, 16);
  plate(top.X - 3, top.Y - 3, size.X + 6, size.Y + 6, Paper, 0);
  flush();
  if (paper && paper->GetResource()) {
    canvas.K2_DrawTexture(paper, top * scale, size * scale, Vec::ZeroVector, Vec::UnitVector);
  }
  chartFrame(top, top + size, zoom);

  const bool afloat = v.mode == Mode::Sail;
  const Vec ship = plot(v.boat);
  const Vec start = afloat ? ship : plot(ports[v.port].world(v.walker));
  const Vec goal = plot(chartTarget(v));
  const Vec course = (goal - start).GetSafeNormal();
  const double length = (goal - start).Size();
  auto nearRoute = [&](Vec p, double tolerance) {
    const double along = FMath::Clamp(Vec::DotProduct(p - start, course), 0., length);
    return (p - start - course * along).Size() < tolerance;
  };
  struct Caption {
    Vec at;
    FString title, detail;
    double width;
    bool primary;
  };
  TArray<Caption, TInlineAllocator<8>> captions;
  TArray<FBox2D, TInlineAllocator<24>> reserved;
  auto reserve = [&](Vec center, Vec half) { reserved.Emplace(center - half, center + half); };
  reserve(ship, Vec(18, 18));
  reserve(start, Vec(12, 12));
  for (const Port& port : ports) {
    reserve(plot(port.world({12, 0})), Vec(32, 38));
    reserve(plot(port.world({-10, 0})), Vec(39, 18));
  }
  for (const Ground& site : grounds) reserve(plot(site.pos), Vec(19, 19));
  auto annotate = [&](Vec p, Vec offset, const char* name, bool primary, const FString& detail) {
    const FString title = nameOf(name);
    const double width = FMath::Max(widthOf(title, 17), widthOf(detail, 13)) + 18;
    const Vec half(width / 2, detail.IsEmpty() ? 15 : 24);
    // Keep the player's fix and surrounding names legible if the boat
    // sails under a label. The southern grounds sometimes need a diagonal
    // placement to clear the rig and the Gloam quay at the same time.
    Vec at = p + offset;
    const Vec shifts[] = {{0, 0}, {0, -2 * offset.Y}, {0, -57}, {0, 57},
                          {0, -105}, {0, 105}, {-56, 95}, {-130, -125}};
    for (Vec shift : shifts) {
      const Vec center = p + offset + shift;
      const FBox2D bounds(center - half, center + half);
      if (bounds.Min.X < top.X + 12 || bounds.Max.X > top.X + size.X - 12) continue;
      if (bounds.Min.Y < top.Y + 12 || bounds.Max.Y > top.Y + size.Y - 46) continue;
      if (reserved.ContainsByPredicate([&](const FBox2D& b) { return b.Intersect(bounds); })) continue;
      at = center;
      break;
    }
    captions.Add({at, title, detail, width, primary});
    reserve(at, half + Vec(3, 3));
  };
  const Vec portOffsets[] = {{-46, -58}, {46, -58}, {95, 52}};
  const Vec groundOffsets[] = {{0, 53}, {0, -56}, {39, 53}, {-109, 0}};
  static_assert(UE_ARRAY_COUNT(portOffsets) == UE_ARRAY_COUNT(ports));
  static_assert(UE_ARRAY_COUNT(groundOffsets) == UE_ARRAY_COUNT(grounds));
  for (int i = 0; i < static_cast<int>(UE_ARRAY_COUNT(ports)); ++i) {
    const Vec p = plot(ports[i].mooring());
    annotate(p, portOffsets[i], ports[i].name, afloat ? (p - goal).Size() < 1 : v.port == i, FString());
  }
  for (int i = 0; i < static_cast<int>(UE_ARRAY_COUNT(grounds)); ++i) {
    const Ground& site = grounds[i];
    FString detail = nameOf(species[site.shallow]) + TEXT(" / ") + nameOf(species[site.deep]);
    if (site.line > v.gear[0]) detail += site.line == 1 ? TEXT("  ·  Line I") : TEXT("  ·  Line II");
    else if (i == 3 && !v.rig) detail += TEXT("  ·  Winch");
    annotate(plot(site.pos), groundOffsets[i], site.name, (plot(site.pos) - goal).Size() < 1, detail);
  }

  // Lay out staggered spot depths away from route marks, quays and lettering.
  for (int j = 0; j < 8; ++j) {
    for (int i = 0; i < 7; ++i) {
      const Point sample{-96. + i * 31 + (j % 2) * 9, -83. + j * 27 + (i * 7 + j * 3) % 11};
      const Vec p = plot(sample);
      const double depth = surveyDepth(sample.x, sample.y);
      if ((i + j) % 3 || depth < 1 || nearRoute(p, 30) || (ship - p).Size() < 31 ||
          reserved.ContainsByPredicate([&](const FBox2D& b) { return b.ExpandBy(Vec(15, 10)).IsInside(p); })) continue;
      label(FString::Printf(TEXT("%.1f"), depth), p.X, p.Y, 13, ink.CopyWithNewOpacity(contrast ? 1.f : .82f),
            .5, 0, contrast);
    }
  }
  for (int i = 0; i < static_cast<int>(UE_ARRAY_COUNT(ports)); ++i) {
    drawPort(i, origin, zoom);
    const Vec p = plot(ports[i].mooring());
    disc(p, 5, ink);
    disc(p, 3, Paper);
  }
  // Direct course from the current position, including the walk along a pier.
  if (length > 16) {
    stroke(start, goal, ink, 5);
    for (double d = 0; d < length; d += 11) {
      stroke(start + course * d, start + course * FMath::Min(length, d + 7), brass, 2.8);
    }
  }
  disc(goal, afloat ? 18 : 9, ink);
  disc(goal, afloat ? 16 : 7, brass);
  if (afloat) disc(goal, 12, ink);
  if (!afloat) disc(goal, 4, Paper);
  for (const Ground& site : grounds) {
    const Vec p = plot(site.pos);
    const bool primary = (p - goal).Size() < 9;
    if (!primary) disc(p, 12, ink);
    const Tint tint = primary ? brass : Paper;
    triangle(p + Vec(-5, 3), p + Vec(0, -7), p + Vec(5, 3), tint);
    stroke(p + Vec(-7, 5), p + Vec(7, 5), tint, 2);
    disc(p + Vec(0, -6), 2.4, tint);
  }
  for (const Caption& c : captions) {
    const bool detail = !c.detail.IsEmpty();
    const double height = detail ? 47 : 30;
    const double left = c.at.X - c.width / 2, y = c.at.Y - height / 2;
    plate(left, y + 2, c.width, height, ink.CopyWithNewOpacity(.32f), 4);
    plate(left, y, c.width, height, c.primary ? brass : contrast ? Tint::White : Paper.CopyWithNewOpacity(.94f), 4);
    label(c.title, c.at.X, c.at.Y - (detail ? 9 : 0), 17, ink, .5);
    label(c.detail, c.at.X, c.at.Y + 10, 13, ink, .5);
  }

  const Vec forward = direction(v.yaw), side(-forward.Y, forward.X);
  disc(ship, 14, Paper);
  disc(ship, 12, ink);
  triangle(ship + forward * 10, ship - forward * 7 + side * 7, ship - forward * 7 - side * 7, brass);
  triangle(ship - forward * 2, ship - forward * 8 + side * 7, ship - forward * 8 - side * 7, ink);
  if (!afloat) {
    disc(start, 7, ink);
    disc(start, 5, Paper);
    disc(start, 3, Bronze);
  }
  chartLegend(top + Vec(758, 0), prices);
}

void FHelm::chartLegend(Vec at, bool prices) {
  const double x = at.X, y = at.Y, right = x + 324;
  const bool sail = v.mode == Mode::Sail;
  const Point here = sail ? v.boat : ports[v.port].world(v.walker);
  const Point target = chartTarget(v);
  const Vec displacement = xy(target) - xy(here);
  const double heading = FMath::RadiansToDegrees(std::atan2(displacement.Y, displacement.X));
  const int seconds = FMath::CeilToInt32(dayLength - v.time);
  auto rule = [&](double offset) { stroke({x, y + offset}, {right, y + offset}, hairline); };
  label(TEXT("The Sound"), x, y + 16, 31, ivory);
  hint(TEXT("TAB"), TEXT("Close"), right - 98, y + 16, 44);
  rule(48);
  label(FString::Printf(TEXT("DAY %02d    /    %s"), v.day, sail ? TEXT("UNDER WAY") : TEXT("ASHORE")),
        x, y + 73, 14, brass);
  label(nameOf(v.objective()), x, y + 102, 20, ivory, 0, 324);
  auto reading = [&](double offset, FStringView name, const FString& value) {
    label(name, x + offset, y + 140, 13, mist);
    label(value, x + offset, y + 164, 19, ivory);
  };
  reading(0, TEXT("DISTANCE"), FString::Printf(TEXT("%.0f m"), displacement.Size()));
  reading(116, TEXT("BEARING"), displacement.Size() < .5 ? FString(TEXT("—")) : bearingText(heading));
  const Point station = ports[v.port].local(target);
  const TCHAR* destination = station.x < 0 ? TEXT("Boat") : v.port == 2 ? TEXT("Winch")
    : station.y < 0 ? TEXT("Market") : TEXT("Gear");
  reading(233, sail ? TEXT("DEPTH") : TEXT("WALK TO"), sail ? sounding(here) : FString(destination));
  rule(192);

  hint(TEXT("SPACE"), prices ? TEXT("Route") : TEXT("Prices"), x, y + 590, 65);
  label(FString::Printf(TEXT("%d:%02d to reset"), seconds / 60, seconds % 60), right, y + 590, 15, mist, 1);
  rule(619);
  label(hold(), x, y + 644, 18, ivory);
  label(FString::Printf(TEXT("%d shells"), v.gold), right, y + 644, 18, brass, 1);
  if (!prices) {
    label(TEXT("Daily orders"), x, y + 235, 23, ivory);
    for (int port = 0; port < 2; ++port) {
      const Order order = v.order(port);
      const double row = y + 310 + port * 127;
      plate(x, row - 43, 324, 106, hairline.CopyWithNewOpacity(.12f), 12);
      label(port ? TEXT("GLOAM") : TEXT("BRINDLE"), x + 18, row - 19, 14, mist);
      label(orderText(order), x + 18, row + 12, 21, ivory);
      label(FString::Printf(TEXT("+%d shells"), order.bonus), right - 17, row + 12, 17, brass, 1);
      for (int i = 0; i < order.quantity; ++i)
        plate(x + 18 + i * 47, row + 38, 41, 6, i < v.cargo[order.kind] ? brass : ink, 3);
      label(FString::Printf(TEXT("%d held"), v.cargo[order.kind]), right - 17, row + 41, 14, mist, 1);
    }
    label(TEXT("Sell each pair together for the bonus."), x, y + 535, 16, mist);
    return;
  }
  label(TEXT("Fish market"), x, y + 220, 21, ivory);
  label(TEXT("PER FISH"), x, y + 256, 13, mist);
  label(TEXT("HELD"), x + 142, y + 256, 13, mist, 1);
  label(TEXT("BRINDLE"), x + 235, y + 256, 13, mist, 1);
  label(TEXT("GLOAM"), right, y + 256, 13, mist, 1);
  for (int i = 0; i < static_cast<int>(UE_ARRAY_COUNT(species)); ++i) {
    const double row = y + 283 + i * 30;
    const int a = v.quote(0, i), b = v.quote(1, i);
    label(nameOf(species[i]), x, row, 16, v.cargo[i] ? ivory : mist);
    label(FString::FromInt(v.cargo[i]), x + 142, row, 16, v.cargo[i] ? ivory : mist, 1);
    label(FString::FromInt(a), x + 235, row, 16, a > b ? brass : ivory, 1, 0, a >= b);
    label(FString::FromInt(b), right, row, 16, b > a ? brass : ivory, 1, 0, b >= a);
  }
  rule(457);
  label(TEXT("Hold payout"), x, y + 481, 17, ivory);
  const int a = v.value(0), b = v.value(1);
  label(FString::FromInt(a), x + 235, y + 481, 19, a > b ? brass : ivory, 1);
  label(FString::FromInt(b), right, y + 481, 19, b > a ? brass : ivory, 1);
  rule(505);

  label(TEXT("Includes order bonuses"), x, y + 534, 15, mist);
}

void FHelm::counter() {
  const bool selling = v.mode == Mode::Market;
  const double x = w / 2 - 320, y = h / 2 - 274;
  plate(0, 0, w, h, ink.CopyWithNewOpacity(.48f), 0);
  panel(x, y, 640, 548, 19);
  label(nameOf(ports[v.port].name).ToUpper(), x + 34, y + 31, 14, brass);
  label(selling ? TEXT("Fish market") : TEXT("Outfitter"), x + 34, y + 66, 31, ivory);
  label(FString::Printf(TEXT("%d shells"), v.gold), x + 606, y + 57, 22, brass, 1);
  stroke({x + 32, y + 100}, {x + 608, y + 100}, hairline);
  const int index = v.selection;
  const double pitch = selling ? 43 : 75;
  const Order order = v.order(v.port);
  const TCHAR* effects[] = {TEXT("Deeper grounds  /  stronger line"), TEXT("Faster reeling  /  less strain"),
                            TEXT("+2.5 m/s cruise speed"), TEXT("+2 fish capacity")};
  for (int i = 0; i < (selling ? 7 : 4); ++i) {
    const double row = y + 114 + (i + .5) * pitch;
    const bool active = i == index;
    const int count = selling && i ? v.cargo[i - 1] : v.count();
    const Tint fg = active ? ink : selling && !count ? mist : ivory;
    if (active) {
      plate(x + 24, row - pitch / 2, 592, pitch - 3, brass, 10);
      triangle({x + 35, row - 7}, {x + 43, row}, {x + 35, row + 7}, ink);
    }
    if (selling) {
      if (!i) catchIcon({x + 72, row}, fg);
      else if (count) label(FString::Printf(TEXT("×%d"), count), x + 72, row, 17, fg, .5);
      label(i ? nameOf(species[i - 1]) : FString(TEXT("Entire hold")), x + 110, row, 19, fg);
      if (i == order.kind + 1)
        label(FString::Printf(TEXT("+%d per pair"), order.bonus), x + 290, row, 15, active ? ink : brass);
      const int amount = i ? v.payout(v.port, i - 1) : v.value(v.port);
      if (count) label(FString::Printf(TEXT("+%d"), amount), x + 570, row, 20, fg, 1);
      else if (i) label(FString::Printf(TEXT("%d each"), v.quote(v.port, i - 1)), x + 570, row, 15, fg, 1);
    } else {
      gearIcon({x + 80, row}, i, fg, active ? brass : ink);
      label(nameOf(upgrades[i]), x + 118, row, 22, fg);
      for (int tier = 0; tier < 2; ++tier) {
        const double left = x + 271 + tier * 50;
        plate(left, row - 7, 44, 14, fg, 4);
        if (tier >= v.gear[i]) plate(left + 2, row - 5, 40, 10, active ? brass : ink, 2);
      }
      const int price = v.price(i);
      label(price ? FString::Printf(TEXT("%d shells"), price) : FString(TEXT("Max")),
            x + 570, row, 19, fg, 1);
    }
  }
  FString status;
  if (v.noticeTime > 0) status = nameOf(v.notice);
  else if (selling) {
    if (!v.count()) status = TEXT("Hold empty");
    else if (index) status = FString::Printf(TEXT("%d shells each"), v.quote(v.port, index - 1));
    else status = hold();
  } else {
    const int cost = v.price(index);
    status = cost ? effects[index] : TEXT("Fully upgraded");
    if (cost > v.gold) status += FString::Printf(TEXT("     /     %d short"), cost - v.gold);
  }
  label(status, w / 2, y + 445, 17, v.noticeTime > 0 ? brass : ivory, .5, 565);
  stroke({x + 32, y + 472}, {x + 608, y + 472}, hairline);
  hint(TEXT("W / S"), TEXT("Select"), x + 34, y + 508, 54);
  hint(TEXT("E"), nameOf(v.prompt()), x + 239, y + 508);
  hint(TEXT("ESC"), TEXT("Back"), x + 513, y + 508, 44);
}

void FHelm::fishing() {
  const Ground& site = grounds[v.ground];
  // The six-metre fishing stage represents the water column at this buoy.
  const double depth = surveyDepth(site.pos.x, site.pos.y) * v.hook.y / 6.;
  const bool fight = v.mode == Mode::Fight;
  const FString heading = fight && v.hooked >= 0
    ? nameOf(species[v.fish[v.hooked].kind]) : nameOf(site.name);
  plate(24, 24, 79 + widthOf(heading, 18), 45, ink, 22);
  catchIcon({54, 46}, brass);
  label(heading, 84, 46, 18, ivory, 0, 153);
  plate(w - 147, 24, 123, 45, ink, 22);
  hint(TEXT("ESC"), TEXT("Back"), w - 132, 46, 42);
  if (!fight) {
    // A bright enamel bead and a dark edge keep the eye of the hook
    // distinguishable both against the sand and the sunlit surface.
    const FVector eye = canvas.Project(FVector(-9, v.hook.x*100, 21.6 - v.hook.y*100));
    const Vec at = Vec(eye.X, eye.Y) / scale;
    disc(at, 6.8, ink);
    disc(at, 4.7, brass);
    disc(at + Vec(-1.3,-1.3), 1.9, ivory);
    // A sounding scale follows the hook without obscuring the lure.
    const double top = h / 2 - 128;
    plate(24, top - 19, 38, 294, ink, 19);
    for (int i = 0; i <= 16; ++i)
      stroke({35, top + 16 * i}, {i % 4 ? 44. : 52., top + 16 * i}, mist, 2);
    const double row = top + 256 * v.hook.y / 6.;
    plate(31, row - 16, 104, 32, brass, 16);
    label(FString::Printf(TEXT("%.1f m"), depth), 83, row, 16, ink, .5);
    const FString guide = nameOf(v.objective());
    const double width = widthOf(guide, 17) + 109;
    plate((w - width) / 2, h - 77, width, 48, ink, 24);
    hint(TEXT("WASD"), guide, (w - width) / 2 + 14, h - 53, 61);
    return;
  }

  const double cx = w / 2, y = h - 81;
  const bool warning = !v.running && v.phaseLeft <= .32;
  const bool risk = v.tension >= .8;
  const Tint accent = v.running || warning ? Signal : brass;
  panel(cx - 300, y - 48, 600, 96, 22);
  label(TEXT("Landing"), cx - 278, y - 13, 16, ivory);
  label(risk ? TEXT("Line at risk!") : TEXT("Tension"), cx + 278, y - 13, 16, risk ? Signal : ivory, 1);
  meter(cx - 278, y + 10, 126, v.progress, brass);
  meter(cx + 152, y + 10, 126, v.tension, risk ? Signal : ivory);
  stroke({cx + 253, y + 6}, {cx + 253, y + 21}, Signal, 2);
  if (v.running) {
    const int side = v.pullSide > 0 ? -1 : 1;
    const double tip = cx + side * 121;
    triangle({tip, y - 4}, {tip - side * 13, y - 15}, {tip - side * 13, y + 7}, accent);
    key(side < 0 ? TEXT("A") : TEXT("D"), cx + side * 82 - 17, y - 4, 34);
    label(TEXT("Release reel"), cx, y - 16, 17, accent, .5);
    label(TEXT("Lean"), cx, y + 4, 15, ivory, .5);
  } else if (warning) {
    label(TEXT("Run coming"), cx, y - 5, 21, accent, .5);
  } else {
    key(TEXT("SPACE / LMB"), cx - 119, y - 4, 101);
    label(nameOf(v.objective()), cx - 8, y - 5, 17, ivory, 0, 135);
  }
  label(FString::Printf(TEXT("%.1f s"), v.phaseLeft), cx, y + 25, 14, mist, .5);
}
} // namespace HelmUI

void DrawHelm(UCanvas* Surface, const Fshing::Voyage& V, UTexture2D* Logo,
  bool bTitle, bool bPaused, bool bMuted, bool bContrast, bool bReduced, bool bChart, bool bPrices, UTexture2D* ChartPaper) {
  if (!Surface || !Surface->Canvas || Surface->ClipX <= 0 || Surface->ClipY <= 0 ||
      !GEngine || !UEngine::GetMediumFont()) return;
  HelmUI::FHelm helm(*Surface, V, bContrast);
  using Fshing::Mode;
  if (bTitle) helm.opening(Logo);
  else if (bPaused) helm.pause(bMuted, bReduced);
  else if (V.mode == Mode::Market || V.mode == Mode::Gear) helm.counter();
  else if (V.mode == Mode::Dive || V.mode == Mode::Fight) helm.fishing();
  else if (bChart) helm.chart(ChartPaper, bPrices);
  else helm.navigation(bMuted);
  helm.flush();
}
