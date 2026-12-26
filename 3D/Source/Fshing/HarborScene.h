#pragma once

#include "CoreMinimal.h"
#include "Voyage.h"
#include "SeaSurface.h"

class ACameraActor;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UPointLightComponent;
class USkyLightComponent;
class UStaticMeshComponent;

// Owned by the HUD. World actors and their registered components keep the
// render objects alive. No transforms are fed back into the simulation.
class FHarborScene {
public:
  void Create(APlayerController* Player);
  void Update(const Fshing::Voyage& V, float Dt, bool Title, bool Reduced, float Orbit);
  void Destroy();

private:
  using Part = UStaticMeshComponent;
  Part* Mesh(const FString& Name, FVector At, double Yaw = 0, const FString& Shader = TEXT("M_Paint"));
  void Trees();
  void Lighting(bool Submerged, float Sun);
  void Crew(const Fshing::Voyage& V, float Dt);
  void Underwater(const Fshing::Voyage& V, float Dt, bool Reduced);
  void CameraView(FVector Eye, FVector Focus, float Field, bool Cut);
  AActor* Set = nullptr;
  ACameraActor* Camera = nullptr;
  UDirectionalLightComponent* Key = nullptr;
  USkyLightComponent* Sky = nullptr;
  UExponentialHeightFogComponent* Mist = nullptr;
  UPointLightComponent* RigLamp = nullptr;
  UPointLightComponent* DiveLamp = nullptr;
  FSeaSurface Ocean;
  Part *Boat = nullptr, *Skipper = nullptr, *Boots[2]{};
  Part *Float[4]{}, *Hook = nullptr, *Cord = nullptr, *Fish[4]{};
  Part* Habitat[4]{};
  TArray<Part*> Bubbles;
  TArray<Part*> Land;
  TArray<Part*> Dive;
  Fshing::Mode Previous = Fshing::Mode::Sail;
  float Elapsed = 0, Stride = 0, Helm = 0, LastLight = -1;
  int LastGround = -1;
  bool Opening = true, First = true;
};
