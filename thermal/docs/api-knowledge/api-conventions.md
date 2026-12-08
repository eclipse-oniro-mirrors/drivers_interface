# drivers_interface_thermal API设计与变更约束

新增或修改本部件 API 前必读。本页是 API 层面的部件铁律；通用编码约束见 docs/knowledge/（存在，含 architecture/business-context/coding-standards/glossary/thermal-Entity/thermal-Technology 6 篇）与 AGENTS.md（存在，含知识路由），不重复。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4`（生成日期 2026-12-01）
> 本页规则从当前代码与构建配置核实得出；社区通用规范仅在与本仓实际一致时引用。

## 命名与风格

- **包名**：IDL 顶部 package 声明为 ohos.hdi.thermal.vX_Y（如 `v1_1/IThermalInterface.idl` 为 ohos.hdi.thermal.v1_1）。版本号 vX_Y 与目录名一致，新增版本须新建 vX_Y 目录并同步包名。
- **接口命名**：主接口以 I 前缀 + 领域名 + Interface/Callback 命名（IThermalInterface、IThermalCallback、IFanCallback）。回调接口须在 interface 前标注 [callback] 属性（见 `v1_1/IFanCallback.idl` 的 [callback] interface IFanCallback）。
- **文件命名**：接口文件 I*.idl（IThermalInterface.idl、IThermalCallback.idl、IFanCallback.idl）；共享类型文件 ThermalTypes.idl。每个版本目录内文件命名保持一致，v1_1 相对 v1_0 仅新增 IFanCallback.idl。
- **方法命名**：动词开头驼峰（SetCpuFreq、GetThermalZoneInfo、Register、Unregister、IsolateCpu、RegisterFanCallback）。参数方向用 [in]/[out] 标注。
- **BUILD.gn 与目录放置**：IDL 文件置于对应版本目录（v1_0/、v1_1/）；各版本 `BUILD.gn` 顶部均用绝对路径 `import("//build/config/components/hdi/hdi.gni")`（GN 模板），调用 hdi 模板（hdi("thermal")）从 sources 列出的 .idl 生成 proxy/stub/IDL 头；module_name 固定为 thermal_interface_service，part_name 为 drivers_interface_thermal。新增版本应统一沿用该绝对路径写法。

## 错误码

- **成功码**：所有方法返回 HDF_SUCCESS（hdf_core 框架定义，非本仓声明）。
- **本仓无专属错误码表**：IDL 未声明部件专属错误码枚举/宏；失败码取自 HDF 框架与驱动实现侧，具体码值与触发条件待核实（须查 hdf_core 错误码定义与外设驱动实现）。
- **新增错误码规则**：HDI 接口层不新增错误码宏；如需表达新的失败语义，应在驱动实现侧返回既有 HDF 错误码，不得在本仓 IDL 中臆造错误码。

## 权限与安全

- **IDL 级权限声明**：本部件 IDL 未声明 ohos.permission.* 权限。HDI 接口由系统服务（thermal_manager）调用，调用鉴权与 token/AccessToken 校验在驱动实现侧完成（待核实具体策略）。
- **系统 API 边界**：本部件为 HDI 接口定义，面向系统服务与驱动，非三方应用直接消费。
- **敏感信息约束**：热数据含设备温度等硬件信息，日志输出应避免打印可识别敏感内容；具体脱敏要求待核实（本仓 IDL 未声明）。

## 兼容性与版本

- **HDI 版本化（核心约束）**：每个版本目录（v1_0、v1_1）是一组冻结的接口集。新增方法只能在新 minor 版本目录追加，**旧版本目录的接口签名不得删除、修改或重排**。v1_0（@version 1.0，@since 3.1）冻结；v1_1（@version 1.1）为当前激活版本，相对 v1_0 仅做加法：新增 IThermalInterface.IsolateCpu、RegisterFanCallback、UnregisterFanCallback（均 @since 4.0）与 IFanCallback 接口（@since 4.0）。
- **@since 标注**：每个方法/类型/接口须用 @since 标注引入版本（如 @since 3.1、@since 4.0）。新增方法标注其引入的系统版本号。注意 `v1_1/IFanCallback.idl` 的 OnFanDataEvent 方法注释存在 @since4.0 拼写缺空格的笔误（文件级与组级 @since 4.0 正确），维护时应修正为 @since 4.0。
- **生成物两侧同步**：proxy 与 stub 均由 hdi-gen 从同一份 IDL 生成，IDL 变更后两侧自动同步重生成，无需手工维护 proxy/stub 代码。
- **序列化与接口码**：Stub 分发码由 hdi-gen 依据 IDL 方法声明顺序生成；旧版本方法顺序冻结，新方法追加在末尾，禁止重排以免破坏既有版本兼容性。
- **IPC 与序列化**：数据结构 ThermalZoneInfo、HdfThermalCallbackInfo 字段冻结，变更字段属于不兼容变更，须升 major 版本并新建目录。
- **跨仓对齐**：IDL 版本目录须与外设驱动实现仓的 stub 实现版本对齐；新增 minor 版本须同步外设驱动仓提供对应实现。

## syscap与产品适配

- **syscap 声明**：本部件 `bundle.json` 未声明 syscap 字段（HDI 接口非 syscap 直接管控对象）。HDI 能力的对外 syscap 暴露由消费方部件（如 thermal_manager）声明，本仓不重复。
- **adapted_system_type**：`bundle.json` 声明适配 small 与 standard（见 `bundle.json` 的 adapted_system_type 字段）。ohos_lite/small 分支下 BUILD.gn 以 group 占位（如 `v1_1/BUILD.gn` 的 group("libthermal_proxy_1.1")，deps 为空），不生成实际 proxy/stub；standard 分支走 hdi 模板完整生成。
- **特性开关**：未发现 config.gni 特性开关（待核实）；small 与 standard 的差异由 ohos_lite 编译宏在 BUILD.gn 内分支处理。
- **inner_kits 目标**：`bundle.json` 的 inner_kits 仅声明 v1_1 目标 libthermal_proxy_1.1、libthermal_stub_1.1、thermal_idl_headers；header_files 为空、header_base 指向部件根。消费方按目标名引用，目标名变更属不兼容变更须同步消费方。

## DFX要求

- **HiSysEvent**：本仓 IDL 未声明 HiSysEvent 事件定义（hisysevent.yaml 待核实是否在消费方/驱动仓）。
- **HiLog/dump**：HDI 接口本身的日志 domain 与 dump 支持由驱动实现侧与消费方负责，本仓 IDL 不涉及（待核实）。

## 变更检查清单

### 新增API

- [ ] 新方法置于新的 minor 版本目录（如 v1_2），package 同步为 ohos.hdi.thermal.vX_Y；旧版本目录不动
- [ ] IDL 文件已加入对应版本 BUILD.gn 的 sources（如 v1_1/BUILD.gn 的 sources 列表）
- [ ] 方法/类型已标注 @since；[callback] 接口已加 [callback] 属性
- [ ] 数据结构变更评估为加法（新增字段须谨慎，改字段须升 major）
- [ ] 外设驱动实现仓已同步提供对应 stub 实现（跨仓对齐）
- [ ] [api-inventory.md](api-inventory.md) 与 [drivers_interface_thermal-Api.md](drivers_interface_thermal-Api.md) 已新增条目与版本演进记录

### 修改API

- [ ] 旧版本目录签名不得修改；如需变更签名须在新版本目录定义新接口，旧接口保留
- [ ] 序列化结构字段变更评估为不兼容（须升 major 版本）
- [ ] hdi-gen 生成物两侧（proxy/stub）已随 IDL 同步重生成
- [ ] 消费方（thermal_manager）已评估影响并适配

### 删除/废弃API

- [ ] 旧版本目录接口不得删除（HDI 版本化冻结）；如需废弃，在新版本标注 @deprecated 并保留旧定义
- [ ] 消费方已确认无依赖或已迁移至新版本
- [ ] [api-inventory.md](api-inventory.md) 稳定性边界声明未违反（旧版本仍冻结可用）
