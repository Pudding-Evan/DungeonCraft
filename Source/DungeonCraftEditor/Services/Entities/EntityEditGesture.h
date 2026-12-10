#pragma once

#include "Entity/DungeonEntityGrid.h"
#include "Models/Entities/DungeonEntityEditorTypes.h"
#include "ScopedTransaction.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

class UDungeonElement;
class UDungeonEntity;

// One gesture holds its target and records the entity once, on the first write.
class FEntityEditGesture
{
public:
    bool IsEditing(const UDungeonEntity* Target, int32 Part) const { return Entity.Get() == Target && PartIndex == Part; }

protected:
    FEntityEditGesture(UDungeonEntity& Target, int32 Part);
    bool HasTransaction() const { return Transaction.IsValid(); }
    void BeginWrite(const TCHAR* Description);
    bool FinishTransaction(bool bCommit, FName RoomProperty, EPropertyChangeType::Type ChangeType = EPropertyChangeType::ValueSet);

    TStrongObjectPtr<UDungeonEntity> Entity;
    int32 PartIndex;

private:
    TUniquePtr<FScopedTransaction> Transaction;
};

class FEntityPlacementStroke : public FEntityEditGesture
{
public:
    FEntityPlacementStroke(UDungeonEntity& Target, int32 Part);
    bool Paint(UDungeonElement& Element, const FTransform& Transform, FName Group, FText& Error);
    bool Finish(bool bCancel, TArray<int32>& Selection);

private:
    int32 FirstIndex{INDEX_NONE};
    TMap<FIntPoint, EDungeonGridLayer> InitialCellEdits;
};

class FEntityGridStroke : public FEntityEditGesture
{
public:
    FEntityGridStroke(UDungeonEntity& Target, int32 Part);
    bool Paint(FIntPoint Cell, EDungeonGridLayer Layer, const FDungeonEntityGrid& Grid, FText& Error);
    bool Finish(bool bCancel, FText& Error);

private:
    TMap<FIntPoint, EDungeonGridLayer> InitialOverrides;
    FDungeonEntityGrid AutomaticGrid;
};

class FEntityTransformDrag : public FEntityEditGesture
{
public:
    FEntityTransformDrag(UDungeonEntity& Target, int32 Part, const TArray<int32>& Selection);
    const TMap<int32, FTransform>& GetStartTransforms() const { return StartTransforms; }
    bool SetTransform(int32 Index, const FTransform& Transform);
    bool Finish(bool bCancel);

private:
    TMap<int32, FTransform> StartTransforms;
    TMap<FIntPoint, EDungeonGridLayer> InitialCellEdits;
};
