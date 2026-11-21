#pragma once

#include "core/CoreTypes.h"

namespace tsim
{

// 画布当前的工具模式
enum class EditorTool
{
    Select,
    PlaceNmos,
    PlacePmos,
    PlaceResistor,
    PlaceCapacitor,
    PlaceInductor,
    PlaceGround,
    PlaceVcc,
    PlaceVdc,
    Wire,
    Junction,
    Eraser
};

inline bool isPlaceTool(EditorTool tool)
{
    return tool >= EditorTool::PlaceNmos && tool <= EditorTool::PlaceVdc;
}

inline ComponentKind componentKindOf(EditorTool tool)
{
    switch (tool)
    {
    case EditorTool::PlaceNmos:
        return ComponentKind::Nmos;
    case EditorTool::PlacePmos:
        return ComponentKind::Pmos;
    case EditorTool::PlaceResistor:
        return ComponentKind::Resistor;
    case EditorTool::PlaceCapacitor:
        return ComponentKind::Capacitor;
    case EditorTool::PlaceInductor:
        return ComponentKind::Inductor;
    case EditorTool::PlaceGround:
        return ComponentKind::Ground;
    case EditorTool::PlaceVcc:
        return ComponentKind::Vcc;
    case EditorTool::PlaceVdc:
        return ComponentKind::Vdc;
    default:
        return ComponentKind::Vdc;
    }
}

} // namespace tsim
