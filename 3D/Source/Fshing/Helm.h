#pragma once

class UCanvas;
class UTexture2D;
namespace Fshing { struct Voyage; }

// The HUD owns the survey texture for the lifetime of this voyage.
UTexture2D* MakeChartPaper();
void DrawHelm(UCanvas* Surface, const Fshing::Voyage& V, UTexture2D* Logo,
  bool bTitle, bool bPaused, bool bMuted, bool bContrast, bool bReduced, bool bChart, bool bPrices, UTexture2D* ChartPaper);
