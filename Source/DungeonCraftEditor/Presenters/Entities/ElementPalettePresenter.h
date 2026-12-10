#pragma once

#include "Models/Elements/ElementListItem.h"

class FElementPalettePresenter
{
public:
    void SetLibrary(FDungeonElementLibrary InLibrary);
    void Select(const FAssetData& Asset);
    const FDungeonElementLibrary& GetLibrary() const { return Library; }
    const FSoftObjectPath& GetSelection() const { return SelectedAsset; }
    TDelegate<void(const FAssetData&)> OnBrushChanged;

private:
    FDungeonElementLibrary Library;
    FSoftObjectPath SelectedAsset;
};
