#pragma once

#include "Element/DungeonElement.h"
#include "UObject/StrongObjectPtr.h"

class FElementCreatePresenter
{
public:
    FElementCreatePresenter(const FString& InDirectory, const FGameplayTagContainer& InitialTags);
    UDungeonElement* GetDraft() const { return Draft.Get(); }
    const FText& GetError() const { return Error; }
    FString GetAssetPath() const;
    void SetName(const FText& Name);
    void SetType(TSubclassOf<UDungeonElement> Type);
    bool CanSubmit() const;
    bool Submit();

    DECLARE_DELEGATE_TwoParams(FOnCreated, const FSoftObjectPath&, const FText&);
    FOnCreated OnCreated;

private:
    FString Directory;
    TStrongObjectPtr<UDungeonElement> Draft;
    FText Error;
    bool bSubmitting{false};
    bool bCreated{false};
};
