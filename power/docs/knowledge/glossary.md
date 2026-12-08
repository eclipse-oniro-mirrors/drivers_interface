# drivers_interface_power 术语表

> 按拼音/字母排序。首次接触某个术语时先查此表，再按"读取"栏深入。
>
> 本仓为 IDL 定义仓，术语聚焦接口定义层面；proxy/stub/错误码/测试/驱动实现相关术语标注"由 hdi-gen 生成"或"在消费方/驱动仓"。

## 接口术语

| 术语 | 英文/标识符 | 含义 | 读取 |
|---|---|---|---|
| 孤儿版本 | v1_1 | 不在 bundle.json sub_component 与 inner_kits 中的版本，BUILD.gn 保留可被外部引用 | bundle.json:33-36（无 v1_1）、v1_1/BUILD.gn |
| 强制休眠 | ForceSuspend / ForceSuspendEx | 强制设备进入休眠；v1_4 的 Ex 版本支持 mode（auto/ignore_wakelock）与 tag（mem/ulsr） | v1_0/IPowerInterface.idl:93、v1_4/IPowerInterface.idl:67 |
| 休眠 | Hibernate / StartSuspend | 设备进入休眠状态；StartSuspend 为基础休眠（v1_0），Hibernate 为 @since 5.0 新增 | v1_0/IPowerInterface.idl:75、v1_2/IPowerInterface.idl:221 |
| 运行锁 | RunningLock | 阻止设备休眠的锁机制，按场景类型（PHONE/AUDIO/NAVIGATION 等）区分 | v1_1/RunningLockTypes.idl |
| 运行锁信息 | RunningLockInfo | 运行锁结构体（name/type/timeoutMs/pid/uid），v1_1 引入 | v1_1/RunningLockTypes.idl:104-115 |
| 运行锁类型 | RunningLockType | 运行锁场景类型枚举（6 值，位运算编码），v1_1 引入 | v1_1/RunningLockTypes.idl:68-97 |
| 基础运行锁类型 | BaseRunningLockType | 运行锁基础类型枚举（SCREEN/BACKGROUND/PROXIMITY_SCREEN_CONTROL），v1_1 引入 | v1_1/RunningLockTypes.idl:48-61 |
| 电源状态 | PowerHdfState | 设备电源状态枚举（AWAKE/INACTIVE/SLEEP） | v1_0/PowerTypes.idl:82-89 |
| 电源回调 | IPowerHdiCallback | 休眠/唤醒状态回调接口（OnSuspend/OnWakeup），v1_0 引入 | v1_0/IPowerHdiCallback.idl:51-69 |
| 电源扩展回调 | IPowerHdiCallbackExt | 带 tag 的休眠/唤醒回调（OnSuspendWithTag/OnWakeupWithTag），v1_3 引入 | v1_3/IPowerHdiCallbackExt.idl:55-81 |
| 运行锁回调 | IPowerRunningLockCallback | 运行锁状态回调（HandleRunningLockMessage），v1_1 引入，@deprecated | v1_1/IPowerRunningLockCallback.idl:51-61 |
| 唤醒原因 | GetWakeupReason | 查询系统唤醒原因，v1_1 引入（@since 4.1） | v1_1/IPowerInterface.idl:164 |
| 休眠标签 | SetSuspendTag | 设置特殊休眠模式 tag（如 S3/ULSR），v1_2 引入（@since 5.0） | v1_2/IPowerInterface.idl:237 |
| 电源配置 | SetPowerConfig/GetPowerConfig | 按 scene 读写电源配置文件值，v1_2 引入（@since 5.0） | v1_2/IPowerInterface.idl:252/267 |

## 类型标识表

| 类型 | 种类 | 定义位置 | 引入版本 | 说明 |
|---|---|---|---|---|
| `PowerHdfCmd` | enum | PowerTypes.idl | v1_0 | 7 值：CMD_REGISTER_CALLBCK=0 … CMD_DUMP=6；v1_1+ 标 @deprecated |
| `PowerHdfCallbackCmd` | enum | PowerTypes.idl | v1_0 | 2 值：CMD_ON_SUSPEND=0, CMD_ON_WAKEUP=1；v1_1+ 标 @deprecated |
| `PowerHdfState` | enum | PowerTypes.idl | v1_0 | 3 值：AWAKE=0, INACTIVE=1, SLEEP=2 |
| `BaseRunningLockType` | enum | RunningLockTypes.idl | v1_1 | 3 值：SCREEN=0, BACKGROUND=1, PROXIMITY_SCREEN_CONTROL=2 |
| `RunningLockType` | enum | RunningLockTypes.idl | v1_1 | 7 值：PHONE=3, NOTIFICATION=5, AUDIO=9, SPORT=17, NAVIGATION=33, TASK=65, BUTT(66) |
| `RunningLockInfo` | struct | RunningLockTypes.idl | v1_1 | 5 字段：name(String), type(enum), timeoutMs(int), pid(int), uid(int) |
| `IPowerInterface` | interface | IPowerInterface.idl | v1_0 | 主接口；v1_0=7, v1_1=13, v1_2=16, v1_3=extends+2, v1_4=extends+1 |
| `IPowerHdiCallback` | [callback] interface | IPowerHdiCallback.idl | v1_0 | 2 方法：OnSuspend/OnWakeup；v1_0~v1_2 一致 |
| `IPowerRunningLockCallback` | [callback] interface | IPowerRunningLockCallback.idl | v1_1 | 1 方法：HandleRunningLockMessage（@deprecated） |
| `IPowerHdiCallbackExt` | [callback] interface | IPowerHdiCallbackExt.idl | v1_3 | 2 方法：OnSuspendWithTag/OnWakeupWithTag（@since 6.0） |

## 版本与配置表

| 版本 | 目录 | 包名 | 演进模式 | 方法增量 | bundle.json 构建 | inner_kits 导出 | innerapi | LOG_DOMAIN | sequenceable_ext_deps |
|---|---|---|---|---|---|---|---|---|---|
| v1_0 | `v1_0/` | `ohos.hdi.power.v1_0` | 全量 | 7（基础） | 是 | proxy/stub/headers 1.0 | chipsetsdk | 0xD002511 | ✓ |
| v1_1 | `v1_1/` | `ohos.hdi.power.v1_1` | 全量 | +7（RunningLock+ wakeup reason） | **否（孤儿）** | **否** | chipsetsdk | 无 | 无 |
| v1_2 | `v1_2/` | `ohos.hdi.power.v1_2` | 全量 | +4（Hibernate/SuspendTag/PowerConfig） | 是 | proxy/stub/headers 1.2 | chipsetsdk | 0xD002511 | ✓ |
| v1_3 | `v1_3/` | `ohos.hdi.power.v1_3` | extends v1_2 | +2（RegisterPowerCallbackExt） | 是 | proxy/stub/headers 1.3 | chipsetsdk | 0xD002511 | ✓ |
| v1_4 | `v1_4/` | `ohos.hdi.power.v1_4` | extends v1_3 | +1（ForceSuspendEx） | 是 | proxy/stub/headers 1.4 | 无 | 0xD002511 | ✓ |

### bundle.json 关键配置

| 字段 | 值 | 读取 |
|---|---|---|
| name | `@ohos/drivers_interface_power` | bundle.json:2 |
| version | 3.2 | bundle.json:4 |
| subsystem | hdf | bundle.json:14 |
| adapted_system_type | small, standard | bundle.json:15-18 |
| rom / ram | 675KB / 1024KB | bundle.json:19-20 |
| deps.components | ipc, hdf_core, hilog, c_utils, bounds_checking_function | bundle.json:22-28 |
| sub_component | v1_0, v1_2, v1_3, v1_4（**无 v1_1**） | bundle.json:33-36 |
| inner_kits | 4 版本 × 3 件套（v1_0/v1_2/v1_3/v1_4，**无 v1_1**） | bundle.json:40-136 |

### 各版本方法清单（有效方法，不含 @deprecated 标注但保留的方法）

| 方法 | v1_0 | v1_1 | v1_2 | v1_3 | v1_4 | @since | 状态 |
|---|:---:|:---:|:---:|:---:|:---:|---|---|
| RegisterCallback | ✓ | ✓ | ✓ | (extends) | (extends) | 3.1 | 有效 |
| StartSuspend | ✓ | ✓ | ✓ | (extends) | (extends) | 3.1 | 有效 |
| StopSuspend | ✓ | ✓ | ✓ | (extends) | (extends) | 3.1 | 有效 |
| ForceSuspend | ✓ | ✓ | ✓ | (extends) | (extends) | 3.1 | 有效 |
| SuspendBlock | ✓ | ✓ | ✓ | (extends) | (extends) | 3.1 | @deprecated(v1_1+) |
| SuspendUnblock | ✓ | ✓ | ✓ | (extends) | (extends) | 3.1 | @deprecated(v1_1+) |
| PowerDump | ✓ | ✓ | ✓ | (extends) | (extends) | 3.1 | 有效 |
| HoldRunningLock | — | ✓ | ✓ | (extends) | (extends) | 4.0 | 有效 |
| UnholdRunningLock | — | ✓ | ✓ | (extends) | (extends) | 4.0 | 有效 |
| GetWakeupReason | — | ✓ | ✓ | (extends) | (extends) | 4.1 | 有效 |
| HoldRunningLockExt | — | ✓ | ✓ | (extends) | (extends) | 4.1 | @deprecated |
| UnholdRunningLockExt | — | ✓ | ✓ | (extends) | (extends) | 4.1 | @deprecated |
| RegisterRunningLockCallback | — | ✓ | ✓ | (extends) | (extends) | 4.1 | @deprecated |
| UnRegisterRunningLockCallback | — | ✓ | ✓ | (extends) | (extends) | 4.1 | @deprecated |
| Hibernate | — | — | ✓ | (extends) | (extends) | 5.0 | 有效 |
| SetSuspendTag | — | — | ✓ | (extends) | (extends) | 5.0 | 有效 |
| SetPowerConfig | — | — | ✓ | (extends) | (extends) | 5.0 | 有效 |
| GetPowerConfig | — | — | ✓ | (extends) | (extends) | 5.0 | 有效 |
| RegisterPowerCallbackExt | — | — | — | ✓ | (extends) | 6.0 | 有效 |
| UnRegisterPowerCallbackExt | — | — | — | ✓ | (extends) | 6.0 | 有效 |
| ForceSuspendEx | — | — | — | — | ✓ | 7.0 | 有效 |

> "(extends)" 表示该方法通过 extends 继承链可见，不在该版本 IDL 中显式声明。

相关机制展开见 [power-Technology.md](power-Technology.md)；类型实体详解见 [power-Entity.md](power-Entity.md)。
