# drivers_interface_power API清单

本模块全部对外API面的盘点。本模块为**纯 HDI 接口定义仓**（A3 HDI接口 + A8 配置声明格式）：仓内仅含 `.idl` 接口定义文件，proxy/stub 的 `.h`/`.cpp` 由 `hdi-gen` 在构建期生成至 out 目录，源码仓不含任何 proxy/stub 实现源文件。共 4 个接口族（IPowerInterface、IPowerHdiCallback、IPowerRunningLockCallback、IPowerHdiCallbackExt），分布在 v1_0、v1_1、v1_2、v1_3、v1_4 五个版本目录。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4` | 生成日期：2026-12-01 | 代码路径均相对组件子目录解析
>
> 每组的契约详情见 [drivers_interface_power-Api.md](drivers_interface_power-Api.md)；本页只回答"有什么、给谁用、多稳定"。

## API分类总览

| API类别 | 覆盖内容（目录/头文件） | 主要消费者 | 稳定性 | 详细条目 |
|---|---|---|---|---|
| HDI接口 | `v1_0`、`v1_1`、`v1_2`、`v1_3`、`v1_4` 各版本目录下 `.idl` 文件 | 电源管理服务（HDI 客户端）↔ 电源设备驱动（HDI 服务端，外仓） | HDI版本化 | drivers_interface_power-Api.md 各接口族节 |
| 配置声明格式 | `bundle.json`、各版本 `BUILD.gn` | 构建系统（gn/ninja）、部件管理 | 视格式定 | bundle.json 部件配置 |

> 说明：本仓不存在 A1 Inner API、A2 SA IPC、A4 NDK/CAPI、A5 NAPI/ArkTS、A6 DDK、A7 CLI 等其它API面——这些面均不在本 `drivers_interface` 仓内（NDK/d.ts 在 interface/sdk_c，HDI 服务端实现在外设驱动仓），故上表只保留实际存在的两类。

## 各API面明细

### HDI接口

> 条目列指向 [drivers_interface_power-Api.md](drivers_interface_power-Api.md) 中的节名。服务端实现均为"待核实（电源驱动外仓，源码仓不含）"；客户端形态由 `hdi-gen` 从对应版本 `BUILD.gn` 的 `hdi` 模板目标生成。

#### v1_0（HDI 1.0，@since 3.1）

| IDL文件 | 服务端实现 | 客户端形态 | 条目 |
|---|---|---|---|
| `v1_0/IPowerInterface.idl` | 待核实（电源驱动外仓） | hdi-gen 生成 `libpower_proxy_1.0`（见 `v1_0/BUILD.gn`） | IPowerInterface（电源状态控制主接口） |
| `v1_0/IPowerHdiCallback.idl` | 待核实（电源驱动外仓） | hdi-gen 生成 `libpower_proxy_1.0`（见 `v1_0/BUILD.gn`） | IPowerHdiCallback（电源状态变化回调接口） |
| `v1_0/PowerTypes.idl` | —（共享数据类型） | 类型头由 `power_idl_headers` 提供 | IPowerInterface（数据类型） |

#### v1_1（HDI 1.1，@since 4.0/4.1）

| IDL文件 | 服务端实现 | 客户端形态 | 条目 |
|---|---|---|---|
| `v1_1/IPowerInterface.idl` | 待核实（电源驱动外仓） | hdi-gen 生成 `libpower_proxy_1.1`（见 `v1_1/BUILD.gn`） | IPowerInterface（电源状态控制主接口） |
| `v1_1/IPowerHdiCallback.idl` | 待核实（电源驱动外仓） | 同上 | IPowerHdiCallback（电源状态变化回调接口） |
| `v1_1/IPowerRunningLockCallback.idl` | 待核实（电源驱动外仓） | 同上 | IPowerRunningLockCallback（运行锁状态回调接口） |
| `v1_1/PowerTypes.idl` | —（共享数据类型） | 类型头 | IPowerInterface（数据类型） |
| `v1_1/RunningLockTypes.idl` | —（共享数据类型） | 类型头 | IPowerInterface（数据类型） |

> 注意：v1_1 目录虽含完整 `BUILD.gn`（定义 `libpower_proxy_1.1`），但 **未列入 `bundle.json` 的 `sub_component` 与 `inner_kits`**，故非当前构建目标，属过渡版本。其接口定义被 v1_2 全量继承并扩展。

#### v1_2（HDI 1.2，@since 5.0）

| IDL文件 | 服务端实现 | 客户端形态 | 条目 |
|---|---|---|---|
| `v1_2/IPowerInterface.idl` | 待核实（电源驱动外仓） | hdi-gen 生成 `libpower_proxy_1.2`（见 `v1_2/BUILD.gn`） | IPowerInterface（电源状态控制主接口） |
| `v1_2/IPowerHdiCallback.idl` | 待核实（电源驱动外仓） | 同上 | IPowerHdiCallback（电源状态变化回调接口） |
| `v1_2/IPowerRunningLockCallback.idl` | 待核实（电源驱动外仓） | 同上 | IPowerRunningLockCallback（运行锁状态回调接口） |
| `v1_2/PowerTypes.idl` | —（共享数据类型） | 类型头由 `power_idl_headers` 提供 | IPowerInterface（数据类型） |
| `v1_2/RunningLockTypes.idl` | —（共享数据类型） | 类型头 | IPowerInterface（数据类型） |

#### v1_3（HDI 1.3，@since 6.0）

| IDL文件 | 服务端实现 | 客户端形态 | 条目 |
|---|---|---|---|
| `v1_3/IPowerInterface.idl` | 待核实（电源驱动外仓） | hdi-gen 生成 `libpower_proxy_1.3`（见 `v1_3/BUILD.gn`） | IPowerInterface（电源状态控制主接口） |
| `v1_3/IPowerHdiCallbackExt.idl` | 待核实（电源驱动外仓） | 同上 | IPowerHdiCallbackExt（扩展电源回调接口） |

> v1_3 的 `IPowerInterface` 通过 `extends ohos.hdi.power.v1_2.IPowerInterface` 继承 v1_2 全部方法，并在 `v1_3/BUILD.gn` 中以 `proxy_deps`/`stub_deps` 依赖 v1_2 的 `libpower_proxy_1.2`/`libpower_stub_1.2`；v1_3 不再重复定义 `PowerTypes.idl`/`RunningLockTypes.idl`/`IPowerHdiCallback.idl`/`IPowerRunningLockCallback.idl`，复用 v1_2 定义。

#### v1_4（HDI 1.4，@since 7.0，当前最新构建目标）

| IDL文件 | 服务端实现 | 客户端形态 | 条目 |
|---|---|---|---|
| `v1_4/IPowerInterface.idl` | 待核实（电源驱动外仓） | hdi-gen 生成 `libpower_proxy_1.4`（见 `v1_4/BUILD.gn`） | IPowerInterface（电源状态控制主接口） |

> v1_4 的 `IPowerInterface` 通过 `extends ohos.hdi.power.v1_3.IPowerInterface` 继承 v1_3（进而继承 v1_2）全部方法，仅新增 `ForceSuspendEx([in] String mode, [in] String tag)`（@since 7.0）；package 为 `ohos.hdi.power.v1_4`。`v1_4/BUILD.gn` 以 `proxy_deps`/`stub_deps` 依赖 v1_2 与 v1_3 的 `libpower_proxy_1.2`/`libpower_stub_1.2`/`libpower_proxy_1.3`/`libpower_stub_1.3`；v1_4 不重复定义既有类型与回调，复用 v1_2/v1_3 定义。

### 配置声明格式

| 格式 | 典型文件位置 | 声明对象 | 解析方 | 条目 |
|---|---|---|---|---|
| JSON | `bundle.json` | 部件配置：name/subsystem/adapted_system_type/sub_component/inner_kits/rom/ram/deps | 构建系统（hb/gn）、部件管理 | bundle.json 部件配置 |
| GN | `v1_0/BUILD.gn`、`v1_1/BUILD.gn`、`v1_2/BUILD.gn`、`v1_3/BUILD.gn`、`v1_4/BUILD.gn` | `hdi` 模板目标及其 sources/proxy_deps/stub_deps | hdi-gen、构建系统 | 各版本 BUILD.gn |

## 消费者视图

| API面 | 已知主要消费方 | 跨仓同步点（如有） |
|---|---|---|
| HDI接口（客户端） | 电源管理服务（power_manager，作为 HDI 客户端调用 proxy） | IDL 为本仓唯一来源；新增/变更方法需同步 power_manager 客户端适配 |
| HDI接口（服务端） | 电源设备驱动（外设驱动仓，HDI 服务端实现，待核实确切仓路径） | 服务端 Stub 实现需按新版本 IDL 同步；新增方法必须由驱动侧实现，否则客户端调用返回 HDF_ERR_NOT_SUPPORT 类错误（待核实错误码） |
| 配置声明格式 | 构建系统、部件管理、依赖本部件的其它部件（见 `bundle.json` deps：ipc、hdf_core、hilog、c_utils） | `bundle.json` 的 `inner_kits` 目标名变更需同步所有声明依赖该目标的消费方 |

## 稳定性与变更边界

- **HDI版本化**：每个版本目录（v1_0~v1_4）是一组**冻结的接口集**；新版本只做加法（新增方法/类型/枚举值），不删改既有签名。`@since` 标注每个方法/类型引入的 OpenHarmony 版本（3.1/4.0/4.1/5.0/6.0/7.0）。被废弃的方法用 `@deprecated` 标注但保留，不得删除。
- **需跨仓同步**：IDL 方法签名/数据类型变更，必须同步①HDI 服务端驱动实现仓（Stub 侧）②电源管理服务 power_manager（Proxy 客户端侧）；`bundle.json` 的 `inner_kits` 生成目标名（`libpower_proxy_X.Y`/`libpower_stub_X.Y`/`power_idl_headers` 系列）变更需同步依赖方。
- **版本化/评审冻结**：HDI 接口遵循 HDI 版本管理流程——v1_4 已存在（`extends v1_3`，新增 `ForceSuspendEx` @since 7.0）；后续新增接口应新建更高版本目录（如 v1_5）并在 `bundle.json` `sub_component`/`inner_kits` 登记目标，旧版本目录保持冻结；详见 [api-conventions.md](api-conventions.md)。
