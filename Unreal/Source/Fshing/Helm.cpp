#include "Helm.h"

#include "Voyage.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Math/Box2D.h"

#include <cmath>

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
const Tint Sound = paint(12, 44, 55);
const Tint Bronze = paint(166, 94, 35);
const Tint Signal = paint(255, 130, 93);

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
    plate(x, y, width, 7, hairline, 3.5);
    plate(x, y, width * FMath::Clamp(fraction, 0., 1.), 7, color, 3.5);
  }

  FString hold() const { return FString::Printf(TEXT("Hold   %d / %d"), v.count(), v.capacity()); }

  void opening(UTexture2D* logo);
  void pause(bool muted, bool reduced);
  void navigation(bool muted);
  void markers();
  void compass(Vec center);
  void chart();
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
  const double y = h - 107;
  plate(cx - 139, y - 23, 278, 59, Bronze, 14);
  plate(cx - 139, y - 28, 278, 59, brass, 14);
  rose({cx - 108, y + 1}, 16);
  label(TEXT("Set sail"), cx, y, 25, ink, .5);
  label(TEXT("Press Enter or left-click to play"), cx, y + 61, 16, ivory, .5);
}

void FHelm::pause(bool muted, bool reduced) {
  const double cx = w / 2, y = h / 2 - 229, left = cx - 179;
  plate(0, 0, w, h, ink.CopyWithNewOpacity(.58f), 0);
  panel(cx - 214, y, 428, 458, 17);
  rose({cx, y + 43}, 21);
  label(TEXT("Voyage paused"), cx, y + 91, 32, ivory, .5);
  stroke({left, y + 128}, {cx + 179, y + 128}, hairline);
  auto setting = [&](double at, FStringView shortcut, FStringView title, bool enabled) {
    hint(shortcut, title, left, y + at);
    label(enabled ? TEXT("ON") : TEXT("OFF"), cx + 177, y + at, 15, enabled ? brass : mist, 1);
  };
  setting(163, TEXT("M"), TEXT("Mute audio"), muted);
  setting(209, TEXT("H"), TEXT("High contrast"), contrast);
  setting(255, TEXT("R"), TEXT("Reduced motion"), reduced);
  stroke({left, y + 289}, {cx + 179, y + 289}, hairline);
  command(TEXT("P / ESC"), TEXT("Resume"), y + 346, brass);
  hint(TEXT("Q"), TEXT("Quit game"), cx - 56, y + 415);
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
  label(FString::Printf(TEXT("%.1f"), std::abs(v.speed) * 1.943844), center.X, center.Y - 6, 23, ivory, .5, 57);
  label(v.speed < -.05 ? TEXT("REV KT") : TEXT("KT"), center.X, center.Y + 15, 11, brass, .5);
}

void FHelm::navigation(bool muted) {
  const bool sail = v.mode == Mode::Sail;
  const FString objective = nameOf(v.objective());
  const FString location = sail ? TEXT("THE SOUND") : nameOf(ports[v.port].name).ToUpper();
  const FString day = FString::Printf(TEXT("DAY %02d    /    %s"), v.day, *location);
  const double logWidth = FMath::Clamp(FMath::Max(widthOf(objective, 19), widthOf(day, 13)) + 83, 302., 506.);
  panel(24, 23, logWidth, 73);
  rose({56, 59}, 20);
  label(day, 88, 45, 13, brass, 0, logWidth - 82);
  label(objective, 88, 71, 19, ivory, 0, logWidth - 82);

  const double corner = w - 24;
  panel(corner - 257, 23, 257, 55);
  label(hold(), corner - 237, 50, 17, v.count() == v.capacity() ? brass : ivory);
  stroke({corner - 129, 36}, {corner - 129, 65}, hairline);
  hint(TEXT("TAB"), TEXT("Chart"), corner - 113, 50, 44);
  if (muted) {
    panel(corner - 105, 86, 105, 37);
    hint(TEXT("M"), TEXT("Muted"), corner - 95, 105);
  }

  markers();

  if (sail) {
    panel(111, h - 127, 199, 80);
    compass({92, h - 87});
    label(v.boosting ? TEXT("BOOSTING") : TEXT("BOOST"), 173, h - 101, 13, brass);
    label(FString::Printf(TEXT("%.0f%%"), v.charge * 100), 291, h - 101, 15, ivory, 1);
    meter(173, h - 78, 118, v.charge, brass);
    panel(corner - 790, h - 72, 790, 49);
    hint(TEXT("W / S"), TEXT("Thrust"), corner - 773, h - 48, 52);
    hint(TEXT("A / D"), TEXT("Steer"), corner - 641, h - 48, 52);
    hint(TEXT("SPACE"), TEXT("Brake"), corner - 521, h - 48, 60);
    hint(TEXT("SHIFT"), TEXT("Boost"), corner - 389, h - 48, 56);
    hint(TEXT("RMB"), TEXT("Drag to orbit"), corner - 260, h - 48, 47);
  } else {
    panel(24, h - 72, 192, 49);
    label(FString::Printf(TEXT("%d shells"), v.gold), 120, h - 48, 19, brass, .5, 170);
    panel(corner - 500, h - 72, 500, 49);
    hint(TEXT("WASD"), TEXT("Walk"), corner - 480, h - 48, 59);
    hint(TEXT("W"), TEXT("Inland"), corner - 346, h - 48);
    hint(TEXT("E"), TEXT("Interact"), corner - 230, h - 48);
  }
  hint(TEXT("P"), TEXT("Pause"), corner - 98, h - 48);

  const FString prompt = nameOf(v.prompt());
  if (sail && v.nearbyPort() == 0 && !v.sold && !v.count() && !v.gear[0]) {
    panel(24, 105, 173, 38);
    hint(TEXT("E"), TEXT("Go ashore"), 40,124);
  } else if (!sail && v.port != 2 && v.walker.x > 7) {
    command(TEXT("S"), TEXT("Return to stalls"), h - 121, brass);
  } else if (!prompt.IsEmpty() && !(v.cue == Cue::Complete && v.noticeTime > 0)) {
    const bool brake = sail && std::abs(v.speed) > slowSpeed;
    const int ground = sail ? v.nearbyGround() : -1;
    const bool castLocked = ground >= 0 && (v.count() >= v.capacity() ||
      grounds[ground].line > v.gear[0] || (ground == 3 && v.rig == 0));
    const bool winchLocked = v.action() == Action::Winch && (v.gear[0] < 2 || v.rig == 1 || v.rig == 3);
    if (!brake && (castLocked || winchLocked)) {
      const double width = widthOf(prompt, 18) + 40;
      panel((w - width) / 2, h - 143, width, 44);
      label(prompt, w / 2, h - 121, 18, brass, .5);
    } else {
      command(brake ? TEXT("SPACE") : TEXT("E"), prompt, h - 121, brass);
    }
  }
  if (v.noticeTime > 0 && v.cue != Cue::Dock && nameOf(v.notice) != prompt) {
    FString notice = nameOf(v.notice);
    if (v.cue == Cue::Land) notice = TEXT("Landed   /   ") + notice;
    const double width = FMath::Min(518., widthOf(notice, 18) + 40);
    panel((w - width) / 2, h - 207, width, 44);
    label(notice, w / 2, h - 185, 18, v.cue == Cue::Denied ? Signal : ivory, .5, width - 24);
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
    for (const auto& site : grounds) add(site.pos, site.name, 155);
    for (const auto& harbor : ports) add(harbor.mooring(), harbor.name, 300);
  } else {
    // Local landmarks correspond to the counters and the end of the boarding pier.
    add(dock.world({-15, 0}), "Boat", 260);
    if (v.port == 2) add(dock.world({6, 0}), "Winch", 360);
    else {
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
    const double width = widthOf(place.name, 16) + widthOf(distance, 14) + 45;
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
    label(place.name, x + 15, p.Y - 44, 16, place.goal ? ink : ivory);
    label(distance, x + width - 15, p.Y - 44, 14, place.goal ? ink : mist, 1);
    if (occupied.Num() == 2) break;
  }
}

void FHelm::chart() {
  const double x = w / 2 - 483, y = h / 2 - 329;
  plate(0, 0, w, h, ink.CopyWithNewOpacity(.54f), 0);
  panel(x, y, 966, 658, 16);
  label(TEXT("The Sound"), x + 32, y + 37, 29, ivory);
  label(TEXT("N A U T I C A L    C H A R T"), x + 216, y + 38, 13, brass);
  hint(TEXT("TAB"), TEXT("Close chart"), x + 804, y + 38, 44);

  // Simplified shoreline follows the control points in Art/basin.py.
  const Vec center(x + 329, y + 321);
  constexpr double zoom = 2.06;
  auto plot = [center](Point p) { return center + xy(p) * zoom; };
  constexpr Point shore[] = {
    {-147, 145}, {-137, 114}, {-110, 89}, {-116, 66}, {-111, 40}, {-125, 25},
    {-129, 11}, {-127, -13}, {-123, -24}, {-108, -34}, {-115, -53}, {-131, -91},
    {-118, -107}, {-87, -111}, {-66, -119}, {-42, -108}, {-19, -98}, {10, -110},
    {38, -107}, {54, -99}, {78, -101}, {119, -119}, {122, -81}, {106, -51},
    {116, -39}, {125, -22}, {129, -12}, {127, 18}, {124, 30}, {110, 44},
    {118, 69}, {113, 95}, {129, 126}, {147, 145}
  };
  plate(x + 24, y + 68, 610, 552, paint(41, 72, 72), 4);
  const Tint sea = contrast ? ink : Sound;
  for (int i = 1; i < static_cast<int>(UE_ARRAY_COUNT(shore)); ++i) {
    Vec a = plot(shore[i - 1]), b = plot(shore[i]);
    triangle(center, a, b, sea);
    stroke(a, b, mist, 2);
    stroke(center + (a - center) * .97, center + (b - center) * .97, hairline);
  }
  triangle(center, plot(shore[0]), plot(shore[UE_ARRAY_COUNT(shore) - 1]), sea);
  for (int i = -5; i <= 5; ++i) {
    const double offset = i * 25. * zoom;
    stroke({center.X + offset, y + 68}, {center.X + offset, y + 620}, mist.CopyWithNewOpacity(.13f));
    if (i >= -4)
      stroke({x + 24, center.Y + offset}, {x + 634, center.Y + offset}, mist.CopyWithNewOpacity(.13f));
  }
  rose({x + 79, y + 137}, 31);
  label(TEXT("N"), x + 79, y + 94, 15, brass, .5);
  stroke({x + 58, y + 589}, {x + 58 + 50 * zoom, y + 589}, ivory, 2);
  for (int i = 0; i <= 2; ++i) {
    double at = x + 58 + i * 25 * zoom;
    stroke({at, y + 585}, {at, y + 593}, ivory, 2);
  }
  label(TEXT("50 m"), x + 109, y + 568, 14, ivory, .5);

  const Vec ship = plot(v.boat);
  const Vec goal = plot(v.target());
  const Vec course = (goal - ship).GetSafeNormal();
  for (double along = 12; along < (goal - ship).Size() - 10; along += 11)
    stroke(ship + course * along, ship + course * (along + 5), brass, 2);

  auto site = [&](Point pos, Vec offset, const char* name, bool harbor, const FString& gate) {
    const Vec p = plot(pos);
    const bool primary = (p - goal).Size() < 1;
    const Tint color = primary ? brass : ivory;
    if (primary) {
      disc(p, 14, brass);
      disc(p, 12, ink);
    }
    if (harbor) plate(p.X - 6, p.Y - 6, 12, 12, color, 1);
    else {
      disc(p, 7, color);
      disc(p, 4, ink);
    }
    const FString title = nameOf(name);
    const double width = widthOf(title, 16) + 18;
    Vec at = p + offset;
    if (std::abs(ship.X - at.X) < width / 2 + 13 && ship.Y >= at.Y - 26 &&
        ship.Y <= at.Y + (gate.IsEmpty() ? 26 : 44)) {
      at.Y = ship.Y < p.Y ? p.Y + 33 : p.Y - 50;
    }
    plate(at.X - width / 2, at.Y - 13, width, 26, ink, 5);
    label(title, at.X, at.Y, 16, color, .5);
    if (!gate.IsEmpty()) label(gate, at.X, at.Y + 23, 13, brass, .5);
  };
  const Vec dockLabels[] = {{-27, -37}, {20, -37}, {69, 17}};
  const Vec groundLabels[] = {{0, 32}, {0, -45}, {41, 32}, {-69, -9}};
  static_assert(UE_ARRAY_COUNT(dockLabels) == UE_ARRAY_COUNT(ports));
  static_assert(UE_ARRAY_COUNT(groundLabels) == UE_ARRAY_COUNT(grounds));
  for (int i = 0; i < static_cast<int>(UE_ARRAY_COUNT(ports)); ++i)
    site(ports[i].mooring(), dockLabels[i], ports[i].name, true, FString());
  for (int i = 0; i < static_cast<int>(UE_ARRAY_COUNT(grounds)); ++i) {
    const Ground& ground = grounds[i];
    FString gate;
    if (ground.line > v.gear[0]) gate = ground.line == 1 ? TEXT("Line I") : TEXT("Line II");
    else if (i == 3 && v.rig == 0) gate = TEXT("Winch offline");
    site(ground.pos, groundLabels[i], ground.name, false, gate);
  }

  const Vec forward = direction(v.yaw);
  const Vec side(-forward.Y, forward.X);
  disc(ship, 13, ink);
  triangle(ship + forward * 12, ship - forward * 8 + side * 8, ship - forward * 8 - side * 8, brass);
  triangle(ship - forward * 2, ship - forward * 9 + side * 7, ship - forward * 9 - side * 7, ink);

  const double left = x + 661, right = x + 934;
  label(FString::Printf(TEXT("DAY %02d"), v.day), left, y + 92, 14, brass);
  label(nameOf(v.objective()), left, y + 125, 20, ivory, 0, 273);
  stroke({left, y + 158}, {right, y + 158}, hairline);
  label(hold(), left, y + 196, 22, ivory);
  label(FString::Printf(TEXT("%d shells"), v.gold), right, y + 196, 16, brass, 1, 131);
  for (int i = 0; i < static_cast<int>(UE_ARRAY_COUNT(species)); ++i) {
    double at = y + 237 + 34 * i;
    label(nameOf(species[i]), left, at, 16, v.cargo[i] ? ivory : mist);
    label(FString::FromInt(v.cargo[i]), right, at, 16, ivory, 1);
  }
  stroke({left, y + 442}, {right, y + 442}, hairline);
  label(TEXT("TODAY'S HOLD VALUE"), left, y + 475, 14, brass);
  for (int i = 0; i < 2; ++i) {
    label(nameOf(ports[i].name), left, y + 512 + i * 35, 17, ivory);
    label(FString::Printf(TEXT("%d shells"), v.value(i)), right, y + 512 + i * 35, 17, ivory, 1);
  }
  plate(left, y + 595, 10, 10, ivory, 1);
  disc({left + 115, y + 600}, 6, ivory);
  disc({left + 115, y + 600}, 3, ink);
  label(TEXT("Port"), left + 20, y + 600, 15, mist);
  label(TEXT("Fishing ground"), left + 132, y + 600, 15, mist);
}

void FHelm::counter() {
  const bool selling = v.mode == Mode::Market;
  const double height = selling ? 579 : 494;
  const double x = w / 2 - 350, y = (h - height) / 2, bottom = y + height;
  plate(0, 0, w, h, ink.CopyWithNewOpacity(.46f), 0);
  panel(x, y, 700, height, 17);
  rose({x + 54, y + 55}, 25);
  label(FString::Printf(TEXT("%s    /    DAY %02d"), *nameOf(ports[v.port].name).ToUpper(), v.day),
        x + 96, y + 34, 14, brass);
  label(selling ? TEXT("Fish market") : TEXT("Outfitter"), x + 96, y + 69, 32, ivory);
  label(FString::Printf(TEXT("%d shells"), v.gold), x + 664, y + 41, 22, brass, 1);
  label(hold(), x + 664, y + 71, 16, mist, 1);
  stroke({x + 30, y + 105}, {x + 670, y + 105}, hairline);

  label(selling ? TEXT("CATCH") : TEXT("EQUIPMENT"), x + 57, y + 131, 13, mist);
  if (selling) label(TEXT("EACH"), x + 351, y + 131, 13, mist, 1);
  label(selling ? TEXT("IN HOLD") : TEXT("FITTED"), x + 476, y + 131, 13, mist, 1);
  label(selling ? TEXT("PAYOUT") : TEXT("NEXT TIER"), x + 642, y + 131, 13, mist, 1);
  const int rows = selling ? 7 : 4;
  const double pitch = selling ? 44 : 56;
  const TCHAR* effects[] = {
    TEXT("Reach new grounds and resist strain"), TEXT("Land fish faster with less strain"),
    TEXT("Increase cruising speed"), TEXT("Carry two more fish")
  };
  const TCHAR* tiers[] = {TEXT("Standard"), TEXT("I"), TEXT("II")};
  for (int i = 0; i < rows; ++i) {
    const double row = y + 149 + (i + .5) * pitch;
    const bool selected = i == v.selection;
    const Tint fg = selected ? ink : ivory;
    if (selected) {
      plate(x + 27, row - pitch / 2, 646, pitch - 2, brass);
      triangle({x + 38, row - 6}, {x + 46, row}, {x + 38, row + 6}, ink);
    } else if (i % 2 == 1) {
      plate(x + 27, row - pitch / 2, 646, pitch - 2, ivory.CopyWithNewOpacity(.05f));
    }
    if (selling) {
      const int count = i ? v.cargo[i - 1] : v.count();
      const int price = i ? v.quote(v.port, i - 1) : 0;
      const int payout = i ? count * price : v.value(v.port);
      label(i ? nameOf(species[i - 1]) : FString(TEXT("Entire hold")), x + 57, row, 18, fg);
      if (i) label(FString::FromInt(price), x + 351, row, 17, fg, 1);
      label(FString::FromInt(count), x + 476, row, 17, fg, 1);
      label(FString::Printf(TEXT("%d shells"), payout), x + 642, row, 17, fg, 1);
    } else {
      const int price = v.price(i);
      label(nameOf(upgrades[i]), x + 57, row - 10, 18, fg);
      label(effects[i], x + 57, row + 10, 14, selected ? ink : mist, 0, 285, false);
      label(tiers[v.gear[i]], x + 476, row, 17, fg, 1);
      label(price ? FString::Printf(TEXT("%d shells"), price) : FString(TEXT("Max tier")),
            x + 642, row, 17, fg, 1);
    }
  }
  FString status;
  if (v.noticeTime > 0) status = nameOf(v.notice);
  else if (!selling) {
    const int cost = v.price(v.selection);
    if (cost == 0) status = TEXT("Fully upgraded");
    else if (cost > v.gold) status = FString::Printf(TEXT("You need %d more shells"), cost - v.gold);
    else status = FString::Printf(TEXT("%d shells left after purchase"), v.gold - cost);
  } else if (!v.count()) status = TEXT("Your hold is empty");
  else if (v.selection && !v.cargo[v.selection - 1]) status = TEXT("None in the hold");
  else status = TEXT("Prices change each day");
  label(status, w / 2, bottom - 94, 16, v.noticeTime > 0 ? brass : mist, .5, 612);
  stroke({x + 30, bottom - 69}, {x + 670, bottom - 69}, hairline);
  hint(TEXT("W / S"), TEXT("Select"), x + 39, bottom - 35, 53);
  hint(TEXT("E"), nameOf(v.prompt()), x + 268, bottom - 35);
  hint(TEXT("ESC"), TEXT("Back"), x + 575, bottom - 35, 44);
}

void FHelm::fishing() {
  const Ground& site = grounds[v.ground];
  const bool fight = v.mode == Mode::Fight;
  const FString heading = fight && v.hooked >= 0
    ? nameOf(species[v.fish[v.hooked].kind]) : nameOf(site.name);
  panel(24, 23, 282, 54);
  label(heading, 42, 50, 19, ivory, 0, 158);
  label(FString::Printf(TEXT("%.1f m"), v.hook.y), 287, 50, 17, brass, 1);
  panel(w - 277, 23, 253, 54);
  label(hold(), w - 258, 50, 16, ivory);
  hint(TEXT("ESC"), TEXT("Back"), w - 130, 50, 43);

  if (!fight) {
    // A bright enamel bead and a dark edge keep the eye of the hook
    // distinguishable both against the sand and the sunlit surface.
    const FVector eye = canvas.Project(FVector(-9, v.hook.x*100, 21.6 - v.hook.y*100));
    const Vec at = Vec(eye.X, eye.Y) / scale;
    disc(at, 6.8, ink);
    disc(at, 4.7, brass);
    disc(at + Vec(-1.3,-1.3), 1.9, ivory);
    panel(w / 2 - 199, h - 82, 398, 58);
    key(TEXT("WASD"), w / 2 - 179, h - 53, 65);
    label(nameOf(v.objective()), w / 2 - 98, h - 54, 19, ivory, 0, 280);
    return;
  }

  auto gauge = [&](double x, FStringView name, double value, Tint color) {
    panel(x, h - 102, 266, 77);
    label(name, x + 18, h - 76, 16, ivory);
    label(FString::Printf(TEXT("%d%%"), FMath::FloorToInt32(value * 100)), x + 248, h - 76, 18, color, 1);
    meter(x + 18, h - 53, 230, value, color);
  };
  gauge(24, TEXT("Landing"), v.progress, brass);
  gauge(w - 290, v.tension >= .8 ? TEXT("Line at risk") : TEXT("Tension"), v.tension,
        v.tension >= .8 ? Signal : ivory);
  command(TEXT("SPACE / LMB"), nameOf(v.objective()), h - 64, v.running ? Signal : brass);
}
} // namespace HelmUI

void DrawHelm(UCanvas* Surface, const Fshing::Voyage& V, UTexture2D* Logo,
  bool bTitle, bool bPaused, bool bMuted, bool bContrast, bool bReduced, bool bChart) {
  if (!Surface || !Surface->Canvas || Surface->ClipX <= 0 || Surface->ClipY <= 0 ||
      !GEngine || !UEngine::GetMediumFont()) return;
  HelmUI::FHelm helm(*Surface, V, bContrast);
  using Fshing::Mode;
  if (bTitle) helm.opening(Logo);
  else if (bPaused) helm.pause(bMuted, bReduced);
  else if (V.mode == Mode::Market || V.mode == Mode::Gear) helm.counter();
  else if (V.mode == Mode::Dive || V.mode == Mode::Fight) helm.fishing();
  else if (bChart) helm.chart();
  else helm.navigation(bMuted);
  helm.flush();
}
