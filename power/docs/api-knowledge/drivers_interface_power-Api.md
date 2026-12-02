# drivers_interface_power API实体知识

按API组组织，每组一张五维表：**接口定义、语义与场景、规格与约束、知识关联、代码与符号**。路径相对组件子目录解析；docs/knowledge/ 存在（含 architecture/business-context/coding-standards/glossary/power-Entity/power-Technology 6 篇），运行机制见对应知识库，本页聚焦"对外契约"。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4` | 生成日期：2026-12-01 | 代码路径均相对组件子目录解析
>
> API分组与总览见 [api-inventory.md](api-inventory.md)；只摘录本模块**对外承诺**的方法，内部辅助函数不入本页。
>
> **HDI 关键性质**：本仓仅含 `.idl` 接口定义；proxy/stub 的 `.h`/`.cpp` 由 `hdi-gen` 在构建期从 `BUILD.gn` 的 `hdi` 模板目标生成至 out 目录，源码仓不含任何 proxy/stub 实现源文件。电源服务端驱动实现在独立的外设驱动仓（非本仓）。故下文"实现入口"维度统一标注为待核实。

## IPowerInterface（电源状态控制主接口）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | IDL 定义于 `v1_4/IPowerInterface.idl`（最新，`extends ohos.hdi.power.v1_3.IPowerInterface`）；历史定义见 `v1_0/IPowerInterface.idl`、`v1_1/IPowerInterface.idl`、`v1_2/IPowerInterface.idl`、`v1_3/IPowerInterface.idl`。最新构建目标为 `libpower_proxy_1.4`/`libpower_stub_1.4`（见 `v1_4/BUILD.gn`），由 hdi-gen 构建期生成。 |
| 关键方法 | v1_0 基线（@since 3.1）：`RegisterCallback` 注册休眠/唤醒回调；`StartSuspend` 设备休眠；`StopSuspend` 唤醒设备；`ForceSuspend` 强制休眠；`SuspendBlock` 按名持运行锁阻止休眠（@deprecated）；`SuspendUnblock` 按名释放运行锁（@deprecated）；`PowerDump` 获取电源 dump 信息。v1_1 新增：`HoldRunningLock`（@since 4.0）持运行锁；`UnholdRunningLock`（@since 4.0）释放运行锁；`GetWakeupReason`（@since 4.1）获取唤醒原因；`HoldRunningLockExt`/`UnholdRunningLockExt`（@since 4.1，@deprecated）扩展持/释锁；`RegisterRunningLockCallback`/`UnRegisterRunningLockCallback`（@since 4.1，@deprecated）注册/注销运行锁回调。v1_2 新增：`Hibernate`（@since 5.0）休眠设备；`SetSuspendTag`（@since 5.0）休眠前设置 suspend tag；`SetPowerConfig`（@since 5.0）设置场景对应文件值；`GetPowerConfig`（@since 5.0）获取场景对应文件值。v1_3 新增：`RegisterPowerCallbackExt`（@since 6.0）注册带 tag 的休眠/唤醒回调；`UnRegisterPowerCallbackExt`（@since 6.0）注销带 tag 的休眠/唤醒回调。v1_4 新增：`ForceSuspendEx`（@since 7.0）扩展强制休眠，参数 mode（auto/ignore_wakelock）与 tag（mem/ulsr）。 |
| 数据类型 | 见 `v1_2/PowerTypes.idl`：`PowerHdfCmd`（命令参数枚举，@since 3.1，v1_1+ 标 @deprecated）、`PowerHdfCallbackCmd`（回调命令枚举，@since 3.1，@deprecated）、`PowerHdfState`（电源状态：AWAKE=0/INACTIVE/SLEEP，@since 3.1）。见 `v1_2/RunningLockTypes.idl`：`BaseRunningLockType`（@since 4.0：RUNNINGLOCK_SCREEN=0/RUNNINGLOCK_BACKGROUND=1/RUNNINGLOCK_PROXIMITY_SCREEN_CONTROL=2）、`RunningLockType`（@since 4.0：BACKGROUND_PHONE=3/BACKGROUND_NOTIFICATION=5/BACKGROUND_AUDIO=9/BACKGROUND_SPORT=17/BACKGROUND_NAVIGATION=33/BACKGROUND_TASK=65，RUNNINGLOCK_BUTT 占位）、`RunningLockInfo`（@since 4.0 结构体：name/type/timeoutMs/pid/uid）。 |
| 获取方式 | HDI 服务名 `power_interface_service`（见各版本 `BUILD.gn` 的 module_name）。客户端通过 HDI 服务管理获取 `IPowerInterface` proxy 对象，具体获取函数由 hdi-gen 生成（待核实确切 API，源码仓不含客户端获取实现）。 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 执行设备休眠/唤醒/强制休眠/休眠（Hibernate）、运行锁持有与释放、电源配置按场景读写、休眠/唤醒回调订阅。返回 `HDF_SUCCESS` 表示受理成功；`HoldRunningLock` 在运行锁类型与当前锁冲突时返回 `HDF_FAILED`。受理成功≠执行完成（休眠/唤醒为异步状态迁移，完成经回调通知）。 |
| 典型调用流程 | 客户端取 proxy → `RegisterCallback` 注册回调（可选）→ 调用控制/查询方法（如 `StartSuspend`/`SetSuspendTag`/`HoldRunningLock`）→ 同步返回受理结果 → 设备状态迁移完成后经 `IPowerHdiCallback`/`IPowerHdiCallbackExt` 异步回调通知。 |
| 前置条件 | HDI 服务端驱动已加载并发布 `power_interface_service` 服务；客户端已链接对应版本 proxy 库（如 `libpower_proxy_1.3`）。v1_3 客户端依赖 v1_2（见 `v1_3/BUILD.gn` 的 proxy_deps）。 |
| 后置状态 | `StartSuspend`/`ForceSuspend`/`Hibernate` 触发设备进入低功耗；`StopSuspend` 唤醒；`HoldRunningLock` 持锁期间阻止对应休眠；`SetSuspendTag` 影响下次 suspend 选择的睡眠模式（未设置 tag 触发标准 S3，见 IDL 注释）。失败路径不改变设备状态（除半迁移场景，待核实）。 |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | HDI 为系统内部 SA↔驱动通道；权限/AccessToken 校验由上层电源管理服务 power_manager 负责（待核实具体权限声明，源码仓不含）。 |
| 错误码 | IDL 注释仅声明 `HDF_SUCCESS`（成功）与 `HDF_FAILED`（失败，如运行锁类型冲突）；完整 HDF 错误码定义在 HDF 公共错误码头文件（待核实确切路径，非本仓）。 |
| 线程与并发 | 同步方法在调用线程返回；回调在 HDI 服务端线程触发，客户端回调实现须线程安全。并发与锁边界待核实（源码仓不含实现）。 |
| 容量与配额 | 无（IDL 未声明数量/频率/超时限额）。 |
| 稳定性等级 | HDI 版本化：既有方法签名冻结，`@deprecated` 方法保留不删；新增方法须走新版本目录。详见 [api-conventions.md](api-conventions.md)。 |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | HDF 框架（hdf_core）、IPC（ipc）、hilog、c_utils（见 `bundle.json` 的 deps）。 |
| 下游影响 | 改变设备电源状态（休眠/唤醒）、持锁阻止休眠、按场景读写电源配置文件、触发休眠/唤醒回调通知电源管理服务。 |
| 平级关联 | `IPowerHdiCallback`（v1_0~v1_2 休眠/唤醒回调，无 tag）、`IPowerHdiCallbackExt`（v1_3 带 tag 增强回调）；`IPowerRunningLockCallback`（运行锁回调，@deprecated）。 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `v1_4/IPowerInterface.idl`（最新）；历史 `v1_0/IPowerInterface.idl`、`v1_1/IPowerInterface.idl`、`v1_2/IPowerInterface.idl`、`v1_3/IPowerInterface.idl` |
| 实现入口 | 待核实（源码仓不含 proxy/stub 实现，由 hdi-gen 构建期生成至 out/；电源服务端驱动实现在外设驱动仓，非本仓） |
| IPC接口码/协议 | `PowerHdfCmd` 枚举（见 `v1_0/PowerTypes.idl` 等，@deprecated）；v1_1+ 接口码由 hdi-gen 按方法生成（待核实生成规则与码值） |
| 测试参考 | `bundle.json` 的 build.test 为空（无仓内测试目标）；待核实（外仓） |

权威接口定义（v1_3，extends v1_2）：

```idl
package ohos.hdi.power.v1_3;

import ohos.hdi.power.v1_2.IPowerInterface;
import ohos.hdi.power.v1_3.IPowerHdiCallbackExt;

interface IPowerInterface extends ohos.hdi.power.v1_2.IPowerInterface {
    RegisterPowerCallbackExt([in] IPowerHdiCallbackExt ipowerHdiCallback);   // @since 6.0
    UnRegisterPowerCallbackExt([in] IPowerHdiCallbackExt ipowerHdiCallback); // @since 6.0
}
```

权威接口定义（v1_4，extends v1_3，当前最新）：

```idl
package ohos.hdi.power.v1_4;

import ohos.hdi.power.v1_3.IPowerInterface;

interface IPowerInterface extends ohos.hdi.power.v1_3.IPowerInterface {
    ForceSuspendEx([in] String mode, [in] String tag);   // @since 7.0
}
```

v1_2 继承的方法集（v1_3 经 extends 全量继承，签名见 `v1_2/IPowerInterface.idl`）：

```idl
// v1_0 基线 @since 3.1
RegisterCallback([in] IPowerHdiCallback ipowerHdiCallback);
StartSuspend();
StopSuspend();
ForceSuspend();
SuspendBlock([in] String name);        // @deprecated
SuspendUnblock([in] String name);      // @deprecated
PowerDump([out] String info);
// v1_1 新增
HoldRunningLock([in] struct RunningLockInfo info);          // @since 4.0
UnholdRunningLock([in] struct RunningLockInfo info);        // @since 4.0
GetWakeupReason([out] String reason);                       // @since 4.1
HoldRunningLockExt([in] struct RunningLockInfo info, [in] unsigned long lockid, [in] String bundleName);   // @since 4.1 @deprecated
UnholdRunningLockExt([in] struct RunningLockInfo info, [in] unsigned long lockid, [in] String bundleName); // @since 4.1 @deprecated
RegisterRunningLockCallback([in] IPowerRunningLockCallback iPowerRunningLockCallback); // @since 4.1 @deprecated
UnRegisterRunningLockCallback();                            // @since 4.1 @deprecated
// v1_2 新增
Hibernate();                            // @since 5.0
SetSuspendTag([in] String tag);         // @since 5.0
SetPowerConfig([in] String scene, [in] String value);   // @since 5.0
GetPowerConfig([in] String scene, [out] String value);  // @since 5.0
```

共享数据类型（`v1_2/PowerTypes.idl`、`v1_2/RunningLockTypes.idl`）：

```idl
// PowerTypes.idl
enum PowerHdfState { AWAKE = 0, INACTIVE, SLEEP };              // @since 3.1
enum PowerHdfCmd { CMD_REGISTER_CALLBCK = 0, CMD_START_SUSPEND, CMD_STOP_SUSPEND,
                   CMD_FORCE_SUSPEND, CMD_SUSPEND_BLOCK, CMD_SUSPEND_UNBLOCK, CMD_DUMP };  // @deprecated
enum PowerHdfCallbackCmd { CMD_ON_SUSPEND = 0, CMD_ON_WAKEUP }; // @deprecated

// RunningLockTypes.idl
enum BaseRunningLockType { RUNNINGLOCK_SCREEN = 0, RUNNINGLOCK_BACKGROUND = 1,
                           RUNNINGLOCK_PROXIMITY_SCREEN_CONTROL = 2 };          // @since 4.0
enum RunningLockType { RUNNINGLOCK_BACKGROUND_PHONE = 3, RUNNINGLOCK_BACKGROUND_NOTIFICATION = 5,
                       RUNNINGLOCK_BACKGROUND_AUDIO = 9, RUNNINGLOCK_BACKGROUND_SPORT = 17,
                       RUNNINGLOCK_BACKGROUND_NAVIGATION = 33, RUNNINGLOCK_BACKGROUND_TASK = 65,
                       RUNNINGLOCK_BUTT };  // @since 4.0，v1_1 与 v1_2 一致无新增场景值
struct RunningLockInfo { String name; enum RunningLockType type; int timeoutMs; int pid; int uid; };  // @since 4.0
```

## IPowerHdiCallback（电源状态变化回调接口）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | IDL 定义于 `v1_0/IPowerHdiCallback.idl`（v1_0、v1_1、v1_2 各版本均定义，方法签名一致），标记 `[callback]`。随各版本 proxy/stub 一并由 hdi-gen 生成。 |
| 关键方法 | `OnSuspend`（@since 3.1）设备进入休眠状态回调；`OnWakeup`（@since 3.1）设备进入唤醒状态回调。 |
| 数据类型 | `PowerHdfCallbackCmd` 枚举（CMD_ON_SUSPEND=0、CMD_ON_WAKEUP，见 `v1_0/PowerTypes.idl`，@since 3.1，v1_1+ 标 @deprecated）。 |
| 获取方式 | 客户端实现 `IPowerHdiCallback` 回调对象，通过 `IPowerInterface.RegisterCallback` 注册。 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 设备休眠/唤醒状态迁移完成时由 HDI 服务端回调通知电源管理服务。`OnSuspend`=进入休眠，`OnWakeup`=进入唤醒。不带 tag。 |
| 典型调用流程 | 客户端实现 `IPowerHdiCallback` → `RegisterCallback` 注册 → 设备状态变化时服务端回调 `OnSuspend`/`OnWakeup`。 |
| 前置条件 | 已通过 `RegisterCallback` 注册到 `IPowerInterface`；服务端驱动已发布。 |
| 后置状态 | 无状态副作用，仅通知。 |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 无（回调由已注册客户端接收）。 |
| 错误码 | 回调无返回值（void）。 |
| 线程与并发 | 回调在 HDI 服务端线程触发；客户端实现须线程安全。 |
| 容量与配额 | 无。 |
| 稳定性等级 | HDI 版本化；`OnSuspend`/`OnWakeup` 签名冻结。v1_3 引入带 tag 的增强版 `IPowerHdiCallbackExt`，本接口未废弃，但需区分 tag 的新场景建议使用 Ext 版。 |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | `IPowerInterface.RegisterCallback`（注册入口）。 |
| 下游影响 | 通知电源管理服务执行休眠/唤醒后处理（如亮灭屏、状态机切换）。 |
| 平级关联 | `IPowerHdiCallbackExt`（v1_3 带 tag 增强版，`OnSuspendWithTag`/`OnWakeupWithTag`）。 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `v1_0/IPowerHdiCallback.idl`、`v1_1/IPowerHdiCallback.idl`、`v1_2/IPowerHdiCallback.idl` |
| 实现入口 | 待核实（源码仓不含 proxy/stub 实现，由 hdi-gen 构建期生成至 out/） |
| IPC接口码/协议 | `PowerHdfCallbackCmd` 枚举（见 `PowerTypes.idl`，@deprecated） |
| 测试参考 | 待核实（无仓内测试目标） |

权威接口定义：

```idl
[callback] interface IPowerHdiCallback {
    OnSuspend();   // @since 3.1
    OnWakeup();    // @since 3.1
}
```

## IPowerRunningLockCallback（运行锁状态回调接口）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | IDL 定义于 `v1_1/IPowerRunningLockCallback.idl`（v1_1、v1_2 定义，签名一致），标记 `[callback]`。@since 4.1，@version 1.1。随各版本 proxy/stub 一并由 hdi-gen 生成。 |
| 关键方法 | `HandleRunningLockMessage`（@since 4.1，@deprecated）运行锁状态消息回调，参数为 String message。 |
| 数据类型 | 无独立类型（参数为 String message）。 |
| 获取方式 | 客户端实现该回调，通过 `IPowerInterface.RegisterRunningLockCallback` 注册（该方法亦 @deprecated）。 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 运行锁状态变化时回调通知。整个接口族及其注册/注销方法在 IDL 中均标记 `@deprecated`。 |
| 典型调用流程 | 实现 `IPowerRunningLockCallback` → `RegisterRunningLockCallback` 注册 → 服务端回调 `HandleRunningLockMessage`。 |
| 前置条件 | 已通过 `RegisterRunningLockCallback` 注册。 |
| 后置状态 | 仅通知，无状态副作用。 |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 无。 |
| 错误码 | 回调无返回值（void）。 |
| 线程与并发 | 回调在 HDI 服务端线程触发；客户端实现须线程安全。 |
| 容量与配额 | 无。 |
| 稳定性等级 | `@deprecated`；签名冻结、保留不删，新场景不应使用。 |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | `IPowerInterface.RegisterRunningLockCallback`/`UnRegisterRunningLockCallback`（均 @deprecated）。 |
| 下游影响 | 运行锁状态消息通知电源管理服务。 |
| 平级关联 | `IPowerHdiCallback`（电源状态回调，未废弃）。 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `v1_1/IPowerRunningLockCallback.idl`、`v1_2/IPowerRunningLockCallback.idl` |
| 实现入口 | 待核实（源码仓不含 proxy/stub 实现，由 hdi-gen 构建期生成至 out/） |
| IPC接口码/协议 | 待核实（由 hdi-gen 按方法生成） |
| 测试参考 | 待核实（无仓内测试目标） |

权威接口定义：

```idl
[callback] interface IPowerRunningLockCallback {
    HandleRunningLockMessage([in] String message);   // @since 4.1 @deprecated
}
```

## IPowerHdiCallbackExt（扩展电源回调接口）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | IDL 定义于 `v1_3/IPowerHdiCallbackExt.idl`，标记 `[callback]`。@since 6.0，@version 1.0。随 v1_3 proxy/stub 由 hdi-gen 生成。 |
| 关键方法 | `OnSuspendWithTag`（@since 6.0）带 tag 的休眠状态回调；`OnWakeupWithTag`（@since 6.0）带 tag 的唤醒状态回调。二者参数均为 String tag。 |
| 数据类型 | 无独立类型（参数为 String tag）。 |
| 获取方式 | 客户端实现该回调，通过 `IPowerInterface.RegisterPowerCallbackExt` 注册、`UnRegisterPowerCallbackExt` 注销（v1_3 新增）。 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | v1_3 增强的休眠/唤醒回调，携带 suspend/wakeup tag，是对旧版 `OnSuspend`/`OnWakeup` 的增强（与 `SetSuspendTag` 配合：设置 tag 后触发休眠，回调回传该 tag，便于区分不同休眠场景）。 |
| 典型调用流程 | 实现 `IPowerHdiCallbackExt` → `RegisterPowerCallbackExt` 注册 → `SetSuspendTag` 设置 tag → 触发休眠 → 服务端回调 `OnSuspendWithTag`/`OnWakeupWithTag`。 |
| 前置条件 | 已通过 `RegisterPowerCallbackExt` 注册；使用 v1_3 proxy（依赖 v1_2）。 |
| 后置状态 | 仅通知，无状态副作用。 |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 无。 |
| 错误码 | 回调无返回值（void）。 |
| 线程与并发 | 回调在 HDI 服务端线程触发；客户端实现须线程安全。 |
| 容量与配额 | 无。 |
| 稳定性等级 | HDI 版本化（v1_3 新增，@since 6.0）；签名冻结。 |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | `IPowerInterface.RegisterPowerCallbackExt`/`UnRegisterPowerCallbackExt`（v1_3）、`SetSuspendTag`（v1_2）。 |
| 下游影响 | 带 tag 的休眠/唤醒状态通知，便于电源管理服务按休眠场景差异化处理。 |
| 平级关联 | `IPowerHdiCallback`（旧版无 tag 回调）；本 Ext 版为其增强替代。 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `v1_3/IPowerHdiCallbackExt.idl` |
| 实现入口 | 待核实（源码仓不含 proxy/stub 实现，由 hdi-gen 构建期生成至 out/） |
| IPC接口码/协议 | 待核实（由 hdi-gen 按方法生成） |
| 测试参考 | 待核实（无仓内测试目标） |

权威接口定义：

```idl
[callback] interface IPowerHdiCallbackExt {
    OnSuspendWithTag([in] String tag);   // @since 6.0
    OnWakeupWithTag([in] String tag);    // @since 6.0
}
```

> 注：`v1_3/IPowerHdiCallbackExt.idl` 的类注释称本回调"unregistered via UnRegisterRunningLockCallback"，与接口定义中的 `UnRegisterPowerCallbackExt` 不一致——以接口定义（方法签名）为准，注销应使用 `UnRegisterPowerCallbackExt`，该注释为 IDL 文档笔误（差异已记入生成报告）。
