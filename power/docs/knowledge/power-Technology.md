# drivers_interface_power 技术机制

> 每个机制按"问题 → 机制说明 → 边界与陷阱"展开。实体静态职责见 [power-Entity.md](power-Entity.md)。
>
> 本仓为 IDL 定义仓，技术机制聚焦"接口定义、版本演进、构建生成、extends 继承"层面。proxy/stub/IPC 序列化/驱动实现的具体运行机制由 hdi-gen 与消费方仓提供，标注"由 hdi-gen 构建期生成"或"在消费方/驱动仓"。

## 机制一：双演进模式（全量复制 + extends 继承）

### 解决的问题
HDI 接口需要随系统版本演进而追加方法与类型，同时保持旧版本独立可用。不同版本需要不同的演进策略以平衡兼容性与维护成本。

### 机制说明
power 部件在版本演进中采用了两种模式：

**模式 A：全量复制（v1_0 → v1_1 → v1_2）**

每个新版本在新目录下重新声明完整的接口、回调与类型定义，包名带版本号。方法集为超集（v1_0=7 → v1_1=14 → v1_2=18）。每个版本的 BUILD.gn 独立调用 `hdi("power")` 生成版本专属的 proxy/stub 库。

**模式 B：extends 继承（v1_2 → v1_3 → v1_4）**

新版本通过 `interface IXxx extends ohos.hdi.power.vX_Y.IXxx` 语法继承父版本接口，仅声明新增方法。BUILD.gn 通过 `proxy_deps`/`stub_deps` 链接父版本库。

演进链路：
```
v1_0（7 方法，全量）
  → v1_1（14 方法，全量，孤儿）
    → v1_2（18 方法，全量）
      → v1_3（+2 方法，extends v1_2）
        → v1_4（+1 方法，extends v1_3）
```

### 边界与陷阱
- **extends 依赖链必须完整声明**：v1_4 extends v1_3 extends v1_2，v1_4 的 BUILD.gn 必须同时声明 v1_2 和 v1_3 的 proxy/stub 依赖（v1_4/BUILD.gn:24-31），不能只声明直接父版本 v1_3。
- **extends 版本 sources 精简**：v1_3 仅 2 个 `.idl` 文件（IPowerHdiCallbackExt.idl + IPowerInterface.idl），v1_4 仅 1 个（IPowerInterface.idl）。父版本的 Types/Callback 文件不在 sources 中（由父版本 BUILD.gn 负责生成）。
- **全量复制版本间无编译依赖**：v1_0/v1_1/v1_2 各自独立 BUILD.gn，互不引用；extends 版本有显式编译依赖。
- **v1_1 孤儿但仍可构建**：v1_1 不在 bundle.json sub_component/inner_kits，但 BUILD.gn 保留，可被外部部件通过 `deps = ["//drivers/interface/power/v1_1:libpower_proxy_1.1"]` 引用。v1_1 的方法集被 v1_2 全量继承，功能不丢失。

## 机制二：extends 继承的 BUILD.gn 依赖声明

### 解决的问题
extends 版本仅声明新增方法，其 proxy/stub 代码需要链接父版本的 proxy/stub 库才能编译通过（子接口的 C++ 类继承父接口的 proxy/stub 类）。

### 机制说明
extends 版本的 BUILD.gn 通过两个关键参数声明父版本依赖：

**v1_3（extends v1_2）**（v1_3/BUILD.gn:24-25）：
```gn
proxy_deps = [ "../v1_2:libpower_proxy_1.2" ]
stub_deps = [ "../v1_2:libpower_stub_1.2" ]
```

**v1_4（extends v1_3 extends v1_2）**（v1_4/BUILD.gn:24-31）：
```gn
proxy_deps = [
  "../v1_2:libpower_proxy_1.2",
  "../v1_3:libpower_proxy_1.3",
]
stub_deps = [
  "../v1_2:libpower_stub_1.2",
  "../v1_3:libpower_stub_1.3",
]
```

hdi-gen 在处理 extends 接口时，生成的 C++ proxy 类继承父版本 proxy 类（如 `class PowerInterfaceProxy : public IPowerInterface, public v1_2::PowerInterfaceProxy`），因此编译时需要父版本 proxy 库的头文件与符号。stub 同理。

### 边界与陷阱
- **多级 extends 需声明全部祖先**：v1_4 extends v1_3，但 v1_3 本身 extends v1_2，因此 v1_4 的 BUILD.gn 必须同时声明 v1_2 和 v1_3 的依赖，不能只声明 v1_3。遗漏 v1_2 会导致编译时找不到 v1_2 的 proxy/stub 符号。
- **proxy_deps vs stub_deps**：`proxy_deps` 声明客户端代理库依赖（消费方使用），`stub_deps` 声明服务端桩库依赖（驱动侧使用）。两者必须同时声明。
- **路径相对**：依赖路径使用 `../vX_Y:libpower_proxy_X.Y` 形式，相对于当前版本目录。

## 机制三：hdi-gen 构建期代码生成

### 解决的问题
IDL 接口定义需要自动转换为 C++ proxy/stub 代码、IPC 码值头文件与类型头文件。

### 机制说明
每个版本的 BUILD.gn 通过 `import("//build/config/components/hdi/hdi.gni")` 引入 `hdi()` 模板。`hdi()` 模板调用 hdi-gen 工具读取 `.idl` 源文件，生成以下产物至 `out/`：

| 生成产物 | 来源 | 用途 |
|---|---|---|
| `power_proxy.h/.cpp` | `IPowerInterface.idl` | 客户端代理 |
| `power_stub.h/.cpp` | `IPowerInterface.idl` | 服务端桩 |
| `power_interface_code.h` | `IPowerInterface.idl` | IPC 码值枚举 |
| 类型头文件 | `PowerTypes.idl`/`RunningLockTypes.idl` | C++ 结构体/枚举定义 |
| 回调 proxy/stub | `IPowerHdiCallback.idl`/`IPowerHdiCallbackExt.idl`/`IPowerRunningLockCallback.idl` | 回调方向代理与桩 |

关键参数差异：
- v1_0/v1_2/v1_3/v1_4 有 `sequenceable_ext_deps` + `LOG_DOMAIN=0xD002511`；v1_1 无（v1_1/BUILD.gn 无此两行）。
- v1_0/v1_1/v1_2/v1_3 有 `innerapi_tags = ["chipsetsdk"]`；v1_4 无（v1_4/BUILD.gn 无此行）。
- v1_0/v1_2 sources 含 3-5 文件；v1_3 sources 仅 2 文件；v1_4 sources 仅 1 文件（extends 精简）。

### 边界与陷阱
- **生成产物不在本仓**：所有 proxy/stub/类型头文件生成至 `out/`，本仓仅含 `.idl` 源文件。
- **`interface.gni` 封装未被使用**：仓根 `interface.gni` 提供 `interface()` 模板封装，但 power 各版本 BUILD.gn 直接使用 `hdi.gni` 的 `hdi()` 模板，未经过 `interface.gni` 封装。
- **lite 系统降级**：`if (defined(ohos_lite))` 分支提供空 group（v1_0/BUILD.gn:15-19）。
- **错误码不在本仓**：HDF 通用错误码（HDF_SUCCESS/HDF_FAILED 等）定义在 hdf_core 仓。`HoldRunningLock` 注释提及返回 `HDF_FAILED` 表示锁类型冲突（v1_1/IPowerInterface.idl:137-138），具体码值定义待核实（在 hdf_core 仓）。

## 机制四：回调注册与多版本回调共存

### 解决的问题
电源状态变化（休眠/唤醒）需要主动通知消费方，且随版本演进回调能力需增强（从无 tag 到有 tag），同时保持旧回调可用。

### 机制说明
power 采用**多回调接口共存**模式：

1. **v1_0 `IPowerHdiCallback`**：`RegisterCallback(IPowerHdiCallback)` 注册，接收 `OnSuspend()`/`OnWakeup()`（无参数）。4 版本（v1_0~v1_2 全量声明，v1_3/v1_4 extends 继承）均可用。
2. **v1_3 `IPowerHdiCallbackExt`**：`RegisterPowerCallbackExt(IPowerHdiCallbackExt)` 注册，接收 `OnSuspendWithTag(tag)`/`OnWakeupWithTag(tag)`（携带休眠模式 tag）。v1_3/v1_4 可用。
3. **v1_1 `IPowerRunningLockCallback`**（@deprecated）：`RegisterRunningLockCallback` 注册，接收 `HandleRunningLockMessage(message)`。已废弃。

两个有效回调（IPowerHdiCallback + IPowerHdiCallbackExt）可同时注册，消费方按需选择。Ext 回调是基础回调的增强（注释说明 "enhancement to old version interface OnSuspend"，v1_3/IPowerHdiCallbackExt.idl:60），而非替代。

### 边界与陷阱
- **Ext 回调不替代基础回调**：v1_3 同时保留 `RegisterCallback`（基础）与 `RegisterPowerCallbackExt`（Ext），消费方可同时注册两者。删除基础回调属破坏性变更。
- **@deprecated 回调保留**：`IPowerRunningLockCallback` 虽废弃但在 v1_1/v1_2 IDL 中保留，v1_3/v1_4 通过 extends 继承仍可见。消费方不应使用。
- **回调对象生命周期**：IDL 层不定义死亡通知机制；具体清理逻辑在消费方/驱动仓实现（待核实）。
- **UnRegisterPowerCallbackExt 参数**：v1_3 的注销方法 `UnRegisterPowerCallbackExt([in] IPowerHdiCallbackExt ipowerHdiCallback)` 接受回调对象作为参数（:81），与基础 `RegisterCallback` 的注册模式一致但注销方式不同（基础版本无显式 UnRegister 方法，待核实注销机制）。

## 机制五：RunningLockType 位运算编码

### 解决的问题
运行锁需要同时表达"基础类型"（SCREEN/BACKGROUND/PROXIMITY）与"场景类型"（PHONE/AUDIO/NAVIGATION 等），且场景类型可从基础类型推导。

### 机制说明
`RunningLockType` 枚举采用位运算编码（v1_1/RunningLockTypes.idl:68-97）：

- 基础位：`RUNNINGLOCK_BACKGROUND = 1`（BaseRunningLockType）
- 场景位移位：每个场景类型 = `BACKGROUND | (1 << N)`，N 从 1 到 6

| 枚举值 | 编码 | 二进制 |
|---|---|---|
| BACKGROUND_PHONE | 1 \| (1<<1) | 0b00000011 = 3 |
| BACKGROUND_NOTIFICATION | 1 \| (1<<2) | 0b00000101 = 5 |
| BACKGROUND_AUDIO | 1 \| (1<<3) | 0b00001001 = 9 |
| BACKGROUND_SPORT | 1 \| (1<<4) | 0b00010001 = 17 |
| BACKGROUND_NAVIGATION | 1 \| (1<<5) | 0b00100001 = 33 |
| BACKGROUND_TASK | 1 \| (1<<6) | 0b01000001 = 65 |

这种编码允许通过位运算判断锁的基础类型（`type & RUNNINGLOCK_BACKGROUND`）与场景类型（`type & ~(1<<0)` 提取场景位）。

### 边界与陷阱
- **RUNNINGLOCK_BUTT 无显式赋值**：紧接 RUNNINGLOCK_BACKGROUND_TASK(65) 之后，隐式赋值 66（v1_1/RunningLockTypes.idl:96）。消费方不应依赖此数值。
- **BaseRunningLockType 与 RunningLockType 分离**：BaseRunningLockType（SCREEN=0/BACKGROUND=1/PROXIMITY=2）与 RunningLockType（PHONE=3+）是两个独立枚举，数值域不重叠。`RunningLockInfo.type` 字段类型为 `enum RunningLockType`（v1_1/RunningLockTypes.idl:108），不接受 BaseRunningLockType 值。
- **编码注释在源码中**：每个枚举值后的 `// RUNNINGLOCK_BACKGROUND | 1 << N = 0b...` 注释（v1_1/RunningLockTypes.idl:72-92）是源码原始注释，非生成产物。
