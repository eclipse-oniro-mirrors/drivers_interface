# drivers_interface_thermal 技术机制

> 每个机制按"问题 → 机制说明 → 边界与陷阱"展开。实体静态职责见 [thermal-Entity.md](thermal-Entity.md)。
>
> 本仓为 IDL 定义仓，技术机制聚焦"接口定义、版本演进、构建生成、回调机制"层面。proxy/stub/IPC 序列化/驱动实现的具体运行机制由 hdi-gen 与消费方仓提供，标注"由 hdi-gen 构建期生成"或"在消费方/驱动仓"。

## 机制一：全量复制版本演进模式

### 解决的问题
HDI 接口需要随系统版本演进而追加方法与回调，同时保持旧版本接口的独立可用性。

### 机制说明
thermal 部件采用**全量复制**演进：v1_1 在新目录下重新声明完整的接口、回调与类型定义，包名带版本号（`ohos.hdi.thermal.v1_1`），通过追加方法实现增量。

演进链路：
```
v1_0（6 方法，@since 3.1，IThermalCallback）
  → v1_1（9 方法，@since 4.0，+IsolateCpu +RegisterFanCallback +UnregisterFanCallback，+IFanCallback）
```

v1_1 的 `IThermalInterface.idl` 完整重声明 v1_0 的 6 个方法 + 新增 3 个方法（共 9 方法），`ThermalTypes.idl` 逐字复制 v1_0（无类型变更）。每个版本的 BUILD.gn 独立调用 `hdi("thermal")` 模板，生成版本专属的 proxy/stub 库。

### 边界与陷阱
- **类型零演进**：v1_0→v1_1 的 `ThermalTypes.idl` 完全一致（ThermalZoneInfo + HdfThermalCallbackInfo 逐字相同），演进纯粹是方法追加与回调接口新增。
- **方法顺序调整**：v1_1 中 `IsolateCpu` 插入在 `GetThermalZoneInfo` 与 `Register` 之间（v1_1:108），导致 v1_0 的 `Register`/`Unregister`（v1_0 第 5-6 位）在 v1_1 中变为第 6-7 位。方法顺序对 IPC 码值无影响（hdi-gen 按声明顺序自动分配码值，但不同版本码值独立），但影响 IDL 可读性。
- **与 extends 的对比**：power 部件 v1_3/v1_4 采用 `extends` 继承（仅声明新增方法），thermal 未采用此模式。若后续新增版本，建议评估 extends 以降低复制成本。
- **v1_0 不在 bundle.json 构建**：v1_0 不在 `sub_component`（bundle.json:33 仅 v1_1），但 BUILD.gn 保留，可被其他部件通过 `deps` 引用（如 `//drivers/interface/thermal/v1_0:libthermal_proxy_1.0`）。

## 机制二：hdi-gen 构建期代码生成

### 解决的问题
IDL 接口定义需要自动转换为 C++ proxy/stub 代码、IPC 码值头文件与类型头文件。

### 机制说明
每个版本的 BUILD.gn 通过 `import("//build/config/components/hdi/hdi.gni")` 引入 `hdi()` 模板（v1_0/BUILD.gn:14、:21）。`hdi()` 模板调用 hdi-gen 工具读取 `.idl` 源文件，生成以下产物至 `out/`：

| 生成产物 | 来源 | 用途 |
|---|---|---|
| `thermal_proxy.h/.cpp` | `IThermalInterface.idl` | 客户端代理：消费方调用 proxy 方法 → IPC 请求 → 驱动 stub |
| `thermal_stub.h/.cpp` | `IThermalInterface.idl` | 服务端桩：驱动侧继承 stub 实现具体逻辑 |
| `thermal_interface_code.h` | `IThermalInterface.idl` | IPC 码值枚举 |
| `ThermalTypes.h` | `ThermalTypes.idl` | C++ 结构体定义头文件 |
| `IThermalCallback` proxy/stub | `IThermalCallback.idl` | 温度回调方向代理与桩 |
| `IFanCallback` proxy/stub | `IFanCallback.idl`（v1_1） | 风扇回调方向代理与桩 |

`hdi()` 模板关键参数（以 v1_1 为例，v1_1/BUILD.gn:21-34）：
- `module_name = "thermal_interface_service"`：生成的服务模块名
- `sources = ["IFanCallback.idl", "IThermalCallback.idl", "IThermalInterface.idl", "ThermalTypes.idl"]`：4 个 `.idl` 文件（v1_0 仅 3 个，无 IFanCallback.idl）
- `sequenceable_ext_deps = ["bounds_checking_function:libsec_shared"]`：序列化外部依赖（v1_1 引入，v1_0 无）
- `language = "cpp"`

### 边界与陷阱
- **生成产物不在本仓**：所有 proxy/stub/类型头文件生成至 `out/` 目录，本仓仅含 `.idl` 源文件。
- **`interface.gni` 封装未被使用**：仓根 `interface.gni` 提供 `interface()` 模板封装，但 thermal 各版本 BUILD.gn 直接使用 `hdi.gni` 的 `hdi()` 模板。
- **lite 系统降级**：`if (defined(ohos_lite))` 分支提供空 group（v1_0/BUILD.gn:15-19）。
- **无 innerapi_tags / LOG_DOMAIN**：thermal 的 BUILD.gn 无 `innerapi_tags`（与 power 的 chipsetsdk 不同）与 `LOG_DOMAIN` defines（与 battery/power 不同）。这意味着 thermal HDI 接口不作为芯片 SDK 级接口导出，且不设置专属日志域。
- **错误码不在本仓**：HDI 通用错误码（HDF_SUCCESS 等）定义在 hdf_core 仓。

## 机制三：双回调注册机制（温度 + 风扇）

### 解决的问题
温度数据与风扇数据是两类不同的异步事件，需要独立的回调通道分别订阅，避免数据混流。

### 机制说明
thermal 采用**双回调独立注册**模式：

**温度回调**（v1_0+）：
1. 消费方实现 `IThermalCallback` 接口（继承 hdi-gen 生成的 callback stub），实现 `OnThermalDataEvent(HdfThermalCallbackInfo)` 方法。
2. 消费方调用 `IThermalInterface::Register([in] IThermalCallback callbackObj)`（v1_0/IThermalInterface.idl:108），将回调对象 proxy 传递给驱动侧。
3. 驱动侧持有 callback proxy，在热区温度变化时调用 `proxy->OnThermalDataEvent(info)`，经 IPC 送达消费方。
4. 消费方调用 `Unregister()`（:117）注销回调。

**风扇回调**（v1_1+，@since 4.0）：
1. 消费方实现 `IFanCallback` 接口，实现 `OnFanDataEvent(HdfThermalCallbackInfo)` 方法。
2. 消费方调用 `RegisterFanCallback([in] IFanCallback callbackObj)`（v1_1/IThermalInterface.idl:141）。
3. 驱动侧在风扇数据变化时调用 `proxy->OnFanDataEvent(info)`。
4. 消费方调用 `UnregisterFanCallback()`（:150）注销。

IDL 层面的关键声明：
- `[callback] interface IThermalCallback`（v1_0/IThermalCallback.idl:53）与 `[callback] interface IFanCallback`（v1_1/IFanCallback.idl:53）：`[callback]` 属性告知 hdi-gen 生成回调方向的 proxy/stub。
- 两个回调接口的注册/注销方法独立（Register/Unregister vs RegisterFanCallback/UnregisterFanCallback），互不干扰。

### 边界与陷阱
- **回调数据类型复用**：温度回调与风扇回调均使用 `HdfThermalCallbackInfo`（含 `List<ThermalZoneInfo>`）作为参数类型，未定义风扇专用数据结构。消费方需根据回调来源区分 `ThermalZoneInfo` 中 type/temp 的语义（温度回调=传感器温度，风扇回调=可能含风扇转速数据，字段映射待核实）。
- **单回调注册**：`Register`/`RegisterFanCallback` 只接受一个 callback 对象（非列表），若多个消费方需订阅，需在驱动侧维护回调列表（实现细节在驱动仓，待核实）。
- **HDI 服务状态监听不在本仓**：thermal_manager 的 `HdiServiceStatusListener`（继承 ServStatListenerStub，V1_0）用于监听 HDI 服务上下线并自动重订阅回调（thermal_manager 仓 hdi_service_status_listener.h:27），该监听器使用的是 HDF 框架的通用服务状态接口（drivers_interface 的其他定义），不在 thermal IDL 中声明。
- **回调对象生命周期**：IDL 层不定义死亡通知机制；具体清理逻辑在消费方/驱动仓实现（待核实）。

## 机制四：温度数据的拉取与推送双模式

### 解决的问题
消费方对温度数据有不同获取需求：一次性查询（拉取）适合低频场景，持续订阅（推送）适合实时温控决策。

### 机制说明
thermal 提供两种温度获取模式：

**拉取模式**（`GetThermalZoneInfo`）：
- 消费方调用 `GetThermalZoneInfo([out] struct HdfThermalCallbackInfo event)`（v1_0/IThermalInterface.idl:96）。
- 驱动侧同步读取当前全部热区温度，通过 `[out]` 参数返回 `HdfThermalCallbackInfo`（含 `List<ThermalZoneInfo>`）。
- 适合一次性查询、调试、dump 等场景。

**推送模式**（`Register` + `OnThermalDataEvent`）：
- 消费方通过 `Register` 注册 `IThermalCallback`，驱动侧在温度变化时主动推送 `OnThermalDataEvent`。
- 适合实时温控决策（thermal_manager 的温度采集链路依赖此模式，thermal_manager 仓 thermal_service.cpp:692 的 `HandleThermalCallbackEvent` 为回调落地入口）。
- 推送频率由驱动侧决定（非本仓控制）。

### 边界与陷阱
- **拉取与推送数据类型一致**：两者均使用 `HdfThermalCallbackInfo`，数据结构完全相同，消费方可复用解析逻辑。
- **推送非轮询**：本仓 IDL 不定义轮询机制；推送由驱动侧主动触发。thermal_manager 的 `ThermalCallback::RegisterThermalEvent` 通过静态注册将回调挂到驱动（thermal_manager 仓 thermal_callback.h:30），驱动侧在有新温度时触发。
- **温度单位约定**：IDL 注释未声明 `ThermalZoneInfo.temp` 的单位（v1_0/ThermalTypes.idl:51 仅 `/** Device temperature */`）。消费侧 thermal_manager 使用 0.001℃（配置中 40000 = 40℃），HDI 上报的单位与消费侧的约定待核实（在驱动实现侧确认）。

## 机制五：控制下发与查询的参数方向

### 解决的问题
HDI 方法需要区分"消费方→驱动"的控制指令（`[in]`）与"驱动→消费方"的查询结果（`[out]`），IDL 通过参数方向标注实现。

### 机制说明
thermal 的方法参数方向遵循以下模式：

| 方法类别 | 参数方向 | 示例 |
|---|---|---|
| 控制下发 | `[in]` only | `SetCpuFreq([in] int freq)`、`SetBatteryCurrent([in] int current)`、`IsolateCpu([in] int num)` |
| 查询 | `[out]` only | `GetThermalZoneInfo([out] struct HdfThermalCallbackInfo event)` |
| 回调注册 | `[in]` callback | `Register([in] IThermalCallback callbackObj)`、`RegisterFanCallback([in] IFanCallback callbackObj)` |
| 注销 | 无参数 | `Unregister()`、`UnregisterFanCallback()` |

所有方法的返回值为 `int32_t`（HDF 错误码，`HDF_SUCCESS` 表示成功），IDL 中以 `@return Returns HDF_SUCCESS if the operation is successful.` 描述。

### 边界与陷阱
- **控制方法无 `[out]`**：`SetCpuFreq`/`SetGpuFreq`/`SetBatteryCurrent`/`IsolateCpu` 均为纯 `[in]` 方法，不返回控制结果详情（仅返回成功/失败码）。控制是否实际生效需消费方通过后续查询或回调确认。
- **查询方法无 `[in]`**：`GetThermalZoneInfo` 无输入参数，一次性返回全部热区温度，不支持按 type 过滤查询。消费方需在收到全量数据后自行过滤。
- **回调注册的 `[in]` 方向**：`Register([in] IThermalCallback callbackObj)` 中回调对象作为 `[in]` 参数传递给驱动侧，驱动侧持有其 proxy。这与控制下发的 `[in]` 语义不同——这里是"传递回调对象引用"而非"传递控制值"。
