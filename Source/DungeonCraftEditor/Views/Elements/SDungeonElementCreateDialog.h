#pragma once

#include "Widgets/Input/SComboBox.h"
#include "Widgets/SCompoundWidget.h"

class IDetailsView;
class SWindow;
class FElementCreatePresenter;

struct FElementTypeOption
{
    UClass* Class;
    FText Label;
};

class SDungeonElementCreateDialog : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDungeonElementCreateDialog) {}
        SLATE_ARGUMENT(TSharedPtr<SWindow>, OwnerWindow)
        SLATE_ARGUMENT(TSharedPtr<FElementCreatePresenter>, Presenter)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

private:
    TSharedRef<SWidget> MakeTypeWidget(TSharedPtr<FElementTypeOption> Type) const;

    FReply OnCreateClicked();
    FReply CloseDialog();

    void OnNameChanged(const FText& Name);
    void OnTypeChanged(TSharedPtr<FElementTypeOption> Type, ESelectInfo::Type SelectInfo);

    TSharedPtr<FElementCreatePresenter> Presenter;
    TArray<TSharedPtr<FElementTypeOption>> TypeOptions;
    TSharedPtr<FElementTypeOption> SelectedType;

    TSharedPtr<IDetailsView> DetailsView;
    TWeakPtr<SWindow> OwnerWindow;
};
