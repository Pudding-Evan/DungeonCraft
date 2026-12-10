#include "Modules/ModuleManager.h"

#include "Assets/DungeonCraftAsset.h"
#include "FileHelpers.h"
#include "Misc/PackageName.h"
#include "Brushes/SlateImageBrush.h"
#include "ContentBrowserModule.h"
#include "Entity/DungeonEntityActor.h"
#include "PropertyEditorModule.h"
#include "Framework/Commands/InputBindingManager.h"
#include "Framework/Commands/UIAction.h"
#include "Framework/Commands/UICommandList.h"
#include "Framework/Docking/TabManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "Settings/DungeonCraftEditorSettings.h"
#include "Styling/AppStyle.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "Textures/SlateIcon.h"
#include "ToolMenus.h"
#include "UObject/UObjectGlobals.h"
#include "Views/Entities/SDungeonPlacementDetails.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SDungeonCraftEditor.h"

class FDungeonCraftEditorModule final : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
        FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").RegisterCustomClassLayout(ADungeonEntityActor::StaticClass()->GetFName(),
            FOnGetDetailCustomizationInstance::CreateStatic(&SDungeonPlacementDetails::MakeActorDetails));
        FContentBrowserModule& Browser = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
        Browser.GetAllContentBrowserCommandExtenders().Add(FContentBrowserCommandExtender::CreateRaw(
            this, &FDungeonCraftEditorModule::ExtendBrowserCommands));
        FGlobalTabmanager::Get()->RegisterNomadTabSpawner(DungeonCraftTabId,
            FOnSpawnTab::CreateRaw(this, &FDungeonCraftEditorModule::SpawnDungeonManager))
            .SetDisplayName(FText::FromString(TEXT("DungeonCraft")))
            .SetMenuType(ETabSpawnerMenuType::Hidden);

        UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(
            this, &FDungeonCraftEditorModule::RegisterToolbar));
    }

    virtual void ShutdownModule() override
    {
        if (auto* Properties = FModuleManager::GetModulePtr<FPropertyEditorModule>("PropertyEditor"))
        {
            Properties->UnregisterCustomClassLayout(ADungeonEntityActor::StaticClass()->GetFName());
        }
        if (auto* Browser = FModuleManager::GetModulePtr<FContentBrowserModule>("ContentBrowser"))
        {
            Browser->GetAllContentBrowserCommandExtenders().RemoveAll([this](const auto& Extender) { return Extender.IsBoundToObject(this); });
        }
        for (const FBatchRenameBinding& Binding : BatchRenameBindings)
        {
            if (const auto Commands = Binding.Commands.Pin())
            {
                const FUIAction* Action = Commands->GetActionForCommand(Binding.Command);
                if (Action && Action->CanExecuteAction.GetHandle() == Binding.Guard) { Commands->MapAction(Binding.Command, Binding.Original); }
            }
        }
        UToolMenus::UnRegisterStartupCallback(this);
        UToolMenus::UnregisterOwner(this);
        if (ToolbarStyle)
        {
            FSlateStyleRegistry::UnRegisterSlateStyle(*ToolbarStyle);
            ToolbarStyle.Reset();
        }
        FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(DungeonCraftTabId);
    }

private:
    struct FBatchRenameBinding
    {
        TWeakPtr<FUICommandList> Commands;
        TSharedPtr<const FUICommandInfo> Command;
        FUIAction Original;
        FDelegateHandle Guard;
    };
    TArray<FBatchRenameBinding> BatchRenameBindings;
    TUniquePtr<FSlateStyleSet> ToolbarStyle;

    void ExtendBrowserCommands(TSharedRef<FUICommandList> Commands, FOnContentBrowserGetSelection GetSelection)
    {
        // The optional Batch Renamer issues renames directly, bypassing the asset definition's CanRename.
        const auto Command = FInputBindingManager::Get().FindCommandInContext(TEXT("AdvancedRenamer"), TEXT("BatchRenameObject"));
        if (!Command || !Commands->IsActionMapped(Command)) { return; }
        const FUIAction Original = *Commands->GetActionForCommand(Command);
        FUIAction Guarded = Original;
        Guarded.CanExecuteAction = FCanExecuteAction::CreateLambda([GetSelection, CanExecute = Original.CanExecuteAction]
        {
            if (!GetSelection.IsBound() || (CanExecute.IsBound() && !CanExecute.Execute())) { return false; }
            TArray<FAssetData> Assets;
            TArray<FString> Paths;
            GetSelection.Execute(Assets, Paths);
            return !Assets.ContainsByPredicate(&UDungeonCraftAsset::IsManaged);
        });
        BatchRenameBindings.RemoveAll([](const FBatchRenameBinding& Binding) { return !Binding.Commands.IsValid(); });
        BatchRenameBindings.Add({Commands, Command, Original, Guarded.CanExecuteAction.GetHandle()});
        Commands->MapAction(Command, Guarded);
    }

    FSlateIcon RegisterToolbarIcon()
    {
        const FString PluginDirectory = IPluginManager::Get().FindPlugin(TEXT("DungeonCraft"))->GetBaseDir();
        const UDungeonCraftEditorSettings& Settings = *GetDefault<UDungeonCraftEditorSettings>();
        const FString IconPath = FPaths::ConvertRelativePathToFull(PluginDirectory, Settings.ToolbarIcon.FilePath);
        const FString LibraryIconPath = FPaths::ConvertRelativePathToFull(PluginDirectory, Settings.ElementLibraryIcon.FilePath);
        const FString LibraryOpenIconPath = FPaths::ConvertRelativePathToFull(PluginDirectory, Settings.ElementLibraryOpenIcon.FilePath);
        const FName IconName{TEXT("ToolbarIcon")};
        const FName SmallIconName{TEXT("ToolbarIcon.Small")};
        ToolbarStyle = MakeUnique<FSlateStyleSet>(TEXT("DungeonCraft.Toolbar"));
        const bool bHasToolbarIcon = FPaths::FileExists(IconPath);
        if (bHasToolbarIcon)
        {
            ToolbarStyle->Set(IconName, new FSlateImageBrush(IconPath, FVector2D(24.0, 24.0)));
            ToolbarStyle->Set(SmallIconName, new FSlateImageBrush(IconPath, FVector2D(16.0, 16.0)));
        }
        const FVector2D LibraryIconSize(96.0, 87.75);
        if (FPaths::FileExists(LibraryIconPath))
        {
            ToolbarStyle->Set(TEXT("ElementLibraryIcon"), new FSlateImageBrush(LibraryIconPath, LibraryIconSize));
        }
        if (FPaths::FileExists(LibraryOpenIconPath))
        {
            ToolbarStyle->Set(TEXT("ElementLibraryOpenIcon"), new FSlateImageBrush(LibraryOpenIconPath, LibraryIconSize));
        }
        FSlateStyleRegistry::RegisterSlateStyle(*ToolbarStyle);
        if (!bHasToolbarIcon)
        {
            UE_LOG(LogTemp, Warning, TEXT("DungeonCraft ToolbarIcon file not found: %s"), *IconPath);
            return FSlateIcon(FAppStyle::GetAppStyleSetName(), TEXT("LevelEditor.Tabs.PlacementBrowser"));
        }
        return FSlateIcon(ToolbarStyle->GetStyleSetName(), IconName, SmallIconName);
    }

    void RegisterToolbar()
    {
        FToolMenuOwnerScoped Owner(this);

        UToolMenu* Toolbar = UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.LevelEditorToolBar.PlayToolBar"));

        FToolMenuSection& Section = Toolbar->AddSection(TEXT("DungeonCraft"), FText::GetEmpty(),
            FToolMenuInsert(TEXT("Play"), EToolMenuInsertType::After));

        FUIAction Action;
        Action.ExecuteAction = FExecuteAction::CreateRaw(this, &FDungeonCraftEditorModule::OpenDungeonManager);

        const FSlateIcon Icon = RegisterToolbarIcon();
        FToolMenuEntry Button = FToolMenuEntry::InitToolBarButton(TEXT("OpenDungeonManager"), Action,
            FText::FromString(TEXT("DungeonCraft")),
            FText::FromString(TEXT("Open DungeonCraft Manager")), Icon);

        // The slim toolbar applies its own size to standard button icons.
        Button.MakeCustomWidget.BindLambda([Icon](const FToolMenuContext&, const FToolMenuCustomWidgetContext&)
        {
            return SNew(SBox)
                .HAlign(HAlign_Center)
                .VAlign(VAlign_Center)
                [
                    SNew(SImage)
                    .Image(Icon.GetIcon())
                    .ColorAndOpacity(FSlateColor::UseForeground())
                    .DesiredSizeOverride(FVector2D(26.0, 26.0))
                    .Visibility(EVisibility::HitTestInvisible)
                ];
        });

        Section.AddEntry(Button);

        auto* Tools = UToolMenus::Get()->ExtendMenu(TEXT("LevelEditor.MainMenu.Tools"));
        auto& Samples = Tools->FindOrAddSection(TEXT("DungeonCraftSamples"), FText::FromString(TEXT("DungeonCraft")));
        for (const auto& Map : GetDefault<UDungeonCraftEditorSettings>()->ExampleMaps)
        {
            const FSoftObjectPath Path = Map.ToSoftObjectPath();
            if (Path.IsNull()) { continue; }
            const FText Label = FText::Format(FText::FromString(TEXT("Open {0} Example")),
                FText::FromString(FName::NameToDisplayString(Path.GetAssetName(), false)));
            Samples.AddMenuEntry(FName(*Path.GetAssetName()), Label, FText::GetEmpty(), FSlateIcon(),
                FUIAction(FExecuteAction::CreateLambda([Path]
                {
                    FString Filename;
                    if (FPackageName::DoesPackageExist(Path.GetLongPackageName(), &Filename)
                        && FEditorFileUtils::SaveDirtyPackages(true, true, true))
                    {
                        FEditorFileUtils::LoadMap(Filename);
                    }
                })));
        }
    }

    void OpenDungeonManager()
    {
        FGlobalTabmanager::Get()->TryInvokeTab(DungeonCraftTabId);
    }

    TSharedRef<SDockTab> SpawnDungeonManager(const FSpawnTabArgs& SpawnTabArgs)
    {
        TSharedRef<SDockTab> Tab = SNew(SDockTab)
            .TabRole(ETabRole::NomadTab);

        Tab->SetContent(SNew(SDungeonCraftEditor)
            .OwnerTab(Tab));

        return Tab;
    }

    const FName DungeonCraftTabId = TEXT("DungeonCraft");
};

IMPLEMENT_MODULE(FDungeonCraftEditorModule, DungeonCraftEditor)
