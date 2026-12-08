# drivers_interface_power 编码规范

> 从现有 IDL 代码归纳，修改 IDL 前先对齐本节。通用背景见 [business-context.md](business-context.md)。
>
> 本仓为 IDL 定义仓，规范聚焦"接口定义、版本管理、构建配置、extends 继承"。

## 命名规范

| 项 | 约定 | 示例 |
|---|---|---|
| 接口名 | `I` 前缀 + PascalCase | `IPowerInterface`（v1_0/IPowerInterface.idl:55）、`IPowerHdiCallback`（v1_0/IPowerHdiCallback.idl:51）、`IPowerHdiCallbackExt`（v1_3/IPowerHdiCallbackExt.idl:55） |
| 方法名 | PascalCase（动词开头） | `StartSuspend`、`HoldRunningLock`、`ForceSuspendEx`（v1_0:75、v1_1:142、v1_4:67） |
| 枚举名 | PascalCase | `PowerHdfCmd`、`RunningLockType`、`PowerHdfState`（PowerTypes.idl、RunningLockTypes.idl） |
| 枚举值 | UPPER_SNAKE_CASE | `CMD_START_SUSPEND`、`RUNNINGLOCK_BACKGROUND_AUDIO`（v1_0/PowerTypes.idl:52、v1_1/RunningLockTypes.idl:80） |
| 结构体名 | PascalCase | `RunningLockInfo`（v1_1/RunningLockTypes.idl:104） |
| 结构体字段 | camelCase | `timeoutMs`、`bundleName`（v1_1/RunningLockTypes.idl:110、v1_1/IPowerInterface.idl:177） |
| 包名 | `ohos.hdi.power.v<major>_<minor>` | `ohos.hdi.power.v1_0`、`ohos.hdi.power.v1_3`（v1_0:42、v1_3:42） |
| 回调接口 | `[callback]` 属性 + `I` 前缀 | `[callback] interface IPowerHdiCallback`（v1_0/IPowerHdiCallback.idl:51） |
| 扩展回调命名 | 基础名 + `Ext` 后缀 | `IPowerHdiCallbackExt`（v1_3）、`RegisterPowerCallbackExt`/`UnRegisterPowerCallbackExt`（v1_3:68/81） |
| 扩展方法命名 | 基础名 + `Ex` 后缀 | `ForceSuspendEx`（v1_4:67）、`HoldRunningLockExt`/`UnholdRunningLockExt`（v1_1:177/189） |

## 版本管理规则

| 规则 | 约定 | 证据 |
|---|---|---|
| 版本目录命名 | `v<major>_<minor>` | v1_0 ~ v1_4 |
| 包名含版本号 | `ohos.hdi.power.vX_Y` | v1_0/IPowerInterface.idl:42 |
| 全量复制（v1_0~v1_2） | 新版本重新声明完整接口 | v1_1/v1_2 均完整重声明 7-18 方法 |
| extends 继承（v1_3+） | `interface IXxx extends ohos.hdi.power.vX_Y.IXxx` | v1_3/IPowerInterface.idl:56、v1_4/IPowerInterface.idl:53 |
| 方法追加标记 `@since` | 新增方法标注引入版本 | `HoldRunningLock` @since 4.0（v1_1:140）、`Hibernate` @since 5.0（v1_2:219） |
| 废弃标记 `@deprecated` | 方法/枚举可标 @deprecated | `SuspendBlock` @deprecated（v1_1:105）、`PowerHdfCmd` @deprecated（v1_1/PowerTypes.idl:47） |
| bundle.json 构建 | sub_component 列出参与构建的版本 | v1_0/v1_2/v1_3/v1_4（bundle.json:33-36），**v1_1 不列** |
| inner_kits 导出 | 每版本三件套（proxy/stub/headers） | v1_0/v1_2/v1_3/v1_4 各 3 件（bundle.json:40-136），**v1_1 不导出** |

## BUILD.gn / hdi.gni 引入规范

| 规则 | 约定 | 证据 |
|---|---|---|
| hdi.gni 导入 | `import("//build/config/components/hdi/hdi.gni")` | 各版本 BUILD.gn:14 |
| lite 降级 | `if (defined(ohos_lite))` 空 group | v1_0/BUILD.gn:15-19 |
| hdi 模板 | `hdi("power") { ... }`，target name "power" | v1_0/BUILD.gn:21 |
| module_name | `"power_interface_service"` | v1_0/BUILD.gn:22 |
| sources | 列出全部 `.idl` 文件（字母序） | v1_0:24-28（3 文件）、v1_1:24-30（5 文件）、v1_3:27-30（2 文件）、v1_4:33-35（1 文件） |
| language | `"cpp"` | 各版本 BUILD.gn |
| subsystem_name | `"hdf"` | 各版本 BUILD.gn |
| part_name | `"drivers_interface_power"` | 各版本 BUILD.gn |
| sequenceable_ext_deps | v1_0/v1_2/v1_3/v1_4 引入；v1_1 无 | v1_0/BUILD.gn:29、v1_1/BUILD.gn 无此行 |
| LOG_DOMAIN defines | v1_0/v1_2/v1_3/v1_4 `["LOG_DOMAIN=0xD002511"]`；v1_1 无 | v1_0/BUILD.gn:34 |
| innerapi_tags | v1_0/v1_1/v1_2/v1_3 `["chipsetsdk"]`；v1_4 无 | v1_0/BUILD.gn:31、v1_4/BUILD.gn 无此行 |

## extends 继承规则

| 规则 | 约定 | 证据 |
|---|---|---|
| extends 语法 | `interface IXxx extends ohos.hdi.<module>.vX_Y.IXxx` | v1_3/IPowerInterface.idl:56 |
| import 父版本接口 | 必须 `import` 父版本的主接口与新增回调 | v1_3:44-45（import v1_2.IPowerInterface + v1_3.IPowerHdiCallbackExt） |
| BUILD.gn proxy_deps | 声明父版本 proxy 库依赖 | v1_3/BUILD.gn:24 `proxy_deps = ["../v1_2:libpower_proxy_1.2"]` |
| BUILD.gn stub_deps | 声明父版本 stub 库依赖 | v1_3/BUILD.gn:25 `stub_deps = ["../v1_2:libpower_stub_1.2"]` |
| 多级 extends 依赖链 | extends 链需声明所有祖先版本依赖 | v1_4/BUILD.gn:24-31 同时声明 v1_2+v1_3 的 proxy/stub |
| sources 精简 | extends 版本仅列新增 `.idl` 文件 | v1_3: 2 文件（IPowerHdiCallbackExt.idl + IPowerInterface.idl）、v1_4: 1 文件 |
| 不重复声明父方法 | extends 版本的 IDL 不包含父版本方法 | v1_3/IPowerInterface.idl 仅 2 方法、v1_4 仅 1 方法 |

## @deprecated 标注规范

| 规则 | 约定 | 证据 |
|---|---|---|
| 方法级 @deprecated | 在方法 Doxygen 块中标注 | v1_1/IPowerInterface.idl:105（SuspendBlock）、:175（HoldRunningLockExt） |
| 枚举级 @deprecated | 在枚举 Doxygen 块中标注 | v1_1/PowerTypes.idl:47（PowerHdfCmd）、:70（PowerHdfCallbackCmd） |
| 回调方法 @deprecated | 回调接口方法可标 @deprecated | v1_1/IPowerRunningLockCallback.idl:58（HandleRunningLockMessage） |
| @deprecated 不删除 | 废弃方法保留在 IDL 中，不物理删除 | v1_0 的 SuspendBlock 在 v1_1/v1_2 中仍存在（标 @deprecated） |
| 替代方法标注 | @deprecated 方法通常有替代方法 | SuspendBlock → HoldRunningLock（v1_1:142） |

## IDL 类型使用规范

| IDL 类型 | 用途 | 示例 |
|---|---|---|
| `int` | 整型参数 | `SetCpuFreq([in] int freq)` |
| `String` | 字符串参数 | `SuspendBlock([in] String name)`（v1_0:104）、`ForceSuspendEx([in] String mode, [in] String tag)`（v1_4:67） |
| `unsigned long` | 无符号长整型 | `HoldRunningLockExt(..., [in] unsigned long lockid, ...)`（v1_1:177） |
| `enum` | 枚举参数 | （power 接口方法无 enum 参数，枚举用于 struct 字段） |
| `struct` | 结构体参数 | `HoldRunningLock([in] struct RunningLockInfo info)`（v1_1:142） |
| `[in]` / `[out]` | 参数方向标注，必填 | 所有方法参数均标注方向 |

## 注释与文档规范

- 文件级 Doxygen 块：`@addtogroup power` + `@file` + `@brief` + `@since` + `@version`（v1_0/IPowerInterface.idl:16-40）。
- 方法级 `@brief` + `@param` + `@return` + `@see` + `@since`（v1_0/IPowerInterface.idl:56-65）。
- `@version` 文件头标注：v1_0 `@version 1.0`、v1_3/v1_4 `@version 1.1`（v1_3/IPowerInterface.idl:27）。
- 枚举值逐行注释（v1_0/PowerTypes.idl:49-63）。
- 位运算编码注释：RunningLockType 枚举值附编码说明（v1_1/RunningLockTypes.idl:72 `// RUNNINGLOCK_BACKGROUND | 1 << 1 = 0b00000011`）。
