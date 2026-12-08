# drivers_interface_thermal 架构说明

> 本文描述静态结构：IDL 版本分层、目录布局、版本演进。运行动态机制见 [thermal-Technology.md](thermal-Technology.md)，业务背景见 [business-context.md](business-context.md)。
>
> 本仓为 IDL 定义仓，仅含 `.idl` 接口定义文件与 `BUILD.gn`/`bundle.json` 构建元数据。proxy/stub 头文件与源码由 hdi-gen 构建期生成至 `out/`，驱动实现与测试在消费方/驱动仓（如 `drivers/peripheral/thermal`），均不在本仓。

## 总体架构

### 分层结构

```plantuml
@startuml
package "IDL 定义仓（本仓） drivers_interface/thermal" {
  package "v1_0" {
    [IThermalInterface.idl\n6 方法] as V10_IF
    [IThermalCallback.idl\n[callback] 1 方法] as V10_CB
    [ThermalTypes.idl\n2 struct] as V10_T
  }
  package "v1_1（bundle.json 唯一构建版本）" {
    [IThermalInterface.idl\n9 方法 (+3 @since 4.0)] as V11_IF
    [IThermalCallback.idl\n同 v1_0] as V11_CB
    [IFanCallback.idl\n[callback] 1 方法 @since 4.0] as V11_FAN
    [ThermalTypes.idl\n同 v1_0] as V11_T
  }
}
package "hdi-gen 构建期生成（→ out/）" {
  [thermal_proxy.h/.cpp] as PROXY
  [thermal_stub.h/.cpp] as STUB
  [thermal_interface_code.h] as CODE
  [ThermalTypes.h\nThermalZoneInfo / HdfThermalCallbackInfo] as TYPES_H
}
package "消费方（不在本仓）" {
  [drivers/peripheral/thermal\n驱动实现（继承 stub）] as DRV
  [powermgr_thermal_manager\n框架消费侧（使用 proxy）] as FWK
}

V11_IF ..> PROXY : hdi-gen 生成
V11_IF ..> STUB : hdi-gen 生成
V11_IF ..> CODE : hdi-gen 生成
V11_T ..> TYPES_H : hdi-gen 生成
PROXY <-- FWK
STUB <-- DRV
@enduml
```

要点：

- **全量复制演进**：thermal 的 2 个版本不使用 `extends` 继承，v1_1 重新声明完整接口（`package ohos.hdi.thermal.v1_1`），通过追加方法实现演进。v1_1 是 v1_0 的超集（6→9 方法）。
- **bundle.json 唯一构建入口**：`sub_component` 仅列出 `//drivers/interface/thermal/v1_1:thermal_idl_target`（bundle.json:33），v1_0 虽有独立 BUILD.gn 可被外部引用，但不参与本部件默认构建。
- **inner_kits 三件套**：导出 `libthermal_proxy_1.1`、`libthermal_stub_1.1`、`thermal_idl_headers`（bundle.json:37-61），均指向 v1_1。
- **类型零演进**：v1_0 与 v1_1 的 `ThermalTypes.idl` 完全一致（ThermalZoneInfo + HdfThermalCallbackInfo），v1_1 的演进纯粹是方法追加与回调接口新增。

### 目录结构

| 路径（相对 thermal/） | 职责 |
|---|---|
| `bundle.json` | 部件元数据：name=`@ohos/drivers_interface_thermal`、subsystem=`hdf`、version=3.2、deps=[ipc, hdf_core, hilog, c_utils, bounds_checking_function]、sub_component 仅 v1_1 |
| `v1_0/` | 初版 IDL（@since 3.1）：IThermalInterface（6 方法，温度控制+查询+订阅）、IThermalCallback、ThermalTypes（2 struct） |
| `v1_1/` | 当前构建版本（@since 4.0）：+IsolateCpu（CPU 隔离）、+RegisterFanCallback/UnregisterFanCallback（风扇回调）、+IFanCallback |

构建元数据：`interface.gni`（仓根）封装 `hdi()` 模板；thermal 各版本 BUILD.gn 直接使用 `hdi.gni` 的 `hdi()` 模板。

## 关键数据结构

### ThermalZoneInfo（温度信息单元，2 版本一致）

| 字段 | 类型 | 语义 |
|---|---|---|
| type | String | 设备/传感器类型（如 "soc"、"battery"、"shell"） |
| temp | int | 设备温度（单位待核实，thermal_manager 消费侧使用 0.001℃） |

定义位置：v1_0/ThermalTypes.idl:47-52、v1_1/ThermalTypes.idl:47-52。

### HdfThermalCallbackInfo（温度回调信息，2 版本一致）

| 字段 | 类型 | 语义 |
|---|---|---|
| info | List<struct ThermalZoneInfo> | 设备温度信息列表（多传感器一次性上报） |

定义位置：v1_0/ThermalTypes.idl:59-62、v1_1/ThermalTypes.idl:59-62。

> 注意：`HdfThermalCallbackInfo` 同时用于温度回调（`IThermalCallback::OnThermalDataEvent`）与风扇回调（`IFanCallback::OnFanDataEvent`），v1_1 的 IFanCallback 注释提及"fan information including device temperature and fan speed"（v1_1/IFanCallback.idl:57），但实际参数类型仍为 `HdfThermalCallbackInfo`（含 ThermalZoneInfo 列表），风扇数据复用同一结构体——具体风扇数据字段映射待核实（在驱动实现侧）。

## 版本演进图

```plantuml
@startuml
digraph thermal_versions {
  rankdir=LR;
  node [shape=box, style=filled, fillcolor=lightblue];

  V10 [label="v1_0\n@since 3.1\n6 方法\n2 struct (ThermalZoneInfo + HdfThermalCallbackInfo)\nIThermalCallback"];
  V11 [label="v1_1（当前构建版本）\n@since 3.1/4.0\n9 方法 (+3)\n+IsolateCpu @since 4.0\n+RegisterFanCallback/UnregisterFanCallback @since 4.0\n+IFanCallback\n类型无变化\n+sequenceable_ext_deps", fillcolor=lightgreen];

  V10 -> V11 [label="全量复制+追加"];
}
@enduml
```

版本演进要点：

- **方法追加**：v1_1 在 v1_0 的 6 方法基础上追加 3 方法——`IsolateCpu`（CPU 核隔离，@since 4.0）、`RegisterFanCallback`/`UnregisterFanCallback`（风扇回调注册/注销，@since 4.0）。方法位置：v1_1/IThermalInterface.idl 中 `IsolateCpu` 插入在 `GetThermalZoneInfo` 之后（:108），`RegisterFanCallback`/`UnregisterFanCallback` 在末尾（:141/150）。
- **回调接口新增**：v1_1 新增 `IFanCallback`（@since 4.0），唯一方法 `OnFanDataEvent`，用于风扇数据/故障检测回调。
- **类型零演进**：v1_0→v1_1 的 `ThermalTypes.idl` 完全一致，无 struct/enum 变更。`ThermalZoneInfo` 与 `HdfThermalCallbackInfo` 在两版本中逐字相同。
- **BUILD.gn 差异**：v1_0 的 BUILD.gn 无 `sequenceable_ext_deps`（v1_0/BUILD.gn:21-33）；v1_1 引入 `sequenceable_ext_deps = ["bounds_checking_function:libsec_shared"]`（v1_1/BUILD.gn:30）。两版本均无 `innerapi_tags`（与 power 的 chipsetsdk 不同）与 `LOG_DOMAIN` defines（与 battery/power 不同）。
