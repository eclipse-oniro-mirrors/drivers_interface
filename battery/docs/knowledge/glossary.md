# drivers_interface_battery 术语表

> 按拼音/字母排序。首次接触某个术语时先查此表，再按"读取"栏深入。
>
> 本仓为 IDL 定义仓，术语聚焦接口定义层面；proxy/stub/错误码/测试/驱动实现相关术语标注"由 hdi-gen 生成"或"在消费方/驱动仓"。

## 接口术语

| 术语 | 英文/标识符 | 含义 | 读取 |
|---|---|---|---|
| 充电类型 | ChargeType | 充电器类型枚举（有线普通/快充/超级快充、无线普通/快充/超级快充），v1_2 引入 | v1_2/Types.idl:171-187 |
| 充电限值 | ChargingLimit | 充电电流/电压限值结构体（type + protocol + value），v1_1 引入 | v1_1/Types.idl:159-164 |
| 充电限值类型 | ChargingLimitType | 限值类型枚举（TYPE_CURRENT=0, TYPE_VOLTAGE），v1_1 引入 | v1_1/Types.idl:146-152 |
| 充电状态 | BatteryChargeState | 充电状态枚举（NONE/ENABLE/DISABLE/FULL/RESERVED） | v1_0/Types.idl:70-82 |
| 电池健康状态 | BatteryHealthState | 电池健康枚举（UNKNOWN/GOOD/OVERHEAT/OVERVOLTAGE/COLD/DEAD/RESERVED） | v1_0/Types.idl:47-63 |
| 电池信息 | BatteryInfo | 电池全量信息结构体，v1_0 有 15 字段，v2_0 扩至 16 字段（+uevent） | v1_0/Types.idl:108-139、v2_0/Types.idl:108-141 |
| 充电设备类型 | BatteryPluggedType | 充电器接入类型枚举（NONE/AC/USB/WIRELESS/BUTT） | v1_0/Types.idl:89-101 |
| 电池信息回调 | IBatteryCallback | 电池信息变化回调接口，`[callback]` 声明，唯一方法 `Update` | v1_0/IBatteryCallback.idl:53-66 |
| 电池主接口 | IBatteryInterface | 电池 HDI 主接口，方法数随版本递增（16→17→21→21） | v1_0/IBatteryInterface.idl:52 |
| 场景化充电配置 | SetBatteryConfig/GetBatteryConfig | 按 sceneName 设置/获取充电配置值，v1_2 引入（@since 4.1） | v1_2/IBatteryInterface.idl:265-291 |

## 类型标识表

| 类型 | 种类 | 定义位置 | 引入版本 | 说明 |
|---|---|---|---|---|
| `BatteryHealthState` | enum | Types.idl | v1_0 | 7 值：UNKNOWN=0, GOOD=1, OVERHEAT=2, OVERVOLTAGE=3, COLD=4, DEAD=5, RESERVED=6 |
| `BatteryChargeState` | enum | Types.idl | v1_0 | 5 值：NONE=0, ENABLE=1, DISABLE=2, FULL=3, RESERVED=4 |
| `BatteryPluggedType` | enum | Types.idl | v1_0 | 5 值：NONE=0, AC=1, USB=2, WIRELESS=3, BUTT=4 |
| `BatteryInfo` | struct | Types.idl | v1_0 | v1_0/v1_1/v1_2: 15 字段；v2_0: 16 字段（+uevent）。字段为 int/String/byte 混合 |
| `ChargingLimitType` | enum | Types.idl | v1_1 | 2 值：TYPE_CURRENT=0, TYPE_VOLTAGE=1 |
| `ChargingLimit` | struct | Types.idl | v1_1 | 3 字段：type(enum), protocol(String), value(int) |
| `ChargeType` | enum | Types.idl | v1_2 | 7 值：NONE=0, WIRED_NORMAL=1, WIRED_QUICK=2, WIRED_SUPER_QUICK=3, WIRELESS_NORMAL=4, WIRELESS_QUICK=5, WIRELESS_SUPER_QUICK=6 |
| `IBatteryInterface` | interface | IBatteryInterface.idl | v1_0 | 主接口；v1_0=16 方法, v1_1=17, v1_2/v2_0=21 |
| `IBatteryCallback` | [callback] interface | IBatteryCallback.idl | v1_0 | 回调接口；1 方法 `Update`；4 版本签名一致 |

## 版本与配置表

| 版本 | 目录 | 包名 | @since | 方法数 | bundle.json 构建 | inner_kits 导出 | LOG_DOMAIN | sequenceable_ext_deps |
|---|---|---|---|---|---|---|---|---|
| v1_0 | `v1_0/` | `ohos.hdi.battery.v1_0` | 3.1 | 16 | 否（BUILD.gn 保留） | 否 | 无 | 无 |
| v1_1 | `v1_1/` | `ohos.hdi.battery.v1_1` | 3.2 | 17 | 否（BUILD.gn 保留） | 否 | 无 | 无 |
| v1_2 | `v1_2/` | `ohos.hdi.battery.v1_2` | 3.2 | 20 | 否（BUILD.gn 保留） | 否 | 无 | 无 |
| v2_0 | `v2_0/` | `ohos.hdi.battery.v2_0` | 3.2 | 20 | **是**（sub_component 唯一） | proxy_2.0 / stub_2.0 / idl_headers | `0xD002923` | `bounds_checking_function:libsec_shared` |

### bundle.json 关键配置

| 字段 | 值 | 读取 |
|---|---|---|
| name | `@ohos/drivers_interface_battery` | bundle.json:2 |
| version | 3.2 | bundle.json:4 |
| subsystem | hdf | bundle.json:14 |
| adapted_system_type | small, standard | bundle.json:15-18 |
| rom / ram | 675KB / 1024KB | bundle.json:19-20 |
| deps.components | ipc, hdf_core, hilog, c_utils, bounds_checking_function | bundle.json:22-28 |
| sub_component | `//drivers/interface/battery/v2_0:battery_idl_target` | bundle.json:33 |
| inner_kits | libbattery_proxy_2.0, libbattery_stub_2.0, battery_idl_headers | bundle.json:37-61 |

### 各版本方法清单

| 方法 | v1_0 | v1_1 | v1_2 | v2_0 | @since |
|---|:---:|:---:|:---:|:---:|---|
| Register | ✓ | ✓ | ✓ | ✓ | 3.1 |
| UnRegister | ✓ | ✓ | ✓ | ✓ | 3.1 |
| ChangePath | ✓ | ✓ | ✓ | ✓ | 3.1 |
| GetCapacity | ✓ | ✓ | ✓ | ✓ | 3.1 |
| GetVoltage | ✓ | ✓ | ✓ | ✓ | 3.1 |
| GetTemperature | ✓ | ✓ | ✓ | ✓ | 3.1 |
| GetHealthState | ✓ | ✓ | ✓ | ✓ | 3.1 |
| GetPluggedType | ✓ | ✓ | ✓ | ✓ | 3.1 |
| GetChargeState | ✓ | ✓ | ✓ | ✓ | 3.1 |
| GetPresent | ✓ | ✓ | ✓ | ✓ | 3.1 |
| GetTechnology | ✓ | ✓ | ✓ | ✓ | 3.1 |
| GetTotalEnergy | ✓ | ✓ | ✓ | ✓ | 3.1 |
| GetCurrentAverage | ✓ | ✓ | ✓ | ✓ | 3.1 |
| GetCurrentNow | ✓ | ✓ | ✓ | ✓ | 3.1 |
| GetRemainEnergy | ✓ | ✓ | ✓ | ✓ | 3.1 |
| GetBatteryInfo | ✓ | ✓ | ✓ | ✓ | 3.1 |
| SetChargingLimit | — | ✓ | ✓ | ✓ | 3.2 |
| GetChargeType | — | — | ✓ | ✓ | 4.0 |
| SetBatteryConfig | — | — | ✓ | ✓ | 4.1 |
| GetBatteryConfig | — | — | ✓ | ✓ | 4.1 |
| IsBatteryConfigSupported | — | — | ✓ | ✓ | 4.1 |

相关机制展开见 [battery-Technology.md](battery-Technology.md)；类型实体详解见 [battery-Entity.md](battery-Entity.md)。
