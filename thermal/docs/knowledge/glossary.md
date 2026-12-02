# drivers_interface_thermal 术语表

> 按拼音/字母排序。首次接触某个术语时先查此表，再按"读取"栏深入。
>
> 本仓为 IDL 定义仓，术语聚焦接口定义层面；proxy/stub/错误码/测试/驱动实现相关术语标注"由 hdi-gen 生成"或"在消费方/驱动仓"。

## 接口术语

| 术语 | 英文/标识符 | 含义 | 读取 |
|---|---|---|---|
| 风扇回调 | IFanCallback | 风扇数据/故障检测回调接口，`[callback]` 声明，唯一方法 `OnFanDataEvent`，v1_1 引入（@since 4.0） | v1_1/IFanCallback.idl:53-63 |
| 风扇回调注册 | RegisterFanCallback/UnregisterFanCallback | 注册/注销风扇回调，v1_1 引入（@since 4.0） | v1_1/IThermalInterface.idl:141/150 |
| 温度回调 | IThermalCallback | 温度数据变化回调接口，`[callback]` 声明，唯一方法 `OnThermalDataEvent` | v1_0/IThermalCallback.idl:53-63 |
| 温度回调信息 | HdfThermalCallbackInfo | 温度回调数据结构体，含 `List<ThermalZoneInfo> info`（多传感器一次性上报） | v1_0/ThermalTypes.idl:59-62 |
| 温度信息单元 | ThermalZoneInfo | 单个传感器温度信息结构体（type + temp），是 HdfThermalCallbackInfo 的元素类型 | v1_0/ThermalTypes.idl:47-52 |
| 热管理主接口 | IThermalInterface | 热管理 HDI 主接口，方法数随版本递增（6→9） | v1_0/IThermalInterface.idl:52 |
| CPU 核隔离 | IsolateCpu | 隔离指定数量的 CPU 核（高温时减少活跃核数），v1_1 引入（@since 4.0） | v1_1/IThermalInterface.idl:108 |
| 充电电流限制 | SetBatteryCurrent | 设置充电电流限值（mA），温控限流动作 | v1_0/IThermalInterface.idl:84 |
| CPU 频率限制 | SetCpuFreq | 设置 CPU 频率限值 | v1_0/IThermalInterface.idl:62 |
| GPU 频率限制 | SetGpuFreq | 设置 GPU 频率限值 | v1_0/IThermalInterface.idl:73 |
| 热区信息查询 | GetThermalZoneInfo | 一次性查询全部热区温度信息（返回 HdfThermalCallbackInfo） | v1_0/IThermalInterface.idl:96 |

## 类型标识表

| 类型 | 种类 | 定义位置 | 引入版本 | 说明 |
|---|---|---|---|---|
| `ThermalZoneInfo` | struct | ThermalTypes.idl | v1_0 | 2 字段：type(String), temp(int)；2 版本一致 |
| `HdfThermalCallbackInfo` | struct | ThermalTypes.idl | v1_0 | 1 字段：info(List<ThermalZoneInfo>)；2 版本一致 |
| `IThermalInterface` | interface | IThermalInterface.idl | v1_0 | 主接口；v1_0=6 方法, v1_1=9 方法 |
| `IThermalCallback` | [callback] interface | IThermalCallback.idl | v1_0 | 1 方法：OnThermalDataEvent；2 版本一致 |
| `IFanCallback` | [callback] interface | IFanCallback.idl | v1_1 | 1 方法：OnFanDataEvent（@since 4.0） |

## 版本与配置表

| 版本 | 目录 | 包名 | @since | 方法数 | bundle.json 构建 | inner_kits 导出 | LOG_DOMAIN | sequenceable_ext_deps | innerapi |
|---|---|---|---|---|---|---|---|---|---|
| v1_0 | `v1_0/` | `ohos.hdi.thermal.v1_0` | 3.1 | 6 | 否（BUILD.gn 保留） | 否 | 无 | 无 | 无 |
| v1_1 | `v1_1/` | `ohos.hdi.thermal.v1_1` | 3.1/4.0 | 9 | **是**（sub_component 唯一） | proxy_1.1 / stub_1.1 / idl_headers | 无 | `bounds_checking_function:libsec_shared` | 无 |

### bundle.json 关键配置

| 字段 | 值 | 读取 |
|---|---|---|
| name | `@ohos/drivers_interface_thermal` | bundle.json:2 |
| version | 3.2 | bundle.json:4 |
| subsystem | hdf | bundle.json:14 |
| adapted_system_type | small, standard | bundle.json:15-18 |
| rom / ram | 675KB / 1024KB | bundle.json:19-20 |
| deps.components | ipc, hdf_core, hilog, c_utils, bounds_checking_function | bundle.json:22-28 |
| sub_component | `//drivers/interface/thermal/v1_1:thermal_idl_target` | bundle.json:33 |
| inner_kits | libthermal_proxy_1.1, libthermal_stub_1.1, thermal_idl_headers | bundle.json:37-61 |

### 各版本方法清单

| 方法 | v1_0 | v1_1 | @since | 说明 |
|---|:---:|:---:|---|---|
| SetCpuFreq | ✓ | ✓ | 3.1 | 设置 CPU 频率 |
| SetGpuFreq | ✓ | ✓ | 3.1 | 设置 GPU 频率 |
| SetBatteryCurrent | ✓ | ✓ | 3.1 | 设置充电电流（mA） |
| GetThermalZoneInfo | ✓ | ✓ | 3.1 | 查询热区温度信息 |
| Register | ✓ | ✓ | 3.1 | 注册温度回调 |
| Unregister | ✓ | ✓ | 3.1 | 注销温度回调 |
| IsolateCpu | — | ✓ | 4.0 | 隔离 CPU 核 |
| RegisterFanCallback | — | ✓ | 4.0 | 注册风扇回调 |
| UnregisterFanCallback | — | ✓ | 4.0 | 注销风扇回调 |

### 各版本回调接口清单

| 回调接口 | v1_0 | v1_1 | @since | 方法 |
|---|:---:|:---:|---|---|
| IThermalCallback | ✓ | ✓ | 3.1 | OnThermalDataEvent(HdfThermalCallbackInfo) |
| IFanCallback | — | ✓ | 4.0 | OnFanDataEvent(HdfThermalCallbackInfo) |

相关机制展开见 [thermal-Technology.md](thermal-Technology.md)；类型实体详解见 [thermal-Entity.md](thermal-Entity.md)。
