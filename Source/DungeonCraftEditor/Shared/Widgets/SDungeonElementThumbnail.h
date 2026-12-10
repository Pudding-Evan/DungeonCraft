#pragma once

#include "AssetRegistry/AssetData.h"
#include "Widgets/SCompoundWidget.h"

class FAssetThumbnail;
class FAssetThumbnailPool;
struct FStreamableHandle;

class SDungeonElementThumbnail : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SDungeonElementThumbnail) {}
        SLATE_ARGUMENT(FAssetData, Asset)
        SLATE_ARGUMENT(TSharedPtr<FAssetThumbnailPool>, Pool)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args);
    virtual ~SDungeonElementThumbnail() override;

private:
    TSharedPtr<FAssetThumbnail> Thumbnail;
    TSharedPtr<FStreamableHandle> LoadHandle;
};
