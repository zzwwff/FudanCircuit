#pragma once

#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/Point.h"

namespace tsim
{

// 器件类型
enum class ComponentKind
{
    Nmos,
    Pmos,
    Resistor,
    Capacitor,
    Inductor,
    Ground,
    Vcc,
    Vdc
};

// 器件引脚：由 SymbolLibrary 按器件类型和朝向计算
struct Pin
{
    int mComponentId = -1;
    std::string mName;
    Point mPosition;
};

class Component
{
public:
    int mId = -1;
    ComponentKind mKind = ComponentKind::Vdc;
    std::string mName;
    Point mPosition;
    std::map<std::string, std::string> mParams;

    int mOrientation = 0;        // 0 = 水平，1 = 垂直（仅 2 端器件）
    bool mShowName = true;       // 器件上方黑色名称
    bool mShowValue = true;      // 器件下方灰色参数
};

// 导线：正交折线，点吸附在网格上
class Wire
{
public:
    int mId = -1;
    std::vector<Point> mPoints;
};

// 网络标签：贴在某一根导线上
struct NetLabel
{
    int mWireId = -1;
    std::string mName;
};

// 连接点：放在交叉处，把穿过的导线连起来
struct Junction
{
    Point mPoint;
};

struct Net
{
    int mId = -1;
    std::string mName;
    std::vector<Pin> mPins;
    std::vector<int> mWireIds;
};

// 引脚名 → 网络名，供属性面板显示
struct PinNetInfo
{
    std::string mPinName;
    std::string mPinLabel;
    std::string mNetName;
};

// 连通性结果：网络列表 + 导线 → 网络索引
class NetTable
{
public:
    const Net* netOfWire(int wireId) const
    {
        const auto it = mWireToNet.find(wireId);
        if (it == mWireToNet.end())
        {
            return nullptr;
        }
        return &mNets[static_cast<std::size_t>(it->second)];
    }

    std::vector<Net> mNets;
    std::unordered_map<int, int> mWireToNet;
};

} // namespace tsim
