# drivers_interface_thermal 实体清单

> 每个实体按"职责 → 代码位置 → 数据结构 → 接口 → 版本演进"展开，行号基于当前主干（git: 9b449715）。总览见 [architecture.md](architecture.md)；跨实体运行机制见 [thermal-Technology.md](thermal-Technology.md)。
>
> 本仓为 IDL 定义仓，"实体"指 IDL 中定义的接口与数据类型，非运行时对象。proxy/stub 由 hdi-gen 构建期生成至 out/。

## 实体一：IThermalInterface（热管理主接口）

### 职责与能力
热管理 HDI 主接口，定义温度控制下发（CPU/GPU 频率、充电电流、CPU 核隔离）、温度信息查询与回调订阅的全部方法。消费方（热管理框架 thermal_manager）通过 proxy 调用，驱动侧通过 stub 实现。方法集随版本递增（v1_0=6 → v1_1=9），采用全量复制演进（无 extends）。

### 代码位置
| 版本 | 文件 | 方法数 |
|---|---|---|
| v1_0 | v1_0/IThermalInterface.idl:52-118 | 6 |
| v1_1 | v1_1/IThermalInterface.idl:53-151 | 9 |

### 数据结构
无内部状态（纯接口声明）；方法参数引用 `ThermalTypes.idl` 的 struct 与回调接口。

### 接口清单（按功能分组）

**温度控制下发**：
- `SetCpuFreq([in] int freq)` — 设置 CPU 频率（:62，@since 3.1）
- `SetGpuFreq([in] int freq)` — 设置 GPU 频率（:73，@since 3.1）
- `SetBatteryCurrent([in] int current)` — 设置充电电流（mA）（:84，@since 3.1）
- `IsolateCpu([in] int num)` — 隔离 CPU 核（v1_1:108，@since 4.0）

**温度查询**：
- `GetThermalZoneInfo([out] struct HdfThermalCallbackInfo event)` — 查询全部热区温度信息（:96，@since 3.1）

**回调管理**：
- `Register([in] IThermalCallback callbackObj)` — 注册温度回调（:108/120，@since 3.1）
- `Unregister()` — 注销温度回调（:117/129，@since 3.1）
- `RegisterFanCallback([in] IFanCallback callbackObj)` — 注册风扇回调（v1_1:141，@since 4.0）
- `UnregisterFanCallback()` — 注销风扇回调（v1_1:150，@since 4.0）

### 版本演进
- v1_0→v1_1：+3 方法（IsolateCpu/RegisterFanCallback/UnregisterFanCallback，@since 4.0）。`IsolateCpu` 插入在 `GetThermalZoneInfo` 与 `Register` 之间（v1_1:108），`RegisterFanCallback`/`UnregisterFanCallback` 在末尾（:141/150）。方法顺序在 v1_1 中有调整（`Register`/`Unregister` 从 v1_0 的第 5-6 位移至 v1_1 的第 6-7 位，因 `IsolateCpu` 插入在前）。

## 实体二：IThermalCallback（温度数据回调接口）

### 职责与能力
`[callback]` 接口，消费方（热管理框架）实现后通过 `Register` 注册，驱动侧在热区温度变化时主动推送 `HdfThermalCallbackInfo`（含多传感器温度列表）。2 个版本签名完全一致，无演进。

### 代码位置
| 版本 | 文件 |
|---|---|
| v1_0 | v1_0/IThermalCallback.idl:53-63 |
| v1_1 | v1_1/IThermalCallback.idl:53-63 |

### 数据结构
无内部状态；回调参数引用 `HdfThermalCallbackInfo` 结构体。

### 接口清单
- `OnThermalDataEvent([in] struct HdfThermalCallbackInfo event)` — 温度数据变化回调，推送多传感器温度列表（:62，@since 3.1）

### 版本演进
2 版本完全一致，无变化。消费方（thermal_manager 的 `ThermalCallback` 类）继承此接口并实现 `OnThermalDataEvent`，将 `event.info`（vector<{type, temp}>）转换为 `TypeTempMap` 送入温控决策链（thermal_manager 仓 thermal_callback.h:26/31、thermal_service.cpp:692）。

## 实体三：IFanCallback（风扇数据回调接口，v1_1+）

### 职责与能力
`[callback]` 接口，v1_1 引入（@since 4.0）。消费方（热管理框架）实现后通过 `RegisterFanCallback` 注册，驱动侧在风扇数据变化时推送 `OnFanDataEvent`。供温控服务进行风扇故障检测（FanFaultDetect）。

### 代码位置
v1_1/IFanCallback.idl:53-63。

### 数据结构
无内部状态；回调参数引用 `HdfThermalCallbackInfo` 结构体（与温度回调复用同一类型）。

### 接口清单
- `OnFanDataEvent([in] struct HdfThermalCallbackInfo event)` — 风扇数据变化回调（:62，@since 4.0）

### 版本演进
v1_1 引入，无后续版本。注意：
- 回调参数类型为 `HdfThermalCallbackInfo`（含 `List<ThermalZoneInfo>`），与温度回调相同。但 IFanCallback 注释提及"fan information including device temperature and fan speed"（v1_1/IFanCallback.idl:57），暗示风扇数据（转速）通过 `ThermalZoneInfo` 的 `type`/`temp` 字段编码传递——具体字段映射（如 type="fan_speed"、temp=转速值）待核实（在驱动实现侧）。
- 源码注释 `@since4.0`（v1_1/IFanCallback.idl:60）缺少空格（应为 `@since 4.0`），为源码原始状态。
- 注释 `@see HdfThermalCallbackInfo`（:58）交叉引用温度回调信息类型，确认复用关系。

## 实体四：ThermalZoneInfo（温度信息单元结构体）

### 职责与能力
单个传感器/热区的温度信息单元，是 `HdfThermalCallbackInfo.info` 列表的元素类型。`type` 标识传感器/热区名称（如 "soc"、"battery"、"shell"、"charger"、"ambient"、"ap"、"pa"），`temp` 为温度值。

### 代码位置
v1_0/ThermalTypes.idl:47-52、v1_1/ThermalTypes.idl:47-52。

### 数据结构
| 字段 | 类型 | 语义 | 说明 |
|---|---|---|---|
| type | String | 设备/传感器类型 | 消费侧 thermal_manager 使用字符串 type 流通（如 "battery"、"pa"），与 SensorType 枚举映射 |
| temp | int | 设备温度 | 单位待核实；thermal_manager 消费侧使用 0.001℃（配置中 40000 = 40℃），HDI 层未在注释中声明单位 |

### 接口清单
纯数据结构，无方法。

### 版本演进
2 版本完全一致，无变化。温度单位在 IDL 注释中未明确（v1_0/ThermalTypes.idl:51 仅注释 `/** Device temperature */`），消费侧 thermal_manager 的 `TypeTempMap` 使用 0.001℃ 单位（thermal_manager 仓 thermal_observer.h:31），HDI 与消费侧的单位约定待核实（在驱动实现侧确认 HDI 上报的温度单位）。

## 实体五：HdfThermalCallbackInfo（温度/风扇回调信息结构体）

### 职责与能力
温度回调与风扇回调的统一数据载体，包含 `ThermalZoneInfo` 列表（多传感器一次性上报）。同时用于 `IThermalCallback::OnThermalDataEvent`（温度数据）与 `IFanCallback::OnFanDataEvent`（风扇数据），以及 `GetThermalZoneInfo` 的返回值。

### 代码位置
v1_0/ThermalTypes.idl:59-62、v1_1/ThermalTypes.idl:59-62。

### 数据结构
| 字段 | 类型 | 语义 |
|---|---|---|
| info | List<struct ThermalZoneInfo> | 设备温度/传感器信息列表（多传感器一次性上报） |

### 接口清单
纯数据结构，无方法。

### 版本演进
2 版本完全一致，无变化。

### 协作关系
- `GetThermalZoneInfo([out] struct HdfThermalCallbackInfo event)`：一次性拉取全部热区温度（v1_0/IThermalInterface.idl:96）。
- `IThermalCallback::OnThermalDataEvent([in] struct HdfThermalCallbackInfo event)`：驱动主动推送温度变化（v1_0/IThermalCallback.idl:62）。
- `IFanCallback::OnFanDataEvent([in] struct HdfThermalCallbackInfo event)`：驱动主动推送风扇数据变化（v1_1/IFanCallback.idl:62）。

> 三处使用同一结构体类型，消费方需根据回调来源（温度回调 vs 风扇回调）区分 `info` 列表中 `ThermalZoneInfo` 的语义：温度回调中 type/temp 为传感器类型与温度，风扇回调中可能包含风扇转速数据（字段映射待核实）。
