# drivers_interface_power 业务上下文

> 面向新成员：读本文即可理解 power HDI 接口为什么存在、为谁服务、解决什么问题。技术实现细节见 [architecture.md](architecture.md)，实体与机制详解见 [power-Entity.md](power-Entity.md) 与 [power-Technology.md](power-Technology.md)。
>
> 本仓为 IDL 定义仓，不含驱动实现与框架消费代码；以下消费方描述基于 IDL 接口契约推断，具体实现细节待核实（在消费方/驱动仓）。

## 业务定位

drivers_interface_power 是 OpenHarmony HDF 子系统下的电源设备驱动接口定义部件，部件名 `drivers_interface_power`，归属 `hdf` 子系统（bundle.json:13-14）。它定义了设备休眠/唤醒控制、运行锁（RunningLock）管理、休眠状态回调与场景化电源配置的 HDI 接口契约，为上层电源框架服务（powermgr_power_manager）与底层电源驱动（drivers/peripheral/power）之间提供版本化的接口层。

系统适配类型为 small + standard（bundle.json:15-18），ROM 675KB、RAM 1024KB（:19-20）。部件版本 3.2（:4）。v1_0/v1_1/v1_2/v1_3 版本标注 `innerapi_tags = ["chipsetsdk"]`，表示为芯片 SDK 级内部接口。

核心价值四件：

1. **休眠/唤醒控制**：`StartSuspend`/`StopSuspend`/`ForceSuspend`（v1_0）控制设备进入/退出休眠；v1_2 追加 `Hibernate`（@since 5.0，标准休眠）与 `SetSuspendTag`（@since 5.0，设置特殊休眠模式 tag，如 S3/ULSR）；v1_4 追加 `ForceSuspendEx`（@since 7.0，支持 `mode="auto"`/`"ignore_wakelock"` 与 `tag="mem"`/`"ulsr"`，绕过 wakelock 检查直接写 /sys/power/state）。
2. **运行锁管理**：`HoldRunningLock`/`UnholdRunningLock`（v1_1，@since 4.0）阻止/允许设备休眠，支持按 `RunningLockType`（PHONE/NOTIFICATION/AUDIO/SPORT/NAVIGATION/TASK）区分场景；v1_0 的 `SuspendBlock`/`SuspendUnblock` 在 v1_1 起标记 @deprecated。
3. **休眠/唤醒状态回调**：`RegisterCallback`（v1_0）注册 `IPowerHdiCallback`，接收 `OnSuspend`/`OnWakeup` 事件；v1_3 追加 `RegisterPowerCallbackExt`（@since 6.0）注册 `IPowerHdiCallbackExt`，接收带 tag 的 `OnSuspendWithTag`/`OnWakeupWithTag` 事件。
4. **场景化电源配置**：`SetPowerConfig`/`GetPowerConfig`（v1_2，@since 5.0）按 scene 名称读写配置文件值，支撑产品差异化电源策略。

## 接口消费方

| 消费方角色 | 方向 | 使用的 IDL 元素 | 位置（不在本仓） |
|---|---|---|---|
| 电源驱动实现侧 | 实现 stub | `IPowerInterface`（服务端实现）、`IPowerHdiCallback`/`IPowerHdiCallbackExt`（回调触发方） | drivers/peripheral/power（待核实） |
| 电源框架消费侧 | 使用 proxy | `IPowerInterface`（客户端调用休眠/唤醒/RunningLock）、回调接口（接收休眠/唤醒事件） | powermgr_power_manager（待核实） |
| 芯片 SDK 消费方 | 使用 inner_kits | v1_0/v1_1/v1_2/v1_3 标注 `chipsetsdk` innerapi | 芯片厂商 SDK（待核实） |
| HDF 框架 | 构建期 | hdi-gen 读取 `.idl` 生成 proxy/stub/IPC code | out/ 生成产物 |

> 注：v1_4 无 `innerapi_tags` 标注（v1_4/BUILD.gn 无此行），不作为 chipsetsdk 级接口导出，但仍通过 inner_kits 导出 proxy/stub/headers（bundle.json:113-136）。

## 核心业务流程

### 休眠/唤醒控制流程

```plantuml
@startuml
participant FWK as "电源框架\n(powermgr_power_manager)"
participant PROXY as "IPowerInterface Proxy"
participant DRV as "电源驱动\n(drivers/peripheral/power)"

FWK -> PROXY: StartSuspend()
PROXY -> DRV: IPC: StartSuspend
DRV -> DRV: 写 /sys/power/state\n触发内核 suspend
DRV -> PROXY: HDF_SUCCESS

note right of DRV: 设备进入休眠后\n驱动触发回调

DRV -> PROXY: callback.OnSuspend()
PROXY -> FWK: IPowerHdiCallback::OnSuspend()

note right of FWK: 唤醒时
FWK -> PROXY: StopSuspend()
DRV -> PROXY: callback.OnWakeup()
@enduml
```

### RunningLock 管理流程（v1_1+）

```plantuml
@startuml
participant APP as "应用\n(via powermgr_power_manager)"
participant FWK as "电源框架"
participant PROXY as "IPowerInterface Proxy\n(v1_2)"
participant DRV as "电源驱动"

APP -> FWK: createRunningLock(name, type)
FWK -> PROXY: HoldRunningLock(RunningLockInfo{name, type, timeoutMs, pid, uid})
PROXY -> DRV: IPC: HoldRunningLock
DRV -> DRV: 持有 wakelock\n阻止设备休眠
DRV -> PROXY: HDF_SUCCESS

note right of APP: 任务完成后
APP -> FWK: releaseRunningLock()
FWK -> PROXY: UnholdRunningLock(RunningLockInfo{...})
PROXY -> DRV: IPC: UnholdRunningLock
DRV -> DRV: 释放 wakelock
@enduml
```

### 带 tag 的休眠回调流程（v1_3+）

```plantuml
@startuml
participant FWK as "电源框架"
participant PROXY as "IPowerInterface Proxy\n(v1_3)"
participant DRV as "电源驱动"

FWK -> PROXY: SetSuspendTag("ulsr")
PROXY -> DRV: IPC: SetSuspendTag
FWK -> PROXY: RegisterPowerCallbackExt(IPowerHdiCallbackExt)
PROXY -> DRV: IPC: RegisterPowerCallbackExt

note right of DRV: 设备按 tag 模式休眠/唤醒
DRV -> PROXY: callbackExt.OnSuspendWithTag("ulsr")
PROXY -> FWK: IPowerHdiCallbackExt::OnSuspendWithTag("ulsr")
@enduml
```

## 版本演进流程

| 版本 | @since | 新增方法 | 新增类型/回调 | 构建状态 | innerapi |
|---|---|---|---|---|---|
| v1_0 | 3.1 | 7 方法（休眠/唤醒/RunningLock基础/Dump） | PowerHdfCmd, PowerHdfCallbackCmd, PowerHdfState; IPowerHdiCallback | bundle.json 构建 | chipsetsdk |
| v1_1 | 4.0/4.1 | +7 方法（HoldRunningLock/UnholdRunningLock 4.0, GetWakeupReason/HoldRunningLockExt/UnholdRunningLockExt/RegisterRunningLockCallback/UnRegisterRunningLockCallback 4.1） | RunningLockTypes(BaseRunningLockType/RunningLockType/RunningLockInfo); IPowerRunningLockCallback | **孤儿（不在 bundle.json）** | chipsetsdk |
| v1_2 | 5.0 | +4 方法（Hibernate/SetSuspendTag/SetPowerConfig/GetPowerConfig） | （类型同 v1_1） | bundle.json 构建 | chipsetsdk |
| v1_3 | 6.0 | +2 方法（RegisterPowerCallbackExt/UnRegisterPowerCallbackExt） | IPowerHdiCallbackExt(OnSuspendWithTag/OnWakeupWithTag) | bundle.json 构建（extends v1_2） | chipsetsdk |
| v1_4 | 7.0 | +1 方法（ForceSuspendEx） | （无新增） | bundle.json 构建（extends v1_3） | 无 |

演进脉络（从 IDL 结构推断，非承诺）：

- **RunningLock 从简单到场景化**：v1_0 的 `SuspendBlock`/`SuspendUnblock` 仅按 name 持有/释放锁（v1_1 起 @deprecated）；v1_1 引入 `HoldRunningLock(RunningLockInfo)` 支持类型化锁（PHONE/NOTIFICATION/AUDIO 等 6 种场景），通过位运算编码（BACKGROUND=1 | 场景位）。
- **休眠模式从单一到多模式**：v1_0 仅 `StartSuspend`/`ForceSuspend`；v1_2 引入 `SetSuspendTag` 支持特殊休眠模式（S3/ULSR）；v1_4 的 `ForceSuspendEx` 进一步支持 `mode="ignore_wakelock"` 绕过 wakelock 检查。
- **回调从无 tag 到有 tag**：v1_0 的 `IPowerHdiCallback` 仅通知 `OnSuspend`/`OnWakeup`（无参数）；v1_3 的 `IPowerHdiCallbackExt` 追加 `OnSuspendWithTag(tag)`/`OnWakeupWithTag(tag)`，携带休眠模式 tag。
- **v1_1 孤儿原因推断**：v1_1 引入大量 @deprecated 方法（HoldRunningLockExt/UnholdRunningLockExt/RegisterRunningLockCallback/UnRegisterRunningLockCallback），可能因设计迭代未达稳定而跳过 bundle.json 导出，其有效方法被 v1_2 全量继承。

## 演进方向

从 IDL 版本结构可见的演进脉络（非承诺，仅现状推断）：

- **extends 模式成为新标准**：v1_3/v1_4 已从全量复制切换到 extends 继承，后续版本预计延续此模式（见 [power-Technology.md](power-Technology.md) 机制一）。
- **ForceSuspendEx 的 mode/tag 设计**：v1_4 的 `ForceSuspendEx(mode, tag)` 引入了策略参数化设计（mode 选择 auto/ignore_wakelock，tag 选择 mem/ulsr），暗示休眠控制正从单一操作向策略驱动演进。
- **v1_1 的 @deprecated 方法清理**：v1_1 中 5 个 @deprecated 方法（SuspendBlock/SuspendUnblock/HoldRunningLockExt/UnholdRunningLockExt/RegisterRunningLockCallback/UnRegisterRunningLockCallback）在 v1_2 中仍保留（全量复制），未来 extends 版本不继承这些方法的新声明，但通过 extends 链仍可见。
