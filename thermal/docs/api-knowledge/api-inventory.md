# drivers_interface_thermal API清单

本模块全部对外API面的盘点。本部件为 HDI 接口定义仓，仅含 A3 HDI接口（IDL定义侧）与 A8 配置声明格式（bundle.json）两类 API 面；HDI 接口跨 v1_0、v1_1 两个版本目录，共 3 个接口族（IThermalInterface、IThermalCallback、IFanCallback）。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4`（生成日期 2026-12-01）
> 各组契约详情见 [API实体知识](drivers_interface_thermal-Api.md)；本页只回答"有什么、给谁用、多稳定"。

## API分类总览

| API类别 | 覆盖内容（目录/头文件） | 主要消费者 | 稳定性 | 详细条目 |
|---|---|---|---|---|
| HDI接口 | `v1_0/*.idl`、`v1_1/*.idl` | thermal_manager 服务（proxy 侧）↔ 热外设驱动（stub 侧） | HDI版本化 | drivers_interface_thermal-Api.md |
| 配置声明格式 | `bundle.json` | 构建系统、依赖部件 | 视格式定 | api-conventions.md |

## 各API面明细

### 1. HDI接口

本仓仅含 IDL 定义文件，proxy/stub 的 .h/.cpp 由 hdi-gen 在构建期生成至 out/ 目录，源码仓不含生成产物。服务端（stub）驱动实现位于独立外设驱动仓（非本仓，具体仓路径待核实）。

| IDL文件（interface） | 版本 | 服务端实现 | 客户端形态 | 条目 |
|---|---|---|---|---|
| `v1_0/IThermalInterface.idl` | 1.0 | 待核实（hdi-gen 生成至 out/，驱动实现在独立外设仓） | hdi 模板生成 proxy/stub（非 lite）；ohos_lite 分支为 libthermal_proxy_1.0 group 占位 | IThermalInterface |
| `v1_0/IThermalCallback.idl` | 1.0 | 同上 | 同上（callback stub 由客户端实现） | IThermalCallback |
| `v1_1/IThermalInterface.idl` | 1.1 | 待核实（hdi-gen 生成至 out/，驱动实现在独立外设仓） | libthermal_proxy_1.1、libthermal_stub_1.1、thermal_idl_headers（bundle.json inner_kits 声明） | IThermalInterface |
| `v1_1/IThermalCallback.idl` | 1.1 | 同上 | 同上（callback stub 由客户端实现） | IThermalCallback |
| `v1_1/IFanCallback.idl` | 1.1 | 同上 | 同上（callback stub 由客户端实现） | IFanCallback |

> 共享类型文件 `v1_0/ThermalTypes.idl` 与 `v1_1/ThermalTypes.idl` 定义数据结构 ThermalZoneInfo（type/temp）与 HdfThermalCallbackInfo（info 列表），被上述接口引用，不作为独立接口组，详见 [API实体知识](drivers_interface_thermal-Api.md) 各组"数据类型"维度。

### 2. 配置声明格式

| 格式 | 典型文件位置 | 声明对象 | 解析方 | 条目 |
|---|---|---|---|---|
| JSON（部件配置 bundle.json） | `bundle.json` | 部件名、子系统（hdf）、适配系统类型（small/standard）、依赖部件（ipc/hdf_core/hilog/c_utils）、构建目标（sub_component 指向 v1_1）、inner_kits 目标名 | 构建系统（GN/hb） | api-conventions.md |

## 消费者视图

| API面 | 已知主要消费方 | 跨仓同步点（如有） |
|---|---|---|
| HDI接口 | thermal_manager 系统服务（链接 proxy 库调用热驱动）；热外设驱动仓（实现 stub 侧） | IDL 版本目录须与外设驱动 stub 实现版本对齐；新增方法由 hdi-gen 在两侧（proxy/stub）同步生成 |
| 配置声明格式 | 构建系统；依赖部件 ipc/hdf_core/hilog/c_utils | inner_kits 目标名（如 libthermal_proxy_1.1）变更需同步消费方构建引用 |

## 稳定性与变更边界

- **自由演进**：无（本仓全部为版本化 HDI 接口与构建声明，无自由演进的 API 面）。
- **需跨仓同步**：HDI IDL 版本目录须与外设驱动实现仓的 stub 版本对齐；inner_kits 目标名变更需同步消费方；hdi-gen 生成物（proxy/stub/IDL头）由 IDL 驱动，两侧自动同步。
- **版本化/评审冻结**：HDI 走版本化管理。v1_0 为冻结的历史接口集；v1_1 为当前激活版本（`bundle.json` 的 build.sub_component 指向 v1_1 目录，由 `v1_1/BUILD.gn` 的 hdi 模板生成 thermal_idl_target 目标）。新增方法只能在新的 minor 版本目录追加，旧版本目录的接口签名不得删除或重排。
