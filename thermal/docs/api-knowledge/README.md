# drivers_interface_thermal API知识库

面向 SDD 需求开发的 API 知识导航，回答四类问题：本部件**提供哪些API**、每个API的**契约与约束**、典型需求场景**如何组合API**、新增/修改API要遵守**什么规范**。本部件为 HDI 接口定义仓（drivers_interface 仓 thermal 子目录），仅含 .idl 接口定义，proxy/stub 由 hdi-gen 构建期生成，源码仓不含 .h/.cpp；模块内部实现机制见兄弟目录 docs/knowledge/（存在，含 architecture/business-context/coding-standards/glossary/thermal-Entity/thermal-Technology 6 篇）。

> 源码基线：`a27342ec38f866310d0df48315ef4d71429093c4`（生成日期 2026-12-01）
> 代码路径均相对本部件目录解析；文档与源码冲突时以源码为准，并应同步更新本目录文档。

## 按问题路由

| 问题 | 先读 |
|---|---|
| 本部件对外有哪些API面？各面的消费者与稳定性？ | [API清单](api-inventory.md) |
| 某个HDI接口的签名、语义、错误码、线程与权限约束？ | [API实体知识](drivers_interface_thermal-Api.md) |
| 一类需求场景应组合哪些API？用法骨架是什么？ | [API场景用法](drivers_interface_thermal-Api-Usage.md) |
| 新增/修改HDI接口的命名、版本化、hdi-gen与bundle.json规则？ | [API设计与变更约束](api-conventions.md) |

## 与其他知识的关系

| 依赖 | 说明 |
|---|---|
| docs/knowledge/ | 存在，含 architecture/business-context/coding-standards/glossary/thermal-Entity/thermal-Technology 6 篇；术语、架构等机制类内容见对应知识库 |
| AGENTS.md | 存在，含知识路由；本目录可作为其中"API知识路由"的补充章节 |
| bundle.json | API面的事实来源之一；HDI 接口以版本目录实际 IDL 为准，inner_kits 目标名与 sub_component 以 `bundle.json` 声明为准，不一致时注明差异 |

## 本部件API面速览

- **API类别**：仅 A3 HDI接口（IDL定义侧）与 A8 配置声明格式（bundle.json）。无 A1/A2/A4/A5/A6/A7。
- **接口族**：IThermalInterface（热档位查询与设置主接口）、IThermalCallback（热档位变化回调）、IFanCallback（风扇转速回调，v1_1 新增）。
- **版本**：v1_0（@version 1.0，@since 3.1，冻结）、v1_1（@version 1.1，当前激活版本，@since 4.0 新增风扇相关能力）。
- **共享类型**：ThermalTypes.idl 定义 ThermalZoneInfo、HdfThermalCallbackInfo，详见各接口组"数据类型"维度。

## 维护规则

- **变更同步**：新增/修改/删除 HDI 接口（IDL）、版本目录、构建目标的代码合入时，同步更新对应条目；[API清单](api-inventory.md) 与 [API实体知识](drivers_interface_thermal-Api.md) 的版本演进记录在每个 minor 版本后复查一次。
- **基线更新**：整目录重新生成时刷新基线 commit 与生成日期；单条目维护不动基线，但在条目内注明核实日期。
- **禁止编造**：所有条目必须落到真实代码路径；proxy/stub 生成物不在源码仓，相关字段标注"待核实"并说明原因，不得臆测具体 .h/.cpp 路径。
