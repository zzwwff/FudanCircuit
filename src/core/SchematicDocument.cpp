#include "core/SchematicDocument.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <unordered_map>

#include "core/SymbolLibrary.h"

namespace tsim
{
namespace
{

// 并查集
class DisjointSet
{
public:
    int find(int node)
    {
        const auto it = mParent.find(node);
        if (it == mParent.end())
        {
            mParent.emplace(node, node);
            return node;
        }

        const int parent = it->second;
        if (parent == node)
        {
            return node;
        }

        const int root = find(parent);
        mParent[node] = root;
        return root;
    }

    void unite(int lhs, int rhs)
    {
        const int rootLhs = find(lhs);
        const int rootRhs = find(rhs);
        if (rootLhs != rootRhs)
        {
            mParent[rootRhs] = rootLhs;
        }
    }

private:
    std::unordered_map<int, int> mParent;
};

// 点是否落在（轴对齐的）线段上
bool pointOnSegment(const Point& point, const Point& start, const Point& end)
{
    const double minX = std::min(start.mX, end.mX);
    const double maxX = std::max(start.mX, end.mX);
    const double minY = std::min(start.mY, end.mY);
    const double maxY = std::max(start.mY, end.mY);

    constexpr double kEpsilon = 1e-6;
    if (point.mX < minX - kEpsilon || point.mX > maxX + kEpsilon)
    {
        return false;
    }
    if (point.mY < minY - kEpsilon || point.mY > maxY + kEpsilon)
    {
        return false;
    }

    if (std::abs(start.mX - end.mX) < kEpsilon)
    {
        return std::abs(point.mX - start.mX) < kEpsilon;
    }
    if (std::abs(start.mY - end.mY) < kEpsilon)
    {
        return std::abs(point.mY - start.mY) < kEpsilon;
    }
    return false;
}

bool wireContainsPoint(const Wire& wire, const Point& point)
{
    for (std::size_t i = 0; i + 1 < wire.mPoints.size(); ++i)
    {
        if (pointOnSegment(point, wire.mPoints[i], wire.mPoints[i + 1]))
        {
            return true;
        }
    }
    return false;
}

std::string paramOf(const Component& component, const std::string& key)
{
    const auto it = component.mParams.find(key);
    if (it == component.mParams.end())
    {
        return std::string("?");
    }
    return it->second;
}

std::string netNameOfPin(const NetTable& table, int componentId, const std::string& pinName)
{
    for (const Net& net : table.mNets)
    {
        for (const Pin& pin : net.mPins)
        {
            if (pin.mComponentId == componentId && pin.mName == pinName)
            {
                return net.mName;
            }
        }
    }
    return "NC";
}

} // namespace

int SchematicDocument::addComponent(ComponentKind kind, const Point& position)
{
    Component component;
    component.mId = mNextId++;
    component.mKind = kind;
    component.mName = nextComponentName(kind);
    component.mPosition = position;
    component.mParams = SymbolLibrary::defaultParams(kind);
    mComponents.push_back(component);
    return component.mId;
}

void SchematicDocument::removeComponent(int componentId)
{
    mComponents.erase(std::remove_if(mComponents.begin(), mComponents.end(),
                                     [componentId](const Component& component) {
                                         return component.mId == componentId;
                                     }),
                      mComponents.end());
}

void SchematicDocument::moveComponent(int componentId, const Point& position)
{
    Component* component = findComponent(componentId);
    if (component != nullptr)
    {
        component->mPosition = position;
    }
}

void SchematicDocument::setComponentName(int componentId, const std::string& name)
{
    Component* component = findComponent(componentId);
    if (component != nullptr && !name.empty())
    {
        component->mName = name;
    }
}

void SchematicDocument::setParam(int componentId, const std::string& key, const std::string& value)
{
    Component* component = findComponent(componentId);
    if (component != nullptr)
    {
        component->mParams[key] = value;
    }
}

void SchematicDocument::setOrientation(int componentId, int orientation)
{
    Component* component = findComponent(componentId);
    if (component != nullptr && SymbolLibrary::isRotatable(component->mKind))
    {
        component->mOrientation = (orientation == 1) ? 1 : 0;
    }
}

void SchematicDocument::setRenderFlags(int componentId, bool showName, bool showValue)
{
    Component* component = findComponent(componentId);
    if (component != nullptr)
    {
        component->mShowName = showName;
        component->mShowValue = showValue;
    }
}

int SchematicDocument::addWire(const std::vector<Point>& points)
{
    Wire wire;
    wire.mId = mNextId++;
    wire.mPoints = points;
    mWires.push_back(wire);
    return wire.mId;
}

void SchematicDocument::removeWire(int wireId)
{
    mWires.erase(std::remove_if(mWires.begin(), mWires.end(),
                                [wireId](const Wire& wire) { return wire.mId == wireId; }),
                 mWires.end());

    mNetLabels.erase(std::remove_if(mNetLabels.begin(), mNetLabels.end(),
                                    [wireId](const NetLabel& label) {
                                        return label.mWireId == wireId;
                                    }),
                     mNetLabels.end());
}

void SchematicDocument::setNetLabel(int wireId, const std::string& name)
{
    const auto it = std::find_if(mNetLabels.begin(), mNetLabels.end(),
                                 [wireId](const NetLabel& label) {
                                     return label.mWireId == wireId;
                                 });

    if (name.empty())
    {
        if (it != mNetLabels.end())
        {
            mNetLabels.erase(it);
        }
        return;
    }

    if (it != mNetLabels.end())
    {
        it->mName = name;
    }
    else
    {
        mNetLabels.push_back(NetLabel{ wireId, name });
    }
}

std::string SchematicDocument::netLabelOfWire(int wireId) const
{
    for (const NetLabel& label : mNetLabels)
    {
        if (label.mWireId == wireId)
        {
            return label.mName;
        }
    }
    return std::string();
}

void SchematicDocument::addJunction(const Point& point)
{
    if (!hasJunction(point))
    {
        mJunctions.push_back(Junction{ point });
    }
}

void SchematicDocument::removeJunction(const Point& point)
{
    mJunctions.erase(std::remove_if(mJunctions.begin(), mJunctions.end(),
                                    [&point](const Junction& junction) {
                                        return junction.mPoint == point;
                                    }),
                     mJunctions.end());
}

bool SchematicDocument::hasJunction(const Point& point) const
{
    return std::any_of(mJunctions.begin(), mJunctions.end(), [&point](const Junction& junction) {
        return junction.mPoint == point;
    });
}

void SchematicDocument::clear()
{
    mComponents.clear();
    mWires.clear();
    mNetLabels.clear();
    mJunctions.clear();
    mNextId = 1;
}

Component* SchematicDocument::findComponent(int componentId)
{
    for (Component& component : mComponents)
    {
        if (component.mId == componentId)
        {
            return &component;
        }
    }
    return nullptr;
}

const Component* SchematicDocument::findComponent(int componentId) const
{
    for (const Component& component : mComponents)
    {
        if (component.mId == componentId)
        {
            return &component;
        }
    }
    return nullptr;
}

Component* SchematicDocument::findComponentByName(const std::string& name)
{
    for (Component& component : mComponents)
    {
        if (component.mName == name)
        {
            return &component;
        }
    }
    return nullptr;
}

Wire* SchematicDocument::findWire(int wireId)
{
    for (Wire& wire : mWires)
    {
        if (wire.mId == wireId)
        {
            return &wire;
        }
    }
    return nullptr;
}

const Wire* SchematicDocument::findWire(int wireId) const
{
    for (const Wire& wire : mWires)
    {
        if (wire.mId == wireId)
        {
            return &wire;
        }
    }
    return nullptr;
}

std::vector<Pin> SchematicDocument::allPins() const
{
    std::vector<Pin> pins;
    for (const Component& component : mComponents)
    {
        const std::vector<Pin> componentPins = SymbolLibrary::pinsOf(component);
        pins.insert(pins.end(), componentPins.begin(), componentPins.end());
    }
    return pins;
}

NetTable SchematicDocument::buildNetTable() const
{
    NetTable table;

    const int wireCount = static_cast<int>(mWires.size());
    DisjointSet disjointSet;
    for (int index = 0; index < wireCount; ++index)
    {
        disjointSet.find(index);
    }

    // 1. 导线端点落在另一根导线上 → 自动 T 型连接
    //    两根线只是十字穿过、都没有端点 → 不连（需要放连接点）
    for (int a = 0; a < wireCount; ++a)
    {
        const Wire& wire = mWires[a];
        if (wire.mPoints.size() < 2)
        {
            continue;
        }

        const Point endpoints[2] = { wire.mPoints.front(), wire.mPoints.back() };
        for (const Point& endpoint : endpoints)
        {
            for (int b = 0; b < wireCount; ++b)
            {
                if (a == b)
                {
                    continue;
                }
                if (wireContainsPoint(mWires[b], endpoint))
                {
                    disjointSet.unite(a, b);
                }
            }
        }
    }

    // 2. 连接点：穿过它的导线全部相连
    for (const Junction& junction : mJunctions)
    {
        int first = -1;
        for (int a = 0; a < wireCount; ++a)
        {
            if (!wireContainsPoint(mWires[a], junction.mPoint))
            {
                continue;
            }
            if (first < 0)
            {
                first = a;
            }
            else
            {
                disjointSet.unite(first, a);
            }
        }
    }

    // 3. 引脚：压在哪根导线上就连哪根（含导线穿过引脚）
    const std::vector<Pin> pins = allPins();
    for (std::size_t index = 0; index < pins.size(); ++index)
    {
        const int pinNode = wireCount + static_cast<int>(index);
        disjointSet.find(pinNode);

        for (int a = 0; a < wireCount; ++a)
        {
            if (wireContainsPoint(mWires[a], pins[index].mPosition))
            {
                disjointSet.unite(pinNode, a);
            }
        }
    }

    // 4. 按根分组
    std::map<int, Net> netsByRoot;
    for (int a = 0; a < wireCount; ++a)
    {
        netsByRoot[disjointSet.find(a)].mWireIds.push_back(mWires[a].mId);
    }
    for (std::size_t index = 0; index < pins.size(); ++index)
    {
        netsByRoot[disjointSet.find(wireCount + static_cast<int>(index))].mPins.push_back(
            pins[index]);
    }

    // 5. 标签：找出每个根上的名字
    std::map<int, std::string> wireLabel;
    for (const NetLabel& label : mNetLabels)
    {
        wireLabel[label.mWireId] = label.mName;
    }

    std::map<int, std::string> rootLabel;
    for (const auto& entry : netsByRoot)
    {
        for (int wireId : entry.second.mWireIds)
        {
            const auto it = wireLabel.find(wireId);
            if (it != wireLabel.end() && !it->second.empty())
            {
                rootLabel[entry.first] = it->second;
                break;
            }
        }
    }

    // 6. 命名
    std::vector<int> roots;
    roots.reserve(netsByRoot.size());
    for (const auto& entry : netsByRoot)
    {
        roots.push_back(entry.first);
    }
    std::sort(roots.begin(), roots.end());

    int autoIndex = 1;
    for (int root : roots)
    {
        Net net = netsByRoot[root];
        net.mId = static_cast<int>(table.mNets.size());

        bool isGround = false;
        bool isVcc = false;
        for (const Pin& pin : net.mPins)
        {
            const Component* component = findComponent(pin.mComponentId);
            if (component == nullptr)
            {
                continue;
            }
            if (component->mKind == ComponentKind::Ground)
            {
                isGround = true;
            }
            if (component->mKind == ComponentKind::Vcc)
            {
                isVcc = true;
            }
        }

        const auto labelIt = rootLabel.find(root);
        if (isGround)
        {
            net.mName = "0";
        }
        else if (isVcc)
        {
            net.mName = "VDD";
        }
        else if (labelIt != rootLabel.end())
        {
            net.mName = labelIt->second;
        }
        else
        {
            std::ostringstream name;
            name << 'N' << std::setw(3) << std::setfill('0') << autoIndex++;
            net.mName = name.str();
        }

        const int netIndex = net.mId;
        for (int wireId : net.mWireIds)
        {
            table.mWireToNet[wireId] = netIndex;
        }
        table.mNets.push_back(net);
    }

    return table;
}

std::string SchematicDocument::generateNetlist() const
{
    const NetTable table = buildNetTable();

    std::ostringstream out;
    out << "* FudanCircuit netlist\n";
    out << "* generated by FudanCircuit v0.3\n";
    out << "* 由原理图自动生成\n\n";

    bool needsNmosModel = false;
    bool needsPmosModel = false;
    std::set<std::string> emittedVccNets;

    for (const Component& component : mComponents)
    {
        switch (component.mKind)
        {
        case ComponentKind::Ground:
            break;

        case ComponentKind::Vcc:
        {
            const std::string net = netNameOfPin(table, component.mId, "P");
            if (emittedVccNets.insert(net).second)
            {
                out << component.mName << ' ' << net << " 0 DC " << paramOf(component, "value")
                    << '\n';
            }
            break;
        }

        case ComponentKind::Vdc:
        {
            const std::string plus = netNameOfPin(table, component.mId, "+");
            const std::string minus = netNameOfPin(table, component.mId, "-");
            if (paramOf(component, "waveform") == "SIN")
            {
                out << component.mName << ' ' << plus << ' ' << minus << " SIN "
                    << paramOf(component, "vo") << ' ' << paramOf(component, "va") << ' '
                    << paramOf(component, "freq") << ' ' << paramOf(component, "td") << '\n';
            }
            else
            {
                out << component.mName << ' ' << plus << ' ' << minus << " DC "
                    << paramOf(component, "value") << '\n';
            }
            break;
        }

        case ComponentKind::Resistor:
        case ComponentKind::Capacitor:
        case ComponentKind::Inductor:
        {
            const std::string first = netNameOfPin(table, component.mId, "1");
            const std::string second = netNameOfPin(table, component.mId, "2");
            out << component.mName << ' ' << first << ' ' << second << ' '
                << paramOf(component, "value") << '\n';
            break;
        }

        case ComponentKind::Nmos:
        case ComponentKind::Pmos:
        {
            const std::string drain = netNameOfPin(table, component.mId, "D");
            const std::string gate = netNameOfPin(table, component.mId, "G");
            const std::string source = netNameOfPin(table, component.mId, "S");
            out << component.mName << ' ' << drain << ' ' << gate << ' ' << source << ' '
                << SymbolLibrary::modelName(component.mKind) << ' ' << paramOf(component, "w")
                << ' ' << paramOf(component, "l") << '\n';

            if (component.mKind == ComponentKind::Nmos)
            {
                needsNmosModel = true;
            }
            else
            {
                needsPmosModel = true;
            }
            break;
        }
        }
    }

    if (needsNmosModel || needsPmosModel)
    {
        out << '\n';
        if (needsNmosModel)
        {
            out << SymbolLibrary::modelCard(ComponentKind::Nmos) << '\n';
        }
        if (needsPmosModel)
        {
            out << SymbolLibrary::modelCard(ComponentKind::Pmos) << '\n';
        }
    }

    out << "\n.END\n";
    return out.str();
}

std::string SchematicDocument::nextComponentName(ComponentKind kind) const
{
    const std::string prefix = SymbolLibrary::instancePrefix(kind);

    int index = 1;
    while (true)
    {
        const std::string candidate = prefix + std::to_string(index);
        const bool used = std::any_of(mComponents.begin(), mComponents.end(),
                                      [&candidate](const Component& component) {
                                          return component.mName == candidate;
                                      });
        if (!used)
        {
            return candidate;
        }
        ++index;
    }
}

} // namespace tsim
