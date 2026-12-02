# drivers_interface_battery API实体知识

按API组组织，每组一张五维表：**接口定义、语义与场景、规格与约束、知识关联、代码与符号**。路径相对仓根（本部件 battery 子目录）解析；涉及的运行机制细节见 docs/knowledge/（存在，含 architecture/business-context/coding-standards/glossary/battery-Entity/battery-Technology 6 篇），本页聚焦"对外契约"。

本仓为 HDI 接口定义仓（drivers_interface 仓库），仅含 `.idl` 接口定义文件。proxy/stub 的 C/C++ 代码由 `hdi-gen` 在构建期从 IDL 生成至 out 目录，源码仓不含 `.h`/`.cpp` proxy/stub 文件；电池驱动服务端实现位于独立外设驱动仓（不在本仓）。下文"实现入口"维度据此填写。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4` | 生成日期：2026-12-01
>
> API分组与总览见 [api-inventory.md](api-inventory.md)；只摘录本模块**对外承诺**的方法，内部辅助函数不入本页。本文档以当前活跃版本 v2_0 的完整方法集为基线，各方法以 IDL `@since` 标注其引入版本。

## IBatteryInterface（电池信息查询与订阅主接口）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | IDL 定义见 `v2_0/IBatteryInterface.idl`；生成的客户端库为 `libbattery_proxy_2.0`、服务端桩库为 `libbattery_stub_2.0`、IDL 头文件目标为 `battery_idl_headers`（由 `v2_0/BUILD.gn` 的 `hdi("battery")` 模板经 hdi-gen 生成） |
| 关键方法 | `Register([in] IBatteryCallback event)` — 注册电池信息变化回调（@since 3.1）；`UnRegister()` — 注销电池信息变化回调（@since 3.1）；`ChangePath([in] String path)` — 设置电池信息 sysfs 节点路径（@since 3.1）；`GetCapacity([out] int capacity)` — 获取电池百分比（@since 3.1）；`GetVoltage([out] int voltage)` — 获取电池电压，单位微伏（@since 3.1）；`GetTemperature([out] int temperature)` — 获取充电温度，单位 0.1°C（@since 3.1）；`GetHealthState([out] enum BatteryHealthState healthState)` — 获取电池健康状态（@since 3.1）；`GetPluggedType([out] enum BatteryPluggedType pluggedType)` — 获取充电设备类型（@since 3.1）；`GetChargeState([out] enum BatteryChargeState chargeState)` — 获取充电状态（@since 3.1）；`GetPresent([out] boolean present)` — 电池是否支持/在位（@since 3.1）；`GetTechnology([out] String technology)` — 获取电池技术类型（@since 3.1）；`GetTotalEnergy([out] int totalEnergy)` — 获取总容量，单位 mA（@since 3.1）；`GetCurrentAverage([out] int curAverage)` — 获取平均电流，单位 mA（@since 3.1）；`GetCurrentNow([out] int curNow)` — 获取实时电流，单位 mA（@since 3.1）；`GetRemainEnergy([out] int remainEnergy)` — 获取剩余容量，单位 mA（@since 3.1）；`GetBatteryInfo([out] struct BatteryInfo info)` — 获取全部电池信息（@since 3.1）；`SetChargingLimit([in] struct ChargingLimit[] chargingLimit)` — 设置充电电流/电压限制（@since 3.2，v1_1 引入）；`GetChargeType([out] enum ChargeType type)` — 获取充电器类型（@since 4.0，v1_2 引入）；`SetBatteryConfig([in] String sceneName, [in] String value)` — 按场景名设置电池充电配置（@since 4.1，v1_2 引入）；`GetBatteryConfig([in] String sceneName, [out] String value)` — 按场景名获取电池充电配置（@since 4.1，v1_2 引入）；`IsBatteryConfigSupported([in] String sceneName, [out] boolean value)` — 查询某场景配置是否支持（@since 4.1，v1_2 引入） |
| 数据类型 | 枚举 `BatteryHealthState`（@since 3.1）：BATTERY_HEALTH_UNKNOWN=0、BATTERY_HEALTH_GOOD、BATTERY_HEALTH_OVERHEAT、BATTERY_HEALTH_OVERVOLTAGE、BATTERY_HEALTH_COLD、BATTERY_HEALTH_DEAD、BATTERY_HEALTH_RESERVED；枚举 `BatteryChargeState`（@since 3.1）：CHARGE_STATE_NONE=0、CHARGE_STATE_ENABLE、CHARGE_STATE_DISABLE、CHARGE_STATE_FULL、CHARGE_STATE_RESERVED；枚举 `BatteryPluggedType`（@since 3.1，v1_0）：PLUGGED_TYPE_NONE=0、PLUGGED_TYPE_AC、PLUGGED_TYPE_USB、PLUGGED_TYPE_WIRELESS、PLUGGED_TYPE_BUTT；枚举 `ChargingLimitType`（@since 3.2，v1_1 引入）：TYPE_CURRENT=0、TYPE_VOLTAGE；枚举 `ChargeType`（@since 4.0，v1_2 引入）：CHARGE_TYPE_NONE=0、CHARGE_TYPE_WIRED_NORMAL、CHARGE_TYPE_WIRED_QUICK、CHARGE_TYPE_WIRED_SUPER_QUICK、CHARGE_TYPE_WIRELESS_NORMAL、CHARGE_TYPE_WIRELESS_QUICK、CHARGE_TYPE_WIRELESS_SUPER_QUICK；结构体 `BatteryInfo`（@since 3.1）：capacity、voltage、temperature、healthState、pluggedType、pluggedMaxCurrent、pluggedMaxVoltage、chargeState、chargeCounter、totalEnergy、curAverage、curNow、remainEnergy（均为 int）、present（byte）、technology（String）、uevent（String，v2_0 新增字段）；结构体 `ChargingLimit`（@since 3.2，v1_1 引入）：type（enum ChargingLimitType）、protocol（String）、value（int）。类型定义见 `v2_0/Types.idl` |
| 获取方式 | 电池服务通过 HDI 服务管理获取 `IBatteryInterface` 的 proxy 对象（hdi-gen 生成 proxy 类）；具体获取入口符号待核实（源码仓不含 proxy/stub 实现，由 hdi-gen 构建期生成至 out/） |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 提供电池信息查询（百分比/电压/温度/健康/充电类型等单项与聚合 `GetBatteryInfo`）、变化订阅（`Register`/`UnRegister`）、节点路径切换（`ChangePath`）、充电限制（`SetChargingLimit`）与场景化充电配置（`SetBatteryConfig`/`GetBatteryConfig`/`IsBatteryConfigSupported`）。查询类方法经 `[out]` 参数回填结果，返回值为 HDF 状态码——返回 HDF_SUCCESS 表示"受理成功"，是否反映最新硬件读数取决于驱动侧实现（sysfs 节点读取为同步语义） |
| 典型调用流程 | 客户端取 proxy → 调用查询方法 → proxy 封包 IPC → stub 在驱动侧分发 → 读取 sysfs 节点/驱动状态 → 回填 `[out]` 参数并返回状态码；订阅流程：实现 `IBatteryCallback` → `Register` 注册 → 驱动侧电池信息变化时回调 `Update` → 业务处理 → `UnRegister` 注销 |
| 前置条件 | HDI 电池驱动已加载并注册服务；调用方为系统侧（电池服务等）；`Register` 前需已创建有效的 `IBatteryCallback` 回调对象 |
| 后置状态 | 查询方法为只读，无副作用；`Register` 成功后驱动侧持有回调引用直至 `UnRegister`；`SetChargingLimit`/`SetBatteryConfig` 会改变充电配置（驱动侧生效）；失败路径具体副作用待核实（取决于驱动侧实现） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | HDI 接口为系统侧调用（电池服务↔驱动），无 `ohos.permission.*` 声明；IPC 层 AccessToken/权限校验由驱动服务侧实现，本仓 IDL 不声明权限。待核实（具体 token 校验在驱动服务侧实现，非本仓） |
| 错误码 | 本仓无独立错误码头文件；IDL 注释统一以 `HDF_SUCCESS` 表示成功。失败码沿用 hdf_core 公共 HDF 错误码定义（非本仓）。待核实（本仓无独立错误码定义文件；失败码沿用 hdf_core 公共 HDF 错误码） |
| 线程与并发 | HDI 调用经 IPC 跨进程；proxy 调用线程、stub 处理线程、回调 `Update` 所在线程由驱动服务侧决定。待核实（具体线程模型在驱动服务侧实现，非本仓） |
| 容量与配额 | `SetChargingLimit` 入参为数组 `ChargingLimit[]`，可一次下发多条限制；场景配置方法以 `String sceneName` 标识场景。具体数量上限、频率限制待核实（取决于驱动侧实现） |
| 稳定性等级 | HDI版本化：每个版本目录（v1_0/v1_1/v1_2/v2_0）为冻结接口集，新版本加性扩展，禁止删改既有方法签名与已发布类型字段。变更约束详见 [api-conventions.md](api-conventions.md) |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | hdf_core（HDI 框架、hdi-gen、HDF_SUCCESS 等公共错误码）、ipc（跨进程通信）、hilog、c_utils（见 `bundle.json` deps） |
| 下游影响 | 电池服务消费查询结果向上层（NAPI/ArkTS battery 接口）暴露；订阅回调驱动电池状态广播；`SetChargingLimit`/充电配置影响实际充电行为 |
| 平级关联 | `IBatteryCallback`（本组订阅机制的回调侧，配合 `Register`/`UnRegister` 使用）；不同版本目录（v1_0→v2_0）为同一接口的版本演进，v2_0 为当前活跃版本 |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `v2_0/IBatteryInterface.idl`（活跃版本）；历史版本：`v1_0/IBatteryInterface.idl`、`v1_1/IBatteryInterface.idl`、`v1_2/IBatteryInterface.idl` |
| 实现入口 | 待核实（源码仓不含 proxy/stub 实现，由 hdi-gen 构建期生成至 out/）；proxy 由 `libbattery_proxy_2.0` 提供、stub 由 `libbattery_stub_2.0` 提供；电池驱动服务端实现位于独立外设驱动仓（不在本仓） |
| IPC接口码/协议 | HDI 序列化由 hdi-gen 生成；接口码/协议格式文件由 hdi-gen 产出至 out/，本仓不含。待核实（源码仓不含 hdi-gen 生成产物） |
| 测试参考 | 本仓 `bundle.json` 的 `build.test` 为空，无测试目标。待核实（测试用例位于消费方/驱动仓，非本仓） |

## IBatteryCallback（电池信息变化回调接口）

### 接口定义

| 子维度 | 内容 |
|---|---|
| 头文件与目标库 | IDL 定义见 `v2_0/IBatteryCallback.idl`（`[callback] interface`）；回调桩代码由 hdi-gen 生成，随 `libbattery_stub_2.0`/`libbattery_proxy_2.0` 一起产出 |
| 关键方法 | `Update([in] struct BatteryInfo event)` — 电池信息变化时由驱动侧回调，`event` 携带最新 `BatteryInfo`（@since 3.1） |
| 数据类型 | 结构体 `BatteryInfo`（@since 3.1，定义见 `v2_0/Types.idl`，字段同 IBatteryInterface 组说明，含 v2_0 新增 uevent 字段） |
| 获取方式 | 由电池服务侧实现该 callback 接口（继承 hdi-gen 生成的回调基类），创建回调对象后通过 `IBatteryInterface.Register` 注册 |

### 语义与场景

| 子维度 | 内容 |
|---|---|
| 接口语义 | 电池信息变化时驱动侧主动回调 `Update`，将最新 `BatteryInfo` 推送给已注册的订阅方；这是"驱动→服务"的单向通知通道，服务侧不应在 `Update` 内执行阻塞或长耗时操作 |
| 典型调用流程 | 服务侧实现 `IBatteryCallback`（重写 `Update`）→ 创建回调对象 → 调用 `IBatteryInterface.Register` 注册 → 驱动侧检测到电池信息变化 → 回调 `Update(event)` → 服务侧处理 event → 不再需要时调用 `IBatteryInterface.UnRegister` 注销 |
| 前置条件 | 已通过 `IBatteryInterface.Register` 注册回调对象；HDI 电池驱动已加载 |
| 后置状态 | `UnRegister` 后驱动侧不再持有回调引用；若 `Update` 内抛异常或阻塞，可能影响驱动侧后续回调分发。待核实（具体异常处理在驱动服务侧实现） |

### 规格与约束

| 子维度 | 内容 |
|---|---|
| 权限与授权 | 无独立权限声明；回调注册经 `IBatteryInterface.Register`，鉴权随主接口。待核实（鉴权在驱动服务侧实现） |
| 错误码 | `Update` 为 `[in]` 回调（驱动→服务），无返回值约束（IDL 未声明返回错误码）；注册/注销的错误码见 IBatteryInterface 组 |
| 线程与并发 | `Update` 在驱动侧线程回调，服务侧实现需保证线程安全；不应在回调中反向同步调用 `IBatteryInterface` 查询方法造成死锁。待核实（回调线程在驱动服务侧决定） |
| 容量与配额 | 无 |
| 稳定性等级 | HDI版本化：`Update` 签名自 v1_0（@since 3.1）起冻结，各版本目录（v1_0/v1_1/v1_2/v2_0）一致；`BatteryInfo` 字段随版本加性扩展（v2_0 新增 uevent）。变更约束详见 [api-conventions.md](api-conventions.md) |

### 知识关联

| 子维度 | 内容 |
|---|---|
| 上游依赖 | `IBatteryInterface.Register`/`UnRegister`（回调生命周期由主接口管理）；`BatteryInfo` 类型（`Types.idl`） |
| 下游影响 | 服务侧收到变化通知后向上层广播电池状态、刷新缓存 |
| 平级关联 | `IBatteryInterface`（主接口，注册/注销本回调）；本回调是主接口订阅能力的"被动侧" |

### 代码与符号

| 子维度 | 内容 |
|---|---|
| 接口定义 | `v2_0/IBatteryCallback.idl`（活跃版本）；历史版本：`v1_0/IBatteryCallback.idl`、`v1_1/IBatteryCallback.idl`、`v1_2/IBatteryCallback.idl` |
| 实现入口 | 待核实（源码仓不含 proxy/stub 实现，由 hdi-gen 构建期生成至 out/）；服务侧实现继承 hdi-gen 生成的回调基类；电池驱动服务端（回调发起方）位于独立外设驱动仓（不在本仓） |
| IPC接口码/协议 | HDI 回调序列化由 hdi-gen 生成；本仓不含协议文件。待核实（源码仓不含 hdi-gen 生成产物） |
| 测试参考 | 本仓无测试目标。待核实（测试用例位于消费方/驱动仓，非本仓） |
