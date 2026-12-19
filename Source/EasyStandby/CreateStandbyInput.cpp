#include "CoreMinimal.h"
#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Input/FGChildInputMappingContext.h"
#include "InputAction.h"
#include "UObject/UnrealType.h"
#include "PlayerMappableKeySettings.h"
#include "UObject/SavePackage.h"
#include "HAL/IConsoleManager.h"

static bool StoreInput(UObject* Asset)
{
 UPackage* P = Asset->GetOutermost();
 FAssetRegistryModule::AssetCreated(Asset);
 Asset->MarkPackageDirty();
 FSavePackageArgs Args;
 Args.TopLevelFlags = RF_Public | RF_Standalone;
 return UPackage::SavePackage(P, Asset, *FPackageName::LongPackageNameToFilename(
  P->GetName(), FPackageName::GetAssetPackageExtension()), Args);
}

static void CreateStandbyInput()
{
 auto& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
 TArray<FAssetData> Assets;
 Registry.GetAssetsByPath(FName(TEXT("/Game")), Assets, true);
 UFGInputMappingContext* Parent = nullptr;
 for (const auto& A : Assets)
  if (A.AssetName == FName(TEXT("MC_PlayerActions")))
   { Parent = Cast<UFGInputMappingContext>(A.GetAsset()); if (Parent) break; }
 if (!Parent) { UE_LOG(LogTemp,Error,TEXT("MC_PlayerActions missing. Load game stubs first.")); return; }
 const TCHAR* IA = TEXT("/EasyStandby/IA_Standby");
 const TCHAR* MC = TEXT("/EasyStandby/MC_Standby");
 if (FPackageName::DoesPackageExist(IA) || FPackageName::DoesPackageExist(MC))
 { UE_LOG(LogTemp,Warning,TEXT("Existing standby assets detected. No changes.")); return; }
 auto* Action = NewObject<UInputAction>(CreatePackage(IA),TEXT("IA_Standby"),RF_Public | RF_Standalone);
 Action->ValueType = EInputActionValueType::Boolean;
 Action->bConsumeInput = false;
 auto* Settings = NewObject<UPlayerMappableKeySettings>(Action);
 Settings->Name = FName(TEXT("EasyStandby_Toggle"));
 Settings->DisplayName = FText::FromString(TEXT("Toggle Standby"));
 auto* Field = FindFProperty<FObjectProperty>(UInputAction::StaticClass(), TEXT("PlayerMappableKeySettings"));
 if (!Field) { UE_LOG(LogTemp, Error, TEXT("Missing input settings property")); return; }
 Field->SetObjectPropertyValue_InContainer(Action, Settings);
 auto* Context = NewObject<UFGChildInputMappingContext>(CreatePackage(MC),TEXT("MC_Standby"),RF_Public | RF_Standalone);
 Context->mParentContext = Parent;
 Context->mDisplayName = FText::FromString(TEXT("Easy Standby"));
 Context->mMenuPriority = 210;
 Context->MapKey(Action,EKeys::RightMouseButton);
 if (StoreInput(Action) && StoreInput(Context)) { UE_LOG(LogTemp,Display,TEXT("Easy Standby input assets saved.")); }
 else { UE_LOG(LogTemp,Error,TEXT("Save failed. Check the Content directory and save both assets manually.")); }
}
static FAutoConsoleCommand GenerateStandby(TEXT("EasyStandby.CreateInput"),TEXT("Generate Easy Standby assets once in editor"),FConsoleCommandDelegate::CreateStatic(&CreateStandbyInput));
#endif



