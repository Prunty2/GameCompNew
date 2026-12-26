#include "BakeFleetCommandlet.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Serialization/MemoryReader.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "UObject/SavePackage.h"

namespace {
bool Bake(const FString& File) {
  TArray<uint8> Bytes;
  if (!FFileHelper::LoadFileToArray(Bytes, *File)) return false;
  FMemoryReader Reader(Bytes);
  uint32 Magic = 0, Count = 0, Faces = 0;
  Reader << Magic << Count << Faces;
  if (Magic != 0x31485346 || !Faces || !Count ||
      12LL + Count * 12LL + Faces * 120LL != Bytes.Num()) return false;
  const FString Name = FPaths::GetBaseFilename(File);
  const FString Path = TEXT("/Game/Sound/") + Name;
  UPackage* Package = CreatePackage(*Path);
  Package->FullyLoad();
  UStaticMesh* Asset = NewObject<UStaticMesh>(Package, *Name, RF_Public | RF_Standalone);
  Asset->InitResources();
  Asset->SetLightingGuid();
  const FName Slot = TEXT("Surface");
  Asset->GetStaticMaterials().Add(FStaticMaterial(UMaterial::GetDefaultMaterial(MD_Surface), Slot, Slot));
  FStaticMeshSourceModel& Source = Asset->AddSourceModel();
  Source.BuildSettings.bRecomputeNormals = false;
  Source.BuildSettings.bRecomputeTangents = false;
  Source.BuildSettings.bGenerateLightmapUVs = false;
  Source.BuildSettings.bUseFullPrecisionUVs = true;
  if (Name == TEXT("Water") || Name == TEXT("Wake") || Name == TEXT("Coast")) {
    Source.BuildSettings.DistanceFieldResolutionScale = 0;
  }
  FMeshDescription* Mesh = Asset->CreateMeshDescription(0);
  FStaticMeshAttributes Attrib(*Mesh);
  Attrib.Register();
  const FPolygonGroupID Group = Mesh->CreatePolygonGroup();
  Attrib.GetPolygonGroupMaterialSlotNames()[Group] = Slot;
  auto Positions = Attrib.GetVertexPositions();
  auto Normals = Attrib.GetVertexInstanceNormals();
  auto Tangents = Attrib.GetVertexInstanceTangents();
  auto Signs = Attrib.GetVertexInstanceBinormalSigns();
  auto Colors = Attrib.GetVertexInstanceColors();
  auto UV = Attrib.GetVertexInstanceUVs();
  UV.SetNumChannels(3);
  Mesh->ReserveNewVertices(Count);
  Mesh->ReserveNewVertexInstances(3 * Faces);
  Mesh->ReserveNewTriangles(Faces);
  for (uint32 I = 0; I < Count; ++I) {
    FVector3f P;
    Reader << P;
    Positions[Mesh->CreateVertex()] = P;
  }
  for (uint32 I = 0; I < Faces; ++I) {
    FVertexInstanceID Corners[3];
    for (FVertexInstanceID& Corner : Corners) {
      uint32 Index;
      FVector3f N, C;
      float Rough, Metal, Emission;
      Reader << Index << N << C << Rough << Metal << Emission;
      if (Index >= Count || Reader.IsError()) return false;
      const FVertexID ID(Index);
      Corner = Mesh->CreateVertexInstance(ID);
      const FVector3f P = Positions[ID];
      FVector3f T, B;
      N.FindBestAxisVectors(T, B);
      Normals[Corner] = N;
      Tangents[Corner] = T;
      Signs[Corner] = 1;
      Colors[Corner] = FVector4f(C, 1);
      UV.Set(Corner, 0, FVector2f(Rough, Metal));
      UV.Set(Corner, 1, FVector2f(Emission, P.Z * 0.01f));
      UV.Set(Corner, 2, FVector2f(P.X, P.Y) * 0.01f);
    }
    Mesh->CreateTriangle(Group, MakeArrayView(Corners));
  }
  Asset->CommitMeshDescription(0);
  Asset->Build(false);
  FStaticMeshCompilingManager::Get().FinishCompilation({Asset});
  FAssetRegistryModule::AssetCreated(Asset);
  const FString Output = FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension());
  FSavePackageArgs Args;
  Args.TopLevelFlags = RF_Public | RF_Standalone;
  UE_LOG(LogTemp, Display, TEXT("FSHING bake %s %u triangles"), *Name, Faces);
  return UPackage::SavePackage(Package, Asset, *Output, Args);
}
}

int32 UBakeFleetCommandlet::Main(const FString& Params) {
  const FString Root = FPaths::ProjectDir() / TEXT("Art/Build");
  FString Filter;
  FParse::Value(*Params, TEXT("Only="), Filter);
  TArray<FString> Requested;
  Filter.ParseIntoArray(Requested, TEXT("+"), true);
  TArray<FString> Files;
  IFileManager::Get().FindFiles(Files, *(Root / TEXT("*.mesh")), true, false);
  int32 Done = 0;
  for (const FString& File : Files) {
    if (!Requested.IsEmpty() && !Requested.Contains(FPaths::GetBaseFilename(File))) continue;
    if (!Bake(Root / File)) {
      UE_LOG(LogTemp, Error, TEXT("Failed importing %s"), *File);
      return 1;
    }
    ++Done;
    CollectGarbage(RF_NoFlags);
  }
  if (!Requested.IsEmpty() && Done != Requested.Num()) {
    UE_LOG(LogTemp, Error, TEXT("Expected %d meshes but baked %d in %s"), Requested.Num(), Done, *Filter);
    return 1;
  }
  return Done > 0 ? 0 : 1;
}
