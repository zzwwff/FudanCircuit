# FudanCircuit

晶体管级电路仿真器 —— **原理图前端 v0.3**

---

## 已实现

### 器件

| 器件 | 引脚 | 属性 | 可旋转 |
| --- | --- | --- | --- |
| NMOS | 栅极 G / 漏极 D / 源极 S | W、L | 否 |
| PMOS | 栅极 G / 漏极 D / 源极 S（源极在上） | W、L | 否 |
| 电阻 R | 引脚 1 / 引脚 2 | 阻值 | 是 |
| 电容 C | 引脚 1 / 引脚 2 | 容值 | 是 |
| 电感 L | 引脚 1 / 引脚 2 | 感值 | 是 |
| 地 GND | 端点 P | 无（网络固定为 `0`） | 否 |
| 电源 VCC | 端点 P | 电压（网络固定为 `VDD`） | 否 |
| 电压源 VDC | 正端 + / 负端 − | 波形 DC/SIN、直流值、VO/VA/频率/TD | 否 |
| 连接点 Junction | — | 把交叉的导线连成一个网络 | — |

### 交互

| 功能 | 说明 |
| --- | --- |
| 放置 | 点左侧器件库 → **鼠标悬停画布就出现灰色预览** → 左键放置（网格吸附，可连续放置） |
| 旋转 | 放置 R/C/L 时**滚轮**在横 / 竖之间切换；放好后右键 → 旋转 90° |
| 拖动 | 按住器件拖动，跟随灰色预览显示落点，松开才真正移动 |
| 框选 | 空白处按住左键拉蓝色半透明框，松开选中框内所有对象 |
| 右键菜单 | 器件 / 导线 / 连接点上右键 → 删除；R/C/L 还有旋转 |
| 橡皮擦 | **只在工具栏**（`E`），按住左键划过哪里删哪里 |
| 导线 | `W`，正交折线、网格吸附，双击 / 回车结束 |
| 连接点 | 器件库里的“连接点”，点在两根线的交叉处把它们连起来；再点一次取消 |
| 网络标签 | 选中导线 → 属性里输入网络名 → 回车 |
| 属性 | 分组显示：**器件属性 / 通用属性 / 引脚连接**；名称可改、位置可改、可分别控制名称与参数的渲染 |
| 网表 | 工具栏“生成网表”，预览 R/C/L/M/V/GND/VCC 卡与 `.MODEL` |

### 连通性规则

| 情况 | 是否连接 |
| --- | --- |
| 两根线**十字交叉**（都没有端点落在对方上） | **不连**，需要放连接点 |
| 一根线的**端点**落在另一根线上（T 型） | 自动连接 |
| 两根线端点相接 | 自动连接 |
| 导线穿过引脚 / 引脚压在导线上 | 自动连接 |
| 连接点放在交叉处 | 连接 |

### Agent（AI 改图）

- 右侧面板，多会话（新建 / 删除 / 切换），设置里填 DeepSeek API Key
- 每次请求自动附带当前网表
- **可以让 AI 改图**：系统提示词里约定了 `json` 代码块格式，AI 回复中包含 `{"actions":[...]}` 时自动执行
- 支持的指令：

```json
{"actions":[
  {"op":"clear"},
  {"op":"add","kind":"Nmos","name":"M1","x":400,"y":300,"params":{"w":"30u","l":"0.35u"}},
  {"op":"remove","name":"R1"},
  {"op":"move","name":"R1","x":300,"y":200},
  {"op":"setParam","name":"R1","key":"value","value":"2k"},
  {"op":"rotate","name":"R1"},
  {"op":"addWire","points":[[400,300],[460,300]]},
  {"op":"addJunction","x":460,"y":300}
]}
```

`kind` 取值：`Nmos` / `Pmos` / `Resistor` / `Capacitor` / `Inductor` / `Ground` / `Vcc` / `Vdc`。

---

## 快捷键

| 键 | 作用 |
| --- | --- |
| `W` | 导线 |
| `E` | 橡皮擦 |
| `Esc` | 回到选择 / 取消正在画的线 |
| `Del` | 删除选中对象 |
| 双击 / `Enter` | 结束当前导线 |
| 滚轮 | 放置 R/C/L 时旋转 |
| 右键 | 退出当前模式；在对象上弹菜单 |

---

## 构建

Qt：`D:\ProgramData\Qt\6.9.3\mingw_64`

### Qt Creator（推荐）

打开 `CMakeLists.txt` → 套件 **Desktop Qt 6.9.3 MinGW 64-bit** → 构建 / 运行。

### 命令行

```powershell
$env:PATH = "D:\ProgramData\Qt\Tools\mingw1310_64\bin;D:\ProgramData\Qt\Tools\Ninja;" + $env:PATH

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug `
      -DCMAKE_MAKE_PROGRAM="D:\ProgramData\Qt\Tools\Ninja\ninja.exe" `
      -DCMAKE_PREFIX_PATH="D:\ProgramData\Qt\6.9.3\mingw_64"

cmake --build build
```

### 自检 / 截图 / 示例

```powershell
$env:PATH = "D:\ProgramData\Qt\6.9.3\mingw_64\bin;" + $env:PATH
.\build\FudanCircuit.exe -platform offscreen --selftest
.\build\FudanCircuit.exe -platform offscreen --demo --screenshot shot.png
.\build\FudanCircuit.exe --demo
```

---

## 目录

```
FudanCircuit/
├─ CMakeLists.txt
├─ src/
│  ├─ main.cpp
│  ├─ core/                        # 不依赖 Qt
│  │  ├─ Point.h
│  │  ├─ CoreTypes.h
│  │  ├─ SymbolLibrary.h/.cpp      # 引脚、朝向、默认参数、模型卡
│  │  └─ SchematicDocument.h/.cpp  # 文档 + 连通性 + 网表生成
│  └─ app/
│     ├─ EditorTool.h
│     ├─ MainWindow.h/.cpp
│     ├─ SchematicView.h/.cpp
│     ├─ CanvasItems.h/.cpp
│     ├─ DevicePalette.h/.cpp
│     ├─ PropertyPanel.h/.cpp
│     ├─ AgentPanel.h/.cpp
│     ├─ DeepSeekClient.h/.cpp
│     └─ AgentSettingsDialog.h/.cpp
└─ README.md
```

> 根目录的 `mainwindow.h/.cpp/.ui` 和 `main.cpp` 是 Qt Creator 新建工程时的模板，未使用，可删除。

---

## 待办

1. 保存 / 加载 `.tsim`
2. 撤销 / 重做
3. 后端 `ISimulationEngine` + 波形窗口
4. AI 流式输出
