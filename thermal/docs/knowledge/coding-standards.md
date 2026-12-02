# drivers_interface_thermal 编码规范

> 从现有 IDL 代码归纳，修改 IDL 前先对齐本节。通用背景见 [business-context.md](business-context.md)。
>
> 本仓为 IDL 定义仓，规范聚焦"接口定义、版本管理、构建配置"。

## 命名规范

| 项 | 约定 | 示例 |
|---|---|---|
| 接口名 | `I` 前缀 + PascalCase | `IThermalInterface`（v1_0/IThermalInterface.idl:52）、`IThermalCallback`（v1_0/IThermalCallback.idl:53）、`IFanCallback`（v1_1/IFanCallback.idl:53） |
| 方法名 | PascalCase（动词开头） | `SetCpuFreq`、`GetThermalZoneInfo`、`IsolateCpu`、`RegisterFanCallback`（v1_0/IThermalInterface.idl:62/96、v1_1/IThermalInterface.idl:108/141） |
| 枚举名 | PascalCase | （thermal 无独立 enum 定义，类型均为 struct） |
| 结构体名 | PascalCase | `ThermalZoneInfo`、`HdfThermalCallbackInfo`（v1_0/ThermalTypes.idl:47/59） |
| 结构体字段 | camelCase | `type`、`temp`、`info`（v1_0/ThermalTypes.idl:49/51/61） |
| 包名 | `ohos.hdi.thermal.v<major>_<minor>` | `ohos.hdi.thermal.v1_0`、`ohos.hdi.thermal.v1_1`（v1_0/IThermalInterface.idl:40、v1_1/IThermalInterface.idl:40） |
| 回调接口 | `[callback]` 属性 + `I` 前缀 | `[callback] interface IThermalCallback`（v1_0/IThermalCallback.idl:53）、`[callback] interface IFanCallback`（v1_1/IFanCallback.idl:53） |
| 回调方法名 | `On` 前缀 + PascalCase + `Event` 后缀 | `OnThermalDataEvent`、`OnFanDataEvent`（v1_0/IThermalCallback.idl:62、v1_1/IFanCallback.idl:62） |
| 注册/注销方法 | `Register`/`Unregister` + 目标名 | `Register`/`Unregister`（温度回调）、`RegisterFanCallback`/`UnregisterFanCallback`（风扇回调） |

## IDL 文件结构规范

- 每个版本目录下三类文件：主接口 `IThermalInterface.idl`、回调接口 `IThermalCallback.idl`（+ v1_1 的 `IFanCallback.idl`）、类型定义 `ThermalTypes.idl`，三者 `package` 一致。
- 文件头必须包含 Apache 2.0 许可证声明 + Doxygen `@addtogroup`/`@file`/`@brief`/`@since`/`@version` 注释块（v1_0/IThermalInterface.idl:1-39）。
- 主接口文件 `import` 本版本的 `ThermalTypes` 与回调接口（v1_0/IThermalInterface.idl:42-43、v1_1/IThermalInterface.idl:42-44）；回调接口文件 `import` 本版本的 `ThermalTypes`（v1_0/IThermalCallback.idl:43、v1_1/IFanCallback.idl:43）。
- 每个方法必须有 `@brief` 描述 + `@param`（逐参数）+ `@return`（说明返回 `HDF_SUCCESS`）+ `@since` 版本标记（v1_0/IThermalInterface.idl:53-61 示例）。

## 版本管理规则

| 规则 | 约定 | 证据 |
|---|---|---|
| 版本目录命名 | `v<major>_<minor>` | v1_0、v1_1 |
| 包名含版本号 | `ohos.hdi.thermal.vX_Y` | v1_0/IThermalInterface.idl:40 |
| 全量复制演进 | 新版本重新声明完整接口，不使用 `extends` | v1_1 完整重声明 9 方法（v1_0 的 6 + 新增 3） |
| 方法追加标记 `@since` | 新增方法标注引入版本 | `IsolateCpu` @since 4.0（v1_1:106）、`RegisterFanCallback` @since 4.0（v1_1:139） |
| 回调接口追加标记 `@since` | 新增回调标注引入版本 | `IFanCallback` @since 4.0（v1_1/IFanCallback.idl:26） |
| 类型零演进时保持一致 | struct/enum 无变化时逐字复制 | ThermalTypes.idl v1_0 与 v1_1 完全一致 |
| bundle.json 构建入口 | sub_component 仅列当前生效版本 | 仅 `//drivers/interface/thermal/v1_1:thermal_idl_target`（bundle.json:33） |
| 旧版本 BUILD.gn 保留 | 历史版本 BUILD.gn 不删除 | v1_0 有独立 BUILD.gn |

## BUILD.gn / hdi.gni 引入规范

| 规则 | 约定 | 证据 |
|---|---|---|
| hdi.gni 导入路径 | `import("//build/config/components/hdi/hdi.gni")` | 各版本 BUILD.gn:14 |
| lite 系统降级 | `if (defined(ohos_lite))` 分支提供空 group | v1_0/BUILD.gn:15-19 |
| hdi 模板调用 | `hdi("thermal") { ... }`，target name 固定 "thermal" | v1_0/BUILD.gn:21 |
| module_name | `"thermal_interface_service"` | v1_0/BUILD.gn:22 |
| sources | 列出全部 `.idl` 文件（字母序） | v1_0: 3 文件（v1_0/BUILD.gn:24-28）、v1_1: 4 文件（v1_1/BUILD.gn:24-29，+IFanCallback.idl） |
| language | `"cpp"` | v1_0/BUILD.gn:30 |
| subsystem_name | `"hdf"` | v1_0/BUILD.gn:31 |
| part_name | `"drivers_interface_thermal"` | v1_0/BUILD.gn:32 |
| sequenceable_ext_deps | v1_1 引入 `["bounds_checking_function:libsec_shared"]`；v1_0 无 | v1_1/BUILD.gn:30 |
| innerapi_tags | thermal 无此声明（与 power 的 `"chipsetsdk"` 不同） | 各版本 BUILD.gn 均无 |
| LOG_DOMAIN defines | thermal 无此声明（与 battery 的 `0xD002923`、power 的 `0xD002511` 不同） | 各版本 BUILD.gn 均无 |

## extends 继承规则（本部件不适用）

thermal 部件 2 个版本均采用**全量复制**演进模式，不使用 `interface ... extends` 语法。若后续版本需引入 extends，参考 power 部件 v1_3/v1_4 的做法：`import` 父版本接口 + `interface IXxx extends ohos.hdi.xxx.vX_Y.IXxx` + BUILD.gn 声明 `proxy_deps`/`stub_deps`。

## IDL 类型使用规范

| IDL 类型 | 用途 | 示例 |
|---|---|---|
| `int` | 整型参数（频率、电流、温度、核数） | `SetCpuFreq([in] int freq)`（v1_0:62）、`IsolateCpu([in] int num)`（v1_1:108） |
| `String` | 字符串参数（struct 字段 type） | `String type`（ThermalTypes.idl:49） |
| `struct` | 结构体参数 | `GetThermalZoneInfo([out] struct HdfThermalCallbackInfo event)`（v1_0:96） |
| `List<struct T>` | 结构体列表（struct 字段） | `List<struct ThermalZoneInfo> info`（ThermalTypes.idl:61） |
| `[in]` / `[out]` | 参数方向标注，必填 | 所有方法参数均标注方向 |
| `[callback]` | 回调接口属性 | `[callback] interface IThermalCallback`（v1_0/IThermalCallback.idl:53） |

## 注释与文档规范

- 文件级 Doxygen 块：`@addtogroup thermal` + `@file` + `@brief` + `@since` + `@version`（v1_0/IThermalInterface.idl:16-38）。
- 方法级 `@brief` + `@param` + `@return` + `@see` + `@since`（v1_0/IThermalInterface.idl:53-61）。
- `@version` 文件头标注：v1_0 `@version 1.0`、v1_1 `@version 1.1`（v1_0/IThermalInterface.idl:27、v1_1/IThermalInterface.idl:27）。
- struct 字段逐行注释说明语义（v1_0/ThermalTypes.idl:48-51 `/** Device type */ String type;`）。
- `@see` 交叉引用：方法注释中引用相关类型（如 `@see HdfThermalCallbackInfo`，v1_0/IThermalInterface.idl:93）。
