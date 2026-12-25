#include "SoundGameMode.h"

#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

// Exercise the controller and save adapter without touching a player's slot.
void ASoundHUD::ReviewInput() {
  using namespace Fshing;
  ++Frame;
  const auto Key = [this](FKey Code, bool Down) {
    PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(Code,
      Down ? IE_Pressed : IE_Released, Down ? 1.f : 0.f));
  };
  const auto Tap = [&Key,this](int32 When, FKey Code) {
    if (Frame == When || Frame == When + 1) Key(Code, Frame == When);
  };
  const auto Expect = [this](bool Ok, const TCHAR* Test) {
    if (!Ok) {
      UE_LOG(LogTemp, Error, TEXT("Input review FAILED at %s frame %d"), Test, Frame);
      FPlatformMisc::RequestExit(false);
    }
  };
  Tap(55, EKeys::Enter);
  if (Frame == 60) Expect(!bTitle, TEXT("enter"));
  Tap(62, EKeys::Tab);
  if (Frame == 66) Expect(bChart, TEXT("chart"));
  Tap(68, EKeys::Tab);
  Tap(72, EKeys::P);
  Tap(76, EKeys::H);
  Tap(80, EKeys::M);
  Tap(84, EKeys::R);
  if (Frame == 90) {
    Expect(bStopped && bMuted && bContrast && bReduced, TEXT("pause and accessibility"));
    FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir()/TEXT("13-Pause.png"),true,false);
    bMuted = bReduced = bContrast = false;
    LoadProgress();
    Expect(bMuted && bReduced && bContrast, TEXT("isolated save reload"));
  }
  Tap(98, EKeys::P);
  Tap(103, EKeys::E);
  if (Frame == 107) Expect(Run.mode == Mode::Walk, TEXT("moor"));
  if (Frame == 110) Key(EKeys::W,true);
  if (Frame == 134) Key(EKeys::W,false);
  if (Frame == 138) {
    Expect(Run.walker.x > -14 && !bStopped, TEXT("walk"));
    UE_LOG(LogTemp, Display, TEXT("Input review PASSED enter, chart, pause, accessibility, save, moor, walk"));
    UGameplayStatics::DeleteGameInSlot(SlotName, 0);
    FPlatformMisc::RequestExit(false);
  }
}
#endif
