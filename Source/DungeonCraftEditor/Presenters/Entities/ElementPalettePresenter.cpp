#include "Presenters/Entities/ElementPalettePresenter.h"

void FElementPalettePresenter::SetLibrary(FDungeonElementLibrary InLibrary)
{
    Library = MoveTemp(InLibrary);
    if (!SelectedAsset.IsNull() && !Library.Items.ContainsByPredicate([this](const auto& Item)
        { return Item->Asset.GetSoftObjectPath() == SelectedAsset; }))
    {
        Select(FAssetData());
    }
}

void FElementPalettePresenter::Select(const FAssetData& Asset)
{
    SelectedAsset = Asset.GetSoftObjectPath();
    OnBrushChanged.ExecuteIfBound(Asset);
}
