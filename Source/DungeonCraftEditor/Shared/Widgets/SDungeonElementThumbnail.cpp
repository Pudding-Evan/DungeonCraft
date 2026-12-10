#include "Shared/Widgets/SDungeonElementThumbnail.h"

#include "Services/ElementAssetEditor.h"
#include "AssetThumbnail.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Widgets/Text/STextBlock.h"

void SDungeonElementThumbnail::Construct(const FArguments& Args)
{
    const FAssetData Preview = FElementAssetEditor::GetThumbnailAsset(Args._Asset);
    if (!Preview.IsValid())
    {
        ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Center)[ SNew(STextBlock).Text(FText::FromString(TEXT("No preview"))) ];
        return;
    }
    Thumbnail = MakeShared<FAssetThumbnail>(Preview, 96, 96, Args._Pool);
    ChildSlot[ Thumbnail->MakeThumbnailWidget() ];
    if (!Preview.IsAssetLoaded())
    {
        const TWeakPtr<FAssetThumbnail> WeakThumbnail = Thumbnail;
        LoadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Preview.GetSoftObjectPath(),
            FStreamableDelegate::CreateLambda([WeakThumbnail]
            {
                if (const TSharedPtr<FAssetThumbnail> Current = WeakThumbnail.Pin()) { Current->RefreshThumbnail(); }
            }));
    }
}

SDungeonElementThumbnail::~SDungeonElementThumbnail()
{
    if (LoadHandle) { LoadHandle->CancelHandle(); }
}
