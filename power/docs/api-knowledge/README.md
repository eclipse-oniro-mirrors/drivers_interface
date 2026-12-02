# drivers_interface_power API知识库

面向SDD需求开发的API知识导航，回答四类问题：本模块**提供哪些API**、每个API的**契约与约束**、典型需求场景**如何组合API**、新增/修改API要遵守**什么规范**。

本模块为**纯 HDI 接口定义仓**（`drivers_interface` 仓的 power 子目录）：仓内仅含 `.idl` 接口定义文件，proxy/stub 的 `.h`/`.cpp` 由 `hdi-gen` 在构建期从 `BUILD.gn` 的 `hdi` 模板生成至 out 目录，源码仓不含任何 proxy/stub 实现源文件；电源服务端驱动实现在独立的外设驱动仓（非本仓）。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4` | 生成日期：2026-12-01 | 代码路径均相对组件子目录解析
> 文档与源码冲突时以源码为准，并应同步更新本目录文档。

## 按问题路由

| 问题 | 先读 |
|---|---|
| 本模块对外有哪些API面？各版本有哪些 IDL 文件？ | [API清单](api-inventory.md) |
| 某个接口族的签名、语义、错误码、线程与版本演进？ | [API实体知识](drivers_interface_power-Api.md) |
| 回调订阅/运行锁/电源控制等场景应组合哪些API？用法骨架是什么？ | [API场景用法](drivers_interface_power-Api-Usage.md) |
| 新增/修改 HDI 接口的版本化、命名、hdi-gen 构建与 bundle.json 规则？ | [API设计与变更约束](api-conventions.md) |

## 接口族速览

| 接口族 | 引入版本 | 一句话 | 详情 |
|---|---|---|---|
| IPowerInterface | v1_0（@since 3.1），v1_1/v1_2/v1_3/v1_4 扩展 | 电源状态控制主接口：休眠/唤醒/运行锁/电源配置/回调订阅 | [IPowerInterface](drivers_interface_power-Api.md) |
| IPowerHdiCallback | v1_0（@since 3.1） | 休眠/唤醒状态回调（无 tag） | [IPowerHdiCallback](drivers_interface_power-Api.md) |
| IPowerRunningLockCallback | v1_1（@since 4.1，@deprecated） | 运行锁状态消息回调（已废弃） | [IPowerRunningLockCallback](drivers_interface_power-Api.md) |
| IPowerHdiCallbackExt | v1_3（@since 6.0） | 带 tag 的休眠/唤醒增强回调 | [IPowerHdiCallbackExt](drivers_interface_power-Api.md) |

## 与其他知识的关系

| 依赖 | 说明 |
|---|---|
| docs/knowledge/ | 存在，含 architecture/business-context/coding-standards/glossary/power-Entity/power-Technology 6 篇 |
| AGENTS.md | 存在，含知识路由；本目录可作为其"API知识路由"的补充章节 |
| `bundle.json` / 各版本 `BUILD.gn` | API面与构建目标的事实来源；清单以实际 `.idl` 目录为准 |

## 维护规则

- **变更同步**：新增/修改/删除 HDI 接口（`.idl` 方法/类型/枚举值）的代码合入时，同步更新对应条目；新增版本目录后复查一次 [API清单](api-inventory.md)。
- **基线更新**：整目录重新生成时刷新基线 commit 与生成日期。
- **禁止编造**：所有条目必须落到真实代码路径；无法定位来源的写"待核实"并说明原因，不得臆测。proxy/stub 实现路径统一标注"由 hdi-gen 构建期生成至 out/"，不臆测生成产物路径。
