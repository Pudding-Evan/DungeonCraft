#pragma once

#include "CoreMinimal.h"

class FPrimitiveDrawInterface;

class FDungeonEntityViewportClient;
struct FInputKeyEventArgs;

// Only the active tool receives pointer input. UE camera and gizmo handling stay in the client.
class FEntityViewportTool
{
public:
    explicit FEntityViewportTool(FDungeonEntityViewportClient& InClient) : Client(InClient) {}
    virtual ~FEntityViewportTool() = default;
    virtual bool InputKey(const FInputKeyEventArgs& Args) = 0;
    virtual void MouseMove(int32 X, int32 Y) {}
    virtual void MouseLeave() {}
    virtual void Cancel() {}
    virtual bool CapturesPointer() const { return false; }
    virtual bool IsEditing() const { return CapturesPointer(); }

protected:
    FDungeonEntityViewportClient& Client;
};
