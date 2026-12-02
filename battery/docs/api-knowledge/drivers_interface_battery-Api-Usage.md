# drivers_interface_battery API场景用法

面向SDD需求开发的场景知识：**需求场景 → API组合 → 用法骨架 → 约束检查点**。每节回答"要做X需求，用哪些API、怎么组合、坑在哪"。场景选取标准：SDD需求开发中反复出现的调用模式（消费方接入、能力扩展、状态订阅、配置变更等）。

本仓为 HDI 接口定义仓，proxy/stub 由 hdi-gen 构建期生成；以下用法骨架展示 HDI 客户端（电池服务侧）的标准调用模式，使用 hdi-gen 生成的 proxy/回调类，符号名为生成物约定形态（实际生成符号以 out/ 产物为准）。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4` | 生成日期：2026-12-01
>
> 单API契约见 [API实体知识](drivers_interface_battery-Api.md)；新增API规范见 [api-conventions.md](api-conventions.md)。

## 场景：电池服务订阅电池信息变化

| 子维度 | 内容 |
|---|---|
| 需求描述 | 电池服务需在电池信息（电量/电压/温度/健康等）变化时被动接收通知并向上层广播。设计时需先确定三件事：调用方身份（系统侧电池服务）、权限（HDI 系统侧调用，无 ohos.permission 声明）、同步/异步边界（Register 同步受理，Update 异步回调） |
| 涉及API | IBatteryInterface.Register、IBatteryInterface.UnRegister、IBatteryCallback.Update（见 [drivers_interface_battery-Api.md](drivers_interface_battery-Api.md) 对应节） |
| 用法骨架 | 实现回调对象 → 获取 proxy → Register 注册 → 在 Update 中处理 BatteryInfo → 退出前 UnRegister 注销 |
| 约束检查点 | 回调对象生命周期须覆盖 Register 到 UnRegister 全过程（过早释放致悬空回调）；Update 内不得阻塞或反向同步调用查询方法（死锁风险）；UnRegister 必须在服务退出/不再订阅时调用（避免驱动侧残留回调引用）；BatteryInfo 字段随版本扩展，v2_0 含 uevent，消费方按所用 proxy 版本对齐 |
| 常见错误 | 表现：注册后收不到回调 → 根因：回调对象未正确传入或驱动侧未加载 → 正确做法：确认 Register 返回 HDF_SUCCESS 且驱动服务已注册；表现：注销后仍被回调 → 根因：未调用 UnRegister 或调用失败 → 正确做法：退出路径确保 UnRegister 执行 |

```cpp
// 用法骨架：订阅电池信息变化（使用 hdi-gen 生成的 v2_0 proxy/回调类）
// 符号为 hdi-gen 生成物约定形态，实际以 out/ 产物为准
#include <unistd.h>
#include "v2_0/ibattery_interface.h"      // hdi-gen 生成的 proxy 头文件
#include "v2_0/ibattery_callback.h"       // hdi-gen 生成的回调基类头文件

using namespace OHOS::HDI::Battery::V2_0;

// 1. 实现回调：重写 Update 处理变化通知
class BatteryInfoCallback : public IBatteryCallback {
public:
    int32_t Update(const BatteryInfo &event) override
    {
        // 处理最新 BatteryInfo（如刷新缓存、向上层广播）
        // 注意：勿在此阻塞或反向同步调用 IBatteryInterface 查询方法
        return HDF_SUCCESS;
    }
};

void SubscribeBatteryInfo()
{
    // 2. 获取 HDI 服务 proxy（入口符号以生成产物为准）
    sptr<IBatteryInterface> batteryIf = IBatteryInterface::Get();
    if (batteryIf == nullptr) {
        return;  // 驱动未加载
    }

    // 3. 注册回调
    sptr<IBatteryCallback> cb = new BatteryInfoCallback();
    int32_t ret = batteryIf->Register(cb);
    if (ret != HDF_SUCCESS) {
        return;  // 注册失败
    }

    // 4. ...运行期由驱动侧回调 Update 推送变化...

    // 5. 不再订阅时注销（退出路径必须执行）
    batteryIf->UnRegister();
}
```

## 场景：获取电池完整信息

| 子维度 | 内容 |
|---|---|
| 需求描述 | 电池服务需一次性获取全部电池信息（电量、电压、温度、健康、充电类型等聚合数据）用于状态展示或策略决策。设计时需先确定：调用方身份（系统侧）、同步边界（GetBatteryInfo 同步返回，结果经 out 参数回填） |
| 涉及API | IBatteryInterface.GetBatteryInfo（聚合查询）；按需单项查询 IBatteryInterface.GetCapacity/GetVoltage/GetTemperature/GetHealthState/GetPluggedType/GetChargeState/GetChargeType 等（见 [drivers_interface_battery-Api.md](drivers_interface_battery-Api.md)） |
| 用法骨架 | 获取 proxy → 调 GetBatteryInfo 取聚合 BatteryInfo → 校验返回码 → 使用字段 → 错误处理 |
| 约束检查点 | 返回 HDF_SUCCESS 仅表示受理成功，字段有效性取决于驱动侧实现；BatteryInfo 字段随版本扩展（v2_0 含 uevent，v1_0 无），消费方与 proxy 版本对齐；int 字段单位需对照 IDL 注释（电压微伏、温度 0.1°C、容量/电流 mA）；present 为 byte 类型（非 boolean） |
| 常见错误 | 表现：字段值异常/为 0 → 根因：驱动未读到 sysfs 节点或节点路径未配置 → 正确做法：确认 ChangePath 已设置正确节点路径且驱动已加载；表现：uevent 字段不存在 → 根因：使用低于 v2_0 的 proxy → 正确做法：升级至 v2_0 proxy 或回退到不含 uevent 的字段集 |

```cpp
// 用法骨架：获取电池完整信息
#include "v2_0/ibattery_interface.h"
using namespace OHOS::HDI::Battery::V2_0;

void FetchBatteryInfo()
{
    sptr<IBatteryInterface> batteryIf = IBatteryInterface::Get();
    if (batteryIf == nullptr) {
        return;
    }

    BatteryInfo info{};
    int32_t ret = batteryIf->GetBatteryInfo(info);
    if (ret != HDF_SUCCESS) {
        return;  // 查询失败
    }

    // 使用聚合字段（注意单位：电压微伏、温度 0.1°C、容量/电流 mA）
    // info.capacity / info.voltage / info.temperature / info.healthState ...
    // v2_0 含 info.uevent 字段
}
```

## 场景：设置充电限制与充电场景配置（v2_0）

| 子维度 | 内容 |
|---|---|
| 需求描述 | 系统侧需对充电行为施加控制：按电流/电压设置充电限制，或按场景名读写充电配置并查询某场景是否支持。设计时需先确定：调用方身份（系统侧，通常为电源/充电策略服务）、同步边界（SetChargingLimit/SetBatteryConfig/GetBatteryConfig/IsBatteryConfigSupported 均同步受理）、配置生效语义（下发至驱动侧实际改变充电行为） |
| 涉及API | IBatteryInterface.SetChargingLimit（@since 3.2）、IBatteryInterface.SetBatteryConfig（@since 4.1）、IBatteryInterface.GetBatteryConfig（@since 4.1）、IBatteryInterface.IsBatteryConfigSupported（@since 4.1）、IBatteryInterface.GetChargeType（@since 4.0，辅助判断当前充电类型）（见 [drivers_interface_battery-Api.md](drivers_interface_battery-Api.md)） |
| 用法骨架 | 获取 proxy → 先 IsBatteryConfigSupported 探测场景支持 → SetBatteryConfig 下发配置 / GetBatteryConfig 回读 → 按需 SetChargingLimit 下发电流/电压限制 → 校验返回码 |
| 约束检查点 | 这组方法 @since 4.0/4.1（v1_2/v2_0 才有），低版本 proxy 无此方法，消费方需确认 proxy 版本 ≥ v1_2；SetBatteryConfig 的 sceneName/value 为 String，具体取值含义由驱动侧定义（本仓 IDL 不约束枚举）；SetChargingLimit 入参为数组，type 取 ChargingLimitType（TYPE_CURRENT/TYPE_VOLTAGE）；这些方法会实际改变充电行为，调用前需评估安全影响；返回 HDF_SUCCESS 为受理成功，实际生效取决于驱动侧实现 |
| 常见错误 | 表现：SetBatteryConfig 返回非 SUCCESS → 根因：场景不支持或 sceneName 非法 → 正确做法：先调 IsBatteryConfigSupported 探测再下发；表现：编译期找不到方法 → 根因：链接了低于 v1_2 的 proxy 库 → 正确做法：升级 proxy 至 v2_0（bundle.json 当前指向 v2_0） |

```cpp
// 用法骨架：设置充电限制与场景配置（v2_0）
#include "v2_0/ibattery_interface.h"
using namespace OHOS::HDI::Battery::V2_0;

void ConfigureCharging()
{
    sptr<IBatteryInterface> batteryIf = IBatteryInterface::Get();
    if (batteryIf == nullptr) {
        return;
    }

    // 1. 探测场景配置是否支持（@since 4.1）
    bool supported = false;
    int32_t ret = batteryIf->IsBatteryConfigSupported("scene_xxx", supported);
    if (ret == HDF_SUCCESS && supported) {
        // 2. 下发场景配置
        ret = batteryIf->SetBatteryConfig("scene_xxx", "value_xxx");
        // 3. 回读配置
        std::string value;
        batteryIf->GetBatteryConfig("scene_xxx", value);
    }

    // 4. 设置充电电流/电压限制（@since 3.2，入参为数组）
    std::vector<ChargingLimit> limits;
    ChargingLimit cur;
    cur.type = ChargingLimitType::TYPE_CURRENT;
    cur.protocol = "xxx";
    cur.value = 1000;  // mA
    limits.push_back(cur);
    batteryIf->SetChargingLimit(limits);

    // 5. 辅助：获取当前充电器类型（@since 4.0）
    ChargeType type = ChargeType::CHARGE_TYPE_NONE;
    batteryIf->GetChargeType(type);
}
```
