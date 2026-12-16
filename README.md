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

PB4 不做电池检测。TPS63900 稳压后的主控电压不能代表电池剩余电量，原理图没有电池分压采样通路，因此 Power Configuration 电量/电压属性保持未知（0xFF），不会错误报告满电。

## 编译与下载

```powershell
make -j4
make flash DOWNLOAD_PORT=COM3
```

默认工具链 `C:/TelinkSDK/opt/tc32/bin/tc32`。有线固件 `out/TLSR8258_irRemote.bin` 烧录到 0x00000。首次使用请烧录本工程 BIN。

OTA 复用原实现与双槽布局，厂商码 0x6565，**镜像类型 0x0303**（舵机为 0x0302）。Thermostat 功能自 v1.0.2 / 0x10023001 提供。OTA 文件位于 out，后续升级递增 APP_BUILD。不要使用舵机 OTA 包。1MiB Flash，固件槽 0x00000 / 0x40000，NV 起始 0x80000。

## 配网、按键和指示灯

- 出厂上电开启 180 秒配网窗口；扫描 11–26 信道。
- 单击发送当前参数的开/关切换，并进入短时快轮询。没有空调反馈，切换依据上次完成发射的命令状态。
- 双击沿用原网络重连/出厂配网逻辑。
- 长按 5 秒恢复 Zigbee 出厂设置并重启配网。
- LED 沿用原工程：配网 500ms 闪烁，重连 100ms，OTA 200ms，长按确认常亮，待机熄灭。

## 红外协议和状态含义

当前实现 **TCL112AC / TAC09CHSD 类协议**，品牌 TCL 本身不足以确定兼容性。TCL 也存在 TCL96AC 等协议；需要提供空调或遥控器具体型号、或遥控器抓码才能确认本机兼容。板上只有发射，没有红外接收学习功能。

默认参数为关机、制冷、24℃、自动风、不摆风。支持温度 16–31℃（整数）、制热/除湿/制冷/送风/自动、五档风速和上下自动摆风。每次发送完整 14 字节状态帧，低位先发，字节累加校验；38kHz 标称载波实际约 37.915kHz，占空比约 1/3。227 段波形由 PWM0 DMA 一次发送，454 字节，小于 SDK 的 511 字节上限。发射不使用长时间关中断或 CPU 延时，Zigbee 可继续工作。

需要发射的设置在 DMA 完成后更新并上报，发射超时保留旧状态。状态 **sent 表示本机完成发射**，空调实际状态没有反馈。关机时通过标准 Thermostat 设温会直接更新目标温度。已生效的变化通过 SDK 定时器延后写入 NV，重新上电恢复最近保存的命令状态，且保持红外发射器静默。

## Zigbee 接口

模型 `IRRemote_01`，厂商 `XiaoNian`，HA Profile `0x0104`，端点 `1`，HA 设备类型 Thermostat `0x0301`。端点同时提供标准 On/Off `0x0006`，支持开、关和切换。

### 标准 Thermostat 簇 `0x0201`

| 属性 ID | 名称 | 类型和权限 | 含义 |
| --- | --- | --- | --- |
| `0x001C` | SystemMode | enum8 `0x30`，读写、上报 | 写 `0x00` 关机，写 `0x03` 开机制冷 |
| `0x0011` | OccupiedCoolingSetpoint | int16 `0x29`，读写、上报 | 单位 0.01°C，允许 1600–3100，步长 100 |
| `0x0005` / `0x0017` | AbsMinCoolSetpointLimit / MinCoolSetpointLimit | int16，只读 | 1600 |
| `0x0006` / `0x0018` | AbsMaxCoolSetpointLimit / MaxCoolSetpointLimit | int16，只读 | 3100 |
| `0x001B` | ControlSequenceOfOperation | enum8，只读 | `0x00`，仅制冷 |
| `0x0000` | LocalTemperature | int16，只读 | `0x8000`，室温未知 |

开机时设温发送完整的红外状态帧。关机时设温只更新并保存目标温度，下次开机时生效。网关写入成功表示设备接受了请求，属性读回及上报反映已生效的本机设定或已完成发射的命令。若通过旧接口选了其他空调模式，`SystemMode` 读回对应的标准枚举值。

网关使用标准 ZCL 全局命令，关闭厂商专用标志。以下是发往端点 `1`、簇 `0x0201` 的 ZCL 帧示例，包含事务序号。

| 操作 | ZCL 帧 |
| --- | --- |
| 读模式和设温 | `00 21 00 1C 00 11 00` |
| 开机制冷 | `00 22 02 1C 00 30 03` |
| 关机 | `00 23 02 1C 00 30 00` |
| 设置 26°C | `00 24 02 11 00 29 28 0A` |
| 一帧开机并设置 26°C（Write Attributes Undivided） | `00 25 03 1C 00 30 03 11 00 29 28 0A` |

普通 Write Attributes 每次写一个属性。需要一步开机并设温时，使用 Write Attributes Undivided。两种接口共用发射器，发射中、100 ms 帧间隔内、OTA 或恢复出厂期间会返回拒绝，网关可等待后重试。升级后可重新访谈已有设备以刷新端点描述符。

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

通过 `0xFC12` 写入参数会发送包含当前电源状态的完整空调帧。普通 Write Attributes 一次写一个属性，Write Attributes Undivided 可以原子提交多项。

## 低功耗

PM_ENABLE=ON，休眠 Zigbee 终端。默认每 2 秒轮询父节点，按键/入网后 250ms 快轮询 30 秒，OTA 时保持唤醒。发射和 100ms 帧间隔期间保持唤醒；发射完成或超时后停 PWM、关闭 DMA 通道、PC2 切回 GPIO 输出低，MOSFET 截止。无发射、按键或网络任务时进入 SDK 保留休眠。TPS63900 无 MCU 控制关断脚，保持硬件常供电。实际睡眠电流、峰值压降及发射距离需要实板测量。

## 代码分层与验证

- src/hal/hal_ir：硬件 PWM DMA、停止和超时保护。
- src/svc/ir_tcl：独立 TCL112AC 帧编码。
- src/svc/svc_ir：命令状态、持久化、发射服务。
- src/zb：复用网络与 OTA，增加红外参数属性。

```powershell
python tools/test_host.py --cc E:/SoftWare/QT_Creator/Tools/mingw1310_64/bin/gcc.exe
node --check zigbee2mqtt/ir-remote.mjs
```

主机测试覆盖 1600 种 TCL 状态组合、已知向量、LSB 波形、参数边界，以及真实驱动/服务源文件在寄存器桩下的 DMA 长度、异步完成、超时保留旧状态、PC2 空闲低、电源恢复不发射、保留休眠后 NV 定时和 OTA 保存互斥。主机桩不证明实际 PWM 硬件时序；还需示波器核验 PC2 载波、包络及空调响应。未执行实板烧录或控制空调。
