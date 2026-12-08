# drivers_interface_battery 架构说明

> 本文描述静态结构：IDL 版本分层、目录布局、版本演进。运行动态机制见 [battery-Technology.md](battery-Technology.md)，业务背景见 [business-context.md](business-context.md)。
>
> 本仓为 IDL 定义仓，仅含 `.idl` 接口定义文件与 `BUILD.gn`/`bundle.json` 构建元数据。proxy/stub 头文件与源码由 hdi-gen 构建期生成至 `out/`，驱动实现与测试在消费方/驱动仓（如 `drivers/peripheral/battery`），均不在本仓。

## 总体架构

### 分层结构

```plantuml
@startuml
package "IDL 定义仓（本仓） drivers_interface/battery" {
  package "v1_0" {
    [IBatteryInterface.idl\n16 方法] as V10_IF
    [IBatteryCallback.idl\n[callback] 1 方法] as V10_CB
    [Types.idl\n3 enum + BatteryInfo] as V10_T
  }
  package "v1_1" {
    [IBatteryInterface.idl\n17 方法 (+SetChargingLimit)] as V11_IF
    [IBatteryCallback.idl\n同 v1_0] as V11_CB
    [Types.idl\n+ChargingLimitType +ChargingLimit] as V11_T
  }
  package "v1_2" {
    [IBatteryInterface.idl\n21 方法 (+4)] as V12_IF
    [IBatteryCallback.idl\n同 v1_0] as V12_CB
    [Types.idl\n+ChargeType enum] as V12_T
  }
  package "v2_0（bundle.json 唯一构建版本）" {
    [IBatteryInterface.idl\n21 方法（同 v1_2）] as V20_IF
    [IBatteryCallback.idl\n同 v1_0] as V20_CB
    [Types.idl\nBatteryInfo +uevent 字段] as V20_T
  }
}
package "hdi-gen 构建期生成（→ out/）" {
  [battery_proxy.h/.cpp\n客户端代理] as PROXY
  [battery_stub.h/.cpp\n服务端桩] as STUB
  [battery_interface_code.h\nIPC 码值] as CODE
  [Types.h / BatteryInfo.h\nC++ 类型头] as TYPES_H
}
package "消费方（不在本仓）" {
  [drivers/peripheral/battery\n驱动实现（继承 stub）] as DRV
  [powermgr_battery_manager\n框架消费侧（使用 proxy）] as FWK
}

V20_IF ..> PROXY : hdi-gen 生成
V20_IF ..> STUB : hdi-gen 生成
V20_IF ..> CODE : hdi-gen 生成
V20_T ..> TYPES_H : hdi-gen 生成
PROXY <-- FWK
STUB <-- DRV
@enduml
```

要点：

- **全量复制演进**：battery 的 4 个版本均不使用 `extends` 继承，每个版本重新声明完整接口（`package ohos.hdi.battery.vX_Y`），通过逐版本追加方法实现演进。这与 power v1_3/v1_4 的 `extends` 模式不同。
- **bundle.json 唯一构建入口**：`sub_component` 仅列出 `//drivers/interface/battery/v2_0:battery_idl_target`（bundle.json:33），v1_0/v1_1/v1_2 虽有独立 `BUILD.gn` 可被外部引用，但不参与本部件默认构建。
- **inner_kits 三件套**：导出 `libbattery_proxy_2.0`、`libbattery_stub_2.0`、`battery_idl_headers`（bundle.json:38-61），均指向 v2_0。

### 目录结构

| 路径（相对 battery/） | 职责 |
|---|---|
| `bundle.json` | 部件元数据：name=`@ohos/drivers_interface_battery`、subsystem=`hdf`、version=3.2、deps=[ipc, hdf_core, hilog, c_utils, bounds_checking_function]、sub_component 仅 v2_0 |
| `v1_0/` | 初版 IDL（@since 3.1）：IBatteryInterface.idl（16 方法）、IBatteryCallback.idl、Types.idl（3 enum + BatteryInfo）、BUILD.gn |
| `v1_1/` | 充电限值扩展（@since 3.2）：IBatteryInterface +SetChargingLimit、Types +ChargingLimitType +ChargingLimit |
| `v1_2/` | 充电类型与配置扩展：IBatteryInterface +GetChargeType/@since 4.0、+SetBatteryConfig/GetBatteryConfig/IsBatteryConfigSupported/@since 4.1、Types +ChargeType |
| `v2_0/` | 当前构建版本：BatteryInfo 新增 `uevent` 字段；BUILD.gn 增 `sequenceable_ext_deps` 与 `LOG_DOMAIN=0xD002923` |

构建元数据：`interface.gni`（仓根）封装 `hdi()` 模板，按 `is_standard_system`/`is_small_system`/`is_mini_system` 分流；标准系统走 `//drivers/hdf_core/adapter/uhdf2/hdi.gni` 的 `hdi` 模板（interface.gni:14-22）。

## 关键数据结构

### BatteryInfo 演进

| 字段 | v1_0 | v1_1 | v1_2 | v2_0 | 说明 |
|---|:---:|:---:|:---:|:---:|---|
| capacity | ✓ | ✓ | ✓ | ✓ | 电池百分比 |
| voltage | ✓ | ✓ | ✓ | ✓ | 电压（μV） |
| temperature | ✓ | ✓ | ✓ | ✓ | 温度（0.1℃） |
| healthState | ✓ | ✓ | ✓ | ✓ | 健康状态（int 存 BatteryHealthState 值） |
| pluggedType | ✓ | ✓ | ✓ | ✓ | 充电设备类型 |
| pluggedMaxCurrent | ✓ | ✓ | ✓ | ✓ | 最大充电电流 |
| pluggedMaxVoltage | ✓ | ✓ | ✓ | ✓ | 最大充电电压 |
| chargeState | ✓ | ✓ | ✓ | ✓ | 充电状态 |
| chargeCounter | ✓ | ✓ | ✓ | ✓ | 充电次数 |
| totalEnergy | ✓ | ✓ | ✓ | ✓ | 总容量（mA） |
| curAverage | ✓ | ✓ | ✓ | ✓ | 平均电流（mA） |
| curNow | ✓ | ✓ | ✓ | ✓ | 实时电流（mA） |
| remainEnergy | ✓ | ✓ | ✓ | ✓ | 剩余容量（mA） |
| present | ✓ | ✓ | ✓ | ✓ | 是否支持/在场（byte） |
| technology | ✓ | ✓ | ✓ | ✓ | 电池技术（String） |
| uevent | — | — | — | ✓ | **v2_0 新增**：Uevent 名称（String） |

> BatteryInfo 在 IDL 中以 `struct` 声明（非 `sequenceable`），由 hdi-gen 生成对应的 C++ 结构体与序列化代码至 `out/`。

### 枚举类型总览

| 枚举 | 引入版本 | 值数 | 定义文件 |
|---|---|---|---|
| BatteryHealthState | v1_0 | 7（UNKNOWN=0 … RESERVED） | 各版本 Types.idl |
| BatteryChargeState | v1_0 | 5（NONE=0 … RESERVED） | 各版本 Types.idl |
| BatteryPluggedType | v1_0 | 5（NONE=0 … BUTT） | 各版本 Types.idl |
| ChargingLimitType | v1_1 | 2（TYPE_CURRENT=0, TYPE_VOLTAGE） | v1_1+ Types.idl |
| ChargeType | v1_2 | 7（NONE=0 … WIRELESS_SUPER_QUICK） | v1_2+ Types.idl |

## 版本演进图

```plantuml
@startuml
digraph battery_versions {
  rankdir=LR;
  node [shape=box, style=filled, fillcolor=lightblue];

  V10 [label="v1_0\n@since 3.1\n16 方法\n3 enum + BatteryInfo(15字段)"];
  V11 [label="v1_1\n@since 3.2\n17 方法 (+SetChargingLimit)\n+ChargingLimitType +ChargingLimit"];
  V12 [label="v1_2\n@since 3.2/4.0/4.1\n21 方法 (+4)\n+ChargeType enum"];
  V20 [label="v2_0（当前构建版本）\n21 方法（同 v1_2）\nBatteryInfo +uevent 字段\n+LOG_DOMAIN +sequenceable_ext_deps"];

  V10 -> V11 [label="全量复制+追加"];
  V11 -> V12 [label="全量复制+追加"];
  V12 -> V20 [label="全量复制+BatteryInfo 扩字段"];

  note [shape=note, label="bundle.json sub_component\n仅构建 v2_0\nv1_0/v1_1/v1_2 保留 BUILD.gn\n可被外部引用但不默认构建", fillcolor=lightyellow];
  V20 -> note [style=dashed, arrowhead=none];
}
@enduml
```

版本演进要点：

- **无 extends 继承**：4 个版本各自独立声明 `interface IBatteryInterface`，方法集为超集复制（v1_0 的 16 个方法在 v1_1/v1_2/v2_0 中逐字重现）。这与 power 部件 v1_3 起 `extends` 的方式形成对比。
- **方法追加节点**：v1_1 追加 `SetChargingLimit`（@since 3.2）；v1_2 追加 `GetChargeType`（@since 4.0）与 `SetBatteryConfig`/`GetBatteryConfig`/`IsBatteryConfigSupported`（@since 4.1）；v2_0 方法集与 v1_2 完全一致。
- **类型演进**：v1_1 新增 `ChargingLimitType` + `ChargingLimit`；v1_2 新增 `ChargeType`；v2_0 在 `BatteryInfo` 末尾追加 `uevent` 字段（Types.idl:140）——这是唯一一次 struct 字段级扩展。
- **BUILD.gn 差异**：v1_0/v1_1/v1_2 的 BUILD.gn 结构一致（`hdi("battery")` + 3 sources + cpp）；v2_0 额外引入 `sequenceable_ext_deps = ["bounds_checking_function:libsec_shared"]`（v2_0/BUILD.gn:29）与 `defines = ["LOG_DOMAIN=0xD002923"]`（:33）。
