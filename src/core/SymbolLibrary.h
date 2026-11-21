#pragma once

#include <map>
#include <string>
#include <vector>

#include "core/CoreTypes.h"

namespace tsim
{

// 属性面板中的一个可编辑参数
struct ParamDefinition
{
    std::string mKey;
    std::string mLabel;
    std::string mDefaultValue;
};

// 符号库：器件类型 → 名称前缀、引脚、默认参数、模型卡
// 界面绘制、属性面板、连通性计算、网表生成都从这里取，保证只有一份定义
class SymbolLibrary
{
public:
    static std::string typeName(ComponentKind kind);
    static std::string instancePrefix(ComponentKind kind);
    static std::vector<Pin> pinsOf(const Component& component);
    static std::vector<ParamDefinition> paramSchema(ComponentKind kind);
    static std::map<std::string, std::string> defaultParams(ComponentKind kind);
    static std::string modelName(ComponentKind kind);
    static std::string modelCard(ComponentKind kind);
    static std::string pinLabel(ComponentKind kind, const std::string& pinName);
    static bool isRotatable(ComponentKind kind);
};

} // namespace tsim
