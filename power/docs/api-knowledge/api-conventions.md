# drivers_interface_power API设计与变更约束

新增或修改本模块API前必读。本页是**API层面的模块铁律**；通用编码约束见 docs/knowledge/（存在，含 architecture/business-context/coding-standards/glossary/power-Entity/power-Technology 6 篇）与 AGENTS.md（存在，含知识路由）。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4` | 生成日期：2026-12-01 | 代码路径均相对组件子目录解析
>
> 本页规则从当前代码/构建配置中核实得出；社区通用规范仅在与本仓实际一致时引用。

## 命名与风格

- **IDL package 命名**：`ohos.hdi.power.vX_Y`，`X_Y` 与版本目录 `vX_Y` 一一对应（如 `ohos.hdi.power.v1_0`、`ohos.hdi.power.v1_1`、`ohos.hdi.power.v1_2`、`ohos.hdi.power.v1_3`、`ohos.hdi.power.v1_4`）。新增版本目录须用对应 package 名。
- **接口文件命名**：接口以 `I` 前缀，`I<Name>.idl`（如 `IPowerInterface.idl`、`IPowerHdiCallback.idl`、`IPowerRunningLockCallback.idl`、`IPowerHdiCallbackExt.idl`）；回调接口在 IDL 内以 `[callback] interface` 声明；共享类型定义文件命名 `<Domain>Types.idl`（如 `PowerTypes.idl`、`RunningLockTypes.idl`）。
- **版本继承**：新版本接口用 `interface IFoo extends ohos.hdi.power.vX_Y.IFoo` 继承上一版本全部方法（见 `v1_3/IPowerInterface.idl` extends `v1_2`），不重复定义既有方法与类型。v1_3 不再重复 `PowerTypes.idl`/`RunningLockTypes.idl`/`IPowerHdiCallback.idl`/`IPowerRunningLockCallback.idl`，复用 v1_2。
- **注释规范**：每个方法/类型/枚举须有 `@brief` 与 `@since` 注释；`@since` 标注引入的 OpenHarmony 版本（3.1/4.0/4.1/5.0/6.0/7.0）；废弃用 `@deprecated` 标注并保留不删。注释须与方法签名一致——`v1_3/IPowerHdiCallbackExt.idl` 类注释曾误写注销方法为 `UnRegisterRunningLockCallback`（实际为 `UnRegisterPowerCallbackExt`），属应避免的注释笔误。

## 错误码

- IDL 注释统一声明 `HDF_SUCCESS`（成功）/`HDF_FAILED`（失败）；完整 HDF 错误码定义在 HDF 公共错误码头文件（非本仓，待核实确切路径）。
- 本仓无独立错误码定义文件，不引入本模块私有错误码；新增方法沿用 HDF 公共错误码。
- 易混区分：`HoldRunningLock` 在运行锁类型与当前锁冲突时返回 `HDF_FAILED`（业务冲突，非权限错误）。

## 权限与安全

- HDI 为系统内部 SA↔驱动通道，权限/AccessToken 校验由上层电源管理服务 power_manager 负责（待核实具体权限声明，源码仓不含）。
- 敏感信息约束（dump/日志输出限制）待核实（源码仓不含相关配置）。

## 兼容性与版本

- **HDI 版本化（核心）**：每个版本目录（v1_0~v1_4）是一组**冻结的接口集**；新版本只做加法——新增方法/类型/枚举值，**不删改既有签名**；`@deprecated` 方法保留不删。v1_4 已存在（`extends ohos.hdi.power.v1_3.IPowerInterface`，新增 `ForceSuspendEx([in] String mode, [in] String tag)` @since 7.0），新增接口应新建更高版本目录（如 v1_5），用 `extends` 继承上一版本。
- **接口继承与依赖链**：新版本经 `extends` 继承上一版本方法，并在 `BUILD.gn` 以 `proxy_deps`/`stub_deps` 依赖上一版本生成库（见 `v1_3/BUILD.gn` 依赖 v1_2 的 `libpower_proxy_1.2`/`libpower_stub_1.2`）；不得在 `sources` 中重复列出上一版本的 `.idl`。
- **枚举与ID**：枚举值只追加不重排（如 `RunningLockType` 场景值按位编码固定：BACKGROUND_PHONE=3/NOTIFICATION=5/AUDIO=9/SPORT=17/NAVIGATION=33/TASK=65，止于 `RUNNINGLOCK_BUTT`；v1_1 与 v1_2 一致，无新增场景值）；`RUNNINGLOCK_BUTT` 占位项保持末尾。背景锁类型值按位编码（`RUNNINGLOCK_BACKGROUND | 1<<n`），新增值须延续该编码规则。
- **IPC 与序列化**：旧版 `PowerHdfCmd`/`PowerHdfCallbackCmd` 命令枚举已 `@deprecated`（v1_1+）；v1_1+ 接口码由 hdi-gen 按方法自动生成（生成规则与码值待核实）。序列化结构（如 `RunningLockInfo`）字段只增不改序。
- **NDK/公共API**：不适用——本仓为纯 HDI 接口定义仓，不含 NDK/d.ts 公共API（NDK 在 interface/sdk_c，跨仓）。
- **孤儿版本教训**：v1_1 目录存在完整 `BUILD.gn` 与 `.idl`，但未列入 `bundle.json` 的 `sub_component`/`inner_kits`，非构建目标。新增版本**务必同步 `bundle.json`**，避免成为无法构建的孤儿版本。

## syscap与产品适配

- `bundle.json`：subsystem 为 `hdf`，`adapted_system_type` 为 `small`/`standard`（不含 mini）；rom=675KB，ram=1024KB；deps 含 ipc、hdf_core、hilog、c_utils。
- innerapi 等级：各版本 `BUILD.gn` 标 `innerapi_tags = [ "chipsetsdk" ]`，属芯片SDK inner API。
- syscap 声明：本仓 `bundle.json` 无 syscap 字段；HDI 不直接声明 SystemCapability，syscap 由上层 power_manager/NAPI 侧声明（待核实）。
- lite 适配：各 `BUILD.gn` 以 `if (defined(ohos_lite))` 分支，lite 下 proxy 目标退化为空 group（见 `v1_0/BUILD.gn` 等）。

## hdi-gen 构建规则

- 各版本 `BUILD.gn` 用 `hdi` 模板（顶部 import hdi.gni）从 `sources` 列出的 `.idl` 生成 proxy/stub/类型头，`language = "cpp"`。
- `module_name = "power_interface_service"`（HDI 服务名，各版本一致）。
- 生成目标名：`libpower_proxy_X.Y`、`libpower_stub_X.Y`、`power_idl_headers`（v1_0/v1_2）或 `power_idl_headers_1.3`（v1_3，头目标名带版本后缀）；`bundle.json` `sub_component` 聚合为 `power_idl_target`。
- import 路径：全部版本（v1_0/v1_1/v1_2/v1_3/v1_4）BUILD.gn 均用绝对路径 `import("//build/config/components/hdi/hdi.gni")`；新增版本应统一沿用该绝对路径 import。
- 源码仓不含任何生成的 `.h`/`.cpp`；proxy/stub 仅存在于构建 out 目录。

## DFX要求

- 待核实（源码仓不含 hisysevent.yaml/HiLog domain 配置；HDF 侧 DFX 由服务端驱动仓与 hdf_core 负责）。

## 变更检查清单

### 新增API

- [ ] 在新版本目录（如 v1_5）下新增 `.idl`，package 为 `ohos.hdi.power.v1_5`；新接口用 `extends` 继承上一版本（v1_4），不重复定义既有方法/类型
- [ ] 每个新方法/类型/枚举值标注 `@since` 与 `@brief`；枚举值只追加不重排
- [ ] `BUILD.gn` 的 `hdi` 模板 sources 含新 `.idl`；`module_name` 保持 `power_interface_service`；`proxy_deps`/`stub_deps` 依赖上一版本
- [ ] `bundle.json` 的 `sub_component` 与 `inner_kits` 已登记新版本目标（避免 v1_1 式孤儿版本）
- [ ] HDI 服务端驱动实现仓（Stub 侧）与客户端 power_manager（Proxy 侧）已同步适配新方法
- [ ] 单测/接口测试已新增（测试目标位置待核实）
- [ ] [api-inventory.md](api-inventory.md) 与 [drivers_interface_power-Api.md](drivers_interface_power-Api.md) 已同步新条目

### 修改API

- [ ] 禁止修改既有版本目录的既有方法签名（HDI 冻结）；变更须走新版本目录
- [ ] `@deprecated` 方法保留不删；序列化结构字段只增不改序
- [ ] `BUILD.gn` 的 `proxy_deps`/`stub_deps` 依赖链已同步（如 v1_3 依赖 v1_2）
- [ ] 受影响消费方（power_manager、驱动服务端）已核对兼容性

### 删除/废弃API

- [ ] 不得物理删除；用 `@deprecated` 标注并保留签名
- [ ] 给出替代方法说明（如 `IPowerHdiCallbackExt` 替代 `IPowerHdiCallback` 的 tag 场景、`HoldRunningLock` 替代 `SuspendBlock`）
- [ ] [api-inventory.md](api-inventory.md) 稳定性边界声明未违反
