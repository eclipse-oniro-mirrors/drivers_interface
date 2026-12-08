# drivers_interface_battery 编码规范

> 从现有 IDL 代码归纳，修改 IDL 前先对齐本节。通用背景见 [business-context.md](business-context.md)。
>
> 本仓为 IDL 定义仓，规范聚焦"接口定义、版本管理、构建配置"。

## 命名规范

| 项 | 约定 | 示例 |
|---|---|---|
| 接口名 | `I` 前缀 + PascalCase | `IBatteryInterface`（v1_0/IBatteryInterface.idl:52）、`IBatteryCallback`（v1_0/IBatteryCallback.idl:53） |
| 方法名 | PascalCase（动词开头） | `GetCapacity`、`SetChargingLimit`、`Register`、`UnRegister`（v1_0/IBatteryInterface.idl:62-218） |
| 枚举名 | PascalCase | `BatteryHealthState`、`BatteryChargeState`、`ChargeType`（Types.idl） |
| 枚举值 | UPPER_SNAKE_CASE | `BATTERY_HEALTH_UNKNOWN`、`CHARGE_TYPE_WIRED_QUICK`（v1_0/Types.idl:50、v1_2/Types.idl:178） |
| 结构体名 | PascalCase | `BatteryInfo`、`ChargingLimit`、`ThermalZoneInfo`（Types.idl） |
| 结构体字段 | camelCase | `capacity`、`healthState`、`pluggedMaxCurrent`、`totalEnergy`（v1_0/Types.idl:110-138） |
| 包名 | `ohos.hdi.<module>.v<major>_<minor>` | `ohos.hdi.battery.v1_0`、`ohos.hdi.battery.v2_0`（v1_0/IBatteryInterface.idl:40、v2_0/IBatteryInterface.idl:40） |
| 回调接口 | `[callback]` 属性 + `I` 前缀 | `[callback] interface IBatteryCallback`（v1_0/IBatteryCallback.idl:53） |

## IDL 文件结构规范

- 每个版本目录下三类文件：主接口 `IBatteryInterface.idl`、回调接口 `IBatteryCallback.idl`、类型定义 `Types.idl`，三者 `package` 一致。
- 文件头必须包含 Apache 2.0 许可证声明 + Doxygen `@addtogroup`/`@file`/`@brief`/`@since`/`@version` 注释块（v1_0/IBatteryInterface.idl:1-39）。
- 主接口文件 `import` 本版本的 `Types` 与回调接口（v1_0/IBatteryInterface.idl:42-43）；回调接口文件 `import` 本版本的 `Types`（v1_0/IBatteryCallback.idl:43）。
- 每个方法必须有 `@brief` 描述 + `@param`（逐参数）+ `@return`（说明返回 `HDF_SUCCESS`）+ `@since` 版本标记（v1_0/IBatteryInterface.idl:53-93 示例）。

## 版本管理规则

| 规则 | 约定 | 证据 |
|---|---|---|
| 版本目录命名 | `v<major>_<minor>` | v1_0、v1_1、v1_2、v2_0 |
| 包名含版本号 | `ohos.hdi.battery.vX_Y` | v1_0/IBatteryInterface.idl:40 |
| 全量复制演进 | 新版本重新声明完整接口，不使用 `extends` | v1_1/v1_2/v2_0 均完整重声明 16+ 方法 |
| 方法追加标记 `@since` | 新增方法标注引入版本 | `SetChargingLimit` @since 3.2（v1_1:239）、`GetChargeType` @since 4.0（v1_2:250） |
| 枚举追加标记 `@since` | 新增类型标注引入版本 | `ChargeType` @since 4.0（v1_2/Types.idl:171） |
| 向后兼容字段追加 | struct 仅在末尾追加字段，不改已有字段顺序 | BatteryInfo v2_0 追加 `uevent` 在末尾（v2_0/Types.idl:140） |
| bundle.json 构建入口 | sub_component 仅列当前生效版本 | 仅 `//drivers/interface/battery/v2_0:battery_idl_target`（bundle.json:33） |
| 旧版本 BUILD.gn 保留 | 历史版本 BUILD.gn 不删除，可被外部引用 | v1_0/v1_1/v1_2 各有独立 BUILD.gn |

## BUILD.gn / hdi.gni 引入规范

| 规则 | 约定 | 证据 |
|---|---|---|
| hdi.gni 导入路径 | `import("//build/config/components/hdi/hdi.gni")` | 各版本 BUILD.gn:14 |
| lite 系统降级 | `if (defined(ohos_lite))` 分支提供空 group 占位 | v1_0/BUILD.gn:15-19 |
| hdi 模板调用 | `hdi("battery") { ... }`，target name 固定 "battery" | v1_0/BUILD.gn:21 |
| module_name | `"battery_interface_service"` | v1_0/BUILD.gn:22 |
| sources | 列出全部 `.idl` 文件（字母序） | `["IBatteryCallback.idl", "IBatteryInterface.idl", "Types.idl"]`（v1_0/BUILD.gn:24-28） |
| language | `"cpp"` | v1_0/BUILD.gn:30 |
| subsystem_name | `"hdf"` | v1_0/BUILD.gn:31 |
| part_name | `"drivers_interface_battery"` | v1_0/BUILD.gn:32 |
| sequenceable_ext_deps | v2_0 起引入 `["bounds_checking_function:libsec_shared"]` | v2_0/BUILD.gn:29 |
| LOG_DOMAIN defines | v2_0 起引入 `["LOG_DOMAIN=0xD002923"]` | v2_0/BUILD.gn:33 |
| innerapi_tags | battery 无此声明（与 power 的 `"chipsetsdk"` 不同） | 各版本 BUILD.gn 均无 |

## extends 继承规则（本部件不适用）

battery 部件 4 个版本均采用**全量复制**演进模式，不使用 `interface ... extends` 语法。相关规则见 [battery-Technology.md](battery-Technology.md) 机制一。若后续版本需引入 extends，参考 power 部件 v1_3/v1_4 的做法：`import` 父版本接口 + `interface IXxx extends ohos.hdi.xxx.vX_Y.IXxx` + BUILD.gn 声明 `proxy_deps`/`stub_deps`。

## IDL 类型使用规范

| IDL 类型 | 用途 | 示例 |
|---|---|---|
| `int` | 整型参数（容量、电压、电流、温度等） | `GetCapacity([out] int capacity)`（v1_0:93） |
| `String` | 字符串参数（路径、技术、协议名） | `ChangePath([in] String path)`（v1_0:82） |
| `boolean` | 布尔输出 | `GetPresent([out] boolean present)`（v1_0:163） |
| `byte` | 字节类型（present 字段用 byte 而非 boolean） | `byte present`（v1_0/Types.idl:136） |
| `enum` | 枚举参数 | `GetHealthState([out] enum BatteryHealthState healthState)`（v1_0:127） |
| `struct` | 结构体参数 | `GetBatteryInfo([out] struct BatteryInfo info)`（v1_0:230） |
| `struct T[]` | 结构体数组 | `SetChargingLimit([in] struct ChargingLimit[] chargingLimit)`（v1_1:241） |
| `[in]` / `[out]` | 参数方向标注，必填 | 所有方法参数均标注方向 |

## 注释与文档规范

- 文件级 Doxygen 块：`@addtogroup battery` + `@file` + `@brief` + `@since` + `@version`（v1_0/IBatteryInterface.idl:16-39）。
- 方法级 Doxygen 块：`@brief` + `@param` + `@return` + `@see`（交叉引用类型）+ `@since`（v1_0/IBatteryInterface.idl:53-61）。
- `@version` 标注接口版本号：文件头 `@version 1.0`（v1_0）、`@version 1.1`（v1_1/v1_2/v2_0 头部，但实际方法集已远超 1.1——此为历史遗留标注，以 `@since` 为准）。
- 枚举值逐行注释说明语义（v1_0/Types.idl:49-62 `BATTERY_HEALTH_UNKNOWN = 0` 后跟 `/** Unknown state */`）。
