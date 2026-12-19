#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "EasyStandbySubsystem.generated.h"

UCLASS()
class UEasyStandbySubsystem final : public UTickableWorldSubsystem
{
 GENERATED_BODY()
public:
 virtual void Initialize(FSubsystemCollectionBase& Collection) override;
 virtual void Tick(float DeltaTime) override;
 virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UEasyStandbySubsystem, STATGROUP_Tickables); }
 virtual void Deinitialize() override;
private:
 UPROPERTY() TObjectPtr<class UInputAction> ToggleAction;
 UPROPERTY() TObjectPtr<class UFGChildInputMappingContext> StandbyContext;
 UPROPERTY() TObjectPtr<class UFont> PromptFont;
 TWeakObjectPtr<class UEnhancedInputComponent> Bound;
 TWeakObjectPtr<class UGameViewportClient> Viewport;
 TWeakObjectPtr<class AFGBuildableFactory> Displayed;
 TSharedPtr<class SWidget> Panel;
 TSharedPtr<class STextBlock> Label;
 TSharedPtr<class STextBlock> KeyLabel;
 uint32 Handle = 0;
 bool TriedLoad = false;
 FKey DisplayedKey;
 FString PreviousDiagnostic;
 float DiagnosticElapsed = 1.0f;
 AFGBuildableFactory* Target(FString* Reason = nullptr) const;
 FKey ResolveKey(class APlayerController* PC, class UEnhancedInputLocalPlayerSubsystem* EI, bool bHasInput) const;
 void ReportState(const FString& State);
 friend class FStandbyMouse;
 TSharedPtr<class FStandbyMouse> Mouse;
 bool TryMouse(FKey Key);
 void Toggle();
};



