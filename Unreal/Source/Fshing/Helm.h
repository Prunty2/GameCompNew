#pragma once

class UCanvas;
class UTexture2D;
namespace Fshing { struct Voyage; }

void DrawHelm(UCanvas* Surface, const Fshing::Voyage& V, UTexture2D* Logo,
  bool bTitle, bool bPaused, bool bMuted, bool bContrast, bool bReduced, bool bChart);
