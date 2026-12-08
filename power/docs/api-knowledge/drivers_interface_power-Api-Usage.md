# drivers_interface_power API场景用法

面向SDD需求开发的场景知识：**需求场景 → API组合 → 用法骨架 → 约束检查点**。每节回答"要做X需求，用哪些API、怎么组合、坑在哪"。场景选取标准：SDD需求开发中反复出现的调用模式（回调订阅、运行锁管理、电源状态控制）。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4` | 生成日期：2026-12-01 | 代码路径均相对组件子目录解析
>
> 单API契约见 [drivers_interface_power-Api.md](drivers_interface_power-Api.md)；新增API规范见 [api-conventions.md](api-conventions.md)。
>
> **说明**：以下用法骨架展示 HDI 客户端调用模式。proxy/callback 头文件与 proxy 获取 API 均由 `hdi-gen` 构建期生成，源码仓不含生成产物，故骨架中确切头文件包含路径、命名空间与 `Get()` 形态标注为待核实——以生成产物为准，骨架仅作模式参照。

## 场景：订阅电源状态变化回调（含 v1_3 带 tag 增强）

| 子维度 | 内容 |
|---|---|
| 需求描述 | 电源管理服务需感知设备休眠/唤醒状态迁移以做亮灭屏与状态机切换。SDD 设计时需先确定三件事：①调用方为电源管理服务（HDI 客户端）；②权限/AccessToken 由上层服务校验（待核实）；③回调为异步通知，受理成功≠状态迁移完成。 |
| 涉及API | [IPowerInterface](drivers_interface_power-Api.md)：`RegisterCallback`（v1_0，@since 3.1）+ [IPowerHdiCallback](drivers_interface_power-Api.md)（`OnSuspend`/`OnWakeup`）；v1_3 增强版 `RegisterPowerCallbackExt`/`UnRegisterPowerCallbackExt`（@since 6.0）+ [IPowerHdiCallbackExt](drivers_interface_power-Api.md)（`OnSuspendWithTag`/`OnWakeupWithTag`），配合 `SetSuspendTag`（@since 5.0）。 |
| 用法骨架 | 见下方代码块：实现回调对象 → 注册（v1_3 用 Ext 版）→ `SetSuspendTag` 设置 tag → 状态迁移后回调回传 tag。 |
| 约束检查点 | 回调实现须线程安全（服务端线程触发）；注册与注销须成对（`RegisterPowerCallbackExt`/`UnRegisterPowerCallbackExt`）；v1_3 客户端依赖 v1_2 proxy（见 `v1_3/BUILD.gn`）；tag 须在 suspend 前由 `SetSuspendTag` 设置，回调回传的 tag 与之一致。 |
| 常见错误 | 用旧版 `RegisterCallback` 注册却期望收到 tag（旧回调 `OnSuspend`/`OnWakeup` 不带 tag，须改用 Ext 版）；进程退出未注销回调导致回调悬空。 |

```cpp
// HDI 客户端订阅电源状态回调（v1_3 带 tag 增强版）
// 待核实：以下头文件包含路径、命名空间、Get() 形态均由 hdi-gen 生成，以生成产物为准
#include <v1_3/ipower_interface.h>
#include <v1_3/ipower_hdi_callback_ext.h>
using namespace OHOS::HDI::Power::V1_3;

class PowerCallbackExt : public IPowerHdiCallbackExt {
public:
    void OnSuspendWithTag(const std::string& tag) override
    {
        // 休眠后处理：按 tag 区分休眠场景
    }
    void OnWakeupWithTag(const std::string& tag) override
    {
        // 唤醒后处理
    }
};

void SubscribePowerCallback()
{
    // 待核实：proxy 获取 API 由 hdi-gen 生成，服务名 power_interface_service
    sptr<IPowerInterface> power = IPowerInterface::Get();
    if (power == nullptr) { return; }  // 获取失败处理

    sptr<IPowerHdiCallbackExt> cb = new PowerCallbackExt();
    int32_t ret = power->RegisterPowerCallbackExt(cb);
    if (ret != HDF_SUCCESS) { /* 注册失败处理 */ }

    // 设置下次 suspend 的 tag（与 OnSuspendWithTag 回传对应）
    ret = power->SetSuspendTag("deep_sleep");
    if (ret != HDF_SUCCESS) { /* 设置失败处理 */ }
}
```

## 场景：运行锁申请与管理

| 子维度 | 内容 |
|---|---|
| 需求描述 | 后台任务（音频/导航/运动/通知等）执行期间需阻止设备休眠。SDD 设计时需先确定：①调用方身份与 PID/UID；②运行锁类型（`RunningLockType`）选择；③超时策略（`timeoutMs < 0` 表示无超时）。 |
| 涉及API | [IPowerInterface](drivers_interface_power-Api.md)：`HoldRunningLock`/`UnholdRunningLock`（@since 4.0，推荐）；数据类型 `RunningLockInfo`/`RunningLockType`/`BaseRunningLockType`（见 `v1_2/RunningLockTypes.idl`）；旧版 `SuspendBlock`/`SuspendUnblock`（@since 3.1，@deprecated）与 `HoldRunningLockExt`/`UnholdRunningLockExt`（@deprecated）不应使用。 |
| 用法骨架 | 见下方代码块：构造 `RunningLockInfo` → `HoldRunningLock` → 执行任务 → `UnholdRunningLock` 成对释放。 |
| 约束检查点 | `name` 不可为空；`type` 须取合法枚举值（BACKGROUND_PHONE=3/NOTIFICATION=5/AUDIO=9/SPORT=17/NAVIGATION=33/TASK=65）；类型与当前锁冲突时 `HoldRunningLock` 返回 `HDF_FAILED`（须处理该分支）；`timeoutMs < 0` 表示无超时；持锁与释锁须成对，释锁用同一 `RunningLockInfo`。 |
| 常见错误 | 持锁后未释放导致设备无法休眠（资源泄漏）；类型冲突时未处理 `HDF_FAILED` 仍以为持锁成功；误用 `@deprecated` 的 `SuspendBlock`（按名持锁，无类型/超时/PID 语义）。 |

```cpp
// 运行锁申请与管理（@since 4.0）
// 待核实：头文件包含路径、命名空间、Get() 形态由 hdi-gen 生成
#include <v1_2/ipower_interface.h>
#include <v1_2/running_lock_types.h>   // RunningLockInfo / RunningLockType
using namespace OHOS::HDI::Power::V1_2;

void HoldLockForBackgroundAudio()
{
    sptr<IPowerInterface> power = IPowerInterface::Get();  // 待核实
    if (power == nullptr) { return; }

    RunningLockInfo info;
    info.name = "bg_audio_lock";                              // 不可为空
    info.type = RunningLockType::RUNNINGLOCK_BACKGROUND_AUDIO;
    info.timeoutMs = -1;                                      // <0 表示无超时
    info.pid = getpid();
    info.uid = getuid();

    int32_t ret = power->HoldRunningLock(info);
    if (ret == HDF_FAILED) { /* 运行锁类型与当前锁冲突 */ return; }
    if (ret != HDF_SUCCESS) { /* 其它失败 */ return; }

    // ... 执行后台音频任务 ...

    ret = power->UnholdRunningLock(info);   // 必须成对释放
    if (ret != HDF_SUCCESS) { /* 释放失败处理 */ }
}
```

## 场景：电源状态控制与休眠模式选择

| 子维度 | 内容 |
|---|---|
| 需求描述 | 系统需主动触发设备休眠/唤醒，并按场景选择不同睡眠模式（标准 S3 vs 内核/硬件支持的特殊模式）。SDD 设计时需先确定：①调用方为电源管理服务；②同步/异步边界（受理返回≠迁移完成，完成经回调通知）；③是否需 tag 场景。 |
| 涉及API | [IPowerInterface](drivers_interface_power-Api.md)：`StartSuspend`/`StopSuspend`/`ForceSuspend`（@since 3.1）、`Hibernate`（@since 5.0）、`SetSuspendTag`（@since 5.0）、`SetPowerConfig`/`GetPowerConfig`（@since 5.0）、`GetWakeupReason`（@since 4.1）。 |
| 用法骨架 | 见下方代码块：取 proxy → `SetSuspendTag`（如需特殊模式）→ `StartSuspend`/`Hibernate` → 回调通知迁移完成 → `StopSuspend` 唤醒 → `GetWakeupReason` 查询唤醒原因。 |
| 约束检查点 | 受理成功≠执行完成（状态迁移异步、经回调通知）；`SetSuspendTag` 须在 suspend 前设置，未设置走标准 S3；`Hibernate` 与 `StartSuspend` 语义差异待核实（IDL 仅声明均为休眠）；`SetPowerConfig`/`GetPowerConfig` 的 scene 名由电源配置 JSON 定义（待核实配置文件位置）。 |
| 常见错误 | 以 `StartSuspend` 返回值推断休眠已完成（应等回调）；未设 tag 却误以为走了特殊睡眠模式；唤醒后未调 `GetWakeupReason` 区分唤醒来源。 |

```cpp
// 电源状态控制与休眠模式选择
// 待核实：头文件包含路径、命名空间、Get() 形态由 hdi-gen 生成
#include <v1_2/ipower_interface.h>
using namespace OHOS::HDI::Power::V1_2;

void EnterSpecialSuspendMode()
{
    sptr<IPowerInterface> power = IPowerInterface::Get();  // 待核实
    if (power == nullptr) { return; }

    // 设置 suspend tag 触发特殊睡眠模式；未设置则走标准 S3
    int32_t ret = power->SetSuspendTag("mem");
    if (ret != HDF_SUCCESS) { /* 失败处理 */ }

    ret = power->StartSuspend();   // 受理返回，迁移完成经回调异步通知
    if (ret != HDF_SUCCESS) { /* 失败处理 */ }
}

void WakeupAndQueryReason()
{
    sptr<IPowerInterface> power = IPowerInterface::Get();  // 待核实
    if (power == nullptr) { return; }

    power->StopSuspend();   // 唤醒设备
    std::string reason;
    int32_t ret = power->GetWakeupReason(reason);  // @since 4.1
    if (ret != HDF_SUCCESS) { /* 失败处理 */ }
    // reason 区分唤醒来源
}
```
