# drivers_interface_battery 技术机制

> 每个机制按"问题 → 机制说明 → 边界与陷阱"展开。实体静态职责见 [battery-Entity.md](battery-Entity.md)。
>
> 本仓为 IDL 定义仓，技术机制聚焦"接口定义、版本演进、构建生成"层面。proxy/stub/IPC 序列化/驱动实现的具体运行机制由 hdi-gen 与消费方仓提供，标注"由 hdi-gen 构建期生成"或"在消费方/驱动仓"。

## 机制一：全量复制版本演进模式

### 解决的问题
HDI 接口需要随系统版本演进而追加方法与类型，同时保持旧版本接口的独立可用性（消费方可按版本号引用特定版本的 proxy/stub）。

### 机制说明
battery 部件采用**全量复制**演进：每个新版本在新目录（`vX_Y/`）下重新声明完整的接口、回调与类型定义，包名带版本号（`ohos.hdi.battery.vX_Y`），通过追加方法实现增量。

演进链路：
```
v1_0（16 方法，@since 3.1）
  → v1_1（17 方法，@since 3.2，+SetChargingLimit +ChargingLimitType +ChargingLimit）
    → v1_2（21 方法，@since 4.0/4.1，+GetChargeType +SetBatteryConfig +GetBatteryConfig +IsBatteryConfigSupported +ChargeType）
      → v2_0（21 方法，同 v1_2，BatteryInfo +uevent 字段）
```

每个版本的 BUILD.gn 独立调用 `hdi("battery")` 模板，生成该版本专属的 proxy/stub 库（如 `libbattery_proxy_1.0`/`libbattery_proxy_2.0`），消费方按需依赖特定版本。

### 边界与陷阱
- **复制维护成本**：全量复制意味着修改一个基础方法（如 `GetCapacity` 的参数语义）需要在所有版本同步修改。battery 共 4 版本，每个 `IBatteryInterface.idl` 均包含 16-21 个方法的完整声明。
- **与 extends 的对比**：power 部件 v1_3/v1_4 采用 `extends` 继承（仅声明新增方法），battery 未采用此模式。若后续新增版本，建议评估 extends 以降低复制成本。
- **版本头 `@version` 标注滞后**：v1_1/v1_2/v2_0 的文件头仍标注 `@version 1.1`（v1_1/IBatteryInterface.idl:27），但实际方法集已包含 @since 4.0/4.1 的方法。以方法级 `@since` 标注为准。
- **旧版本不在 bundle.json 构建**：v1_0/v1_1/v1_2 不在 `sub_component`（bundle.json:33 仅 v2_0），但其 BUILD.gn 保留，可被其他部件通过 `deps` 引用（如 `//drivers/interface/battery/v1_1:libbattery_proxy_1.1`）。

## 机制二：hdi-gen 构建期代码生成

### 解决的问题
IDL 接口定义需要自动转换为 C++ proxy/stub 代码、IPC 码值头文件与类型头文件，避免手写 IPC 序列化代码。

### 机制说明
每个版本的 BUILD.gn 通过 `import("//build/config/components/hdi/hdi.gni")` 引入 `hdi()` 模板（v1_0/BUILD.gn:14、:21）。`hdi()` 模板调用 hdi-gen 工具读取 `.idl` 源文件，生成以下产物至 `out/`：

| 生成产物 | 来源 | 用途 |
|---|---|---|
| `battery_proxy.h/.cpp` | `IBatteryInterface.idl` | 客户端代理：消费方调用 proxy 方法 → IPC 请求 → 驱动 stub |
| `battery_stub.h/.cpp` | `IBatteryInterface.idl` | 服务端桩：驱动侧继承 stub 实现具体逻辑 |
| `battery_interface_code.h` | `IBatteryInterface.idl` 方法声明 | IPC 码值枚举（方法→码值映射） |
| `BatteryInfo.h` / 类型头 | `Types.idl` | C++ 结构体/枚举定义头文件 |
| `IBatteryCallback` proxy/stub | `IBatteryCallback.idl` | 回调方向的代理与桩 |

`hdi()` 模板关键参数（以 v2_0 为例，v2_0/BUILD.gn:21-34）：
- `module_name = "battery_interface_service"`：生成的服务模块名
- `sources = [...]`：参与生成的 `.idl` 文件列表
- `language = "cpp"`：生成 C++ 代码
- `sequenceable_ext_deps`：序列化外部依赖（v2_0 起引入 bounds_checking_function）
- `defines = ["LOG_DOMAIN=0xD002923"]`：日志域宏定义

### 边界与陷阱
- **生成产物不在本仓**：所有 proxy/stub/类型头文件生成至 `out/` 目录，本仓仅含 `.idl` 源文件。不要在本仓寻找 `.h`/`.cpp` 实现文件。
- **`interface.gni` 封装**：仓根 `interface.gni` 提供更高层的 `interface()` 模板，按系统类型分流（standard→hdi、small→hdi_small、mini→hdi_mini，interface.gni:14-43）。但 battery 各版本 BUILD.gn 直接使用 `hdi.gni` 的 `hdi()` 模板，未经过 `interface.gni` 封装。
- **lite 系统降级**：`if (defined(ohos_lite))` 分支提供空 group（v1_0/BUILD.gn:15-19），lite 系统下不生成 proxy/stub。
- **错误码不在本仓**：HDI 通用错误码（HDF_SUCCESS 等）定义在 hdf_core 仓，由 hdi-gen 生成的代码引用。

## 机制三：回调注册机制

### 解决的问题
电池信息变化需要主动推送给消费方，避免上层轮询 sysfs 节点。

### 机制说明
battery 采用**回调对象注册**模式：

1. 消费方实现 `IBatteryCallback` 接口（继承 hdi-gen 生成的 callback stub），实现 `Update(BatteryInfo)` 方法。
2. 消费方调用 `IBatteryInterface::Register([in] IBatteryCallback event)`（v1_0/IBatteryInterface.idl:62），将回调对象 proxy 传递给驱动侧。
3. 驱动侧持有 callback proxy，在电池信息变化时调用 `proxy->Update(BatteryInfo)`，经 IPC 送达消费方的 stub 实现。
4. 消费方调用 `UnRegister()`（v1_0/IBatteryInterface.idl:71）注销回调。

IDL 层面的关键声明：
- `[callback] interface IBatteryCallback`（v1_0/IBatteryCallback.idl:53）：`[callback]` 属性告知 hdi-gen 生成回调方向的 proxy/stub（与主接口方向相反：主接口 proxy 在消费方、stub 在驱动侧；回调 proxy 在驱动侧、stub 在消费方）。
- `Register` 方法的参数方向 `[in] IBatteryCallback event`：回调对象作为入参传递。

### 边界与陷阱
- **回调对象生命周期**：IDL 层不定义死亡通知机制；回调对象的死亡通知与清理逻辑在消费方/驱动仓实现（待核实）。
- **单回调注册**：battery 的 `Register` 只接受一个 callback 对象（非列表），若多个消费方需订阅，需在驱动侧维护回调列表（实现细节在驱动仓，待核实）。
- **回调方法签名 4 版本一致**：`Update([in] struct BatteryInfo event)` 在 v1_0/v1_1/v1_2/v2_0 完全相同，但 `BatteryInfo` 在 v2_0 多了 `uevent` 字段——IPC 序列化按 struct 字段逐个 Marshalling，旧版本消费方收到新版本 BatteryInfo 时多余字段被忽略（向后兼容），但新版本消费方从旧版本驱动收到时 `uevent` 字段为空。

## 机制四：struct 字段向后兼容扩展

### 解决的问题
`BatteryInfo` 结构体需要在已有版本基础上增加字段（v2_0 的 `uevent`），同时不破坏旧版本消费方的反序列化。

### 机制说明
battery 采用**末尾追加**策略扩展 struct 字段：

- v1_0/v1_1/v1_2：`BatteryInfo` 15 字段，末尾为 `String technology`（v1_0/Types.idl:138）。
- v2_0：在 `technology` 之后追加 `String uevent`（v2_0/Types.idl:140），变为 16 字段。

hdi-gen 生成的 IPC 序列化代码按字段声明顺序逐个 Marshalling/Unmarshalling。旧版本 stub 序列化 15 字段，新版本 proxy 反序列化时第 16 字段（uevent）读取失败则置空；反之新版本 stub 序列化 16 字段，旧版本 proxy 只读前 15 字段，多余数据被忽略。

### 边界与陷阱
- **仅末尾追加安全**：在中间插入字段会破坏所有后续字段的序号映射，导致反序列化错位。battery 的 `uevent` 严格追加在末尾。
- **不改已有字段类型**：v1_0→v2_0 的前 15 个字段类型与顺序完全不变。
- **BatteryInfo 非 sequenceable**：IDL 中以 `struct` 声明（v1_0/Types.idl:108），非 `sequenceable` 关键字。序列化代码由 hdi-gen 自动生成（基于 struct 字段列表），消费方无需手写 Marshalling/Unmarshalling。

## 机制五：多版本 proxy/stub 共存与版本选择

### 解决的问题
不同消费方可能依赖不同版本的 battery HDI 接口（如温控服务用 v2_0、旧框架用 v1_1），需要多版本 proxy/stub 库共存。

### 机制说明
每个版本的 BUILD.gn 生成版本专属的库文件：
- v1_0：`libbattery_proxy_1.0` / `libbattery_stub_1.0`（v1_0/BUILD.gn:16）
- v1_1：`libbattery_proxy_1.1` / `libbattery_stub_1.1`（v1_1/BUILD.gn:16）
- v1_2：`libbattery_proxy_1.2` / `libbattery_stub_1.2`（v1_2/BUILD.gn:16）
- v2_0：`libbattery_proxy_2.0` / `libbattery_stub_2.0`（v2_0/BUILD.gn:16）

消费方在自身 BUILD.gn 中通过 `deps` 引用特定版本：
```
deps = [ "//drivers/interface/battery/v2_0:libbattery_proxy_2.0" ]
```

bundle.json 的 `inner_kits` 仅导出 v2_0 的三件套（bundle.json:37-61），但 v1_0/v1_1/v1_2 的库文件仍可通过直接 deps 引用。

### 边界与陷阱
- **bundle.json sub_component 仅 v2_0**：只有 v2_0 参与本部件默认构建（bundle.json:33）。v1_0/v1_1/v1_2 的 BUILD.gn 虽存在，但仅在被其他部件 deps 引用时才触发构建。
- **版本切换需同步消费方**：消费方从 v1_x 升级到 v2_0 需同时更新 deps 路径与代码中的 `#include` 路径（如 `#include "v2_0/ibattery_interface.h"`，生成头文件路径含版本号）。
- **sa_profile 版本声明**：powermgr_thermal_manager 的 sa_profile/3303.json 声明 `libbattery_proxy_2.0.z.so` 为 min_hdi_proxy_version（thermal_manager 仓），说明温控服务依赖 v2_0。其他消费方的版本声明待核实（在各消费方仓）。
