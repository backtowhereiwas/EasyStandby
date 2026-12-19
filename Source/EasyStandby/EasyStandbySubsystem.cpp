#include "EasyStandbySubsystem.h"
#include "FGCharacterPlayer.h"
#include "Buildables/FGBuildableFactory.h"
#include "FGHUD.h"
#include "FGInputLibrary.h"
#include "Input/FGChildInputMappingContext.h"
#include "Modules/ModuleManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Engine/Font.h"
#include "Widgets/SBoxPanel.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "UnrealClient.h"

// Claim only an accepted press and its corresponding release.
class FStandbyMouse final : public IInputProcessor
{
 TWeakObjectPtr<UEasyStandbySubsystem> Owner;
 bool Claimed = false;
public:
 explicit FStandbyMouse(UEasyStandbySubsystem* In) : Owner(In) {}
 virtual void Tick(const float, FSlateApplication& App, TSharedRef<ICursor>) override
 {
  if (Claimed && !App.GetPressedMouseButtons().Contains(EKeys::RightMouseButton)) Claimed = false;
 }
 virtual bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent& E) override
 {
  if (E.GetEffectingButton()!=EKeys::RightMouseButton) return false;
  Claimed = Owner.IsValid() && Owner->TryMouse(E.GetEffectingButton());
  return Claimed;
 }
 virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& App,const FPointerEvent& E) override
 { return HandleMouseButtonDownEvent(App,E); }
 virtual bool HandleMouseButtonUpEvent(FSlateApplication&,const FPointerEvent& E) override
 {
  if (!Claimed || E.GetEffectingButton()!=EKeys::RightMouseButton) return false;
  Claimed = false;
  return true;
 }
};

bool UEasyStandbySubsystem::TryMouse(FKey Key)
{
 auto* VP = Viewport.Get();
 if (!VP || !VP->Viewport || !VP->Viewport->HasFocus() || !Panel ||
     !Panel->GetVisibility().IsVisible() || DisplayedKey != Key) return false;
 auto* M = Target();
 if (!M || M!=Displayed.Get()) return false;
 auto* PC = GetWorld()->GetFirstPlayerController();
 auto* EI = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
 if (!EI || ResolveKey(PC, EI, Bound.IsValid()) != Key) return false;
 M->SetIsProductionPaused(!M->IsProductionPaused());
 UE_LOG(LogTemp, Display, TEXT("EasyStandby: RMB toggled %s, paused=%d"), *M->GetClass()->GetName(), M->IsProductionPaused());
 return true;
}

class FEasyStandbyModule final : public IModuleInterface
{
public:
 virtual void StartupModule() override
 {
  UE_LOG(LogTemp, Display, TEXT("EasyStandby: runtime module started (1.0.0-beta.1)."));
 }
};
IMPLEMENT_MODULE(FEasyStandbyModule, EasyStandby)

void UEasyStandbySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
 Super::Initialize(Collection);
 UE_LOG(LogTemp, Display, TEXT("EasyStandby: world subsystem initialized (%s)."), *GetNameSafe(GetWorld()));
}

void UEasyStandbySubsystem::ReportState(const FString& State)
{
 if (DiagnosticElapsed < 0.5f) return;
 DiagnosticElapsed = 0.0f;
 if (State != PreviousDiagnostic)
 {
  PreviousDiagnostic = State;
  UE_LOG(LogTemp, Display, TEXT("EasyStandby: %s"), *State);
 }
}

AFGBuildableFactory* UEasyStandbySubsystem::Target(FString* Reason) const
{
 auto Fail = [Reason](const TCHAR* Text) -> AFGBuildableFactory*
 {
  if (Reason) *Reason = Text;
  return nullptr;
 };
 auto* PC = GetWorld()->GetFirstPlayerController();
 if (!PC || !PC->IsLocalController()) return Fail(TEXT("no local controller"));
 if (PC->bShowMouseCursor || GetWorld()->IsPaused()) return Fail(TEXT("menu or paused"));
 auto* HUD = Cast<AFGHUD>(PC->GetHUD());
 auto* Player = Cast<AFGCharacterPlayer>(PC->GetPawn());
 if (!HUD || !Player) return Fail(TEXT("no player HUD or character"));
 // Generic AHUD::bShowHUD is not the Satisfactory interaction HUD flag.
 // HiddenHUDMode explicitly allows interaction widgets, so it must not block this prompt.
 if (HUD->GetPumpiMode() || HUD->GetPartialPumpiMode()) return Fail(TEXT("HUD forced hidden"));
 if (Player->IsBuildGunEquipped()) return Fail(TEXT("build gun equipped"));
 if (!Player->IsUseAllowed()) return Fail(TEXT("use not allowed"));
 auto* Usable = Player->GetBestUsableActor();
 auto* Machine = Cast<AFGBuildableFactory>(Usable);
 if (!IsValid(Machine))
 {
  if (Reason) *Reason = FString::Printf(TEXT("no factory target (%s)"), Usable ? *Usable->GetClass()->GetName() : TEXT("none"));
  return nullptr;
 }
 if (!Machine->HasAuthority()) return Fail(TEXT("factory not authoritative"));
 // Some logistics actors inherit Factory but have no manual standby control.
 for (auto* C = Machine->GetClass(); C; C = C->GetSuperClass())
 {
  const FString N = C->GetName();
  if (N.StartsWith(TEXT("FGBuildableGenerator")) || N.StartsWith(TEXT("FGBuildableManufacturer")) ||
      N.StartsWith(TEXT("FGBuildableResourceExtractor")) || N == TEXT("FGBuildablePipelinePump") ||
      N == TEXT("FGBuildableWaterPump") || N == TEXT("FGBuildableFrackingActivator"))
  {
   if (Reason) *Reason = FString::Printf(TEXT("eligible %s (nativeHUD=%d, hiddenHUD=%d)"),
      *Machine->GetClass()->GetName(), HUD->bShowHUD, HUD->GetHiddenHUDMode());
   return Machine;
  }
 }
 if (Reason) *Reason = FString::Printf(TEXT("unsupported factory %s"), *Machine->GetClass()->GetName());
 return nullptr;
}

FKey UEasyStandbySubsystem::ResolveKey(APlayerController* PC, UEnhancedInputLocalPlayerSubsystem* EI, bool bHasInput) const
{
 if (!PC || !EI || !ToggleAction) return FKey();
 const auto ActiveKeys = EI->QueryKeysMappedToAction(ToggleAction.Get());
 for (const FKey& Key : ActiveKeys)
 {
  if (Key.IsValid() && (Key == EKeys::RightMouseButton || bHasInput)) return Key;
 }
 // RMB may be consumed by a higher-priority equipment context. Respect the
 // game's registered key (including an explicit unbind), and only intercept
 // the mouse while the normal player-action parent context is active.
 if (StandbyContext && StandbyContext->mParentContext.IsValid() &&
     EI->HasMappingContext(StandbyContext->mParentContext.Get()))
 {
  FKey Key;
  TArray<FKey> Modifiers;
  if (UFGInputLibrary::GetCurrentMappingForAction(PC, FName(TEXT("EasyStandby_Toggle")), Key, Modifiers)
      && Key == EKeys::RightMouseButton && Modifiers.IsEmpty())
   return Key;
 }
 return FKey();
}
void UEasyStandbySubsystem::Toggle()
{
 auto* M = Target();
 // RMB is exclusively handled before gameplay dispatch. Never toggle on a passed-through press.
 auto* PC = GetWorld()->GetFirstPlayerController();
 if (!PC || DisplayedKey == EKeys::RightMouseButton || PC->IsInputKeyDown(EKeys::RightMouseButton) || PC->WasInputKeyJustPressed(EKeys::RightMouseButton)) return;
 if (M && Displayed.Get() == M) M->SetIsProductionPaused(!M->IsProductionPaused());
}

void UEasyStandbySubsystem::Tick(float DeltaTime)
{
 DiagnosticElapsed += DeltaTime;
 auto* W = GetWorld();
 if (!W || W->GetNetMode() == NM_Client || W->GetNetMode() == NM_DedicatedServer) { ReportState(TEXT("client/dedicated or no world")); return; }
 auto* PC = W->GetFirstPlayerController();
 auto* VP = W->GetGameViewport();
 if (!PC || !VP || !PC->GetLocalPlayer()) { ReportState(TEXT("waiting for local player/viewport")); return; }
 if (!TriedLoad)
 {
  TriedLoad = true;
  ToggleAction = LoadObject<UInputAction>(nullptr,TEXT("/EasyStandby/IA_Standby.IA_Standby"));
  StandbyContext = LoadObject<UFGChildInputMappingContext>(nullptr,TEXT("/EasyStandby/MC_Standby.MC_Standby"));
  UE_LOG(LogTemp, Display, TEXT("EasyStandby: action=%s context=%s parent=%s"),
    *GetNameSafe(ToggleAction.Get()), *GetNameSafe(StandbyContext.Get()),
    StandbyContext ? *StandbyContext->mParentContext.ToSoftObjectPath().ToString() : TEXT("none"));
  if (!ToggleAction) UE_LOG(LogTemp,Error,TEXT("Easy Standby missing IA_Standby. Generate input assets before cooking."));
 }
 if (!ToggleAction) return;
 if (!Mouse && FSlateApplication::IsInitialized())
 {
  Mouse = MakeShared<FStandbyMouse>(this);
  FSlateApplication::Get().RegisterInputPreProcessor(Mouse,0);
 }
 APawn* Pawn = PC->GetPawn();
 auto* Input = Pawn ? Cast<UEnhancedInputComponent>(Pawn->InputComponent) : nullptr;
 if (!Input) Input = Cast<UEnhancedInputComponent>(PC->InputComponent);
 if (Bound.Get() != Input)
 {
  if (Bound.IsValid()) Bound->RemoveBindingByHandle(Handle);
  Bound = Input;
  if (Input) Handle = Input->BindAction(ToggleAction.Get(), ETriggerEvent::Started, this, &UEasyStandbySubsystem::Toggle).GetHandle();
 }
 auto* EI = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
 FString Reason;
 auto* M = Target(&Reason);
 const FKey Key = ResolveKey(PC, EI, Input != nullptr);
 const bool ContextActive = EI && StandbyContext && EI->HasMappingContext(StandbyContext.Get());
 const bool ParentActive = EI && StandbyContext && StandbyContext->mParentContext.IsValid() &&
  EI->HasMappingContext(StandbyContext->mParentContext.Get());
 ReportState(FString::Printf(TEXT("%s; input=%s; context=%d parent=%d key=%s"),
    *Reason, *GetNameSafe(Input), ContextActive, ParentActive, Key.IsValid() ? *Key.GetFName().ToString() : TEXT("none")));
 Displayed.Reset();
 DisplayedKey = FKey();
 if (Panel) Panel->SetVisibility(EVisibility::Collapsed);
 if (!M || !Key.IsValid()) return;
 if (!Panel)
 {
  Viewport = VP;
  // Reuse the installed game's composite font; no font data is shipped with the mod.
  PromptFont = LoadObject<UFont>(nullptr,TEXT("/Game/FactoryGame/Interface/Font/DescriptionText.DescriptionText"));
  const FSlateFontInfo TextFont = PromptFont ? FSlateFontInfo(PromptFont.Get(),13.f,FName(TEXT("Regular")))
   : FCoreStyle::GetDefaultFontStyle("Regular",13);
  const FSlateFontInfo KeyFont = PromptFont ? FSlateFontInfo(PromptFont.Get(),12.f,FName(TEXT("SemiBold")))
   : FCoreStyle::GetDefaultFontStyle("Bold",12);
  const FLinearColor KeyColor = FLinearColor::FromSRGBColor(FColor(226,157,89));
  const FLinearColor TextColor = FLinearColor::FromSRGBColor(FColor(246,246,246));
  Panel = SNew(SConstraintCanvas)
   + SConstraintCanvas::Slot().Anchors(FAnchors(.5f,.575f))
    .Alignment(FVector2D(.5f,0)).Offset(FMargin(0)).AutoSize(true)
   [
    SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
     .BorderBackgroundColor(FLinearColor(0,0,0,0.55f)).Padding(FMargin(8,4))
    [
     SNew(SHorizontalBox)
      + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,7,0)
      [
       SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(KeyColor).Padding(FMargin(5,1))
       [
        SAssignNew(KeyLabel,STextBlock).Font(KeyFont)
         .ColorAndOpacity(FLinearColor::FromSRGBColor(FColor(34,26,21)))
       ]
      ]
      + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
      [
       SAssignNew(Label,STextBlock).Font(TextFont).ColorAndOpacity(TextColor)
      ]
    ]
   ];
  VP->AddViewportWidgetContent(Panel.ToSharedRef(), 5);
 }
 const FText KeyText = Key == EKeys::RightMouseButton ? FText::FromString(TEXT("RMB"))
  : UFGInputLibrary::GetAbbreviatedKeyName(Key);
 KeyLabel->SetText(KeyText.IsEmpty() ? Key.GetDisplayName() : KeyText);
 Label->SetText(FText::FromString(M->IsProductionPaused()
  ? TEXT("Resume from standby") : TEXT("Enter standby")));
 Panel->SetVisibility(EVisibility::HitTestInvisible);
 Displayed = M;
 DisplayedKey = Key;
}

void UEasyStandbySubsystem::Deinitialize()
{
 if (Bound.IsValid()) Bound->RemoveBindingByHandle(Handle);
 if (Mouse && FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(Mouse);
 Mouse.Reset();
 if (Viewport.IsValid() && Panel) Viewport->RemoveViewportWidgetContent(Panel.ToSharedRef());
 Panel.Reset();
 Label.Reset();
 KeyLabel.Reset();
 Super::Deinitialize();
}




