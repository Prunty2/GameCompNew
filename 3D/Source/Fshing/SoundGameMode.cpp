#include "SoundGameMode.h"

#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Helm.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CoreDelegates.h"
#include "UnrealClient.h"

ASoundGameMode::ASoundGameMode() {
  DefaultPawnClass = nullptr;
  HUDClass = ASoundHUD::StaticClass();
}

void ASoundHUD::BeginPlay() {
  Super::BeginPlay();
#if !UE_BUILD_SHIPPING
  bInputReview = FParse::Param(FCommandLine::Get(), TEXT("InputReview"));
  if (bInputReview) SlotName = FGuid::NewGuid().ToString();
  bWakeFilm = FParse::Param(FCommandLine::Get(), TEXT("WakeFilm"));
  bReview = bWakeFilm || FParse::Param(FCommandLine::Get(), TEXT("VoyageReview"));
  if (bWakeFilm) IFileManager::Get().MakeDirectory(*(FPaths::ScreenShotDir()/TEXT("WakeFilm")),true);
#endif
  if (!bReview) LoadProgress();
  FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this, &ASoundHUD::Suspend);
  UpdateCursor();
  Logo = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Sound/Wordmark.Wordmark"));
  ChartPaper = MakeChartPaper();
  Harbor.Create(PlayerOwner);
  Harbor.Update(Run, 0, true, bReduced, 0);
}

void ASoundHUD::UpdateCursor() {
  using Fshing::Mode;
  const bool bMenu = bTitle || bStopped || bChart || Run.mode == Mode::Market || Run.mode == Mode::Gear;
  if (PlayerOwner->ShouldShowMouseCursor() == bMenu) return;

  PlayerOwner->SetShowMouseCursor(bMenu);
  if (bMenu) {
    PlayerOwner->SetInputMode(FInputModeGameAndUI()
      .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock)
      .SetHideCursorDuringCapture(false));
  } else {
    PlayerOwner->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
  }
}

void ASoundHUD::Suspend() {
  if (!bReview && !bTitle) {
    bStopped = true;
    bChart = false;
    UpdateCursor();
    SaveProgress();
  }
}

void ASoundHUD::SaveProgress() {
  if (bReview) return;
  TArray<uint8> Bytes;
  const auto Data = Run.save();
  Bytes.Append(reinterpret_cast<const uint8*>(Data.data()), sizeof(Data));
  Bytes.Add((bMuted ? 1 : 0) | (bContrast ? 2 : 0) | (bReduced ? 4 : 0));
  if (UGameplayStatics::SaveDataToSlot(Bytes, SlotName, 0)) LastSave = Run.revision;
  else UE_LOG(LogTemp, Warning, TEXT("Could not write FSHING voyage"));
}

void ASoundHUD::LoadProgress() {
  Fshing::Save Data{};
  TArray<uint8> Bytes;
  if (!UGameplayStatics::LoadDataFromSlot(Bytes, SlotName, 0) || Bytes.Num() != sizeof(Data) + 1) return;
  FMemory::Memcpy(Data.data(), Bytes.GetData(), sizeof(Data));
  Run.load(Data);
  bMuted = (Bytes.Last() & 1) != 0;
  bContrast = (Bytes.Last() & 2) != 0;
  bReduced = (Bytes.Last() & 4) != 0;
}

void ASoundHUD::HandleKeys(float Dt) {
  using namespace Fshing;
  auto Press = [this](const FKey& K) { return PlayerOwner->WasInputKeyJustPressed(K); };
  auto Down = [this](const FKey& K) { return PlayerOwner->IsInputKeyDown(K); };
  if (Press(EKeys::M)) { bMuted = !bMuted; SaveProgress(); }
  if (Press(EKeys::H)) { bContrast = !bContrast; SaveProgress(); }
  if (Press(EKeys::R)) { bReduced = !bReduced; SaveProgress(); }
  if (bTitle) {
    if (Press(EKeys::Enter) || Press(EKeys::LeftMouseButton) || Press(EKeys::Gamepad_FaceButton_Bottom)) bTitle = false;
    return;
  }
  if (bStopped && Press(EKeys::Q)) {
    SaveProgress();
    UKismetSystemLibrary::QuitGame(this, PlayerOwner, EQuitPreference::Quit, false);
    return;
  }
  if (Press(EKeys::Escape) || Press(EKeys::P)) {
    if (bChart) bChart = false;
    else if (bStopped) bStopped = false;
    else if (Press(EKeys::P) || !Run.back()) Suspend();
    return;
  }
  if (bStopped) return;
  if ((Run.mode == Mode::Sail || Run.mode == Mode::Walk) && Press(EKeys::Tab)) {
    bChart = !bChart;
    bPrices = false;
  }
  if (bChart) {
    if (Press(EKeys::SpaceBar)) bPrices = !bPrices;
    return;
  }
  if (Run.mode == Mode::Gear || Run.mode == Mode::Market) {
    if (Press(EKeys::S) || Press(EKeys::Down)) Run.select(1);
    if (Press(EKeys::W) || Press(EKeys::Up)) Run.select(-1);
  }
  if (Press(EKeys::E) || Press(EKeys::Enter)) Run.interact();
  if (Run.mode == Mode::Sail && Down(EKeys::RightMouseButton)) {
    float X, Y;
    PlayerOwner->GetInputMouseDelta(X, Y);
    Orbit = FRotator::NormalizeAxis(Orbit + X * .31f);
  } else Orbit = bReduced ? 0 : FMath::FInterpTo(Orbit, 0.f, Dt, 7.f);
  Fshing::Input Controls;
  Controls.forward = (Down(EKeys::W) || Down(EKeys::Up)) - (Down(EKeys::S) || Down(EKeys::Down));
  Controls.right = (Down(EKeys::D) || Down(EKeys::Right)) - (Down(EKeys::A) || Down(EKeys::Left));
  Controls.boost = Down(EKeys::LeftShift) || Down(EKeys::RightShift);
  Controls.reel = Down(EKeys::SpaceBar) || Down(EKeys::LeftMouseButton);
  Run.update(Dt, Controls);
}

void ASoundHUD::Tick(float DeltaSeconds) {
  Super::Tick(DeltaSeconds);
  if (!PlayerOwner || !HasActorBegunPlay()) return;
  if (bReview) ReviewFrame();
  else HandleKeys(bInputReview ? 1.f / 60 : DeltaSeconds);
  UpdateCursor();
#if !UE_BUILD_SHIPPING
  if (bInputReview) ReviewInput();
#endif
  if (LastSave != Run.revision && !bReview) SaveProgress();
  float StepSeconds = DeltaSeconds;
#if !UE_BUILD_SHIPPING
  if (bReview) StepSeconds = Frame < 740 ? 1.f/60 : 10.f/120;
#endif
  Harbor.Update(Run, bStopped || bChart ? 0 : StepSeconds, bTitle, bReduced, Orbit);
  Audio.Update(GetWorld(), Run, DeltaSeconds, bMuted || bStopped || bTitle || bChart);
}

void ASoundHUD::DrawHUD() {
  Super::DrawHUD();
  if (Canvas) DrawHelm(Canvas, Run, Logo, bTitle, bStopped, bMuted, bContrast, bReduced, bChart, bPrices, ChartPaper);
}

void ASoundHUD::EndPlay(const EEndPlayReason::Type Reason) {
  FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
  if (!bTitle && !bReview && !bInputReview) SaveProgress();
  Audio.Stop();
  Harbor.Destroy();
  Super::EndPlay(Reason);
}

void ASoundHUD::ReviewFrame() {
#if !UE_BUILD_SHIPPING
  using namespace Fshing;
  ++Frame;
  auto Shot = [this](FString Name) {
    if (Captured.Contains(Name) || FScreenshotRequest::IsScreenshotRequested()) return;
    Captured.Add(Name);
    FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / (Name + TEXT(".png")), true, false);
    UE_LOG(LogTemp, Display, TEXT("Voyage shot %s frame %d"), *Name, Frame);
  };
  if (Frame <= 245) {
    if (Frame == 220) Shot(TEXT("01-Title"));
    if (Frame == 245) { bTitle = false; BenchmarkStart = FPlatformTime::Seconds(); }
    return;
  }
  if (Frame < 290) {
    if (Frame == 261) Shot(TEXT("02-Helm"));
    bChart = Frame >= 267 && Frame < 284;
    if (Frame == 278) Shot(TEXT("03-Chart"));
    return;
  }
  // A normal-speed turn followed by a full stop. Let the player see the
  // wake propagating through the turn and behind a stationary transom.
  if (Frame < 740) {
    const int T = Frame-290;
    Run.update(1./60,{.forward = T < 278 ? 1. : 0., .right = T >= 162 && T < 259 ? 1. : 0.,
                       .reel = T >= 278});
    Orbit = -105*FMath::SmoothStep(138.f,269.f,float(T));
    if (bWakeFilm) {
      if (T % 2 == 0) {
        const FString Name = FString::Printf(TEXT("WakeFilm/Sea%03d.png"), T/2);
        FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir()/Name,true,false);
      }
      return;
    }
    if (T == 152) Shot(TEXT("14-Cruise"));
    if (T == 265) Shot(TEXT("15-Turn"));
    if (T == 400) Shot(TEXT("16-Settle"));
    return;
  }
  if (bWakeFilm) {
    FPlatformMisc::RequestExit(false);
    return;
  }
  if (Frame == 740) {
    Run = Voyage{};
    Orbit = 0;
  }
  for (int I = 0; I < 10 && !Pilot.done && !Pilot.failed; ++I) Pilot.tick(Run);
  if (Pilot.failed || Pilot.done) {
    UE_LOG(LogTemp, Display, TEXT("Voyage review %s at %s rig %d shells %d. %.1f fps incl. captures"),
      Pilot.failed ? TEXT("FAILED") : TEXT("PASSED"), UTF8_TO_TCHAR(Pilot.stage()), Run.rig, Run.gold,
      (Frame - 245) / (FPlatformTime::Seconds() - BenchmarkStart));
    FPlatformMisc::RequestExitWithStatus(false, Pilot.failed ? 1 : 0);
    return;
  }
  bChart = Run.mode == Mode::Walk && Run.port == 2 && Run.rig == 0 &&
    Run.walker.x < -10 && !Captured.Contains(TEXT("18-South"));
  if (bChart) Shot(TEXT("18-South"));
  else if (Run.mode == Mode::Fight && Run.running && Run.phaseLeft > .3) Shot(TEXT("19-Run"));
  else if (Run.mode == Mode::Walk && Run.port == 2 && Run.walker.x > 3.6 && Run.rig == 0)
    Shot(TEXT("20-WinchClose"));
  else if (Run.mode == Mode::Dive && Run.hook.y > .7 && Run.ground == 1) Shot(TEXT("04-Lure"));
  else if (Run.mode == Mode::Fight && Run.progress > .34 && !Run.running) Shot(TEXT("05-Fight"));
  else if (Run.mode == Mode::Market) Shot(TEXT("07-Market"));
  else if (Run.mode == Mode::Gear) Shot(TEXT("08-Gear"));
  else if (Run.mode == Mode::Walk && Run.walker.x > -6) {
    if (Run.rig == 3) Shot(TEXT("12-Delivered"));
    else Shot(Run.port == 0 ? TEXT("06-Brindle") : Run.port == 1 ? TEXT("09-Gloam") : TEXT("11-Winch"));
  } else if (Run.mode == Mode::Sail && Run.gear[0] == 2 && Run.boat.y > 53 && Run.rig == 0) Shot(TEXT("10-Rig"));
#endif
}
