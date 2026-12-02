# drivers_interface_battery API设计与变更约束

新增或修改本模块 API 前必读。本页是**API层面的模块铁律**；通用编码约束见 docs/knowledge/（存在，含 architecture/business-context/coding-standards/glossary/battery-Entity/battery-Technology 6 篇）与 AGENTS.md（存在，含知识路由），不重复。

本仓为 HDI 接口定义仓（drivers_interface 仓库），仅含 `.idl` 接口定义文件，proxy/stub 由 hdi-gen 构建期生成。本页规则从当前 IDL、`BUILD.gn`、`bundle.json` 核实得出。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4` | 生成日期：2026-12-01
>
> 本页规则必须从当前代码/构建配置中核实得出；社区通用规范仅在与本仓实际一致时引用。

## 命名与风格

- **版本目录命名**：每个版本一个目录，命名 `vX_Y`（X=主版本号，Y=次版本号），如 `v1_0`、`v1_1`、`v1_2`、`v2_0`。当前活跃版本为 `v2_0`。
- **IDL 文件命名**：每个版本目录固定包含三个文件，命名稳定不变：主接口 `IBatteryInterface.idl`、回调接口 `IBatteryCallback.idl`、共享类型 `Types.idl`。主接口与回调接口以 `I` 前缀表示 interface；回调接口使用 `[callback]` 修饰符（见 `v2_0/IBatteryCallback.idl`）。
- **package 命名**：IDL package 形如 `ohos.hdi.battery.vX_Y`，与版本目录一一对应（如 `v2_0` 目录对应 `ohos.hdi.battery.v2_0`）。import 同版本内的 `Types` 与 `IBatteryCallback`。
- **方法命名**：查询类以 `Get` 前缀（GetCapacity/GetVoltage/...），设置类以 `Set` 前缀（SetChargingLimit/SetBatteryConfig），注册/注销为 `Register`/`UnRegister`，探测支持性为 `IsXxxSupported`（IsBatteryConfigSupported）。命名沿用既有风格。
- **枚举命名**：枚举类型名采用大驼峰（BatteryHealthState）；枚举值采用全大写下划线（BATTERY_HEALTH_UNKNOWN），首值显式 `= 0`，其后递增；末值保留 `*_BUTT`/`*_RESERVED` 作边界。
- **结构体命名**：大驼峰（BatteryInfo/ChargingLimit）；字段小驼峰（capacity、pluggedMaxCurrent）。

## 错误码

- **本仓无独立错误码定义文件**：IDL 方法注释统一以 `HDF_SUCCESS` 表示成功（见 `v2_0/IBatteryInterface.idl` 各方法注释）。
- **失败码**：沿用 hdf_core 公共 HDF 错误码定义（非本仓）。新增方法不引入本仓私有错误码，继续以 HDF 状态码返回。
- **回调无返回约束**：`IBatteryCallback.Update` 为 `[in]` 回调（驱动→服务），IDL 未声明返回错误码契约。

## 权限与安全

- **HDI 接口为系统侧调用**：电池服务↔电池驱动跨进程，本仓 IDL 不声明 `ohos.permission.*`；IPC 层 AccessToken/token 校验由驱动服务侧实现（非本仓）。
- **敏感信息约束**：`BatteryInfo` 含电流/电压/温度等硬件读数；日志/dump 输出约束由消费方/驱动侧决定，本仓 IDL 不约束。待核实（日志脱敏规则在消费方/驱动仓）。
- **配置类方法安全影响**：`SetChargingLimit`/`SetBatteryConfig` 会实际改变充电行为，调用方需为可信系统服务；新增此类方法需评估被滥用的安全影响。

## 兼容性与版本

- **HDI 版本化（核心铁律）**：每个版本目录（`v1_0`/`v1_1`/`v1_2`/`v2_0`）是一组**冻结的接口集合**。版本演进严格**加性扩展（additive-only）**：
  - 允许：新增方法（追加到 interface 末尾）、新增枚举值（追加，不改既有值序）、新增结构体字段（追加到末尾，不改既有字段序）、新增类型定义。
  - 禁止：删除已发布方法、修改已发布方法签名（参数类型/方向/顺序/返回）、重排已发布枚举值、删除/重排已发布结构体字段、改变枚举首值 `= 0` 约定。
- **版本演进实例**（从 `@since` 标注核实）：
  - v1_0（@since 3.1）：16 个查询/订阅/路径方法 + BatteryInfo/BatteryHealthState/BatteryChargeState/BatteryPluggedType + IBatteryCallback.Update。
  - v1_1（@since 3.2）：新增 `SetChargingLimit` + ChargingLimitType/ChargingLimit。
  - v1_2（@since 4.0/4.1）：新增 `GetChargeType`（@since 4.0）+ ChargeType；新增 `SetBatteryConfig`/`GetBatteryConfig`/`IsBatteryConfigSupported`（@since 4.1）。
  - v2_0（主版本升级）：方法集与 v1_2 一致；`BatteryInfo` 新增 `uevent` 字段（String）。主版本号升级（1.x→2.0）通常对应不兼容的结构体/语义变化，需消费方重新对齐。
- **@since 纪律**：每个方法与类型必须在 IDL 文档注释中标注 `@since X.Y`，指明引入的 OpenHarmony 版本；新增方法/类型必须标注正确的 `@since`，不得遗漏或回改既有项的 `@since`。
- **序列化兼容**：HDI 序列化代码由 hdi-gen 从 IDL 生成；结构体字段加性扩展须保证旧 proxy 能读新 stub 的序列化数据（向后兼容），删除/重排字段会破坏兼容。proxy 与 stub 须同版本对齐。
- **跨仓同步**：IDL 定义在本仓，proxy/stub 由 hdi-gen 生成，电池驱动服务端实现位于独立外设驱动仓。新增/修改 IDL 方法须三方同步：本仓 IDL + 驱动仓 stub 实现 + 消费方（电池服务）proxy 调用。
- **枚举与 ID**：本仓无 SA ID/设备 ID 分配；枚举值域在各版本目录内冻结，跨版本只追加。

## hdi-gen 构建规则

- **GN 模板**：各版本目录的 `BUILD.gn` 使用 `hdi("battery")` 模板驱动 hdi-gen 生成 proxy、stub、IDL 头文件。模板关键属性（见 `v2_0/BUILD.gn`）：`module_name = "battery_interface_service"`、`sources` 列出三个 IDL 文件、`language = "cpp"`、`subsystem_name = "hdf"`、`part_name = "drivers_interface_battery"`。
- **hdi.gni 导入路径**：全部版本（`v1_0/BUILD.gn`、`v1_1/BUILD.gn`、`v1_2/BUILD.gn`、`v2_0/BUILD.gn`）均用绝对路径 `import("//build/config/components/hdi/hdi.gni")`；新增版本目录应统一沿用该绝对路径导入。
- **生成目标命名**：`hdi("battery")` 模板按版本号生成目标 `libbattery_proxy_X.Y`、`libbattery_stub_X.Y`、`battery_idl_headers`（如 v2_0 对应 `libbattery_proxy_2.0`/`libbattery_stub_2.0`/`battery_idl_headers`）；`bundle.json` 的 `inner_kits` 声明 v2_0 的这三个目标。
- **lite 适配**：每个 `BUILD.gn` 含 `if (defined(ohos_lite))` 分支，lite 系统下 `libbattery_proxy_X.Y` 退化为空 `group`（不生成 proxy/stub）。
- **新增方法/类型的构建影响**：新增方法或类型只需修改对应版本目录的 IDL 文件（`hdi("battery")` 的 `sources` 已含三个 IDL，无需改 `BUILD.gn`）；新增版本目录需新建 vX_Y 子目录及其三个 IDL 与 `BUILD.gn`，并在 `bundle.json` 的 `sub_component`/`inner_kits` 切换或追加。

## syscap 与产品适配

- **本仓不声明 syscap**：HDI 接口定义为系统侧硬件设备接口，不直接面向三方应用，`bundle.json` 中无 `SystemCapability.*` 声明。syscap 适用于消费方对外暴露的 NAPI/NDK 层（如 battery_manager 的 `@ohos.batteryInfo`），非本仓职责。
- **适配范围**：`bundle.json` 的 `adapted_system_type` 为 `["small", "standard"]`；lite 系统经 `BUILD.gn` 的 `ohos_lite` 分支退化（见上节）。新增接口需确认在 small/standard 两种系统类型下的可用性。
- **特性开关**：本仓无 `config.gni` 特性开关；接口可用性由版本目录与 `bundle.json` 的 `sub_component` 决定。

## DFX 要求

- **本仓无 hisysevent.yaml/HiLog 配置**：DFX（HiSysEvent/HiLog/dump）由消费方与驱动服务侧实现，非本仓 IDL 职责。新增 IDL 方法不直接引入 DFX 配置；如方法涉及关键路径（如充电限制生效失败），应由消费方/驱动侧补 DFX。待核实（DFX 配置在消费方/驱动仓）。

## 变更检查清单

### 新增 API

- [ ] 在**当前活跃版本目录**（v2_0）或**新版本目录**中新增方法/类型，遵守加性扩展铁律（追加，不删改既有）
- [ ] IDL 文档注释标注正确的 `@since`；枚举新值追加于末值（保留项）之前；结构体新字段追加于末尾
- [ ] 若新增版本目录：新建 vX_Y 子目录含 `IBatteryInterface.idl`、`IBatteryCallback.idl`、`Types.idl`、`BUILD.gn`（`hdi.gni` 导入用绝对路径），并同步 `bundle.json` 的 `sub_component`/`inner_kits`
- [ ] 同步点已评估：驱动仓 stub 实现、消费方（电池服务）proxy 调用、生成库目标名
- [ ] `bundle.json` 的 `inner_kits`/`sub_component` 已同步（若涉及版本切换或新目标）
- [ ] [api-inventory.md] 与 [drivers_interface_battery-Api.md] 已同步新条目与新方法
- [ ] small/standard 适配已确认；lite 退化分支已覆盖

### 修改 API

- [ ] **HDI 接口禁止就地修改已发布签名**——修改须走新版本目录（additive），不得在既有版本目录内改签名/删字段
- [ ] 序列化兼容已评估：旧 proxy 读新 stub 数据向后兼容
- [ ] 受影响消费方（电池服务、驱动仓）已确认并同步
- [ ] 相关知识条目已更新到新语义

### 删除/废弃 API

- [ ] **HDI 接口禁止在已发布版本目录内删除**——废弃通过新版本目录不再包含该方法实现（或文档标注 deprecated）表达，旧版本目录保持冻结
- [ ] 消费方已确认迁移路径；`@since`/deprecated 标注与替代说明已给出
- [ ] [api-inventory.md] 稳定性边界声明（HDI版本化、加性扩展）未违反
