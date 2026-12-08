# drivers_interface_battery API清单

本模块全部对外API面的盘点。本组件为 HDI 接口定义仓（drivers_interface 仓库），仅含 `.idl` 接口定义文件；proxy/stub 的 C/C++ 代码由 `hdi-gen` 在构建期生成至 out 目录，源码仓不含 `.h`/`.cpp` 实现。API面共 2 类：A3 HDI接口（IDL定义侧）与 A8 配置声明格式（bundle.json），合计 2 个接口族（IBatteryInterface、IBatteryCallback）。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4` | 生成日期：2026-12-01
>
> 每组的契约详情见 [API实体知识](drivers_interface_battery-Api.md)；本页只回答"有什么、给谁用、多稳定"。

## API分类总览

| API类别 | 覆盖内容（目录/头文件） | 主要消费者 | 稳定性 | 详细条目 |
|---|---|---|---|---|
| HDI接口 | `v1_0/`、`v1_1/`、`v1_2/`、`v2_0/` 下 `IBatteryInterface.idl`、`IBatteryCallback.idl`、`Types.idl` | 电池服务 ↔ 电池驱动（服务侧通过生成 proxy 消费，驱动侧通过生成 stub 实现） | HDI版本化 | IBatteryInterface（电池信息查询与订阅主接口）、IBatteryCallback（电池信息变化回调接口） |
| 配置声明格式 | `bundle.json` | 构建系统（hdi-gen）、部件依赖解析方 | 视格式定 | 配置声明格式（bundle.json） |

## 各API面明细

### 1. HDI接口

本仓为 HDI 接口定义仓，按版本目录组织（v1_0、v1_1、v1_2、v2_0），每个版本目录固定包含三个 IDL 文件：主接口 `IBatteryInterface.idl`、回调接口 `IBatteryCallback.idl`、共享类型 `Types.idl`。新版本为旧版本的加性扩展（additive），不删改既有方法与类型字段。当前活跃版本为 v2_0（`bundle.json` 的 `sub_component` 指向 v2_0）。

| IDL文件（interface） | 版本 | 服务端实现 | 客户端形态 | 条目 |
|---|---|---|---|---|
| `v1_0/IBatteryInterface.idl` | 1.0（@since 3.1） | 待核实（源码仓不含 proxy/stub 实现，由 hdi-gen 构建期生成至 out/；电池驱动服务端实现位于独立外设驱动仓） | hdi-gen 生成 `libbattery_proxy_1.0`、`libbattery_stub_1.0`、`battery_idl_headers` | IBatteryInterface（电池信息查询与订阅主接口） |
| `v1_0/IBatteryCallback.idl` | 1.0（@since 3.1） | 同上 | hdi-gen 生成回调桩代码 | IBatteryCallback（电池信息变化回调接口） |
| `v1_1/IBatteryInterface.idl` | 1.1（@since 3.2） | 同上 | hdi-gen 生成 `libbattery_proxy_1.1`、`libbattery_stub_1.1`、`battery_idl_headers` | IBatteryInterface（电池信息查询与订阅主接口） |
| `v1_1/IBatteryCallback.idl` | 1.1（@since 3.2） | 同上 | hdi-gen 生成回调桩代码 | IBatteryCallback（电池信息变化回调接口） |
| `v1_2/IBatteryInterface.idl` | 1.2（@since 3.2，方法 @since 4.0/4.1） | 同上 | hdi-gen 生成 `libbattery_proxy_1.2`、`libbattery_stub_1.2`、`battery_idl_headers` | IBatteryInterface（电池信息查询与订阅主接口） |
| `v1_2/IBatteryCallback.idl` | 1.2（@since 3.2） | 同上 | hdi-gen 生成回调桩代码 | IBatteryCallback（电池信息变化回调接口） |
| `v2_0/IBatteryInterface.idl` | 2.0（@since 3.2，方法 @since 4.0/4.1） | 同上 | hdi-gen 生成 `libbattery_proxy_2.0`、`libbattery_stub_2.0`、`battery_idl_headers` | IBatteryInterface（电池信息查询与订阅主接口） |
| `v2_0/IBatteryCallback.idl` | 2.0（@since 3.2） | 同上 | hdi-gen 生成回调桩代码 | IBatteryCallback（电池信息变化回调接口） |

`Types.idl`（`v1_0/Types.idl`、`v1_1/Types.idl`、`v1_2/Types.idl`、`v2_0/Types.idl`）定义两组接口共享的数据类型，不单列为独立 API 组，归入对应接口族的"数据类型"维度（详见 [API实体知识](drivers_interface_battery-Api.md)）。

### 2. 配置声明格式（bundle.json）

`bundle.json` 是本部件的构建与部件配置声明，是 HDI 生成物（inner_kits）与部件依赖的事实来源之一。HDI 接口本身的"声明"载体是 IDL 文件（见上节）；本节记录影响构建与对外暴露的配置声明。

| 格式 | 典型文件位置 | 声明对象 | 解析方 | 条目 |
|---|---|---|---|---|
| JSON（bundle.json 部件配置） | `bundle.json` | 部件名 `drivers_interface_battery`、subsystem `hdf`、适配类型 small/standard、ROM/RAM、依赖部件（ipc、hdf_core、hilog、c_utils）、`sub_component` 指向 v2_0、`inner_kits` 声明 v2_0 的三个生成库目标 | 构建系统（hb/GN）、hdi-gen、部件依赖解析 | 配置声明格式（bundle.json） |

`bundle.json` 关键声明项：

| 声明项 | 值 | 含义 |
|---|---|---|
| name | `@ohos/drivers_interface_battery` | 部件发布名 |
| version | `3.2` | 部件版本 |
| component.name | `drivers_interface_battery` | 部件名（与子系统注册一致） |
| component.subsystem | `hdf` | 所属子系统 |
| component.adapted_system_type | small、standard | 适配系统类型 |
| component.deps.components | ipc、hdf_core、hilog、c_utils | 部件级依赖 |
| build.sub_component | `//drivers/interface/battery/v2_0:battery_idl_target` | 当前活跃构建入口（指向 v2_0） |
| build.inner_kits | `//drivers/interface/battery/v2_0:libbattery_proxy_2.0`、`//drivers/interface/battery/v2_0:libbattery_stub_2.0`、`//drivers/interface/battery/v2_0:battery_idl_headers` | 对内暴露的 HDI 生成库与头文件目标 |

## 消费者视图

| API面 | 已知主要消费方 | 跨仓同步点（如有） |
|---|---|---|
| HDI接口（IBatteryInterface / IBatteryCallback） | 电池服务（battery_manager 等服务侧）通过生成的 proxy 调用查询/订阅接口；电池驱动（外设驱动仓）通过生成的 stub 实现 IDL 方法 | IDL 版本目录与 `@since` 标注；生成库目标名（libbattery_proxy_X.Y / libbattery_stub_X.Y）随版本号变化，消费方需按版本对齐 |
| 配置声明格式（bundle.json） | 构建系统、hdi-gen、依赖本部件的其他部件 | inner_kits 中声明的库目标路径；sub_component 指向的版本目录 |

## 稳定性与变更边界

- **HDI版本化**：每个版本目录（v1_0、v1_1、v1_2、v2_0）是一组冻结的接口集合，新版本只做加性扩展（新增方法、新增枚举值、新增结构体字段），禁止删改既有方法签名与已发布类型字段。版本升级规则与 `@since` 纪律见 [api-conventions.md](api-conventions.md)。
- **需跨仓同步**：IDL 接口定义在本仓，proxy/stub 代码由 hdi-gen 构建期生成；电池驱动的服务端实现位于独立外设驱动仓（不在本仓）。新增/修改 IDL 方法时，需同步驱动仓的 stub 实现与消费方（电池服务）的 proxy 调用。
- **配置声明**：`bundle.json` 的 `sub_component` 与 `inner_kits` 决定构建入口与对外暴露的生成目标；切换活跃版本目录（如从 v2_0 升至更高版本）需同步更新此处声明。
