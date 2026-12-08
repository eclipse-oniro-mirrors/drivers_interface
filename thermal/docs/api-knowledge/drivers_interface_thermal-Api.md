# drivers_interface_thermal API实体知识

按 API 组组织，每组一张五维表：**接口定义、语义与场景、规格与约束、知识关联、代码与符号**。路径相对本部件目录（thermal/）解析；本部件为 HDI 接口定义仓，proxy/stub 由 hdi-gen 构建期生成，源码仓不含 .h/.cpp，故"实现入口"维度标注生成方式与待核实说明。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4`（生成日期 2026-12-01）
> API分组与总览见 [api-inventory.md](api-inventory.md)；只摘录本部件对外承诺的方法，内部辅助函数不入本页。

## IThermalInterface（热档位查询与设置主接口）

热管理主接口，提供频率/电流设置、CPU 核隔离、热信息查询与回调注册。接口族横跨 v1_0→v1_1，下表以当前激活版本 v1_1 的完整方法集为准，并标注各方法引入版本。

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | IDL 定义 `v1_1/IThermalInterface.idl`（包名 ohos.hdi.thermal.v1_1，@version 1.1）；proxy/stub 由 hdi-gen 构建期生成，对应目标 libthermal_proxy_1.1、libthermal_stub_1.1、thermal_idl_headers（见 `v1_1/BUILD.gn` 与 `bundle.json` inner_kits） |
| 关键方法 | `SetCpuFreq([in] int freq)` — 设置 CPU 频率，@since 3.1；`SetGpuFreq([in] int freq)` — 设置 GPU 频率，@since 3.1；`SetBatteryCurrent([in] int current)` — 设置充电电流（单位 mA），@since 3.1；`GetThermalZoneInfo([out] struct HdfThermalCallbackInfo event)` — 获取设备热信息，@since 3.1；`IsolateCpu([in] int num)` — 隔离 CPU 核，@since 4.0（v1_1 新增）；`Register([in] IThermalCallback callbackObj)` — 注册热状态回调，@since 3.1；`Unregister()` — 注销热状态回调，@since 3.1；`RegisterFanCallback([in] IFanCallback callbackObj)` — 注册风扇故障检测回调，@since 4.0（v1_1 新增）；`UnregisterFanCallback()` — 注销风扇回调，@since 4.0（v1_1 新增） |
| 数据类型 | ThermalTypes.idl 定义：struct ThermalZoneInfo（String type 设备类型；int temp 设备温度）；struct HdfThermalCallbackInfo（List<struct ThermalZoneInfo> info 热信息列表）。见 `v1_1/ThermalTypes.idl`，v1_0 定义相同（见 `v1_0/ThermalTypes.idl`） |
| 获取方式 | HDI 客户端通过 hdi-gen 生成的接口代理获取；HDI 服务名由 `v1_1/BUILD.gn` 的 module_name = thermal_interface_service 标识，客户端经 HDI ServiceManager 查询该服务实例取得 IThermalInterface 代理 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 提供热档位查询与设置：设置 CPU/GPU 频率与充电电流限流、隔离 CPU 核、查询当前热区温度信息、注册/注销热状态与风扇状态回调。设置类方法（SetCpuFreq 等）返回 HDF_SUCCESS 表示"指令下发受理"，实际限频/限流/核隔离生效由驱动侧执行——受理成功不等于执行完成；GetThermalZoneInfo 同步返回当前热信息快照 |
| 典型调用流程 | 客户端取 HDI ServiceManager → 查询 thermal_interface_service → 获得 IThermalInterface 代理 → 调用设置/查询方法（同步 IPC）→ Register/RegisterFanCallback 注册后由驱动侧异步回调 OnThermalDataEvent/OnFanDataEvent 上报 |
| 前置条件 | HDI 服务 thermal_interface_service 已由外设驱动加载注册；客户端进程已链接对应版本 proxy 库（v1_1 为 libthermal_proxy_1.1） |
| 后置状态 | 设置类调用下发限频/限流/核隔离指令至驱动侧；Register 后驱动侧在温度变化时回调；Unregister/UnregisterFanCallback 后停止对应回调 |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | HDI 接口由系统服务（thermal_manager）调用，IDL 未声明 ohos.permission.* 权限；具体调用鉴权在驱动实现侧（待核实） |
| 错误码 | 成功返回 HDF_SUCCESS（hdf_core 框架定义）；失败返回 HDF 错误码。本仓 IDL 未声明专属错误码表，具体码值与触发条件待核实（须查驱动实现侧与 hdf_core 错误码定义） |
| 线程与并发 | HDI IPC 为同步调用；回调 OnThermalDataEvent/OnFanDataEvent 由驱动侧线程触发上报，客户端回调实现须线程安全（具体回调线程待核实） |
| 容量与配额 | 无（IDL 未声明数量上限、频率限制或超时值） |
| 稳定性等级 | HDI 版本化；v1_0/v1_1 接口集冻结，新增方法只能在新 minor 版本目录追加，详见 [api-conventions.md](api-conventions.md) |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | hdf_core（HDI 框架、IServiceManager、hdi-gen、HDF_SUCCESS）；ipc（IPC 传输）；hilog、c_utils（依赖部件，见 `bundle.json`） |
| 下游影响 | 设置类方法改变驱动侧限频/限流/核隔离状态；回调上报触发 thermal_manager 热档位决策与风扇控制决策 |
| 平级关联 | IThermalCallback（热数据回调，由 Register 注册）；IFanCallback（风扇回调，由 RegisterFanCallback 注册，v1_1 新增）。两者回调结构体均复用 HdfThermalCallbackInfo，但数据语义不同 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `v1_1/IThermalInterface.idl`（v1_0 对应 `v1_0/IThermalInterface.idl`） |
| 实现入口 | 待核实（源码仓不含 proxy/stub 实现，由 hdi-gen 构建期生成至 out/）；服务端驱动实现位于独立外设驱动仓（非本仓，具体路径待核实） |
| IPC接口码/协议 | 待核实（hdi-gen 依据 IDL 方法声明顺序生成 Stub 分发码，源码仓不含生成产物） |
| 测试参考 | 待核实（`bundle.json` 的 build.test 为空，本仓无测试用例） |

## IThermalCallback（热档位变化回调接口）

热状态变化回调接口，由客户端（thermal_manager）实现并经 IThermalInterface.Register 注册，驱动侧在温度变化时回调上报。横跨 v1_0→v1_1，两版本签名一致。

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | IDL 定义 `v1_1/IThermalCallback.idl`（包名 ohos.hdi.thermal.v1_1，@version 1.1，声明为 [callback] interface）；callback stub 由 hdi-gen 生成，客户端继承实现 |
| 关键方法 | `OnThermalDataEvent([in] struct HdfThermalCallbackInfo event)` — 热状态变化回调，上报设备类型与温度列表，@since 3.1 |
| 数据类型 | 复用 ThermalTypes 的 HdfThermalCallbackInfo（含 ThermalZoneInfo 列表），见 `v1_1/ThermalTypes.idl` |
| 获取方式 | 由 thermal_manager 客户端实现该 callback 接口实例，经 IThermalInterface.Register 注册至驱动侧 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 驱动侧在设备温度变化时通过已注册的 IThermalCallback 上报热数据事件；客户端实现 OnThermalDataEvent 接收并处理 |
| 典型调用流程 | 客户端实现 IThermalCallback → Register 注册 → 驱动侧温度变化触发 OnThermalDataEvent → 客户端处理 → Unregister 注销停止回调 |
| 前置条件 | 已通过 IThermalInterface.Register 注册；驱动侧热监测已启用 |
| 后置状态 | 回调注册期间持续上报；Unregister 后驱动侧停止对该回调的上报 |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 无 IDL 级权限声明（回调由已注册的客户端接收） |
| 错误码 | 回调方法无返回值（IDL 声明为 void）；注册失败由 Register 返回 HDF 错误码 |
| 线程与并发 | OnThermalDataEvent 由驱动侧线程回调，客户端实现须线程安全；多个回调实例并发上报的边界待核实 |
| 容量与配额 | 无（IDL 未声明回调实例上限） |
| 稳定性等级 | HDI 版本化；v1_0/v1_1 接口冻结，详见 [api-conventions.md](api-conventions.md) |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | IThermalInterface.Register（注册入口）；ThermalTypes 数据结构 |
| 下游影响 | 上报数据供 thermal_manager 热档位决策与温控策略 |
| 平级关联 | IFanCallback（风扇回调，v1_1 新增，结构相同但数据语义为风扇状态） |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `v1_1/IThermalCallback.idl`（v1_0 对应 `v1_0/IThermalCallback.idl`） |
| 实现入口 | 待核实（源码仓不含 proxy/stub 实现，由 hdi-gen 构建期生成至 out/） |
| IPC接口码/协议 | 待核实（hdi-gen 生成） |
| 测试参考 | 待核实（本仓无测试用例） |

## IFanCallback（风扇转速回调接口，v1_1 新增）

风扇状态变化回调接口，v1_1（@since 4.0）引入。由客户端实现并经 IThermalInterface.RegisterFanCallback 注册，驱动侧在风扇故障或转速变化时回调上报。v1_0 无此接口。

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | IDL 定义 `v1_1/IFanCallback.idl`（包名 ohos.hdi.thermal.v1_1，@since 4.0，@version 1.1，声明为 [callback] interface）；仅 v1_1 提供，callback stub 由 hdi-gen 生成 |
| 关键方法 | `OnFanDataEvent([in] struct HdfThermalCallbackInfo event)` — 风扇状态变化回调，上报设备温度与风扇转速信息，@since 4.0 |
| 数据类型 | 复用 HdfThermalCallbackInfo（含 ThermalZoneInfo 列表），见 `v1_1/ThermalTypes.idl`。注：IDL 注释说明 event 含温度与风扇转速，但承载结构体字段仍为 type/temp（与热回调共用），风扇转速的具体承载字段待核实 |
| 获取方式 | 由 thermal_manager 客户端实现该 callback 实例，经 IThermalInterface.RegisterFanCallback 注册（@since 4.0） |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 驱动侧在风扇故障或转速变化时通过已注册的 IFanCallback 上报；客户端实现 OnFanDataEvent 接收 |
| 典型调用流程 | 客户端实现 IFanCallback → RegisterFanCallback 注册 → 驱动侧风扇事件触发 OnFanDataEvent → 客户端处理 → UnregisterFanCallback 注销 |
| 前置条件 | 设备具备风扇硬件且外设驱动支持风扇上报；已通过 IThermalInterface.RegisterFanCallback 注册 |
| 后置状态 | 回调注册期间持续上报；UnregisterFanCallback 后驱动侧停止对该回调的上报 |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 无 IDL 级权限声明 |
| 错误码 | 回调方法无返回值（IDL 声明为 void）；注册失败由 RegisterFanCallback 返回 HDF 错误码 |
| 线程与并发 | OnFanDataEvent 由驱动侧线程回调，客户端实现须线程安全 |
| 容量与配额 | 无（IDL 未声明回调实例上限） |
| 稳定性等级 | HDI 版本化；@since 4.0，仅 v1_1 提供，v1_0 无此接口，详见 [api-conventions.md](api-conventions.md) |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | IThermalInterface.RegisterFanCallback（注册入口，@since 4.0）；ThermalTypes 数据结构 |
| 下游影响 | 上报风扇故障/转速供 thermal_manager 风扇控制与告警决策 |
| 平级关联 | IThermalCallback（热数据回调，结构相同，数据语义不同——一个关注温度、一个关注风扇） |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `v1_1/IFanCallback.idl`（仅 v1_1） |
| 实现入口 | 待核实（源码仓不含 proxy/stub 实现，由 hdi-gen 构建期生成至 out/） |
| IPC接口码/协议 | 待核实（hdi-gen 生成） |
| 测试参考 | 待核实（本仓无测试用例） |

## 版本演进（v1_0 → v1_1）

| 版本 | 接口族 | 变更 |
|---|---|---|
| v1_0（@version 1.0，@since 3.1） | IThermalInterface | SetCpuFreq、SetGpuFreq、SetBatteryCurrent、GetThermalZoneInfo、Register、Unregister（共 6 方法） |
| v1_0 | IThermalCallback | OnThermalDataEvent |
| v1_0 | ThermalTypes | ThermalZoneInfo、HdfThermalCallbackInfo |
| v1_1（@version 1.1） | IThermalInterface | 新增 IsolateCpu（@since 4.0）、RegisterFanCallback（@since 4.0）、UnregisterFanCallback（@since 4.0）；v1_0 的 6 方法全部继承保留 |
| v1_1 | IThermalCallback | OnThermalDataEvent（与 v1_0 一致） |
| v1_1 | IFanCallback | 新增回调接口，含 OnFanDataEvent（@since 4.0） |
| v1_1 | ThermalTypes | ThermalZoneInfo、HdfThermalCallbackInfo（与 v1_0 一致） |

> v1_1 为当前激活版本：`bundle.json` 的 build.sub_component 指向 v1_1 目录，inner_kits 仅声明 v1_1 的 libthermal_proxy_1.1、libthermal_stub_1.1、thermal_idl_headers。v1_0 为冻结历史接口集。
