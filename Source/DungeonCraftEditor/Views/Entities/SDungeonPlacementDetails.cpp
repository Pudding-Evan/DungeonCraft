#include "Views/Entities/SDungeonPlacementDetails.h"

#include "Presenters/Entities/EntityPresenter.h"
#include "DetailCategoryBuilder.h"
#include "DetailWidgetRow.h"
#include "IDetailChildrenBuilder.h"
#include "IPropertyTypeCustomization.h"
#include "Services/DungeonAssetMetadata.h"
#include "Shared/Widgets/DungeonAssetView.h"
#include "Models/Elements/ElementListItem.h"
#include "Widgets/Text/STextBlock.h"
#include "DetailLayoutBuilder.h"
#include "Entity/DungeonEntity.h"
#include "IDetailCustomization.h"
#include "IDetailPropertyRow.h"
#include "IDetailsView.h"
#include "IStructureDataProvider.h"
#include "IStructureDetailsView.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

// Generated instance arrays are read-only. Display the element itself in the header of each placement.
class FDungeonGeneratedPlacementDetails final : public IPropertyTypeCustomization
{
public:
    virtual void CustomizeHeader(TSharedRef<IPropertyHandle> Placement, FDetailWidgetRow& Header, IPropertyTypeCustomizationUtils& Utils) override
    {
        const auto Element = Placement->GetChildHandle(GET_MEMBER_NAME_CHECKED(FDungeonElementPlacement, Element));
        UObject* Value = nullptr;
        const auto Result = Element->GetValue(Value);
        if (Result == FPropertyAccess::Success && IsValid(Value))
        {
            FDungeonElementListItem Item;
            Item.Asset = FAssetData(Value);
            Item.Name = FElementAssetMetadata::GetName(Item.Asset);
            Header.ValueContent()[ FDungeonAssetView::Element(Item, Utils.GetThumbnailPool(), true, 48) ];
        }
        else
        {
            Header.ValueContent()[ SNew(STextBlock).Text(FText::FromString(Result == FPropertyAccess::MultipleValues ? TEXT("Multiple elements") : TEXT("Missing element"))) ];
        }
        Header.NameContent()[ Placement->CreatePropertyNameWidget() ];
    }

    virtual void CustomizeChildren(TSharedRef<IPropertyHandle> Placement, IDetailChildrenBuilder& Children, IPropertyTypeCustomizationUtils&) override
    {
        uint32 Count = 0;
        Placement->GetNumChildren(Count);
        for (uint32 Index = 0; Index < Count; ++Index)
        {
            const auto Child = Placement->GetChildHandle(Index);
            const FProperty* Property = Child ? Child->GetProperty() : nullptr;
            if (Property && Property->HasAnyPropertyFlags(CPF_Edit) && Property->GetFName() != GET_MEMBER_NAME_CHECKED(FDungeonElementPlacement, Element))
            {
                Children.AddProperty(Child.ToSharedRef());
            }
        }
    }
};

class FDungeonInstanceDetails final : public IDetailCustomization
{
public:
    virtual void CustomizeDetails(IDetailLayoutBuilder& Builder) override
    {
        Builder.RegisterInstancedCustomPropertyTypeLayout(FDungeonElementPlacement::StaticStruct()->GetFName(),
            FOnGetPropertyTypeCustomizationInstance::CreateLambda([] { return MakeShared<FDungeonGeneratedPlacementDetails>(); }));
    }
};

TSharedRef<IDetailCustomization> SDungeonPlacementDetails::MakeActorDetails()
{
    return MakeShared<FDungeonInstanceDetails>();
}

class FDungeonPlacementDetailsLayout : public IDetailCustomization
{
public:
    static TSharedRef<IDetailCustomization> MakeInstance() { return MakeShared<FDungeonPlacementDetailsLayout>(); }

    virtual void CustomizeDetails(IDetailLayoutBuilder& Builder) override
    {
        const TSharedRef<IPropertyHandle> TransformProperty = Builder.GetProperty(
            GET_MEMBER_NAME_CHECKED(FDungeonElementPlacement, LocalTransform));
        if (!TransformProperty->IsValidHandle())
        {
            return;
        }
        Builder.HideProperty(GET_MEMBER_NAME_CHECKED(FDungeonElementPlacement, Element));
        Builder.HideProperty(GET_MEMBER_NAME_CHECKED(FDungeonElementPlacement, GroupName));
        IDetailCategoryBuilder& Category = Builder.EditCategory("Transform", FText::FromString(TEXT("Selected Elements")), ECategoryPriority::Transform);
        Category.AddProperty(TransformProperty)
            .DisplayName(FText::FromString(TEXT("Transform (Relative to Entity Origin)")))
            .ShouldAutoExpand(true);
        Category.AddProperty(Builder.GetProperty(
            GET_MEMBER_NAME_CHECKED(FDungeonElementPlacement, TypeTagOverride)));
    }
};

void SDungeonPlacementDetails::Construct(const FArguments& InArgs, const TSharedRef<FEntityPresenter>& InPresenter)
{
    Presenter = InPresenter;
    OnBeforeChange = InArgs._OnBeforeChange;

    FDetailsViewArgs Args;
    Args.bAllowSearch = false;
    Args.bHideSelectionTip = true;
    Args.bShowOptions = false;
    Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
    Args.ColumnWidth = 0.3f;
    Args.NotifyHook = this;
    DetailsView = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor")
        .CreateStructureProviderDetailView(Args, FStructureDetailsViewArgs(), TSharedPtr<IStructureDataProvider>());
    DetailsView->GetDetailsView()->SetGenericLayoutDetailsDelegate(
        FOnGetDetailCustomizationInstance::CreateStatic(&FDungeonPlacementDetailsLayout::MakeInstance));
    DetailsView->GetDetailsView()->SetIsPropertyEditingEnabledDelegate(
        FIsPropertyEditingEnabled::CreateLambda([this] { return EditedEntity.Get() && !PlacementIndices.IsEmpty(); }));
    DetailsView->GetOnFinishedChangingPropertiesDelegate().AddSP(this, &SDungeonPlacementDetails::OnFinishedChangingProperties);

    ChildSlot[ DetailsView->GetWidget().ToSharedRef() ];
}

SDungeonPlacementDetails::~SDungeonPlacementDetails()
{
    DetailsView->GetOnFinishedChangingPropertiesDelegate().RemoveAll(this);
    DetailsView->GetDetailsView()->SetIsPropertyEditingEnabledDelegate(FIsPropertyEditingEnabled());
    DetailsView->SetStructureData(nullptr);
}

void SDungeonPlacementDetails::SetSelection(UDungeonEntity* Entity, const TArray<int32>& Indices, int32 Part)
{
    const bool bNewSelection = EditedEntity.Get() != Entity || PartIndex != Part || PlacementIndices != Indices;
    if (bNewSelection)
    {
        bChangingProperties = false;
        EditedEntity = Entity;
        PartIndex = Part;
        PlacementIndices = Indices;
        SelectionData.Reset(Indices.Num());
    }
    for (int32 Slot = 0; Slot < Indices.Num(); ++Slot)
    {
        if (bNewSelection)
        {
            SelectionData.Add(MakeShared<FStructOnScope>(FDungeonElementPlacement::StaticStruct()));
        }
        *reinterpret_cast<FDungeonElementPlacement*>(SelectionData[Slot]->GetStructMemory()) = Entity->GetPlacements(Part)[Indices[Slot]];
    }
    if (bNewSelection)
    {
        DetailsView->SetStructureProvider(SelectionData.IsEmpty() ? TSharedPtr<IStructureDataProvider>()
            : MakeShared<FStructOnScopeStructureDataProvider>(SelectionData));
    }
}

void SDungeonPlacementDetails::ClearSelection()
{
    bChangingProperties = false;
    SetSelection(nullptr, {}, INDEX_NONE);
}

FReply SDungeonPlacementDetails::OnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
    OnBeforeChange.ExecuteIfBound();
    return FReply::Unhandled();
}

bool SDungeonPlacementDetails::ShowsCurrentSelection() const
{
    return EditedEntity.IsValid() && EditedEntity.Get() == Presenter->GetEntity()
        && PartIndex == Presenter->GetPart() && PlacementIndices == Presenter->GetSelection();
}

void SDungeonPlacementDetails::NotifyPreChange(FProperty* PropertyAboutToChange)
{
    bChangingProperties = ShowsCurrentSelection();
    if (bChangingProperties) { Presenter->BeginPlacementEdit(); }
}

void SDungeonPlacementDetails::NotifyPostChange(const FPropertyChangedEvent& Event, FProperty* PropertyThatChanged)
{
    if (!bChangingProperties || !ShowsCurrentSelection()) { return; }
    TArray<FDungeonElementPlacement*> Values;
    Values.Reserve(SelectionData.Num());
    for (const auto& Data : SelectionData)
    {
        Values.Add(reinterpret_cast<FDungeonElementPlacement*>(Data->GetStructMemory()));
    }
    Presenter->ApplyPlacementDetails(Values, Event.ChangeType);
}

void SDungeonPlacementDetails::OnFinishedChangingProperties(const FPropertyChangedEvent& Event)
{
    bChangingProperties = false;
}
