# drivers_interface_battery 业务上下文

> 面向新成员：读本文即可理解 battery HDI 接口为什么存在、为谁服务、解决什么问题。技术实现细节见 [architecture.md](architecture.md)，实体与机制详解见 [battery-Entity.md](battery-Entity.md) 与 [battery-Technology.md](battery-Technology.md)。
>
> 本仓为 IDL 定义仓，不含驱动实现与框架消费代码；以下消费方描述基于 IDL 接口契约推断，具体实现细节待核实（在消费方/驱动仓）。

## 业务定位

drivers_interface_battery 是 OpenHarmony HDF（Hardware Driver Foundation）子系统下的电池设备驱动接口定义部件，部件名 `drivers_interface_battery`，归属 `hdf` 子系统（bundle.json:13-14）。它定义了电池信息查询、订阅与充电控制的 HDI（Hardware Driver Interface）接口契约，为上层电池框架服务（powermgr_battery_manager）与底层电池驱动（drivers/peripheral/battery）之间提供版本化的接口层。

系统适配类型为 small + standard（bundle.json:15-18），ROM 675KB、RAM 1024KB（:19-20）。部件版本 3.2（:4）。

核心价值三件：

1. **电池信息查询**：提供 `GetCapacity`/`GetVoltage`/`GetTemperature`/`GetHealthState`/`GetPluggedType`/`GetChargeState`/`GetTechnology` 等原子查询接口，以及一次性获取全部信息的 `GetBatteryInfo`（v1_0/IBatteryInterface.idl:52-231）。消费方按需轮询或聚合获取。
2. **电池信息订阅**：通过 `Register([in] IBatteryCallback)` 注册回调对象，驱动侧在电池信息变化时主动推送 `Update([in] struct BatteryInfo event)`（v1_0/IBatteryCallback.idl:53-66），避免上层轮询。
3. **充电控制**：v1_1 起提供 `SetChargingLimit`（电流/电压限值，按 protocol 区分），v1_2 起提供 `GetChargeType`（充电类型查询）与 `SetBatteryConfig`/`GetBatteryConfig`/`IsBatteryConfigSupported`（场景化充电配置），支撑智能充电与温控联动（v1_1/IBatteryInterface.idl:241、v1_2/IBatteryInterface.idl:252-291）。

## 接口消费方

| 消费方角色 | 方向 | 使用的 IDL 元素 | 位置（不在本仓） |
|---|---|---|---|
| 电池驱动实现侧 | 实现 stub | `IBatteryInterface`（服务端实现）、`IBatteryCallback`（回调触发方） | drivers/peripheral/battery（待核实） |
| 电池框架消费侧 | 使用 proxy | `IBatteryInterface`（客户端调用查询/控制）、`IBatteryCallback`（回调接收方） | powermgr_battery_manager（待核实） |
| 温控服务联动 | 使用 proxy | `SetChargingLimit`（温控限流限压动作）、`SetBatteryCurrent`（thermal HDI 间接） | powermgr_thermal_manager（sa_profile 声明 `libbattery_proxy_2.0.z.so`） |
| HDF 框架 | 构建期 | hdi-gen 读取 `.idl` 生成 proxy/stub/IPC code | out/ 生成产物 |

> 注：powermgr_thermal_manager 的 sa_profile/3303.json 中声明 `libbattery_proxy_2.0.z.so` 为 min_hdi_proxy_version 之一（thermal_manager 仓内），说明温控限流动作通过 battery HDI v2_0 proxy 下发。具体调用链路在 thermal_manager 仓，待核实。

## 核心业务流程

### 电池信息查询流程

```plantuml
@startuml
participant FWK as "电池框架\n(powermgr_battery_manager)"
participant PROXY as "IBatteryInterface Proxy\n(hdi-gen 生成)"
participant DRV as "电池驱动\n(drivers/peripheral/battery)"

FWK -> PROXY: GetBatteryInfo()
PROXY -> DRV: IPC: GetBatteryInfo
DRV -> DRV: 读取 sysfs / 充电 IC
DRV -> PROXY: BatteryInfo{capacity, voltage, ...}
PROXY -> FWK: 返回 BatteryInfo
@enduml
```

### 电池信息订阅流程

```plantuml
@startuml
participant FWK as "电池框架"
participant PROXY as "IBatteryInterface Proxy"
participant DRV as "电池驱动"

FWK -> PROXY: Register(IBatteryCallback)
PROXY -> DRV: IPC: Register(callback proxy)
note right of DRV: 驱动侧持有 callback proxy

DRV -> DRV: 电池信息变化\n(sysfs uevent / 轮询)
DRV -> PROXY: callback.Update(BatteryInfo)
PROXY -> FWK: IBatteryCallback::Update(BatteryInfo)

FWK -> PROXY: UnRegister()
PROXY -> DRV: IPC: UnRegister
@enduml
```

### 充电限值控制流程（v1_1+）

```plantuml
@startuml
participant THERMAL as "温控服务\n(thermal_manager)"
participant PROXY as "IBatteryInterface Proxy\n(v2_0)"
participant DRV as "电池驱动"

THERMAL -> PROXY: SetChargingLimit(ChargingLimit[])
note right of THERMAL: ChargingLimit{type, protocol, value}\ntype=TYPE_CURRENT/TYPE_VOLTAGE
PROXY -> DRV: IPC: SetChargingLimit
DRV -> DRV: 按协议写入充电 IC 限值节点
DRV -> PROXY: HDF_SUCCESS
@enduml
```

## 版本演进流程

| 版本 | @since | 新增方法 | 新增类型 | 构建状态 |
|---|---|---|---|---|
| v1_0 | 3.1 | 16 方法（基础查询+订阅+ChangePath） | BatteryHealthState, BatteryChargeState, BatteryPluggedType, BatteryInfo(15字段) | 保留 BUILD.gn，不在 bundle.json sub_component |
| v1_1 | 3.2 | +SetChargingLimit | +ChargingLimitType, +ChargingLimit | 保留 BUILD.gn，不在 bundle.json sub_component |
| v1_2 | 3.2/4.0/4.1 | +GetChargeType(4.0), +SetBatteryConfig/GetBatteryConfig/IsBatteryConfigSupported(4.1) | +ChargeType | 保留 BUILD.gn，不在 bundle.json sub_component |
| v2_0 | 3.2 | （方法集同 v1_2） | BatteryInfo +uevent 字段 | **bundle.json 唯一构建版本** |

演进脉络（从 IDL 结构推断，非承诺）：

- **查询→控制→场景化**：v1_0 纯查询订阅；v1_1 引入充电限值控制（配合温控限流）；v1_2 引入充电类型与场景化配置（SetBatteryConfig 按 sceneName 设值），标志充电管理从单一限值走向场景驱动。
- **BatteryInfo 字段扩展**：v2_0 是唯一一次 struct 字段级变更——追加 `uevent`（Types.idl:140），为上层提供 uevent 原始名称，支撑更精细的设备识别。该变更为向后兼容追加（旧字段不变）。
- **BUILD.gn 成熟化**：v2_0 首次引入 `sequenceable_ext_deps`（bounds_checking_function 安全函数库依赖）与 `LOG_DOMAIN` 日志域定义，与 power v1_0/v1_2/v1_3 的做法对齐。

## 演进方向

从 IDL 版本结构可见的演进脉络（非承诺，仅现状推断）：

- **全量复制到 extends 的迁移未发生**：battery 4 版本均为全量复制，不像 power 部件 v1_3 起采用 `extends`。若后续新增版本，建议评估是否切换 extends 以减少复制维护成本。
- **场景化充电配置**：v1_2 的 `SetBatteryConfig`/`GetBatteryConfig` 按 sceneName 驱动，暗示充电策略正从硬编码限值向配置化、场景化演进，具体场景定义待核实（在驱动实现侧）。
- **版本保留策略**：v1_0/v1_1/v1_2 虽不在 bundle.json sub_component，但 BUILD.gn 保留且可独立构建（被消费方按版本号引用 proxy/stub），体现 HDI 版本向后兼容的长期保留约定。
