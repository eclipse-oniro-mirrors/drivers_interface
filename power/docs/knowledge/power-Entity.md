# drivers_interface_power 实体清单

> 每个实体按"职责 → 代码位置 → 数据结构 → 接口 → 版本演进"展开，行号基于当前主干（git: 9b449715）。总览见 [architecture.md](architecture.md)；跨实体运行机制见 [power-Technology.md](power-Technology.md)。
>
> 本仓为 IDL 定义仓，"实体"指 IDL 中定义的接口与数据类型，非运行时对象。proxy/stub 由 hdi-gen 构建期生成至 out/。

## 实体一：IPowerInterface（电源主接口）

### 职责与能力
电源 HDI 主接口，定义休眠/唤醒控制、运行锁管理、休眠状态回调注册与场景化电源配置的全部方法。消费方（电源框架）通过 proxy 调用，驱动侧通过 stub 实现。v1_0~v1_2 采用全量复制演进（7→14→18 方法），v1_3/v1_4 采用 extends 继承（+2/+1 方法）。

### 代码位置
| 版本 | 文件 | 方法数 | 演进模式 |
|---|---|---|---|
| v1_0 | v1_0/IPowerInterface.idl:55-127 | 7 | 全量声明 |
| v1_1 | v1_1/IPowerInterface.idl:57-213 | 14 | 全量声明（孤儿版本） |
| v1_2 | v1_2/IPowerInterface.idl:57-268 | 18 | 全量声明 |
| v1_3 | v1_3/IPowerInterface.idl:56-82 | 2（extends v1_2） | extends 继承 |
| v1_4 | v1_4/IPowerInterface.idl:53-68 | 1（extends v1_3） | extends 继承 |

### 数据结构
无内部状态（纯接口声明）；方法参数引用 `PowerTypes.idl`/`RunningLockTypes.idl` 的 enum/struct 与回调接口。

### 接口清单（按功能分组）

**休眠/唤醒控制**：
- `StartSuspend()` — 休眠设备（v1_0:75，@since 3.1）
- `StopSuspend()` — 唤醒设备（v1_0:84，@since 3.1）
- `ForceSuspend()` — 强制休眠（v1_0:93，@since 3.1）
- `Hibernate()` — 休眠（v1_2:221，@since 5.0）
- `SetSuspendTag([in] String tag)` — 设置休眠 tag（S3/ULSR 模式，v1_2:237，@since 5.0）
- `ForceSuspendEx([in] String mode, [in] String tag)` — 扩展强制休眠（mode=auto/ignore_wakelock，tag=mem/ulsr，v1_4:67，@since 7.0）

**运行锁管理**：
- `SuspendBlock([in] String name)` — 持有运行锁（v1_0:104，@since 3.1，@deprecated v1_1+）
- `SuspendUnblock([in] String name)` — 释放运行锁（v1_0:115，@since 3.1，@deprecated v1_1+）
- `HoldRunningLock([in] struct RunningLockInfo info)` — 持有类型化运行锁（v1_1:142，@since 4.0）
- `UnholdRunningLock([in] struct RunningLockInfo info)` — 释放类型化运行锁（v1_1:153，@since 4.0）
- `HoldRunningLockExt([in] struct RunningLockInfo info, [in] unsigned long lockid, [in] String bundleName)` — 扩展持有（v1_1:177，@since 4.1，@deprecated）
- `UnholdRunningLockExt([in] struct RunningLockInfo info, [in] unsigned long lockid, [in] String bundleName)` — 扩展释放（v1_1:189，@since 4.1，@deprecated）

**回调注册**：
- `RegisterCallback([in] IPowerHdiCallback ipowerHdiCallback)` — 注册休眠/唤醒回调（v1_0:66，@since 3.1）
- `RegisterRunningLockCallback([in] IPowerRunningLockCallback iPowerRunningLockCallback)` — 注册运行锁回调（v1_1:202，@since 4.1，@deprecated）
- `UnRegisterRunningLockCallback()` — 注销运行锁回调（v1_1:212，@since 4.1，@deprecated）
- `RegisterPowerCallbackExt([in] IPowerHdiCallbackExt ipowerHdiCallback)` — 注册带 tag 回调（v1_3:68，@since 6.0）
- `UnRegisterPowerCallbackExt([in] IPowerHdiCallbackExt ipowerHdiCallback)` — 注销带 tag 回调（v1_3:81，@since 6.0）

**查询与配置**：
- `PowerDump([out] String info)` — 获取 dump 信息（v1_0:126，@since 3.1）
- `GetWakeupReason([out] String reason)` — 查询唤醒原因（v1_1:164，@since 4.1）
- `SetPowerConfig([in] String scene, [in] String value)` — 设置场景电源配置（v1_2:252，@since 5.0）
- `GetPowerConfig([in] String scene, [out] String value)` — 获取场景电源配置（v1_2:267，@since 5.0）

### 版本演进
- v1_0→v1_1：+7 方法（RunningLock 核心能力 + wakeup reason + 4 个 @deprecated 扩展方法）；SuspendBlock/SuspendUnblock 标 @deprecated。
- v1_1→v1_2：+4 方法（Hibernate/SetSuspendTag/SetPowerConfig/GetPowerConfig，@since 5.0）。
- v1_2→v1_3：+2 方法（RegisterPowerCallbackExt/UnRegisterPowerCallbackExt，@since 6.0），切换 extends 模式。
- v1_3→v1_4：+1 方法（ForceSuspendEx，@since 7.0），extends 继承。

## 实体二：IPowerHdiCallback（休眠/唤醒状态回调接口）

### 职责与能力
`[callback]` 接口，消费方实现后通过 `RegisterCallback` 注册，驱动侧在设备休眠/唤醒时触发。v1_0~v1_2 签名一致（2 方法），v1_3/v1_4 通过 extends 链继承 v1_2 版本。

### 代码位置
| 版本 | 文件 |
|---|---|
| v1_0 | v1_0/IPowerHdiCallback.idl:51-69 |
| v1_1 | v1_1/IPowerHdiCallback.idl:51-69 |
| v1_2 | v1_2/IPowerHdiCallback.idl:51-69 |
| v1_3/v1_4 | （通过 extends 链继承 v1_2 版本） |

### 接口清单
- `OnSuspend()` — 设备进入休眠态回调（:59，@since 3.1）
- `OnWakeup()` — 设备进入唤醒态回调（:68，@since 3.1）

### 版本演进
3 版本（v1_0/v1_1/v1_2）完全一致，无变化。v1_3/v1_4 不重复声明此接口，通过 extends v1_2 继承。v1_3 新增 `IPowerHdiCallbackExt` 作为带 tag 的增强版回调。

## 实体三：IPowerHdiCallbackExt（带 tag 的休眠/唤醒回调，v1_3+）

### 职责与能力
`[callback]` 接口，v1_3 引入（@since 6.0）。作为 `IPowerHdiCallback` 的增强版，在休眠/唤醒事件中携带 tag 参数（休眠模式标识），支撑 SetSuspendTag 设置的特殊休眠模式回调。

### 代码位置
v1_3/IPowerHdiCallbackExt.idl:55-81（v1_4 通过 extends v1_3 继承）。

### 接口清单
- `OnSuspendWithTag([in] String tag)` — 带 tag 的休眠回调（:67，@since 6.0）。注释说明为"OnSuspend 的增强"（:60）。
- `OnWakeupWithTag([in] String tag)` — 带 tag 的唤醒回调（:80，@since 6.0）。注释说明为"OnWakeup 的增强"（:73）。

### 版本演进
v1_3 引入，v1_4 通过 extends 继承，无变化。注意 Doxygen 注释中提及"unregistered via UnRegisterRunningLockCallback"（v1_3/IPowerHdiCallbackExt.idl:49），此为注释笔误（应为 UnRegisterPowerCallbackExt）。

## 实体四：IPowerRunningLockCallback（运行锁回调，v1_1+，@deprecated）

### 职责与能力
`[callback]` 接口，v1_1 引入（@since 4.1），整体标记 @deprecated。设计意图为通知运行锁状态变化，但未投入使用即废弃。

### 代码位置
v1_1/IPowerRunningLockCallback.idl:51-61、v1_2/IPowerRunningLockCallback.idl:51-61。

### 接口清单
- `HandleRunningLockMessage([in] String message)` — 运行锁状态消息回调（:60，@since 4.1，@deprecated）

### 版本演进
v1_1 引入即 @deprecated，v1_2 全量复制保留，v1_3/v1_4 通过 extends v1_2 继承（仍可见但废弃）。

## 实体五：RunningLockInfo（运行锁信息结构体，v1_1+）

### 职责与能力
`HoldRunningLock`/`UnholdRunningLock` 的参数类型，定义运行锁的名称、类型、超时与持有者标识。

### 代码位置
v1_1/RunningLockTypes.idl:104-115、v1_2/RunningLockTypes.idl:104-115（v1_3/v1_4 通过 extends 链继承 v1_2）。

### 数据结构
| 字段 | 类型 | 语义 | 默认值 |
|---|---|---|---|
| name | String | RunningLock 名称，不可为空 | — |
| type | enum RunningLockType | 运行锁类型 | RUNNINGLOCK_BACKGROUND_TASK |
| timeoutMs | int | 超时时长（ms），<0 表示无超时 | 3000 |
| pid | int | 持有者 PID | — |
| uid | int | 持有者 UID | — |

### 版本演进
v1_1 引入，v1_2/v1_3/v1_4 无变化。默认值注释见 v1_1/RunningLockTypes.idl:108（type 默认 RUNNINGLOCK_BACKGROUND_TASK）、:110（timeoutMs 默认 3000）。

## 实体六：RunningLockType / BaseRunningLockType（运行锁类型枚举，v1_1+）

### 职责与能力
`RunningLockInfo.type` 字段的枚举类型。`BaseRunningLockType` 定义 3 个基础锁类型，`RunningLockType` 定义 6 个场景锁类型 + 1 个保留值，通过位运算编码（BACKGROUND 基础位 | 场景位移位）。

### 代码位置
v1_1/RunningLockTypes.idl:48-97、v1_2/RunningLockTypes.idl:48-97。

### 数据结构
**BaseRunningLockType**：
| 枚举值 | 数值 | 语义 |
|---|---|---|
| RUNNINGLOCK_SCREEN | 0 | 保持屏幕常亮 |
| RUNNINGLOCK_BACKGROUND | 1 | 保持 CPU 运行完成后台任务 |
| RUNNINGLOCK_PROXIMITY_SCREEN_CONTROL | 2 | 接近传感器控制屏幕开关 |

**RunningLockType**：
| 枚举值 | 数值 | 编码 |
|---|---|---|
| RUNNINGLOCK_BACKGROUND_PHONE | 3 | BACKGROUND \| 1<<1 |
| RUNNINGLOCK_BACKGROUND_NOTIFICATION | 5 | BACKGROUND \| 1<<2 |
| RUNNINGLOCK_BACKGROUND_AUDIO | 9 | BACKGROUND \| 1<<3 |
| RUNNINGLOCK_BACKGROUND_SPORT | 17 | BACKGROUND \| 1<<4 |
| RUNNINGLOCK_BACKGROUND_NAVIGATION | 33 | BACKGROUND \| 1<<5 |
| RUNNINGLOCK_BACKGROUND_TASK | 65 | BACKGROUND \| 1<<6 |
| RUNNINGLOCK_BUTT | (66) | 保留值 |

### 版本演进
v1_1 引入，v1_2/v1_3/v1_4 无变化。位运算编码注释见 v1_1/RunningLockTypes.idl:72-92。

## 实体七：PowerHdfState（电源状态枚举）

### 职责与能力
枚举设备电源状态，3 值。作为电源状态语义参照（不在接口方法参数中直接使用，供消费方理解状态语义）。

### 代码位置
v1_0/PowerTypes.idl:82-89（v1_1/v1_2 一致，v1_3/v1_4 继承）。

### 数据结构
| 枚举值 | 数值 | 语义 |
|---|---|---|
| AWAKE | 0 | 唤醒态 |
| INACTIVE | 1 | 非活跃态 |
| SLEEP | 2 | 睡眠态 |

### 版本演进
4 版本一致，无变化，无 @deprecated 标注。

## 实体八：PowerHdfCmd / PowerHdfCallbackCmd（命令参数枚举，@deprecated）

### 职责与能力
v1_0 引入的命令参数枚举，用于 IPC 命令码语义参照。v1_1 起整体标记 @deprecated（hdi-gen 自动生成 IPC 码值，这两个枚举不再用于实际命令分发）。

### 代码位置
v1_0/PowerTypes.idl:48-75（v1_1/v1_2 标 @deprecated，v1_3/v1_4 继承）。

### 数据结构
**PowerHdfCmd**（7 值，@deprecated v1_1+）：CMD_REGISTER_CALLBCK=0, CMD_START_SUSPEND, CMD_STOP_SUSPEND, CMD_FORCE_SUSPEND, CMD_SUSPEND_BLOCK, CMD_SUSPEND_UNBLOCK, CMD_DUMP

**PowerHdfCallbackCmd**（2 值，@deprecated v1_1+）：CMD_ON_SUSPEND=0, CMD_ON_WAKEUP

### 版本演进
v1_0 引入，v1_1/v1_2 标 @deprecated 但保留（全量复制），v1_3/v1_4 通过 extends 继承（仍可见但废弃）。注意 `CMD_REGISTER_CALLBCK` 存在拼写错误（应为 CALLBACK），为源码原始状态（v1_0/PowerTypes.idl:50）。
