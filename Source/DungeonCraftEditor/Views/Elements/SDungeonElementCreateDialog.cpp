#include "Views/Elements/SDungeonElementCreateDialog.h"

#include "Presenters/Elements/ElementCreatePresenter.h"
#include "IDetailsView.h"
#include "PropertyEditorDelegates.h"
#include "PropertyEditorModule.h"
#include "UObject/UnrealType.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

void SDungeonElementCreateDialog::Construct(const FArguments& InArgs)
{
    OwnerWindow = InArgs._OwnerWindow;
    Presenter = InArgs._Presenter.ToSharedRef();
    const auto AddType = [this](UClass* Class, const TCHAR* Label)
    {
        const auto Option = MakeShared<FElementTypeOption>(FElementTypeOption{Class, FText::FromString(Label)});
        TypeOptions.Add(Option);
        if (Presenter->GetDraft()->GetClass() == Class) { SelectedType = Option; }
    };
    AddType(UDungeonStaticMeshElement::StaticClass(), TEXT("Static Mesh"));
    AddType(UDungeonSkeletalMeshElement::StaticClass(), TEXT("Skeletal Mesh"));
    AddType(UDungeonActorElement::StaticClass(), TEXT("Actor"));
    FDetailsViewArgs DetailsArgs;
    DetailsArgs.bHideSelectionTip = true;
    DetailsArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;
    DetailsView = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(DetailsArgs);
    DetailsView->SetIsPropertyVisibleDelegate(FIsPropertyVisible::CreateLambda([](const FPropertyAndParent& PropertyAndParent)
    {
        const FName Name = PropertyAndParent.Property.GetFName();
        return Name != GET_MEMBER_NAME_CHECKED(UDungeonElement, DisplayName)
            && Name != GET_MEMBER_NAME_CHECKED(UDungeonElement, LocalBounds);
    }));
    DetailsView->SetObject(Presenter->GetDraft());

    ChildSlot
    [
        SNew(SBorder)
        .Padding(16.0f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
            [
                SNew(STextBlock).Text(FText::FromString(TEXT("Element Type")))
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
            [
                SNew(SComboBox<TSharedPtr<FElementTypeOption>>)
                .OptionsSource(&TypeOptions)
                .InitiallySelectedItem(SelectedType)
                .OnGenerateWidget(this, &SDungeonElementCreateDialog::MakeTypeWidget)
                .OnSelectionChanged(this, &SDungeonElementCreateDialog::OnTypeChanged)
                [
                    SNew(STextBlock).Text_Lambda([this] { return SelectedType->Label; })
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
            [
                SNew(STextBlock).Text(FText::FromString(TEXT("Element Name")))
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
            [
                SNew(SEditableTextBox)
                .Text_Lambda([this] { return Presenter->GetDraft()->DisplayName; })
                .OnTextChanged(this, &SDungeonElementCreateDialog::OnNameChanged)
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
            [
                SNew(STextBlock)
                .Text_Lambda([this] { return FText::FromString(TEXT("Save to: ")
                    + Presenter->GetAssetPath()); })
                .AutoWrapText(true)
            ]
            + SVerticalBox::Slot().FillHeight(1.0f)
            [
                DetailsView.ToSharedRef()
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(0, 8)
            [
                SNew(STextBlock)
                .Text_Lambda([this] { return Presenter->GetError(); })
                .Visibility_Lambda([this] { return Presenter->GetError().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
                .ColorAndOpacity(FLinearColor(1.0f, 0.35f, 0.25f))
                .AutoWrapText(true)
            ]
            + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
                [
                    SNew(SButton)
                    .Text(FText::FromString(TEXT("Cancel")))
                    .OnClicked(this, &SDungeonElementCreateDialog::CloseDialog)
                ]
                + SHorizontalBox::Slot().AutoWidth()
                [
                    SNew(SButton)
                    .Text(FText::FromString(TEXT("Create and Save")))
                    .IsEnabled_Lambda([this] { return Presenter->CanSubmit(); })
                    .OnClicked(this, &SDungeonElementCreateDialog::OnCreateClicked)
                ]
            ]
        ]
    ];
}

TSharedRef<SWidget> SDungeonElementCreateDialog::MakeTypeWidget(TSharedPtr<FElementTypeOption> Type) const
{
    return SNew(STextBlock).Text(Type->Label);
}

FReply SDungeonElementCreateDialog::OnCreateClicked()
{
    return Presenter->Submit() ? CloseDialog() : FReply::Handled();
}

FReply SDungeonElementCreateDialog::CloseDialog()
{
    if (const TSharedPtr<SWindow> Window = OwnerWindow.Pin())
    {
        Window->RequestDestroyWindow();
    }
    return FReply::Handled();
}

void SDungeonElementCreateDialog::OnNameChanged(const FText& Name)
{
    Presenter->SetName(Name);
}

void SDungeonElementCreateDialog::OnTypeChanged(TSharedPtr<FElementTypeOption> Type, ESelectInfo::Type SelectInfo)
{
    if (!Type.IsValid() || Type == SelectedType)
    {
        return;
    }

    SelectedType = Type;
    Presenter->SetType(Type->Class);
    DetailsView->SetObject(Presenter->GetDraft());
}
