#include "core/SymbolLibrary.h"

namespace tsim
{
namespace
{
constexpr double kPinOffset = 40.0;

ParamDefinition makeParam(const char* key, const char* label, const char* value)
{
    return ParamDefinition{ key, label, value };
}

Point rotateOffset(const Point& offset)
{
    // 逆时针 90°
    return Point{ -offset.mY, offset.mX };
}
} // namespace

std::string SymbolLibrary::typeName(ComponentKind kind)
{
    switch (kind)
    {
    case ComponentKind::Nmos:
        return "NMOS";
    case ComponentKind::Pmos:
        return "PMOS";
    case ComponentKind::Resistor:
        return "电阻";
    case ComponentKind::Capacitor:
        return "电容";
    case ComponentKind::Inductor:
        return "电感";
    case ComponentKind::Ground:
        return "地";
    case ComponentKind::Vcc:
        return "电源";
    case ComponentKind::Vdc:
        return "电压源";
    }
    return "UNKNOWN";
}

std::string SymbolLibrary::instancePrefix(ComponentKind kind)
{
    switch (kind)
    {
    case ComponentKind::Nmos:
    case ComponentKind::Pmos:
        return "M";
    case ComponentKind::Resistor:
        return "R";
    case ComponentKind::Capacitor:
        return "C";
    case ComponentKind::Inductor:
        return "L";
    case ComponentKind::Ground:
        return "GND";
    case ComponentKind::Vcc:
        return "VCC";
    case ComponentKind::Vdc:
        return "V";
    }
    return "X";
}

std::string SymbolLibrary::modelName(ComponentKind kind)
{
    if (kind == ComponentKind::Nmos)
    {
        return "NMOS";
    }
    if (kind == ComponentKind::Pmos)
    {
        return "PMOS";
    }
    return std::string();
}

std::string SymbolLibrary::modelCard(ComponentKind kind)
{
    if (kind == ComponentKind::Nmos)
    {
        return ".MODEL NMOS VT 0.83 MU 0.15 COX 3e-5 LAMBDA 0.05 CJ0 4e-14";
    }
    if (kind == ComponentKind::Pmos)
    {
        return ".MODEL PMOS VT -0.75 MU 0.05 COX 3e-5 LAMBDA 0.05 CJ0 4e-14";
    }
    return std::string();
}

bool SymbolLibrary::isRotatable(ComponentKind kind)
{
    return kind == ComponentKind::Resistor || kind == ComponentKind::Capacitor ||
           kind == ComponentKind::Inductor;
}

std::string SymbolLibrary::pinLabel(ComponentKind kind, const std::string& pinName)
{
    if (kind == ComponentKind::Nmos || kind == ComponentKind::Pmos)
    {
        if (pinName == "G")
        {
            return "栅极 G";
        }
        if (pinName == "D")
        {
            return "漏极 D";
        }
        if (pinName == "S")
        {
            return "源极 S";
        }
    }

    if (pinName == "1")
    {
        return "引脚 1";
    }
    if (pinName == "2")
    {
        return "引脚 2";
    }
    if (pinName == "+")
    {
        return "正端 +";
    }
    if (pinName == "-")
    {
        return "负端 -";
    }
    if (pinName == "P")
    {
        return "端点 P";
    }
    return pinName;
}

std::vector<Pin> SymbolLibrary::pinsOf(const Component& component)
{
    std::vector<Pin> pins;
    const double x = component.mPosition.mX;
    const double y = component.mPosition.mY;

    switch (component.mKind)
    {
    case ComponentKind::Nmos:
        pins.push_back(Pin{ component.mId, "G", Point{ x - kPinOffset, y } });
        pins.push_back(Pin{ component.mId, "D", Point{ x + 20.0, y - kPinOffset } });
        pins.push_back(Pin{ component.mId, "S", Point{ x + 20.0, y + kPinOffset } });
        break;

    case ComponentKind::Pmos:
        // PMOS 源极在上（接 VDD），漏极在下
        pins.push_back(Pin{ component.mId, "G", Point{ x - kPinOffset, y } });
        pins.push_back(Pin{ component.mId, "D", Point{ x + 20.0, y + kPinOffset } });
        pins.push_back(Pin{ component.mId, "S", Point{ x + 20.0, y - kPinOffset } });
        break;

    case ComponentKind::Resistor:
    case ComponentKind::Capacitor:
    case ComponentKind::Inductor:
    {
        Point first{ -kPinOffset, 0.0 };
        Point second{ kPinOffset, 0.0 };
        if (component.mOrientation == 1)
        {
            first = rotateOffset(first);
            second = rotateOffset(second);
        }
        pins.push_back(Pin{ component.mId, "1", Point{ x + first.mX, y + first.mY } });
        pins.push_back(Pin{ component.mId, "2", Point{ x + second.mX, y + second.mY } });
        break;
    }

    case ComponentKind::Ground:
    case ComponentKind::Vcc:
        pins.push_back(Pin{ component.mId, "P", Point{ x, y } });
        break;

    case ComponentKind::Vdc:
        pins.push_back(Pin{ component.mId, "+", Point{ x, y - kPinOffset } });
        pins.push_back(Pin{ component.mId, "-", Point{ x, y + kPinOffset } });
        break;
    }

    return pins;
}

std::vector<ParamDefinition> SymbolLibrary::paramSchema(ComponentKind kind)
{
    switch (kind)
    {
    case ComponentKind::Nmos:
        return { makeParam("w", "宽度 W", "30u"), makeParam("l", "长度 L", "0.35u") };
    case ComponentKind::Pmos:
        return { makeParam("w", "宽度 W", "60u"), makeParam("l", "长度 L", "0.35u") };
    case ComponentKind::Resistor:
        return { makeParam("value", "阻值", "1k") };
    case ComponentKind::Capacitor:
        return { makeParam("value", "容值", "1p") };
    case ComponentKind::Inductor:
        return { makeParam("value", "感值", "1n") };
    case ComponentKind::Vcc:
        return { makeParam("value", "电压", "3") };
    case ComponentKind::Vdc:
        return { makeParam("waveform", "波形", "DC"),
                 makeParam("value", "直流值", "3"),
                 makeParam("vo", "偏置 VO", "0"),
                 makeParam("va", "幅度 VA", "1"),
                 makeParam("freq", "频率", "1meg"),
                 makeParam("td", "延迟 TD", "0") };
    case ComponentKind::Ground:
        break;
    }

    return {};
}

std::map<std::string, std::string> SymbolLibrary::defaultParams(ComponentKind kind)
{
    std::map<std::string, std::string> params;
    for (const ParamDefinition& definition : paramSchema(kind))
    {
        params[definition.mKey] = definition.mDefaultValue;
    }
    return params;
}

} // namespace tsim
