# drivers_interface_battery API知识库

面向SDD需求开发的API知识导航，回答四类问题：本模块**提供哪些API**、每个API的**契约与约束**、典型需求场景**如何组合API**、新增/修改API要遵守**什么规范**。

本组件为 HDI 接口定义仓（drivers_interface 仓库），仅含 `.idl` 接口定义文件；proxy/stub 的 C/C++ 代码由 `hdi-gen` 在构建期从 IDL 生成至 out 目录，源码仓不含 `.h`/`.cpp` proxy/stub 文件；电池驱动服务端实现位于独立外设驱动仓（不在本仓）。本组件 docs/knowledge/ 存在，含 architecture/business-context/coding-standards/glossary/battery-Entity/battery-Technology 6 篇。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4` | 生成日期：2026-12-01
>
> 代码路径均相对仓根（本部件 battery 子目录）解析；文档与源码冲突时以源码为准，并应同步更新本目录文档。

## 按问题路由

| 问题 | 先读 |
|---|---|
| 本模块对外有哪些API面？各面的消费者与稳定性？ | [API清单](api-inventory.md) |
| 某个API的签名、语义、错误码、线程与权限约束？ | [API实体知识](drivers_interface_battery-Api.md) |
| 一类需求场景应组合哪些API？用法骨架是什么？ | [API场景用法](drivers_interface_battery-Api-Usage.md) |
| 新增/修改API的命名、错误码、兼容性与评审要求？ | [API设计与变更约束](api-conventions.md) |

## 文档索引

| 文档 | 内容 |
|---|---|
| [api-inventory.md](api-inventory.md) | API面总清单：HDI接口（v1_0/v1_1/v1_2/v2_0 各版本 IDL 文件）与配置声明格式（bundle.json） |
| [drivers_interface_battery-Api.md](drivers_interface_battery-Api.md) | API实体知识：IBatteryInterface（电池信息查询与订阅主接口）、IBatteryCallback（电池信息变化回调接口）两个接口族五维表 |
| [drivers_interface_battery-Api-Usage.md](drivers_interface_battery-Api-Usage.md) | API场景用法：订阅电池信息变化、获取电池完整信息、设置充电限制与充电场景配置（v2_0） |
| [api-conventions.md](api-conventions.md) | API设计与变更约束：HDI版本化铁律、IDL命名约定、hdi-gen构建规则、bundle.json/syscap规则 |

## 与其他知识的关系

| 依赖 | 说明 |
|---|---|
| docs/knowledge/ | 存在，含 architecture/business-context/coding-standards/glossary/battery-Entity/battery-Technology 6 篇 |
| AGENTS.md | 存在，含知识路由；本目录可作为其中"API知识路由"的补充章节 |
| bundle.json | API面的事实来源之一；清单以 IDL 实际目录为准，声明与目录不一致时注明差异 |

## 维护规则

- **变更同步**：新增/修改/删除 API（IDL 方法、类型字段、枚举值、bundle.json 声明）的代码合入时，同步更新对应条目；新增版本目录时 [API清单](api-inventory.md) 与 [API设计与变更约束](api-conventions.md) 须同步版本演进说明。
- **基线更新**：整目录重新生成时刷新基线与生成日期。
- **禁止编造**：所有条目必须落到真实 IDL/构建文件路径；无法定位来源的写"待核实"并说明原因，不得臆测。
