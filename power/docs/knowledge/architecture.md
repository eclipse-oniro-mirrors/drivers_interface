# drivers_interface_power 架构说明

> 本文描述静态结构：IDL 版本分层、目录布局、版本演进。运行动态机制见 [power-Technology.md](power-Technology.md)，业务背景见 [business-context.md](business-context.md)。
>
> 本仓为 IDL 定义仓，仅含 `.idl` 接口定义文件与 `BUILD.gn`/`bundle.json` 构建元数据。proxy/stub 头文件与源码由 hdi-gen 构建期生成至 `out/`，驱动实现与测试在消费方/驱动仓（如 `drivers/peripheral/power`），均不在本仓。

## 总体架构

### 分层结构

```plantuml
@startuml
package "IDL 定义仓（本仓） drivers_interface/power" {
  package "v1_0（bundle.json 构建）" {
    [IPowerInterface.idl\n7 方法] as V10_IF
    [IPowerHdiCallback.idl\n[callback] 2 方法] as V10_CB
    [PowerTypes.idl\n3 enum] as V10_T
  }
  package "v1_1（孤儿版本，不在 bundle.json）" {
    [IPowerInterface.idl\n14 方法 (+7)\nSuspendBlock/Unblock @deprecated] as V11_IF
    [IPowerHdiCallback.idl\n同 v1_0] as V11_CB
    [IPowerRunningLockCallback.idl\n[callback] 1 方法 @deprecated] as V11_RCB
    [PowerTypes.idl\n@deprecated 标注] as V11_T
    [RunningLockTypes.idl\n+BaseRunningLockType +RunningLockType +RunningLockInfo] as V11_RT
  }
  package "v1_2（bundle.json 构建）" {
    [IPowerInterface.idl\n18 方法 (+4 @since 5.0)] as V12_IF
    [IPowerHdiCallback.idl\n同 v1_0] as V12_CB
    [IPowerRunningLockCallback.idl\n同 v1_1] as V12_RCB
    [PowerTypes.idl\n同 v1_1] as V12_T
    [RunningLockTypes.idl\n同 v1_1] as V12_RT
  }
  package "v1_3（extends v1_2，bundle.json 构建）" {
    [IPowerInterface.idl\nextends v1_2\n+2 方法 @since 6.0] as V13_IF
    [IPowerHdiCallbackExt.idl\n[callback] 2 方法 @since 6.0] as V13_CB
  }
  package "v1_4（extends v1_3，bundle.json 构建）" {
    [IPowerInterface.idl\nextends v1_3\n+1 方法 @since 7.0] as V14_IF
  }
}
package "hdi-gen 构建期生成（→ out/）" {
  [power_proxy.h/.cpp] as PROXY
  [power_stub.h/.cpp] as STUB
}
package "消费方（不在本仓）" {
  [drivers/peripheral/power\n驱动实现（继承 stub）] as DRV
  [powermgr_power_manager\n框架消费侧（使用 proxy）] as FWK
}

V10_IF ..> PROXY : hdi-gen
V12_IF ..> PROXY : hdi-gen
V13_IF ..> PROXY : hdi-gen (extends v1_2)
V14_IF ..> PROXY : hdi-gen (extends v1_3)
PROXY <-- FWK
STUB <-- DRV
@enduml
```

要点：

- **双演进模式并存**：v1_0/v1_1/v1_2 采用全量复制（重新声明完整接口）；v1_3/v1_4 采用 `extends` 继承（仅声明新增方法 + `import` 父版本接口）。这是 power 部件与 battery 部件的关键架构差异。
- **孤儿版本 v1_1**：v1_1 不在 bundle.json 的 `sub_component`（bundle.json:33-36 列出 v1_0/v1_2/v1_3/v1_4）和 `inner_kits`（:40-136）中，但其 BUILD.gn 保留，可被外部引用。v1_1 引入了 RunningLock 能力与大量 @deprecated 方法，其方法集被 v1_2 全量继承。
- **v1_3 extends v1_2，v1_4 extends v1_3**：形成 `v1_2 → v1_3 → v1_4` 的继承链。v1_3 的 BUILD.gn 声明 `proxy_deps = ["../v1_2:libpower_proxy_1.2"]`、`stub_deps = ["../v1_2:libpower_stub_1.2"]`（v1_3/BUILD.gn:24-25）；v1_4 进一步依赖 v1_2 + v1_3（v1_4/BUILD.gn:24-31）。

### 目录结构

| 路径（相对 power/） | 职责 |
|---|---|
| `bundle.json` | 部件元数据：name=`@ohos/drivers_interface_power`、subsystem=`hdf`、version=3.2、sub_component=[v1_0, v1_2, v1_3, v1_4]（无 v1_1）、inner_kits 4 版本 × 3 件套 |
| `v1_0/` | 初版 IDL（@since 3.1）：IPowerInterface（7 方法，休眠/唤醒/RunningLock 基础）、IPowerHdiCallback、PowerTypes（3 enum） |
| `v1_1/` | 孤儿版本：引入 RunningLock（HoldRunningLock/UnholdRunningLock @since 4.0）、wakeup reason（@since 4.1）、RunningLockTypes（@since 4.0）；大量方法 @deprecated |
| `v1_2/` | 休眠增强（@since 5.0）：+Hibernate、+SetSuspendTag、+SetPowerConfig/GetPowerConfig |
| `v1_3/` | extends v1_2：+RegisterPowerCallbackExt/UnRegisterPowerCallbackExt（@since 6.0）、IPowerHdiCallbackExt（OnSuspendWithTag/OnWakeupWithTag） |
| `v1_4/` | extends v1_3：+ForceSuspendEx（@since 7.0，支持 mode="auto"/"ignore_wakelock" 与 tag="mem"/"ulsr"） |

构建元数据：`interface.gni`（仓根）封装 `hdi()` 模板；power 各版本 BUILD.gn 直接使用 `hdi.gni` 的 `hdi()` 模板。

## 关键数据结构

### RunningLockInfo（v1_1+ 引入，v1_1/v1_2 定义一致）

| 字段 | 类型 | 语义 | 默认值 |
|---|---|---|---|
| name | String | RunningLock 名称，不可为空 | — |
| type | enum RunningLockType | RunningLock 类型 | RUNNINGLOCK_BACKGROUND_TASK |
| timeoutMs | int | 超时时长（ms），<0 表示无超时 | 3000 |
| pid | int | 持有者 PID | — |
| uid | int | 持有者 UID | — |

定义位置：v1_1/RunningLockTypes.idl:104-115、v1_2/RunningLockTypes.idl:104-115。

### RunningLockType 枚举（位运算编码）

| 枚举值 | 数值 | 编码说明 |
|---|---|---|
| RUNNINGLOCK_BACKGROUND_PHONE | 3 | BACKGROUND(1) \| 1<<1 = 0b00000011 |
| RUNNINGLOCK_BACKGROUND_NOTIFICATION | 5 | BACKGROUND(1) \| 1<<2 = 0b00000101 |
| RUNNINGLOCK_BACKGROUND_AUDIO | 9 | BACKGROUND(1) \| 1<<3 = 0b00001001 |
| RUNNINGLOCK_BACKGROUND_SPORT | 17 | BACKGROUND(1) \| 1<<4 = 0b00010001 |
| RUNNINGLOCK_BACKGROUND_NAVIGATION | 33 | BACKGROUND(1) \| 1<<5 = 0b00100001 |
| RUNNINGLOCK_BACKGROUND_TASK | 65 | BACKGROUND(1) \| 1<<6 = 0b01000001 |
| RUNNINGLOCK_BUTT | (未显式赋值) | 保留值（紧接 65 之后，隐式 66） |

> BaseRunningLockType（RUNNINGLOCK_SCREEN=0, RUNNINGLOCK_BACKGROUND=1, RUNNINGLOCK_PROXIMITY_SCREEN_CONTROL=2）为基础类型，RunningLockType 为扩展类型，通过位运算组合 BACKGROUND 基础位与场景位（v1_1/RunningLockTypes.idl:48-97）。

### PowerHdfState 枚举（3 值，4 版本一致）

| 枚举值 | 数值 | 语义 |
|---|---|---|
| AWAKE | 0 | 唤醒态 |
| INACTIVE | 1 | 非活跃态 |
| SLEEP | 2 | 睡眠态 |

## 版本演进图

```plantuml
@startuml
digraph power_versions {
  rankdir=LR;
  node [shape=box, style=filled, fillcolor=lightblue];

  V10 [label="v1_0\n@since 3.1\n7 方法\n3 enum (PowerHdfCmd/CallbackCmd/State)\ninnerapi: chipsetsdk"];
  V11 [label="v1_1（孤儿，不在 bundle.json）\n@since 4.0/4.1\n14 方法 (+7)\n+RunningLockTypes\n+IPowerRunningLockCallback\n大量 @deprecated", fillcolor=lightyellow];
  V12 [label="v1_2\n@since 5.0\n18 方法 (+4: Hibernate/SetSuspendTag/SetPowerConfig/GetPowerConfig)\ninnerapi: chipsetsdk"];
  V13 [label="v1_3\nextends v1_2\n@since 6.0\n+2 方法 (RegisterPowerCallbackExt/Unregister)\n+IPowerHdiCallbackExt\ninnerapi: chipsetsdk", fillcolor=lightgreen];
  V14 [label="v1_4\nextends v1_3\n@since 7.0\n+1 方法 (ForceSuspendEx)\n无 innerapi", fillcolor=lightgreen];

  V10 -> V11 [label="全量复制+追加"];
  V11 -> V12 [label="全量复制+追加"];
  V12 -> V13 [label="extends 继承"];
  V13 -> V14 [label="extends 继承"];
}
@enduml
```

版本演进要点：

- **v1_0→v1_1→v1_2：全量复制**。v1_1 引入 RunningLock 能力（HoldRunningLock/UnholdRunningLock，@since 4.0）与 wakeup reason（@since 4.1），同时将 v1_0 的 SuspendBlock/SuspendUnblock 标记 @deprecated（v1_1/IPowerInterface.idl:105/117）。v1_2 在 v1_1 基础上追加 Hibernate/SetSuspendTag/SetPowerConfig/GetPowerConfig（@since 5.0）。
- **v1_2→v1_3→v1_4：extends 继承**。v1_3 通过 `interface IPowerInterface extends ohos.hdi.power.v1_2.IPowerInterface`（v1_3/IPowerInterface.idl:56）仅声明 2 个新方法，BUILD.gn 通过 `proxy_deps`/`stub_deps` 链接 v1_2 库。v1_4 进一步 extends v1_3，链接 v1_2+v1_3 库。
- **v1_1 孤儿版本**：v1_1 不在 bundle.json 的 sub_component 与 inner_kits 中（bundle.json:33-36, :40-136 均无 v1_1），但 BUILD.gn 保留。v1_1 的方法集（含 RunningLock 全部能力）被 v1_2 全量复制继承，因此 v1_1 的功能并未丢失——v1_2 是 v1_1 的超集。
- **innerapi_tags 差异**：v1_0/v1_1/v1_2/v1_3 标注 `innerapi_tags = ["chipsetsdk"]`（v1_0/BUILD.gn:31、v1_1/BUILD.gn:33、v1_2/BUILD.gn:33、v1_3/BUILD.gn:33），v1_4 无此标注（v1_4/BUILD.gn 无 innerapi_tags 行）。
