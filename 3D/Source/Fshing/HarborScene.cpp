#include "HarborScene.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "SailingCamera.h"
#include "Survey.h"

namespace {
using namespace Fshing;

template <class T>
T* Load(const FString& Name) {
  const FString Path = TEXT("/Game/Sound/") + Name + TEXT(".") + Name;
  return LoadObject<T>(nullptr, *Path);
}

template <class T>
T* Attach(AActor* Owner) {
  auto* Component = NewObject<T>(Owner);
  Component->SetMobility(EComponentMobility::Movable);
  Component->SetupAttachment(Owner->GetRootComponent());
  Owner->AddInstanceComponent(Component);
  return Component;
}

FVector Place(Point P, double Z = 0) { return FVector(P.x, P.y, Z) * 100; }
FRotator Heading(double Yaw) { return FRotator(0, Yaw, 0); }

bool Fishing(Mode M) { return M == Mode::Dive || M == Mode::Fight; }

UPointLightComponent* Lamp(AActor* Owner, FVector At, FLinearColor Color, float Power, float Radius) {
  auto* L = Attach<UPointLightComponent>(Owner);
  L->SetWorldLocation(At);
  L->SetLightColor(Color);
  L->SetIntensity(Power);
  L->SetAttenuationRadius(Radius);
  L->SetSourceRadius(18);
  L->SetCastShadows(false);
  L->RegisterComponent();
  return L;
}
}

FHarborScene::Part* FHarborScene::Mesh(const FString& Name, FVector At, double Yaw, const FString& Shader) {
  Part* Piece = Attach<Part>(Set);
  Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Piece->SetStaticMesh(Load<UStaticMesh>(Name));
  Piece->SetMaterial(0, Load<UMaterialInterface>(Shader));
  Piece->SetWorldLocationAndRotation(At, Heading(Yaw));
  Piece->RegisterComponent();
  return Piece;
}

void FHarborScene::Trees() {
  FRandomStream Rng(77);
  for (int K = 0; K < 2; ++K) {
    auto* Grove = Attach<UInstancedStaticMeshComponent>(Set);
    Grove->SetStaticMesh(Load<UStaticMesh>(K ? TEXT("Pine") : TEXT("Rock")));
    Grove->SetMaterial(0, Load<UMaterialInterface>(TEXT("M_Paint")));
    Grove->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Grove->RegisterComponent();
    for (int Bank : {-1, 1}) {
      for (int Side : {-1, 1}) {
        for (int I = 0; I < (K ? 22 : 13); ++I) {
          const double X = Bank * (K ? Rng.FRandRange(113, 134) : Rng.FRandRange(107, 120));
          const double Y = (Bank > 0 ? 5 : 0) + Side * Rng.FRandRange(19, 51);
          const double Size = Rng.FRandRange(.68, 1.72);
          const double Height = -Fshing::surveyDepth(X,Y);
          if ((K && Height < .2) || Height < -2.) continue;
          Grove->AddInstance(FTransform(Heading(Rng.FRandRange(0, 360)), Place({X, Y}, Height - .28*Size),
            FVector(Size, Size, K ? Size : Size * .81)));
        }
      }
    }
    Land.Add(Grove);
  }
}

void FHarborScene::Create(APlayerController* Player) {
  using namespace Fshing;
  UWorld* World = Player->GetWorld();
  Set = World->SpawnActor<AActor>();
  USceneComponent* Root = NewObject<USceneComponent>(Set);
  Set->SetRootComponent(Root);
  Root->RegisterComponent();

  Camera = World->SpawnActor<ACameraActor>();
  Player->bAutoManageActiveCameraTarget = false;
  Player->SetViewTarget(Camera);
  UCameraComponent* Lens = Camera->GetCameraComponent();
  Lens->bConstrainAspectRatio = false;
  Lens->bOverrideAspectRatioAxisConstraint = true;
  Lens->SetAspectRatioAxisConstraint(EAspectRatioAxisConstraint::AspectRatio_MaintainYFOV);
  FPostProcessSettings& Grade = Lens->PostProcessSettings;
  Grade.bOverride_AutoExposureMethod = true;
  Grade.AutoExposureMethod = AEM_Manual;
  Grade.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
  Grade.AutoExposureApplyPhysicalCameraExposure = false;
  Grade.bOverride_AutoExposureBias = true;
  Grade.AutoExposureBias = -0.45f;
  Grade.bOverride_ColorContrast = true;
  Grade.ColorContrast = FVector4(1.02, 1.025, 1.04, 1.02);
  Grade.bOverride_ColorGain = true;
  Grade.ColorGain = FVector4(1.045,.993,.956,1);
  Grade.bOverride_ColorOffset = true;
  Grade.ColorOffset = FVector4(0,.004,.009,0);
  Grade.bOverride_VignetteIntensity = true;
  Grade.VignetteIntensity = .29f;
  Grade.bOverride_BloomIntensity = true;
  Grade.BloomIntensity = .26f;
  Grade.bOverride_AmbientOcclusionIntensity = true;
  Grade.AmbientOcclusionIntensity = .88f;
  Grade.bOverride_AmbientOcclusionRadius = true;
  Grade.AmbientOcclusionRadius = 86;

  auto* Air = Attach<USkyAtmosphereComponent>(Set);
  Air->RegisterComponent();
  auto* Clouds = Attach<UVolumetricCloudComponent>(Set);
  Clouds->SetLayerBottomAltitude(1.6f);
  Clouds->SetLayerHeight(2.8f);
  Clouds->SetViewSampleCountScale(.55f);
  Clouds->SetReflectionViewSampleCountScale(.35f);
  Clouds->RegisterComponent();
  Key = Attach<UDirectionalLightComponent>(Set);
  Key->SetAtmosphereSunLight(true);
  Key->ContactShadowLength = .04f;
  Key->SetDynamicShadowDistanceMovableLight(15300);
  Key->SetLightSourceAngle(1.65f);
  Key->SetShadowAmount(.81f);
  Key->RegisterComponent();
  Mist = Attach<UExponentialHeightFogComponent>(Set);
  Mist->RegisterComponent();
  Sky = Attach<USkyLightComponent>(Set);
  Sky->SetLowerHemisphereColor(FLinearColor(.034,.06,.076));
  Sky->SkyDistanceThreshold = 30000;
  Sky->RegisterComponent();
  Lighting(false, 1);
  Sky->RecaptureSky();

  const TCHAR* Names[] = {TEXT("Brindle"), TEXT("Gloam"), TEXT("Rig")};
  for (int I = 0; I < 3; ++I) {
    const Port& P = ports[I];
    Land.Add(Mesh(Names[I], Place(P.origin), P.yaw));
    if (I == 2) continue;
    for (double Y : {-5., 5.}) {
      Land.Add(Mesh(Y < 0 ? TEXT("Fishmonger") : TEXT("Mechanic"), Place(P.world({7.41, Y}), 1.59), P.yaw + 180));
      Lamp(Set, Place(P.world({7.5, Y}), 3.58), FLinearColor(1,.65,.38), 135, 440);
    }
  }
  // A broad warm work light keeps the faceplate readable after sunset.
  Lamp(Set, Place(ports[2].world({3.4,-1.6}), 4.38), FLinearColor(1,.71,.43), 1250, 690);
  RigLamp = Lamp(Set, Place(ports[2].world({5.18,.76}), 2.64), FLinearColor::Red, 90, 245);
  Land.Add(Mesh(TEXT("Coast"), FVector::ZeroVector, 0, TEXT("M_Shore")));
  Trees();
  auto* Sea = Mesh(TEXT("Water"), FVector::ZeroVector, 0, TEXT("M_Sea"));
  Sea->SetCastShadow(false);
  Land.Add(Sea);
  Boat = Mesh(TEXT("Boat"), Place({-81,0}));
  auto* Beads = Attach<UInstancedStaticMeshComponent>(Set);
  Beads->SetStaticMesh(Load<UStaticMesh>(TEXT("Wake")));
  Beads->SetMaterial(0, Load<UMaterialInterface>(TEXT("M_Foam")));
  Beads->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Beads->SetCastShadow(false);
  Beads->RegisterComponent();
  Ocean.Create(Sea,Beads);
  Land.Add(Boat);
  for (int I = 0; I < 4; ++I) {
    Float[I] = Mesh(TEXT("Buoy"), Place(grounds[I].pos));
    Land.Add(Float[I]);
  }
  Skipper = Mesh(TEXT("Skipper"), FVector::ZeroVector);
  Boots[0] = Mesh(TEXT("LeftLeg"), FVector::ZeroVector);
  Boots[1] = Mesh(TEXT("RightLeg"), FVector::ZeroVector);

  Dive.Add(Mesh(TEXT("Seabed"), FVector::ZeroVector, 0, TEXT("M_Bed")));
  const TCHAR* Reefs[] = {TEXT("Snags"), TEXT("Wreck"), TEXT("Reef"), TEXT("Legs")};
  for (int I = 0; I < 4; ++I) Habitat[I] = Mesh(Reefs[I], FVector::ZeroVector, 0, TEXT("M_Bed"));
  Part* Back = Mesh(TEXT("Skylight"), FVector::ZeroVector, 0, TEXT("M_Depth"));
  Back->SetCastShadow(false);
  Dive.Add(Back);
  Hook = Mesh(TEXT("Hook"), FVector::ZeroVector, 90, TEXT("M_Cord"));
  Cord = Mesh(TEXT("Line"), FVector::ZeroVector, 0, TEXT("M_Cord"));
  Dive.Add(Hook);
  Dive.Add(Cord);
  for (Part*& F : Fish) {
    F = Mesh(TEXT("Bluegill"), FVector::ZeroVector, 90, TEXT("M_Scale"));
    Dive.Add(F);
  }
  for (int I = 0; I < 34; ++I) {
    Part* Bead = Mesh(TEXT("Bubble"), FVector::ZeroVector, 0, TEXT("M_Air"));
    Bead->SetCastShadow(false);
    Bead->SetWorldScale3D(FVector(.32 + .12 * (I % 7)));
    Bubbles.Add(Bead);
  }
  DiveLamp = Lamp(Set, FVector(-245,-160,-80), FLinearColor(.62,.94,1.), 460, 1010);
}

void FHarborScene::Lighting(bool Wet, float Sun) {
  const float Level = Wet ? -2 : Sun;
  if (FMath::Abs(Level - LastLight) < .01f) return;
  LastLight = Level;
  Key->SetWorldRotation(Wet ? FRotator(-67,25,0) : FRotator(-6 - Sun * 28, 29, 0));
  Key->SetLightColor(Wet ? FLinearColor(.5,.9,1) :
    FMath::Lerp(FLinearColor(.44,.52,.87), FLinearColor(1,.85,.685), Sun));
  Key->SetIntensity(Wet ? 4.1f : .54f + Sun * 6.05f);
  Sky->SetIntensity(Wet ? .55f : .37f + Sun * .8f);
  Mist->SetFogDensity(Wet ? .55f : .025f);
  Mist->SetFogHeightFalloff(Wet ? .015f : .19f);
  Mist->SetStartDistance(Wet ? 570 : 1100);
  Mist->SetFogInscatteringColor(Wet ? FLinearColor(.012,.119,.157) :
      FLinearColor(.39,.514,.615) * (.18f + Sun * .82f));
  Mist->SetFogMaxOpacity(.94);
}

void FHarborScene::Crew(const Fshing::Voyage& V, float Dt) {
  using namespace Fshing;
  const bool Walk = V.mode == Mode::Walk || V.mode == Mode::Gear || V.mode == Mode::Market;
  Skipper->SetVisibility(Walk);
  for (Part* Foot : Boots) Foot->SetVisibility(Walk);
  if (!Walk) return;
  const Port& P = ports[V.port];
  Stride += Dt * 14;
  const double Swing = V.moving ? FMath::Sin(Stride) : 0.;
  const FVector Pivot = Place(P.world(V.walker), 1.505 + .038 * Swing * Swing);
  const double Yaw = P.yaw + V.walkYaw;
  const FRotator Lean(V.moving ? -4 : 0, Yaw, Swing * 2);
  const FVector Hip(0,0,86);
  Skipper->SetWorldLocationAndRotation(Pivot + Hip - Lean.RotateVector(Hip), Lean);
  for (int I : {0,1}) {
    Boots[I]->SetWorldLocationAndRotation(Pivot + FVector(0,0,86), FRotator((I ? 28 : -28) * Swing, Yaw, 0));
  }
}

void FHarborScene::Underwater(const Fshing::Voyage& V, float Dt, bool Reduced) {
  using namespace Fshing;
  const bool Fight = V.mode == Mode::Fight;
  const bool Changed = LastGround != V.ground;
  for (int I = 0; I < 4; ++I) {
    const auto& Swimmer = V.fish[I];
    if (Changed) {
      Fish[I]->SetStaticMesh(Load<UStaticMesh>(UTF8_TO_TCHAR(species[Swimmer.kind])));
      Fish[I]->SetWorldScale3D(FVector(1.08 + .106 * Swimmer.kind));
    }
    const double X = V.hooked == I ? -.04 : .035 + .04 * I;
    // During a run the other school moves into the haze beyond the fight.
    const bool Behind = Fight && V.hooked != I;
    const double Range = Behind ? 6.5 : X;
    const double Yaw = Swimmer.facingRight ? 90 : -90;
    const FRotator Pose((Fight && I == V.hooked ? 8 : 3) * FMath::Sin(Elapsed * 5 + I), Yaw, 0);
    const FVector Target(Range, Swimmer.pos.x * (Behind ? 1.85 : 1.), -Swimmer.pos.y);
    const FVector Centre = Behind && !Reduced
      ? FMath::VInterpTo(Fish[I]->GetComponentLocation(), Target*100, Dt, 5)
      : Target*100;
    Fish[I]->SetWorldLocationAndRotation(Centre, Reduced || Changed ? Pose :
      FMath::RInterpTo(Fish[I]->GetComponentRotation(), Pose, Dt, 12));
  }
  LastGround = V.ground;
  FVector Tip(-9, V.hook.x*100, -V.hook.y*100);
  if (Fight) {
    const Part* Catch = Fish[V.hooked];
    Tip = Catch->GetComponentTransform().TransformPosition(FVector(46,0,0));
  }
  const FVector Start(-9, 0, 190);
  const FVector Eye = Tip + FVector(0,0,21.6);
  Cord->SetWorldLocationAndRotation((Eye+Start)*.5, FRotationMatrix::MakeFromZ(Start-Eye).Rotator());
  Cord->SetWorldScale3D(FVector(1,1,(Start-Eye).Size()*.01));
  Hook->SetWorldLocation(Tip);
  for (int32 I = 0; I < Bubbles.Num(); ++I) {
    Bubbles[I]->SetVisibility(!Reduced);
    const double Phase = Elapsed * (.45 + .07 * (I%5)) + I * 2.75;
    Bubbles[I]->SetWorldLocation(FVector(-110 + (I * 47)%410, -562 + (I * 173)%1124 + 13*FMath::Sin(Phase),
      -605 + FMath::Fmod(Phase * 95., 600.)));
  }
}

void FHarborScene::CameraView(FVector Eye, FVector Focus, float Field, bool Cut) {
  Camera->SetActorLocationAndRotation(Eye, (Focus - Eye).Rotation());
  Camera->GetCameraComponent()->SetFieldOfView(Field);
  if (Cut) Camera->GetCameraComponent()->NotifyCameraCut();
}

void FHarborScene::Update(const Fshing::Voyage& V, float Dt, bool Title, bool Reduced, float Orbit) {
  using namespace Fshing;
  Elapsed += Dt;
  const bool Wet = Fishing(V.mode);
  const bool Cut = First || Wet != Fishing(Previous) || Opening != Title ||
    (Previous == Mode::Sail) != (V.mode == Mode::Sail);
  if (Cut) {
    for (int I = 0; I < 4; ++I) Habitat[I]->SetVisibility(Wet && I == V.ground);
    for (Part* P : Land) P->SetVisibility(!Wet);
    for (Part* P : Dive) P->SetVisibility(Wet);
    for (Part* P : Bubbles) P->SetVisibility(Wet);
    DiveLamp->SetVisibility(Wet);
    Helm = V.yaw;
  }
  const float Sun = FMath::SmoothStep(0.f, .36f, float(.53 + .49 * FMath::Cos(2 * PI * (V.time - 51) / dayLength)));
  Lighting(Wet, Sun);
  RigLamp->SetLightColor(V.rig ? FLinearColor(.08,1,.53) : FLinearColor(1,.17,.04));
  Crew(V, Dt);
  const FVector Origin = Place(V.boat);
  Ocean.Update(V, Elapsed, Dt, Sun, Wet, Reduced, Boat, Float);
  if (Title) {
    const double Arc = Reduced ? 0 : FMath::Sin(Elapsed*.13)*.12;
    CameraView(Origin + FVector(-590+Arc*700, 1470, 379), Origin + FVector(0,0,245), 54, Cut);
  } else if (Wet) {
    Underwater(V, Dt, Reduced);
    int32 W = 0, H = 0;
    Camera->GetWorld()->GetFirstPlayerController()->GetViewportSize(W, H);
    const double Width = FMath::Max(1., 1.52 * H / FMath::Max(1, W));
    CameraView(FVector(-836 * Width,0,-284), FVector(0,0,-284), 77, Cut);
  } else if (V.mode == Mode::Sail) {
    Helm += FMath::FindDeltaAngleDegrees(double(Helm), V.yaw) * (Reduced ? 1 : 1-FMath::Exp(-8*Dt));
    const FVector Ahead = Heading(Helm + Orbit).Vector();
    const double Pull = Reduced ? 0 : 275*FMath::SmoothStep(1.,13.,V.groundSpeed());
    double Clearance = 100;
    for (const Port& P : ports) {
      const Point Local = P.local(V.boat);
      Clearance = FMath::Min(Clearance, FVector2D(FMath::Max(0., -Local.x),
        FMath::Max(0., FMath::Abs(Local.y) - 16)).Size());
    }
    const double Shore = 1 - FMath::SmoothStep(1.,14.,FMath::Min(99.-FMath::Abs(V.boat.x),V.boat.y+89.));
    const double Near = FMath::Max(Shore,1 - FMath::SmoothStep(8.,16.,Clearance));
    const FVector ToRig = Place(ports[2].origin) - Origin;
    const double RigView = FMath::SmoothStep(.63,.96, Ahead.Dot(ToRig.GetSafeNormal())) *
      (1-FMath::SmoothStep(8200.,14000.,ToRig.Size())) * (1-Near);
    const double Cliff = Shore > 0 ? Shore * cliffPressure(V.boat, {Ahead.X, Ahead.Y}) : 0;
    const SailingCamera View = sailingCamera(Pull, Near, RigView, Cliff);
    const FVector Eye = Origin - Ahead * View.back + FVector(0,0,View.height);
    const FVector Aim = Origin + Ahead * View.ahead + FVector(0,0,View.targetHeight);
    CameraView(Eye, Aim, View.horizontalFov, Cut);
  } else {
    const Port& P = ports[V.port];
    const FVector Foot = Place(P.world(V.walker), 1.5);
    const FVector Along = Heading(P.yaw).Vector();
    const double Alley = FMath::SmoothStep(6.,10., V.walker.x);
    const double Distance = FVector2D(V.walker.x-6.,V.walker.y).Size();
    const double Panel = V.port == 2 ? 1 - FMath::SmoothStep(2.,6.5,Distance) : 0.;
    const double Shoulder = Panel*(1-FMath::SmoothStep(.8,2.4,Distance));
    const FVector Across(-Along.Y,Along.X,0);
    const double Back = 685 - Alley*375 - Panel*263 - Shoulder*84;
    const FVector Eye = Foot - Along*Back + Across*(Panel*335+Shoulder*115) + FVector(0,0,365-Alley*125-Panel*87);
    const FVector Aim = Foot + Along*(118-Panel*6) + FVector(0,0,185-Alley*44-Panel*58);
    CameraView(Eye,Aim,70,Cut);
  }
  First = false;
  Previous = V.mode;
  Opening = Title;
}

void FHarborScene::Destroy() {
  if (IsValid(Camera)) Camera->Destroy();
  if (IsValid(Set)) Set->Destroy();
}
