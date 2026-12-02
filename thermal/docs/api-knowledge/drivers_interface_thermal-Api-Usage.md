# drivers_interface_thermal API场景用法

面向 SDD 需求开发的场景知识：**需求场景 → API组合 → 用法骨架 → 约束检查点**。每节回答"要做X需求，用哪些API、怎么组合、坑在哪"。本部件为 HDI 接口定义仓，下列用法骨架展示 HDI 客户端标准调用模式，其中接口名、方法名、数据结构字段均源自 `v1_1/*.idl`；proxy/callback 头文件与具体获取符号由 hdi-gen 构建期生成（含于 thermal_idl_headers 目标），本仓不含生成产物，故以注释说明生成路径，不臆测具体生成头文件名。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4`（生成日期 2026-12-01）
> 单API契约见 [API实体知识](drivers_interface_thermal-Api.md)；新增API规范见 [api-conventions.md](api-conventions.md)。

## 场景：订阅热档位变化回调

| 子维度 | 内容 |
|---|---|
| 需求描述 | thermal_manager 需在设备温度变化时实时获取热区数据以驱动温控策略。SDD 设计时先确定三件事：调用方身份（系统服务）、同步/异步边界（注册为同步、上报为异步回调）、生命周期（业务结束时注销）。 |
| 涉及API | IThermalInterface.Register / Unregister（@since 3.1）；IThermalCallback.OnThermalDataEvent（@since 3.1）。详见 [API实体知识](drivers_interface_thermal-Api.md) 的 IThermalInterface、IThermalCallback 节 |
| 用法骨架 | 见下方代码块：实现回调 → 取代理 → 注册 → 处理上报 → 注销 |
| 约束检查点 | ①回调由驱动侧线程触发，OnThermalDataEvent 实现须线程安全；②Register 返回值是"受理"码，回调是否真正生效依赖驱动侧热监测已启用；③退出前必须 Unregister，否则回调对象泄漏且驱动侧持续上报；④使用 v1_1 版本须链接 libthermal_proxy_1.1 |
| 常见错误 | 表现：注册成功但收不到回调 → 根因：驱动侧热监测未启用或上报阈值未触发 → 正确做法：核实外设驱动热区配置；表现：进程退出后驱动侧仍回调 → 根因：未 Unregister → 正确做法：在析构/退出路径成对注销 |

```cpp
// 订阅热档位变化回调（基于 v1_1 IDL；生成头文件由 hdi-gen 产出，路径以 out/ 为准）
#include "hdf_log.h"
// 生成头文件（hdi-gen 从 v1_1/*.idl 生成，命名以产物为准）：
//   IThermalInterface 代理、IThermalCallback 基类、ThermalTypes 结构体

// 1. 客户端实现回调：OnThermalDataEvent（@since 3.1）
class ThermalCallbackImpl : public IThermalCallback {
public:
    void OnThermalDataEvent(const HdfThermalCallbackInfo &event) override
    {
        for (const auto &zone : event.info) {
            HDF_LOGI("thermal event: type=%{public}s temp=%{public}d", zone.type.c_str(), zone.temp);
        }
    }
};

void SubscribeThermal()
{
    // 2. 取 HDI 服务代理（服务名 thermal_interface_service，见 v1_1/BUILD.gn 的 module_name）
    sptr<IThermalInterface> thermal = IThermalInterface::Get();  // 具体获取 API 以 hdi-gen 产物为准
    if (thermal == nullptr) {
        HDF_LOGE("get thermal service failed");
        return;
    }
    // 3. 注册回调（同步受理）
    sptr<ThermalCallbackImpl> cb = new ThermalCallbackImpl();
    int32_t ret = thermal->Register(cb);
    if (ret != HDF_SUCCESS) {
        HDF_LOGE("register failed: %{public}d", ret);
        return;
    }
    // 4. 业务运行期间由驱动侧异步回调 OnThermalDataEvent ...
    // 5. 退出前注销（必须成对）
    thermal->Unregister();
}
```

## 场景：设置热温控等级与查询温度

| 子维度 | 内容 |
|---|---|
| 需求描述 | thermal_manager 根据档位策略对 CPU/GPU 限频、限制充电电流、隔离 CPU 核，并查询当前热区温度校验策略效果。SDD 设计时先确定：调用方身份（系统服务）、参数范围（频率/电流/核数，IDL 仅声明 int 未给边界）、受理与执行的异步边界。 |
| 涉及API | IThermalInterface.SetCpuFreq / SetGpuFreq / SetBatteryCurrent / IsolateCpu（@since 3.1 前 3 个、IsolateCpu @since 4.0）；IThermalInterface.GetThermalZoneInfo（@since 3.1）。详见 [API实体知识](drivers_interface_thermal-Api.md) 的 IThermalInterface 节 |
| 用法骨架 | 见下方代码块：取代理 → 依次下发限频/限流/核隔离 → 查询热信息快照 → 校验错误码 |
| 约束检查点 | ①SetXxx 返回 HDF_SUCCESS 仅表示"下发受理"，实际生效由驱动执行，不得以返回值推断硬件已限频；②参数边界（freq/current/num 取值范围）IDL 未声明，须与驱动实现侧约定，越界由驱动返回错误码；③IsolateCpu、GetThermalZoneInfo 查询为同步返回快照，不代表实时持续值；④v1_1 才有 IsolateCpu，若消费 v1_0 代理则无此方法 |
| 常见错误 | 表现：SetCpuFreq 返回成功但频率未变 → 根因：受理≠执行完成，或参数超出驱动支持范围 → 正确做法：用 GetThermalZoneInfo 或其他渠道交叉核实并检查参数；表现：调用 v1_0 代理时找不到 IsolateCpu → 根因：该方法 @since 4.0 仅 v1_1 提供 → 正确做法：确认链接的是 v1_1 proxy 库 |

```cpp
// 设置热温控等级并查询温度（基于 v1_1 IDL；生成头文件由 hdi-gen 产出）
#include "hdf_log.h"
#include "hdf_base.h"  // HDF_SUCCESS 定义于 hdf_core 框架

void ApplyThermalLevel()
{
    sptr<IThermalInterface> thermal = IThermalInterface::Get();  // 以 hdi-gen 产物为准
    if (thermal == nullptr) {
        HDF_LOGE("get thermal service failed");
        return;
    }
    // 下发限频/限流（受理码，实际生效由驱动执行）
    int32_t ret = thermal->SetCpuFreq(1400000);      // @since 3.1，单位与范围以驱动约定为准
    if (ret != HDF_SUCCESS) { HDF_LOGE("SetCpuFreq failed: %{public}d", ret); }
    ret = thermal->SetGpuFreq(600000);                // @since 3.1
    if (ret != HDF_SUCCESS) { HDF_LOGE("SetGpuFreq failed: %{public}d", ret); }
    ret = thermal->SetBatteryCurrent(500);            // @since 3.1，单位 mA
    if (ret != HDF_SUCCESS) { HDF_LOGE("SetBatteryCurrent failed: %{public}d", ret); }
    ret = thermal->IsolateCpu(2);                     // @since 4.0（仅 v1_1）
    if (ret != HDF_SUCCESS) { HDF_LOGE("IsolateCpu failed: %{public}d", ret); }

    // 查询当前热信息快照（@since 3.1，同步返回）
    HdfThermalCallbackInfo info;
    ret = thermal->GetThermalZoneInfo(info);
    if (ret != HDF_SUCCESS) { HDF_LOGE("GetThermalZoneInfo failed: %{public}d", ret); return; }
    for (const auto &zone : info.info) {
        HDF_LOGI("zone type=%{public}s temp=%{public}d", zone.type.c_str(), zone.temp);
    }
}
```

## 场景：风扇转速控制与故障监听（v1_1）

| 子维度 | 内容 |
|---|---|
| 需求描述 | 设备具备风扇硬件时，thermal_manager 需监听风扇故障与转速变化以做告警与调速。SDD 设计时先确定：设备是否具备风扇硬件（无风扇设备此场景不适用）、调用方身份（系统服务）、回调线程与注销时机。此场景仅 v1_1（@since 4.0）支持。 |
| 涉及API | IThermalInterface.RegisterFanCallback / UnregisterFanCallback（@since 4.0）；IFanCallback.OnFanDataEvent（@since 4.0）。详见 [API实体知识](drivers_interface_thermal-Api.md) 的 IThermalInterface、IFanCallback 节 |
| 用法骨架 | 见下方代码块：实现风扇回调 → 取 v1_1 代理 → 注册 → 处理风扇事件 → 注销 |
| 约束检查点 | ①此场景要求 v1_1（@since 4.0），v1_0 无 RegisterFanCallback/IFanCallback；②OnFanDataEvent 由驱动侧线程回调，实现须线程安全；③承载结构体复用 HdfThermalCallbackInfo（type/temp），风扇转速的具体承载字段待核实，解析时须与驱动侧约定；④退出前必须 UnregisterFanCallback；③设备无风扇硬件时外设驱动不提供风扇上报，注册可能无效 |
| 常见错误 | 表现：v1_0 代理上调用 RegisterFanCallback 编译/链接失败 → 根因：该方法 @since 4.0 仅 v1_1 提供 → 正确做法：升级到 v1_1 proxy 库；表现：收到回调但转速字段错位 → 根因：复用 type/temp 结构承载风扇数据，字段语义未与驱动对齐 → 正确做法：核实外设驱动对风扇数据的承载约定 |

```cpp
// 风扇转速控制与故障监听（v1_1，@since 4.0；生成头文件由 hdi-gen 产出）
#include "hdf_log.h"

// 1. 客户端实现风扇回调：OnFanDataEvent（@since 4.0）
class FanCallbackImpl : public IFanCallback {
public:
    void OnFanDataEvent(const HdfThermalCallbackInfo &event) override
    {
        // 复用 HdfThermalCallbackInfo；风扇转速承载字段待核实，按驱动约定解析
        for (const auto &zone : event.info) {
            HDF_LOGI("fan event: type=%{public}s value=%{public}d", zone.type.c_str(), zone.temp);
        }
    }
};

void SubscribeFan()
{
    sptr<IThermalInterface> thermal = IThermalInterface::Get();  // v1_1 代理，以 hdi-gen 产物为准
    if (thermal == nullptr) {
        HDF_LOGE("get thermal service failed");
        return;
    }
    // 2. 注册风扇回调（@since 4.0，仅 v1_1）
    sptr<FanCallbackImpl> cb = new FanCallbackImpl();
    int32_t ret = thermal->RegisterFanCallback(cb);
    if (ret != HDF_SUCCESS) {
        HDF_LOGE("RegisterFanCallback failed: %{public}d", ret);
        return;
    }
    // 3. 业务期间由驱动侧异步回调 OnFanDataEvent 上报风扇故障/转速 ...
    // 4. 退出前注销（必须成对）
    thermal->UnregisterFanCallback();
}
```
