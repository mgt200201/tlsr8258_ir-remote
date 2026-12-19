# TLSR8258 Zigbee 空调红外伴侣

工程从 `E:/09-Wireless/002-TLSR8258_servoButton` 复制并改造，未修改原工程。保留 SDK、目录分层、OTA、按键、LED、Zigbee 配网/重连和休眠终端框架；删除舵机 PWM、电源控制和角度属性。

## 硬件依据

采用 2026-12-07 本机保存的空调伴侣原理图，见 [原理图](docs/hardware_schematic_20261207.png)。EDA 当前未在线连接，尚未与焊接实板逐点核对。

| 网络 | 用途 |
| --- | --- |
| PC2 / U5.22 | PWM0，经 R14 100Ω 驱动 AO3400A，7 路红外灯各串 82Ω |
| PB6 / U5.16 | 低有效按键，内部上拉，可唤醒 |
| PD4 / U5.1 | 高有效状态灯 |
| VBAT | TPS63900 输出，主控和红外共用；无软件电源使能 |

固件按舵机工程方式通过 PB4 以 VBAT ADC 模式采样供电电压，并按两节 AAA 的 2200–3100 mV 线性换算电量（Power Configuration 簇 `0x0020` 电压、`0x0021` 剩余电量）。**注意：本板 VDD 由 TPS63900 稳压且原理图没有电池分压采样通路，PB4 采样到的是稳压输出而不是电池端电压，无法真实反映剩余电量**；若要准确电量，需硬件从电池正极加分压电阻到 PB4 等 ADC 引脚，并把采样脚和上下限配置在 [board_8258_ir.h](src/include/board_8258_ir.h)。采样值无效或越界时不更新属性（保持上次值或未知 0xFF），不会误报满电。

## 编译与下载

```powershell
make -j4
make flash DOWNLOAD_PORT=COM3
```

默认工具链 `C:/TelinkSDK/opt/tc32/bin/tc32`。有线固件 `out/TLSR8258_irRemote.bin` 烧录到 0x00000。首次使用请烧录本工程 BIN。

OTA 复用原实现与双槽布局，厂商码 0x6565，**镜像类型 0x0303**（舵机为 0x0302）。Thermostat 功能自 v1.0.2 / 0x10023001 提供，v1.0.3 补齐全部空调模式与制热设定点，v1.0.4 改用国内 TCL 遥控器 112 位帧格式（适配 KFRd-25GW/EM21+3），v1.0.5 按泰凌 PWM_IR_DMA_FIFO 参考流程修正发射启动时序（去掉多余的 pwm_start），v1.0.6 增加 Thermostat SetpointRaiseLower 命令支持，v1.0.7 把发射中/100 ms 帧间隔内到达的遥控请求排队合并，避免连续调温或连发命令被丢弃，v1.0.8 抽象多品牌空调协议驱动接口，v1.0.9 在私有簇增加品牌选择属性 `0x1005`（默认 TCL，美的/格力 ID 已预留，驱动待实现），v1.0.10 将空闲 Data Request 间隔由 2 秒缩短为 1 秒以提高控制响应速度，v1.0.11 / 0x100B3001 移植舵机工程的电池电压/电量检测与周期上报（Power Configuration 簇，支持 Configure Reporting）。OTA 文件位于 out，后续升级递增 APP_BUILD。不要使用舵机 OTA 包。1MiB Flash，固件槽 0x00000 / 0x40000，NV 起始 0x80000。

## 配网、按键和指示灯

- 出厂上电开启 180 秒配网窗口；扫描 11–26 信道。
- 单击发送当前参数的开/关切换，并进入短时快轮询。没有空调反馈，切换依据上次完成发射的命令状态。
- 双击沿用原网络重连/出厂配网逻辑。
- 长按 5 秒恢复 Zigbee 出厂设置并重启配网。
- LED 沿用原工程：配网 500ms 闪烁，重连 100ms，OTA 200ms，长按确认常亮，待机熄灭。

## 红外协议和状态含义

目标机型为 **TCL KFRd-25GW/EM21+3**（2018 年定频挂机，配套 GYKQ-34/47 类遥控器），使用 **TCL 112 位协议（TCL112AC 家族）**：引导码 3000/1650µs，位码 500µs 载波 + 1050µs（1）/325µs（0），14 字节低位先发。

帧格式（已对照国内 TCL 实测遥控帧核对）：

| 字节 | 含义 |
| --- | --- |
| 0–2 | 固定 `23 CB 26` |
| 3 | 固定 `01`（普通帧） |
| 4 | 固定 `00` |
| 5 | `0x24` 开机 / `0x20` 关机，bit6 数显关闭，bit7 节能 |
| 6 | 低 4 位模式：1 制热、2 除湿、3 制冷、7 送风、8 自动 |
| 7 | 低 4 位温度：`31 - 设定温度`（16–31℃） |
| 8 | 低 3 位风速：0 自动、2 低、3 中、5 高；bit3–5 上下摆风：0 停、7 开（0x38） |
| 9–12 | `00`（bit6/bit7 不置位，区别于出口 TAC09CHSD 变体） |
| 13 | 字节 0–12 累加和取低 8 位 |

板上只有发射，没有红外接收学习功能；若仍有其他机型差异需以遥控器抓码为准。

默认参数为关机、制冷、24℃、自动风、不摆风。支持温度 16–31℃（整数）、制热/除湿/制冷/送风/自动、五档风速和上下自动摆风。每次发送完整 14 字节状态帧，低位先发，字节累加校验；38kHz 标称载波实际约 37.915kHz，占空比约 1/3。227 段波形由 PWM0 DMA 一次发送，454 字节，小于 SDK 的 511 字节上限。发射不使用长时间关中断或 CPU 延时，Zigbee 可继续工作。

需要发射的设置在 DMA 完成后更新并上报，发射超时保留旧状态。状态 **sent 表示本机完成发射**，空调实际状态没有反馈。关机时通过标准 Thermostat 设温会直接更新目标温度。已生效的变化通过 SDK 定时器延后写入 NV，重新上电恢复最近保存的命令状态，且保持红外发射器静默。

## Zigbee 接口

模型 `IRRemote_01`，厂商 `XiaoNian`，HA Profile `0x0104`，端点 `1`，HA 设备类型 Thermostat `0x0301`。端点同时提供标准 On/Off `0x0006`，支持开、关和切换。

### 标准 Thermostat 簇 `0x0201`

| 属性 ID | 名称 | 类型和权限 | 含义 |
| --- | --- | --- | --- |
| `0x001C` | SystemMode | enum8 `0x30`，读写、上报 | `0x00` 关机、`0x01` 自动、`0x03` 制冷、`0x04` 制热、`0x07` 送风、`0x08` 除湿 |
| `0x0011` / `0x0012` | OccupiedCoolingSetpoint / OccupiedHeatingSetpoint | int16 `0x29`，读写、上报 | 单位 0.01°C，允许 1600–3100，0.5°C 步进按四舍五入换算为整数°C |
| `0x0003` / `0x0004` / `0x0005` / `0x0006` / `0x0015` / `0x0016` / `0x0017` / `0x0018` | Abs/Min/Max Heat/CoolSetpointLimit | int16，只读 | 1600 / 3100 |
| `0x001B` | ControlSequenceOfOperation | enum8，只读 | `0x04`，制冷+制热四管制 |
| `0x0000` | LocalTemperature | int16，只读 | `0x8000`，室温未知 |

设温支持三种方式：写 `0x0011`/`0x0012` 属性、写 `0x0011`+`0x001C`（Undivided）、以及 `SetpointRaiseLower` 簇命令（`0x00`，mode 0/1/2，amount 单位 0.1℃，自动限幅 16–31℃ 后四舍五入）。开机时设温或切模式发送完整的红外状态帧。关机时设温只更新并保存目标温度，下次开机时生效。网关写入成功表示设备接受了请求，属性读回及上报反映已生效的本机设定或已完成发射的命令。若通过旧接口选了其他空调模式，`SystemMode` 读回对应的标准枚举值。

网关使用标准 ZCL 全局命令，关闭厂商专用标志。以下是发往端点 `1`、簇 `0x0201` 的 ZCL 帧示例，包含事务序号。

| 操作 | ZCL 帧 |
| --- | --- |
| 读模式和设温 | `00 21 00 1C 00 11 00` |
| 开机制冷 | `00 22 02 1C 00 30 03` |
| 关机 | `00 23 02 1C 00 30 00` |
| 设置 26°C | `00 24 02 11 00 29 28 0A` |
| 一帧开机并设置 26°C（Write Attributes Undivided） | `00 25 03 1C 00 30 03 11 00 29 28 0A` |

普通 Write Attributes 每次写一个属性。需要一步开机并设温时，使用 Write Attributes Undivided。两种接口共用发射器：发射中或 100 ms 帧间隔内到达的新请求会排队合并为最新状态，等间隔结束后再发送；OTA 或恢复出厂期间返回拒绝。升级后可重新访谈已有设备以刷新端点描述符。

[Zigbee2MQTT 外部转换器](zigbee2mqtt/ir-remote.mjs) 的温控器控件使用 `system_mode`（`off` / `cool`）和 `occupied_cooling_setpoint`（°C）。使用独立的 Matter 网桥时，网桥需要具备 `0x0201` 到 Matter Thermostat 的映射。

### 兼容接口

自定义簇 **0xFC12** 使用制造商码 **0x6565**，属性类型均为 uint8（0x20）。

| 属性 | 字段 | 值 |
| --- | --- | --- |
| 0x1000 | temperature | 16–31℃ |
| 0x1001 | ac_mode | heat=1, dry=2, cool=3, fan_only=7, auto=8 |
| 0x1002 | fan_speed | auto=0, quiet=1, low=2, medium=3, high=5 |
| 0x1003 | swing | off=0, on=1 |
| 0x1004 | ir_tx_status（只读） | idle=0, sending=1, sent=2, timeout=3 |
| 0x1005 | ac_brand（读写，持久化） | 0=tcl（已实现，默认），1=midea（预留），2=gree（预留） |

通过 `0xFC12` 写入参数会发送包含当前电源状态的完整空调帧。普通 Write Attributes 一次写一个属性，Write Attributes Undivided 可以原子提交多项。

### 电量上报

设备入网或重连成功后开始电量检测：默认每 1 秒检查一次是否需要上报，默认每隔 1 小时主动上报电压与剩余电量；网关可向端点 `1` 的 `0x0001` 簇发送标准 Configure Reporting 设置最小/最大间隔和变化阈值（间隔单位为秒，电压阈值 100 mV，电量阈值 0.5%），配置保存在 Flash 中。红外发射或 OTA 传输期间推迟采样。采样无效或电压不在 1800–3600 mV 内时保持上次属性值（初始为未知 0xFF）。Zigbee2MQTT 通过 `0x0001` 簇显示 `battery`（%）和 `voltage`（mV）。

电量换算按 `BATTERY_EMPTY_MV=2200` 到 `BATTERY_FULL_MV=3100` 线性映射到 0–100%，电压属性按 100 mV 取整。板级采样引脚为 PB4（[board_8258_ir.h](src/include/board_8258_ir.h)）。

## 低功耗

PM_ENABLE=ON，休眠 Zigbee 终端。默认每 1 秒轮询父节点，按键/入网后 250ms 快轮询 30 秒，OTA 时保持唤醒。发射和 100ms 帧间隔期间保持唤醒；发射完成或超时后停 PWM、关闭 DMA 通道、PC2 切回 GPIO 输出低，MOSFET 截止。无发射、按键或网络任务时进入 SDK 保留休眠。TPS63900 无 MCU 控制关断脚，保持硬件常供电。实际睡眠电流、峰值压降及发射距离需要实板测量。

## 代码分层与验证

- src/hal/hal_ir：硬件 PWM DMA、停止和超时保护。
- src/svc/ir_protocol：协议驱动接口与注册表（`ir_ac_state_t` 统一状态、`ir_protocol_t` 驱动表）。
- src/svc/ir_tcl：TCL112AC 协议驱动实现。
- src/svc/svc_ir：命令状态、排队合并、持久化、发射服务。
- src/zb：复用网络与 OTA，增加红外参数属性。

### 多品牌空调扩展方式

`svc_ir` 和 Zigbee 层只依赖 `ir_protocol.h` 的通用接口，与具体品牌解耦：

- 统一状态 `ir_ac_state_t`：`power`、`temperature`（整数℃）、`mode`（1 制热、2 除湿、3 制冷、7 送风、8 自动）、`fan`（0 自动、1 静音、2 低、3 中、5 高）、`swing`（0 关、1 开）。新增品牌驱动时在驱动内部把该状态映射成自家帧格式，Zigbee 接口和 NV 数据格式不变。
- 驱动接口 `ir_protocol_t`：`name`、`valid(state)`、`encode(state, frame, max_len)`、`waveform(frame, len, durations, max_count)`，输出从 mark 开始的微秒级 mark/space 数组（最多 254 段，40 万微秒内）。
- 品牌选择：私有簇 `0xFC12` 属性 `0x1005`（uint8）选择当前品牌，写 `0` 为 TCL（当前唯一可用），`1`/`2` 为美的/格力预留 ID；未注册驱动的品牌写入返回 `INVALID_VALUE`。所选品牌与空调状态一起保存在 NV，上电恢复，并在状态上报中带上 `0x1005`。
- 品牌私有属性：各品牌的额外参数（如美的的睡眠/强力等）在后续实现时作为 `0xFC12` 的新属性追加，由对应驱动在 `encode()` 中按当前品牌解释；`svc_ir`、`zb_cluster` 的品牌无关流程不需要改。
- 新增品牌步骤：新建 `src/svc/ir_xxx.c` 实现一个 `const ir_protocol_t ir_protocol_xxx`，在 `ir_protocol.c` 的 `brand_table[]` 中用预留的 `ir_brand_t` ID 登记（并取消注释 extern 声明）；`svc_ir.c`、`zb_cluster.c` 无需修改。
- 主机测试在 `tools/test_host.py` 中为每个驱动补充已知帧向量、波形和品牌选择用例。

```powershell
python tools/test_host.py --cc E:/SoftWare/QT_Creator/Tools/mingw1310_64/bin/gcc.exe
node --check zigbee2mqtt/ir-remote.mjs
```

主机测试覆盖 1600 种 TCL 状态组合、已知向量、LSB 波形、参数边界，以及真实驱动/服务源文件在寄存器桩下的 DMA 长度、异步完成、超时保留旧状态、PC2 空闲低、电源恢复不发射、保留休眠后 NV 定时和 OTA 保存互斥。主机桩不证明实际 PWM 硬件时序；还需示波器核验 PC2 载波、包络及空调响应。未执行实板烧录或控制空调。
