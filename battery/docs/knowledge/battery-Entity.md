# drivers_interface_battery 实体清单

> 每个实体按"职责 → 代码位置 → 数据结构 → 接口 → 版本演进"展开，行号基于当前主干（git: 9b449715）。总览见 [architecture.md](architecture.md)；跨实体运行机制见 [battery-Technology.md](battery-Technology.md)。
>
> 本仓为 IDL 定义仓，"实体"指 IDL 中定义的接口与数据类型，非运行时对象。proxy/stub 由 hdi-gen 构建期生成至 out/。

## 实体一：IBatteryInterface（电池主接口）

### 职责与能力
电池 HDI 主接口，定义电池信息查询、订阅注册/注销、充电控制与场景化配置的全部方法。消费方（电池框架）通过 proxy 调用，驱动侧通过 stub 实现。方法集随版本递增（v1_0=16 → v1_1=17 → v1_2/v2_0=21），采用全量复制演进（无 extends）。

### 代码位置
| 版本 | 文件 | 方法数 |
|---|---|---|
| v1_0 | v1_0/IBatteryInterface.idl:52-231 | 16 |
| v1_1 | v1_1/IBatteryInterface.idl:52-242 | 17 |
| v1_2 | v1_2/IBatteryInterface.idl:52-292 | 21 |
| v2_0 | v2_0/IBatteryInterface.idl:52-292 | 21 |

### 数据结构
无内部状态（纯接口声明）；方法参数引用 `Types.idl` 中的 enum/struct 与 `IBatteryCallback` 回调接口。

### 接口清单（按功能分组）

**订阅管理**：
- `Register([in] IBatteryCallback event)` — 注册电池信息变化回调（:62）
- `UnRegister()` — 注销回调（:71）

**路径配置**：
- `ChangePath([in] String path)` — 设置电池信息节点路径（:82）

**原子查询**（12 个，均 `[out]` 返回）：
- `GetCapacity` → int（百分比，:93）
- `GetVoltage` → int（电压 μV，:104）
- `GetTemperature` → int（温度 0.1℃，:115）
- `GetHealthState` → enum BatteryHealthState（:127）
- `GetPluggedType` → enum BatteryPluggedType（:139）
- `GetChargeState` → enum BatteryChargeState（:151）
- `GetPresent` → boolean（是否在场，:163）
- `GetTechnology` → String（电池技术，:174）
- `GetTotalEnergy` → int（总容量 mA，:185）
- `GetCurrentAverage` → int（平均电流 mA，:196）
- `GetCurrentNow` → int（实时电流 mA，:207）
- `GetRemainEnergy` → int（剩余容量 mA，:218）

**聚合查询**：
- `GetBatteryInfo([out] struct BatteryInfo info)` — 一次性返回全部电池信息（:230）

**充电控制**（v1_1+）：
- `SetChargingLimit([in] struct ChargingLimit[] chargingLimit)` — 设置充电电流/电压限值（v1_1:241）

**充电类型与场景配置**（v1_2+）：
- `GetChargeType([out] enum ChargeType type)` — 查询充电器类型（v1_2:252，@since 4.0）
- `SetBatteryConfig([in] String sceneName, [in] String value)` — 按场景名设置充电配置（v1_2:265，@since 4.1）
- `GetBatteryConfig([in] String sceneName, [out] String value)` — 按场景名获取配置（v1_2:278，@since 4.1）
- `IsBatteryConfigSupported([in] String sceneName, [out] boolean value)` — 查询场景配置是否支持（v1_2:291，@since 4.1）

### 版本演进
- v1_0→v1_1：追加 `SetChargingLimit`（+1 方法），引入充电限值控制能力。
- v1_1→v1_2：追加 `GetChargeType`/`SetBatteryConfig`/`GetBatteryConfig`/`IsBatteryConfigSupported`（+4 方法），引入充电类型查询与场景化配置。
- v1_2→v2_0：方法集无变化，仅 `BatteryInfo` 结构体扩展 `uevent` 字段。

## 实体二：IBatteryCallback（电池信息变化回调接口）

### 职责与能力
`[callback]` 接口，由消费方（电池框架）实现，驱动侧在电池信息变化时通过该回调主动推送 `BatteryInfo`。4 个版本签名完全一致，无演进。

### 代码位置
| 版本 | 文件 |
|---|---|
| v1_0 | v1_0/IBatteryCallback.idl:53-66 |
| v1_1 | v1_1/IBatteryCallback.idl:53-66 |
| v1_2 | v1_2/IBatteryCallback.idl:53-66 |
| v2_0 | v2_0/IBatteryCallback.idl:53-66 |

### 数据结构
无内部状态；回调参数引用 `BatteryInfo` 结构体。

### 接口清单
- `Update([in] struct BatteryInfo event)` — 电池信息变化回调，推送完整 BatteryInfo（:65）

### 版本演进
4 版本完全一致，无变化。回调参数 `BatteryInfo` 在 v2_0 新增 `uevent` 字段，但回调方法签名不变（struct 字段追加对 IPC 序列化向后兼容）。

## 实体三：BatteryInfo（电池全量信息结构体）

### 职责与能力
电池信息聚合结构体，作为 `GetBatteryInfo` 的返回值与 `IBatteryCallback::Update` 的回调参数，是 battery HDI 的核心数据载体。包含容量、电压、温度、健康状态、充电状态、电流等全部电池实时信息。

### 代码位置
| 版本 | 文件 | 行号 | 字段数 |
|---|---|---|---|
| v1_0 | v1_0/Types.idl | :108-139 | 15 |
| v1_1 | v1_1/Types.idl | :108-139 | 15 |
| v1_2 | v1_2/Types.idl | :108-139 | 15 |
| v2_0 | v2_0/Types.idl | :108-141 | 16（+uevent） |

### 数据结构

| 字段 | 类型 | 单位/语义 | v1_0 | v1_1 | v1_2 | v2_0 |
|---|---|---|:---:|:---:|:---:|:---:|
| capacity | int | 百分比 | ✓ | ✓ | ✓ | ✓ |
| voltage | int | 微伏（μV） | ✓ | ✓ | ✓ | ✓ |
| temperature | int | 0.1℃ | ✓ | ✓ | ✓ | ✓ |
| healthState | int | BatteryHealthState 枚举值 | ✓ | ✓ | ✓ | ✓ |
| pluggedType | int | BatteryPluggedType 枚举值 | ✓ | ✓ | ✓ | ✓ |
| pluggedMaxCurrent | int | 最大充电电流 | ✓ | ✓ | ✓ | ✓ |
| pluggedMaxVoltage | int | 最大充电电压 | ✓ | ✓ | ✓ | ✓ |
| chargeState | int | BatteryChargeState 枚举值 | ✓ | ✓ | ✓ | ✓ |
| chargeCounter | int | 充电次数 | ✓ | ✓ | ✓ | ✓ |
| totalEnergy | int | 总容量（mA） | ✓ | ✓ | ✓ | ✓ |
| curAverage | int | 平均电流（mA） | ✓ | ✓ | ✓ | ✓ |
| curNow | int | 实时电流（mA） | ✓ | ✓ | ✓ | ✓ |
| remainEnergy | int | 剩余容量（mA） | ✓ | ✓ | ✓ | ✓ |
| present | byte | 是否支持/在场 | ✓ | ✓ | ✓ | ✓ |
| technology | String | 电池技术 | ✓ | ✓ | ✓ | ✓ |
| uevent | String | Uevent 名称 | — | — | — | ✓ |

### 接口清单
纯数据结构，无方法。

### 版本演进
- v1_0→v1_2：15 字段不变。
- v2_0：末尾追加 `String uevent`（v2_0/Types.idl:140），为上层提供 uevent 原始名称。追加位置在末尾，向后兼容。
- 注意：`healthState`/`pluggedType`/`chargeState` 在 struct 中声明为 `int` 而非 `enum`（v1_0/Types.idl:116-124），但对应方法 `GetHealthState` 等返回 `enum` 类型（v1_0/IBatteryInterface.idl:127）。消费方需注意 struct 中为 int 值，需自行映射枚举语义。

## 实体四：BatteryHealthState（电池健康状态枚举）

### 职责与能力
枚举电池健康状态，作为 `GetHealthState` 的返回类型与 `BatteryInfo.healthState` 字段的语义参照。

### 代码位置
各版本 Types.idl（v1_0:47-63、v1_1:47-63、v1_2:47-63、v2_0:47-63）。

### 数据结构
| 枚举值 | 数值 | 语义 |
|---|---|---|
| BATTERY_HEALTH_UNKNOWN | 0 | 未知状态 |
| BATTERY_HEALTH_GOOD | 1 | 正常状态 |
| BATTERY_HEALTH_OVERHEAT | 2 | 过热状态 |
| BATTERY_HEALTH_OVERVOLTAGE | 3 | 过压状态 |
| BATTERY_HEALTH_COLD | 4 | 冷态 |
| BATTERY_HEALTH_DEAD | 5 | 耗尽状态 |
| BATTERY_HEALTH_RESERVED | 6 | 保留值 |

### 版本演进
4 版本完全一致，无变化。

## 实体五：BatteryChargeState（充电状态枚举）

### 职责与能力
枚举充电状态，作为 `GetChargeState` 返回类型与 `BatteryInfo.chargeState` 字段的语义参照。

### 代码位置
各版本 Types.idl（v1_0:70-82）。

### 数据结构
| 枚举值 | 数值 | 语义 |
|---|---|---|
| CHARGE_STATE_NONE | 0 | 未知状态 |
| CHARGE_STATE_ENABLE | 1 | 充电启用 |
| CHARGE_STATE_DISABLE | 2 | 充电禁用 |
| CHARGE_STATE_FULL | 3 | 电池充满 |
| CHARGE_STATE_RESERVED | 4 | 保留值 |

### 版本演进
4 版本完全一致，无变化。

## 实体六：BatteryPluggedType（充电设备类型枚举）

### 职责与能力
枚举充电器接入类型，作为 `GetPluggedType` 返回类型与 `BatteryInfo.pluggedType` 字段的语义参照。

### 代码位置
各版本 Types.idl（v1_0:89-101）。

### 数据结构
| 枚举值 | 数值 | 语义 |
|---|---|---|
| PLUGGED_TYPE_NONE | 0 | 未知类型 |
| PLUGGED_TYPE_AC | 1 | AC 充电器 |
| PLUGGED_TYPE_USB | 2 | USB 充电器 |
| PLUGGED_TYPE_WIRELESS | 3 | 无线充电器 |
| PLUGGED_TYPE_BUTT | 4 | 保留（BUTT） |

### 版本演进
4 版本完全一致。注意 v1_1/v1_2/v2_0 的 `@since` 标注为 3.2（v1_1/Types.idl:87），但 v1_0 已存在该枚举（@since 3.1），此为版本头注释的历史标注差异。

## 实体七：ChargingLimit / ChargingLimitType（充电限值，v1_1+）

### 职责与能力
`SetChargingLimit` 方法的参数类型，定义充电电流或电压限值。`ChargingLimitType` 区分限值类型，`ChargingLimit` 携带限值类型、协议名与限值数值。支持数组传入（`struct ChargingLimit[]`），可一次设置多个协议的限值。

### 代码位置
v1_1+/Types.idl（v1_1:146-164、v1_2:146-164、v2_0:148-166）。

### 数据结构
**ChargingLimitType**（enum）：
| 枚举值 | 数值 | 语义 |
|---|---|---|
| TYPE_CURRENT | 0 | 限充电电流 |
| TYPE_VOLTAGE | 1 | 限充电电压 |

**ChargingLimit**（struct）：
| 字段 | 类型 | 语义 |
|---|---|---|
| type | enum ChargingLimitType | 限值类型 |
| protocol | String | 充电协议名 |
| value | int | 限值数值 |

### 版本演进
v1_1 引入，v1_2/v2_0 无变化。典型消费方为温控服务（thermal_manager 的充电限流动作）。

## 实体八：ChargeType（充电器类型枚举，v1_2+）

### 职责与能力
枚举充电器类型（有线/无线 × 普通/快充/超级快充），作为 `GetChargeType` 方法的返回类型。v1_2 引入（@since 4.0），支撑智能充电场景区分。

### 代码位置
v1_2+/Types.idl（v1_2:171-187、v2_0:173-189）。

### 数据结构
| 枚举值 | 数值 | 语义 |
|---|---|---|
| CHARGE_TYPE_NONE | 0 | 未知类型 |
| CHARGE_TYPE_WIRED_NORMAL | 1 | 有线普通充电 |
| CHARGE_TYPE_WIRED_QUICK | 2 | 有线快充 |
| CHARGE_TYPE_WIRED_SUPER_QUICK | 3 | 有线超级快充 |
| CHARGE_TYPE_WIRELESS_NORMAL | 4 | 无线普通充电 |
| CHARGE_TYPE_WIRELESS_QUICK | 5 | 无线快充 |
| CHARGE_TYPE_WIRELESS_SUPER_QUICK | 6 | 无线超级快充 |

### 版本演进
v1_2 引入，v2_0 无变化。注意源码注释 `Wireless supeer quick type` 存在拼写错误（v1_2/Types.idl:186），为源码原始状态。
