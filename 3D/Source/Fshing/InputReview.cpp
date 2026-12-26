#include "SoundGameMode.h"

#if !UE_BUILD_SHIPPING
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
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
  const auto ExpectCursor = [this, &Expect](bool Menu) {
    const auto* Viewport = GetWorld()->GetGameViewport();
    Expect(PlayerOwner->ShouldShowMouseCursor() == Menu, TEXT("cursor visibility"));
    Expect(Viewport->GetMouseLockMode() == (Menu ? EMouseLockMode::DoNotLock : EMouseLockMode::LockOnCapture),
      TEXT("cursor lock"));
    Expect(Viewport->GetMouseCaptureMode() == (Menu ? EMouseCaptureMode::CaptureDuringMouseDown
      : EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown), TEXT("cursor capture"));
  };
  if (Frame == 54 || Frame == 66 || Frame == 90) ExpectCursor(true);
  if (Frame == 60 || Frame == 72 || Frame == 102) ExpectCursor(false);
  Tap(55, EKeys::Enter);
  if (Frame == 60) Expect(!bTitle, TEXT("enter"));
  Tap(62, EKeys::Tab);
  if (Frame == 64) {
    Expect(bChart, TEXT("chart"));
    FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir()/TEXT("17-Chart43.png"),true,false);
  }
  Tap(65, EKeys::SpaceBar);
  if (Frame == 67) {
    Expect(bChart && bPrices && Run.groundSpeed() == 0, TEXT("chart prices"));
    FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir()/TEXT("22-Prices.png"),true,false);
  }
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
  }
  Tap(140, EKeys::E);
  if (Frame == 144) {
    Expect(Run.mode == Mode::Sail, TEXT("return to boat"));
    Key(EKeys::W,true);
  }
  if (Frame == 204) Key(EKeys::D,true);
  if (Frame == 248) {
    Expect(Run.groundSpeed() > 4 && Run.yawRate > 10 && Run.sway < 0, TEXT("rudder and drift"));
    Key(EKeys::D,false);
    Key(EKeys::W,false);
    Key(EKeys::SpaceBar,true);
    FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir()/TEXT("21-AccessibleHelm.png"),true,false);
  }
  if (Frame == 360) {
    Expect(Run.groundSpeed() < .05, TEXT("emergency stop"));
    Key(EKeys::SpaceBar,false);
    Key(EKeys::S,true);
    Key(EKeys::D,true);
  }
  if (Frame == 428) {
    Expect(Run.speed < -1 && Run.yawRate < -5, TEXT("backing"));
    Key(EKeys::D,false);
    Key(EKeys::S,false);
    Run.mode = Mode::Market;
  }
  if (Frame == 430 || Frame == 438) ExpectCursor(true);
  Tap(431, EKeys::Escape);
  if (Frame == 435) {
    ExpectCursor(false);
    Run.mode = Mode::Gear;
  }
  Tap(439, EKeys::Escape);
  if (Frame == 443) {
    ExpectCursor(false);
    UE_LOG(LogTemp, Display, TEXT("Input review PASSED menu cursor, enter, chart, pause, accessibility, save, moor, walk, board, steer, brake, reverse"));
    UGameplayStatics::DeleteGameInSlot(SlotName, 0);
    FPlatformMisc::RequestExit(false);
  }
}
#endif
