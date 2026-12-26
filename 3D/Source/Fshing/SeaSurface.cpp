#include "SeaSurface.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Swell.h"

void FSeaSurface::Create(UStaticMeshComponent* Surface, UInstancedStaticMeshComponent* Beads) {
  Water = Surface;
  Drops = Beads;
  Poses.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Count);
  Drops->AddInstances(Poses, false, false, false);
  constexpr int N = Fshing::WakeField::size;
  Sea = Water->CreateDynamicMaterialInstance(0);
  Grid = UTexture2D::CreateTransient(N,N,PF_B8G8R8A8);
  Grid->SRGB = false;
  Grid->NeverStream = true;
  Grid->Filter = TF_Bilinear;
  Grid->AddressX = Grid->AddressY = TA_Clamp;
  Grid->UpdateResource();
  Sea->SetTextureParameterValue(TEXT("HullField"), Grid);
}

void FSeaSurface::Upload() {
  using FieldType = Fshing::WakeField;
  constexpr int N = FieldType::size;
  constexpr float D = .5f / FieldType::spacing;
  auto* Pixels = new FColor[N*N];
  auto Pack = [](float V) { return uint8(FMath::Clamp(FMath::RoundToInt(128+127*V),1,255)); };
  for (int Y = 0; Y < N; ++Y) {
    for (int X = 0; X < N; ++X) {
      const auto& A = Field.at(X,Y);
      const float Dx = D*(Field.at(FMath::Min(X+1,N-1),Y).h - Field.at(FMath::Max(X-1,0),Y).h);
      const float Dy = D*(Field.at(X,FMath::Min(Y+1,N-1)).h - Field.at(X,FMath::Max(Y-1,0)).h);
      // Illuminate the advancing outer crests independently of the
      // longer-lived bubbles behind the propeller. Use the simulated height
      // and vertical velocity so a turn never drags the shoulders with it.
      const float Crest = .81f*FMath::SmoothStep(.012f,.079f,A.h)*
        FMath::SmoothStep(-.009f,.004f,A.velocity);
      Pixels[Y*N+X] = FColor(Pack(2*A.h),Pack(Dx),Pack(Dy),uint8(255*FMath::Max(A.foam,Crest)));
    }
  }
  // Both source and region must outlive this game-thread tick.
  static const FUpdateTextureRegion2D Region(0,0,0,0,N,N);
  Grid->UpdateTextureRegions(0,1,&Region,N*sizeof(FColor),sizeof(FColor),
    reinterpret_cast<uint8*>(Pixels),[](uint8* Data, const FUpdateTextureRegion2D*) {
      delete[] reinterpret_cast<FColor*>(Data);
    });
  Uploaded = true;
}

void FSeaSurface::Spray(const Fshing::Voyage& V, float Seconds, float Dt) {
  const FVector Ahead = FRotator(0,V.yaw,0).Vector();
  const FVector Right(-Ahead.Y,Ahead.X,0);
  const double Force = FMath::Clamp((V.groundSpeed()-1.7)/10.,0.,1.);
  Spawning += Dt * 615 * Force;
  while (Spawning >= 1) {
    Spawning -= 1;
    FDrop& Drop = Splash[Cursor];
    Cursor = (Cursor+1)%Count;
    const double Side = Random.FRand() < .5 ? -1 : 1;
    const bool Screw = Random.FRand() < .33;
    const double X = Screw ? -3.9 : (V.speed >= 0 ? 2.48 : -2.99);
    const double Width = Screw ? Random.FRandRange(.11,.92) : Random.FRandRange(1.34,1.84);
    Drop.Location = FVector(V.boat.x,V.boat.y,0)+Ahead*X+Right*(Width*Side);
    Drop.Location.Z = Fshing::swell(Drop.Location.X,Drop.Location.Y,Seconds)+(Screw ? .12 : .32);
    Drop.Velocity = Ahead*(Screw ? (V.throttle < 0 ? 2.5 : -2.5) : .27*V.speed) +
      Right*(Side*Random.FRandRange(.75,3.35)*Force) +
      FVector(0,0,Random.FRandRange(.7,Screw ? 1.75 : 3.2)*Force);
    Drop.Age = 0;
    Drop.Radius = Random.FRandRange(.44,1.66);
  }
  for (int I = 0; I < Count; ++I) {
    FDrop& Drop = Splash[I];
    if (Drop.Radius == 0) continue;
    Drop.Age += Dt;
    Drop.Location += Dt*Drop.Velocity;
    Drop.Velocity.Z -= 9.81*Dt;
    if (Drop.Age > .7f || (Drop.Velocity.Z < 0 &&
        Drop.Location.Z < Fshing::swell(Drop.Location.X,Drop.Location.Y,Seconds))) {
      Drop.Radius = 0;
    }
    Poses[I] = FTransform(FRotationMatrix::MakeFromZ(Drop.Velocity).ToQuat(),
                           100*Drop.Location, FVector(1.,1.,I%5 ? 1. : 2.25)*Drop.Radius);
  }
  Drops->BatchUpdateInstancesTransforms(0,Poses,false,true,true);
}

void FSeaSurface::Update(const Fshing::Voyage& V, float Seconds, float Dt, float Sun, bool Submerged,
                         bool Reduced, UStaticMeshComponent* Boat, UStaticMeshComponent* const* Buoys) {
  using namespace Fshing;
  Drops->SetVisibility(!Reduced && !Submerged && V.mode == Mode::Sail);
  if (Submerged) {
    Uploaded = false;
    return;
  }
  if (!Uploaded) {
    Field = WakeField{};
    for (auto& Drop : Splash) Drop.Radius = 0;
    for (auto& Pose : Poses) Pose.SetScale3D(FVector::ZeroVector);
  }
  const double Chop = FMath::Clamp((swell(V.boat.x,V.boat.y,Seconds+.26)-
    swell(V.boat.x,V.boat.y,Seconds-.26))*5.,-1.,1.);
  Field.advance({V.boat.x,V.boat.y,V.yaw,V.speed,V.throttle,Chop},Dt);
  if (Dt > 0 || !Uploaded) {
    Upload();
    Water->SetWorldLocation(FVector(Field.x()*100,Field.y()*100,0));
    Sea->SetScalarParameterValue(TEXT("Daylight"),Sun);
    Sea->SetVectorParameterValue(TEXT("OceanOrigin"), FLinearColor(Field.x(),Field.y(),Seconds));
    Spray(V,Seconds,Dt);
  }
  // Sample the waterline over the keel and both chines. A broad hull
  // bridges short wavelengths while the tethered floats follow each crest.
  const FVector Axis = FRotator(0,V.yaw,0).Vector();
  const auto Height = [&](double F, double S) {
    return swell(V.boat.x + F*Axis.X-S*Axis.Y,V.boat.y+F*Axis.Y+S*Axis.X,Seconds);
  };
  const double Bow = Height(2.76,0), Stern = Height(-2.76,0);
  const double Left = Height(0,-1.14), Right = Height(0,1.14);
  const double Lift = (Bow+Stern+Left+Right+Height(0,0)*2)/6;
  const double Pitch = FMath::RadiansToDegrees(FMath::Atan((Bow-Stern)/5.52))*.79 + V.speed*.18;
  const double Bank = FMath::RadiansToDegrees(FMath::Atan((Left-Right)/2.28))*.56 -
    FMath::Clamp(V.yawRate*V.speed*.011,-6.,6.);
  const double Dampen = Reduced ? .22 : 1.;
  Boat->SetWorldLocationAndRotation(100*FVector(V.boat.x,V.boat.y,Lift),
    FRotator(Pitch*Dampen,V.yaw,Bank*Dampen));
  for (int I = 0; I < 4; ++I) {
    const Point P = V.buoyPosition(I);
    const double Z = swell(P.x,P.y,Seconds) + Field.displacement(P.x,P.y);
    const double Heel = (swell(P.x,P.y-.39,Seconds)-swell(P.x,P.y+.39,Seconds))*55;
    Buoys[I]->SetWorldLocationAndRotation(100*FVector(P.x,P.y,Z), FRotator(0,I*31,Heel*Dampen));
  }
}
