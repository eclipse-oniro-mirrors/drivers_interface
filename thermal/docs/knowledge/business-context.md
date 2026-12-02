# drivers_interface_thermal 业务上下文

> 面向新成员：读本文即可理解 thermal HDI 接口为什么存在、为谁服务、解决什么问题。技术实现细节见 [architecture.md](architecture.md)，实体与机制详解见 [thermal-Entity.md](thermal-Entity.md) 与 [thermal-Technology.md](thermal-Technology.md)。
>
> 本仓为 IDL 定义仓，不含驱动实现与框架消费代码；以下消费方描述基于 IDL 接口契约推断，具体实现细节待核实（在消费方/驱动仓）。

## 业务定位

drivers_interface_thermal 是 OpenHarmony HDF 子系统下的热管理设备驱动接口定义部件，部件名 `drivers_interface_thermal`，归属 `hdf` 子系统（bundle.json:13-14）。它定义了设备温度控制（CPU/GPU 频率限制、充电电流限制、CPU 核隔离）、温度信息查询与订阅、风扇数据回调的 HDI 接口契约，为上层热管理框架服务（powermgr_thermal_manager，SA 3303）与底层热驱动（drivers/peripheral/thermal）之间提供版本化的接口层。

系统适配类型为 small + standard（bundle.json:15-18），ROM 675KB、RAM 1024KB（:19-20）。部件版本 3.2（:4）。

核心价值三件：

1. **温度控制下发**：`SetCpuFreq`/`SetGpuFreq`（CPU/GPU 频率限制）、`SetBatteryCurrent`（充电电流限制）、`IsolateCpu`（CPU 核隔离，v1_1 @since 4.0）——温控服务按档位策略将限值下发到驱动侧，由驱动写入硬件节点（v1_0/IThermalInterface.idl:62-84、v1_1/IThermalInterface.idl:108）。
2. **温度信息查询与订阅**：`GetThermalZoneInfo`（一次性查询全部热区温度）与 `Register`/`Unregister`（注册/注销 `IThermalCallback` 回调，驱动侧主动推送 `OnThermalDataEvent(HdfThermalCallbackInfo)`），实现温度数据的拉取与推送两种模式（v1_0/IThermalInterface.idl:96-117）。
3. **风扇数据回调**：v1_1 引入 `RegisterFanCallback`/`UnregisterFanCallback`（@since 4.0），注册 `IFanCallback` 接收 `OnFanDataEvent`，供温控服务进行风扇故障检测（FanFaultDetect，thermal_manager 仓内，v1_1/IThermalInterface.idl:141-150）。

## 接口消费方

| 消费方角色 | 方向 | 使用的 IDL 元素 | 位置（不在本仓） |
|---|---|---|---|
| 热驱动实现侧 | 实现 stub | `IThermalInterface`（服务端实现）、`IThermalCallback`/`IFanCallback`（回调触发方） | drivers/peripheral/thermal（待核实） |
| 热管理框架消费侧 | 使用 proxy | `IThermalInterface`（客户端调用控制/查询/订阅）、`IThermalCallback`/`IFanCallback`（回调接收方） | powermgr_thermal_manager（SA 3303） |
| HDF 框架 | 构建期 | hdi-gen 读取 `.idl` 生成 proxy/stub/IPC code | out/ 生成产物 |

> 注：powermgr_thermal_manager 的 sa_profile/3303.json 声明 `libthermal_proxy_1.1.z.so` 为 min_hdi_proxy_version（thermal_manager 仓内），说明温控框架消费 v1_1 版本。温控服务的 `ThermalCallback` 继承 `IThermalCallback`（V1_1）、`FanCallback` 继承 `IFanCallback`（V1_1），通过 `RegisterThermalEvent`/`RegisterFanEvent` 静态注册（thermal_manager 仓 thermal_callback.h:26/fan_callback.h:27）。

## 核心业务流程

### 温度上报与控制闭环

```plantuml
@startuml
participant DRV as "HDI thermal 驱动\n(drivers/peripheral/thermal)"
participant CB as "IThermalCallback Proxy\n(驱动侧持有)"
participant FWK as "ThermalService\n(thermal_manager, SA 3303)"
participant PROXY as "IThermalInterface Proxy\n(v1_1)"
participant NODE as "硬件节点\n(CPU/GPU/充电IC)"

DRV -> DRV: 内核 thermal zone 温度变化
DRV -> CB: OnThermalDataEvent(HdfThermalCallbackInfo)
CB -> FWK: 回调送达\n{info: [{type, temp}, ...]}
FWK -> FWK: 档位仲裁 + 策略决策

note right of FWK: 高温时下发限值
FWK -> PROXY: SetCpuFreq(freq)
PROXY -> DRV: IPC: SetCpuFreq
DRV -> NODE: 写 CPU 频率节点

FWK -> PROXY: SetBatteryCurrent(current)
PROXY -> DRV: IPC: SetBatteryCurrent
DRV -> NODE: 写充电电流节点

note right of FWK: 更高温时隔离 CPU 核
FWK -> PROXY: IsolateCpu(num)
PROXY -> DRV: IPC: IsolateCpu
DRV -> NODE: 写 CPU 核隔离节点
@enduml
```

### 风扇故障检测流程（v1_1+）

```plantuml
@startuml
participant DRV as "HDI thermal 驱动"
participant FWK as "ThermalService\n(thermal_manager)"
participant FANCB as "IFanCallback Proxy"
participant FAN as "FanFaultDetect\n(thermal_manager)"

FWK -> DRV: RegisterFanCallback(IFanCallback)
note right of DRV: 驱动侧持有 fan callback proxy

DRV -> DRV: 风扇数据变化
DRV -> FANCB: OnFanDataEvent(HdfThermalCallbackInfo)
FANCB -> FWK: 回调送达
FWK -> FAN: OnFanSensorInfoChanged(data)
FAN -> FAN: CheckFanTooSlow/TooFast\n对照门限配置
note right of FAN: 命中故障\n发 HiSysEvent FAN_FAULT
@enduml
```

> 注：风扇数据通过 `HdfThermalCallbackInfo`（含 `ThermalZoneInfo` 列表）传递，具体风扇转速/温度字段映射待核实（在驱动实现侧）。

## 版本演进流程

| 版本 | @since | 新增方法 | 新增回调 | 类型变更 | 构建状态 |
|---|---|---|---|---|---|
| v1_0 | 3.1 | 6 方法（SetCpuFreq/SetGpuFreq/SetBatteryCurrent/GetThermalZoneInfo/Register/Unregister） | IThermalCallback(OnThermalDataEvent) | ThermalZoneInfo + HdfThermalCallbackInfo | 保留 BUILD.gn，不在 bundle.json sub_component |
| v1_1 | 3.1/4.0 | +3 方法（IsolateCpu/RegisterFanCallback/UnregisterFanCallback，@since 4.0） | +IFanCallback(OnFanDataEvent) | 无变化 | **bundle.json 唯一构建版本** |

演进脉络（从 IDL 结构推断，非承诺）：

- **控制能力扩展**：v1_0 提供基础的 CPU/GPU 频率与充电电流限制；v1_1 追加 `IsolateCpu`（CPU 核隔离），标志温控从频率限制扩展到核级资源隔离，支撑更精细的散热策略。
- **风扇支持引入**：v1_1 新增风扇回调（`IFanCallback` + `RegisterFanCallback`/`UnregisterFanCallback`），针对带风扇设备（如产品 lya）的风扇故障检测需求。风扇数据复用 `HdfThermalCallbackInfo` 结构体，未引入新的风扇专用类型。
- **全量复制模式**：v1_1 不使用 extends，完整重声明 v1_0 的 6 方法 + 新增 3 方法。与 battery 部件一致，与 power v1_3+ 的 extends 模式不同。

## 演进方向

从 IDL 版本结构可见的演进脉络（非承诺，仅现状推断）：

- **类型复用待优化**：`HdfThermalCallbackInfo` 同时承载温度数据与风扇数据，但 `ThermalZoneInfo`（type+temp）并非风扇数据的自然表达（风扇数据包含转速而非温度）。后续版本可能引入风扇专用类型（如 FanInfo struct），待核实。
- **无 extends 迁移**：thermal 当前仅 2 版本且均为全量复制。若后续新增版本，可参考 power v1_3+ 的 extends 模式降低维护成本。
- **v1_0 保留策略**：v1_0 不在 bundle.json sub_component，但 BUILD.gn 保留可被外部引用（`libthermal_proxy_1.0`），体现 HDI 版本向后兼容约定。消费方（thermal_manager）已声明依赖 v1_1（`libthermal_proxy_1.1`）。
