#pragma once

#include <string>
#include <vector>

#include "core/CoreTypes.h"

namespace tsim
{

// 原理图文档：器件 + 导线 + 连接点 + 网络标签。
// 网络不存储，每次由 buildNetTable() 按几何重新计算。
class SchematicDocument
{
public:
    // 器件
    int addComponent(ComponentKind kind, const Point& position);
    void removeComponent(int componentId);
    void moveComponent(int componentId, const Point& position);
    void setComponentName(int componentId, const std::string& name);
    void setParam(int componentId, const std::string& key, const std::string& value);
    void setOrientation(int componentId, int orientation);
    void setRenderFlags(int componentId, bool showName, bool showValue);

    // 导线
    int addWire(const std::vector<Point>& points);
    void removeWire(int wireId);

    // 网络标签（挂在导线上）
    void setNetLabel(int wireId, const std::string& name);
    std::string netLabelOfWire(int wireId) const;

    // 连接点
    void addJunction(const Point& point);
    void removeJunction(const Point& point);
    bool hasJunction(const Point& point) const;
    const std::vector<Junction>& junctions() const { return mJunctions; }

    // 清空
    void clear();

    // 查询
    const std::vector<Component>& components() const { return mComponents; }
    const std::vector<Wire>& wires() const { return mWires; }
    const std::vector<NetLabel>& netLabels() const { return mNetLabels; }

    Component* findComponent(int componentId);
    const Component* findComponent(int componentId) const;
    Component* findComponentByName(const std::string& name);
    Wire* findWire(int wireId);
    const Wire* findWire(int wireId) const;

    std::vector<Pin> allPins() const;

    // 连通性：端点落在线上 / 连接点 / 引脚 三种连接方式
    NetTable buildNetTable() const;

    // 网表文本
    std::string generateNetlist() const;

private:
    std::string nextComponentName(ComponentKind kind) const;

    std::vector<Component> mComponents;
    std::vector<Wire> mWires;
    std::vector<NetLabel> mNetLabels;
    std::vector<Junction> mJunctions;
    int mNextId = 1;
};

} // namespace tsim
