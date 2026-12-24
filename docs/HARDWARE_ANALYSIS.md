# Trofeo Vision 9.16″ 硬件分析记录

> 记录日期：2026-12-24
>
> 对象：Thermalright Trofeo Vision 9.16″，主板丝印 `CZ-MT1053-V1.02`，日期 `25-08-19`，PCB P/N `50.LD701001B`。
>
> 依据：本机拆机照片、开源固件、Generalplus / PUYA 公开产品页、公开数据手册，以及使用同款面板的其他项目。

本文件是 [`HARDWARE.md`](HARDWARE.md) 的补充记录，不是原厂 BOM。`HARDWARE.md` 中的面板驱动 IC、DDR 容量等条目来自项目原始记录；本文把公开资料与项目记录之间的冲突单独列出，并注明哪些结论仍待实物确认。

原始数据手册及校验清单见 [docs/datasheets/README.md](datasheets/README.md)。

## 结论

| 部件 | 结论 | 置信度 |
|---|---|---|
| 主板 | `CZ-MT1053-V1.02` / `25-08-19`，PCB P/N `50.LD701001B` | 高，来自照片丝印 |
| 主控 U1 | **Generalplus GP328xxA 系列**；GP328520A 的 LQFP128、513/171 MHz、128Mb DDR 与实物最匹配；GP328525C 为 LFBGA108，与照片中的 LQFP 不符。最终以 U1 顶部丝印确认 | 家族高，GP328520A 较高 |
| DDR | 板上无独立 DDR 颗粒；SoC 官方写 Embedded 128Mb DDR SDRAM（16 MB），项目文档记为 8 MiB，二者不一致 | 待确认 |
| SPI Flash | PUYA 16 Mbit SPI NOR，2 MiB；项目记录为 **P25D16SH**，JEDEC ID `85 60 15`；板上丝印读不清，具体后缀未确认；数据手册见 [docs/datasheets](datasheets/README.md) | 16 Mbit 高，后缀低 |
| 屏幕 | **462 × 1920**（竖屏；横屏 1920 × 462），4-lane MIPI DSI 条形屏；项目和其他项目称为 **AV092K5U** 系列 | 分辨率/接口高，玻璃型号中 |
| 屏驱动 IC | **未确认**。Trofeo 项目写 JD9365DA；使用 `AV092K5U-N10` 的 AIC-BarDisplay 项目使用 FL7707N；公开 JD9365DA-H3 手册标称最大 800 × 1280，FL7707N 标称最大 800 × 2047 | 低 |
| 晶振 Y1 | 32.768 kHz | 高，来自丝印 |
| 背光/屏标签 | `T1066P22-01 RZW`、`BL-T1066P22-01V0`；很可能属于背光/屏组件，公开资料中未找到对应关系 | 文本高，料号映射未知 |
| USB（开放固件） | `0416:540f`，iManufacturer `OpenTrofeo`，iProduct `Trofeo Open Display`，高速 480 Mb/s，Vendor Specific，Bulk IN `0x81` / OUT `0x09`，512 B | 高，来自实机描述符 |

## 拆机照片

照片由本机拆机拍摄，未做像素修改；标注图是在原图上添加编号、框和说明。原始照片也一并保存在本仓库。

![PCB 正面标注图：U1 主控、SPI Flash、Y1 晶振](images/hardware/pcb-front-annotated.jpg)

*图 1：PCB 正面。① U1 主控；② 8 脚 SPI Flash；③ Y1 32.768 kHz 晶振。[原始照片](images/hardware/pcb-front-original.jpg)*

![PCB 背面原始照片](images/hardware/pcb-back-original.jpg)

*图 2：PCB 背面。可见主板丝印 `CZ-MT1053-V1.02`、日期 `25-08-19` 和 USB-C 接口；这一面没有需要识别的主控/闪存芯片。[原始照片](images/hardware/pcb-back-original.jpg)*

![面板背面标签标注图](images/hardware/panel-back-annotated.jpg)

*图 3：面板背面白色标签及其旋转放大。标签文字为 `T1066P22-01 RZW`、`BL-T1066P22-01V0`，日期 `20260821`，批次 `011918`，另见 `HXG`。[原始照片](images/hardware/panel-back-original.jpg)*

面板驱动 IC 位于面板侧的 COG/COF 封装，上述照片中不可见；图中没有、也无法从这些照片框出 JD9365DA 或其他驱动 IC。

## 数据手册

本目录收录了主控、SPI Flash 和面板驱动 IC 的公开数据手册；版本、页数、来源和 SHA-256 校验见 [docs/datasheets/README.md](datasheets/README.md)。与本文最相关的文件：

- [Generalplus GP328520A Data Sheet V1.3](datasheets/Generalplus_GP328520A_Data_Sheet_V1.3_20251126.pdf)（LQFP128）
- [Generalplus GP328525C Data Sheet V1.0](datasheets/Generalplus_GP328525C_Data_Sheet_V1.0_20210827.pdf)（LFBGA108，用于排除）
- [PUYA P25Q16SH Data Sheet V1.9](datasheets/PUYA_P25Q16SH_Data_Sheet_V1.9.pdf)（多 I/O）
- [PUYA P25D16H Data Sheet 2018](datasheets/PUYA_P25D16H_Data_Sheet_20180306.pdf)（标准/双 I/O）
- [JD9365DA-H3 Data Sheet V0.01](datasheets/JD9365DA-H3_Data_Sheet_V0.01_20200819.pdf)（候选面板驱动 IC）
- [FL7707N Data Sheet](datasheets/FL7707N_Data_Sheet_Customer_20230324.pdf)（候选面板驱动 IC）

## 主控 U1

### 实机可见信息

U1 是大尺寸 LQFP 封装，位于 PCB 中央偏左。照片中芯片顶部丝印因反光/磨损不可读；板上没有独立的 DDR 颗粒。

### 开源项目记录

- `HARDWARE.md` 和 `firmware/include/gp328xxa_regs.h` 将主控记为 **Generalplus GP328xxA**，ARM926EJ-S，CPU/系统 513/171 MHz。
- 项目文档写板载 DDR 为 8 MiB，并用于固件运行、双缓冲显示和自升级暂存。
- 项目记录 SPI Flash 位号为 U2，位于 U1 右侧。

### 官方公开规格

Generalplus 的 [GP328520A 产品页](https://www.generalplus.com/GP328520A-Jp18V6-phLVMg5I2LN4990SVpnSNproduct_detail) 和其 Data Sheet V1.3 给出：

- ARM926EJ-S，最高 CPU/system 513/171 MHz
- **Embedded 128Mb DDR SDRAM（16 MB）**
- **LQFP128**；内部 SRAM 最大 238 KB（代理商规格页）
- 4-lane MIPI DSI，官方写“面板分辨率最高 1280 × 720 或 720 × 1280”
- MIPI CSI、TFT-LCD 接口、JPEG CODEC、PPU、16 通道 SPU、USB 2.0 HS device 等

[GP328525C](https://www.generalplus.com/GP328525C-ITxox-phLV47b7LN4991SVpnSNproduct_detail) 的 Data Sheet V1.0 同样给出 513/171 MHz、128Mb DDR 和 4-lane MIPI DSI，但封装为 **LFBGA108**，并集成 2Gb SLC NAND；照片中的 U1 是带引脚的 LQFP，因此 GP328525C 与实物不符。

[GP328503A](https://www.generalplus.com/GP328503A-CQrzw-phLVuhr9LN4996SVpnSNproduct_detail) 是 432/144 MHz 的较低版本，与项目的 513/171 MHz 不匹配，基本可排除。

### 数据手册与项目记录的两个差异

1. **DDR 容量**：官方写 128Mb = 16 MB，项目硬件文档写 8 MiB。可能是固件只映射/使用 8 MiB，也可能是文档或样机差异；仅凭照片不能判定。
2. **MIPI DSI 分辨率**：官方产品页把上限写为 1280 × 720 / 720 × 1280，而本项目使用 462 × 1920（600 × 1920 时序）的面板。一个可能的解释是芯片按像素率/带宽而非单一分辨率规格工作：`600 × 1920 × 48 Hz` 与 `1280 × 720 × 60 Hz` 都约为 55.3 MHz，而全屏刷新正好使用 48 Hz。但这是时序层面的推测，不能当作对具体型号的证明。

因此结论是：**GP328xxA 家族可以确认；GP328520A 的 LQFP128 封装、513/171 MHz 和嵌入式 DDR 与实物最匹配；GP328525C 因 LFBGA108 封装、GP328503A 因 432/144 MHz 基本排除。** 具体后缀仍建议读 U1 顶部丝印或向原厂确认；本文件把 GP328520A 作为最可能型号，而不是已确认型号。

## SPI Flash

### 项目记录

- 位号：`HARDWARE.md` 写 **U2**；照片中 Flash 旁丝印看起来像 **U7**，这可能是板版本或丝印位置差异，需实物核对。
- 型号：**PUYA P25D16SH**，SPI NOR，容量 2 MiB（16 Mbit），SOP-8，3.3 V。
- 实机读得 JEDEC ID：`85 60 15`（厂商 `0x85` 为 PUYA）。

### 公开型号

| 公开型号 | 容量/接口 | 电压 | 封装/备注 |
|---|---|---|---|
| **P25D16SH-TSH-IR** | 16 Mbit（2 MB × 8），SPI | 2.7–3.6 V | 有商品页标为 SOP8 208mil，也有页面标为 TSSOP8，需按实物确认 |
| **P25Q16SH** | 16 Mbit，SPI，X1/X2/X4、QPI、DTR | 2.3–3.6 V | PUYA 官方 V1.9；与 P25D16SH/P25Q16H 同列于 JEDEC `85 60 15` 组 |
| **P25D16H-SSH-IT** | 16 Mbit，SPI，104 MHz | 2.3–3.6 V | SOP-8；立创/JLCPCB 有收录 |

官方数据手册：

- [PUYA P25Q16SH V1.9](datasheets/PUYA_P25Q16SH_Data_Sheet_V1.9.pdf)：16 Mbit，X1/X2/X4、QPI、DTR 多 I/O；spiflash 兼容列表把 P25Q16H / P25Q16SH / P25D16SH 归在 JEDEC `85 60 15` 组下。
- [PUYA P25D16H 2018](datasheets/PUYA_P25D16H_Data_Sheet_20180306.pdf)：16 Mbit，Standard/Dual I/O；不支持 Quad，不能直接当作 P25D16SH 的证据。

照片中的 8 脚芯片丝印太淡，无法确认最后一位后缀。因此只能确认 **16 Mbit SPI NOR、2 MiB、JEDEC `85 60 15`**；`P25D16SH` 是项目记录，`P25D16H-SSH-IT` 和 `P25Q16SH` 是公开兼容型号，不能仅凭照片断言具体后缀。没有找到标题为 `P25D16SH` 的独立公开 PDF。

## 面板与驱动 IC

### 已确认的显示参数

- 主动分辨率：**462 × 1920**（竖屏）；横屏显示区域 **1920 × 462**。
- 接口：**4-lane MIPI DSI**。
- 项目显示缓冲为 544 × 1920，面板扫描时序为 600 × 1920。
- 开源固件已点亮该面板并显示测试图/状态页。

### AV092K5U 和 JD9365DA 的关系

Trofeo 项目记录：

- `HARDWARE.md`：**AV092K5U，JD9365DA 驱动，使用四通道 MIPI DSI**。
- `firmware/include/jd9365da_init.h`：注释写 `JD9365DA (AV092K5U 462x1920 4-Lane MIPI DSI)`，并包含一段 JD9365DA 风格的初始化序列。
- 该初始化序列已被编入可运行的开放固件，刷机后屏幕正常点亮，说明这段初始化在本机上有效。

其他公开项目：

- [Hiold/AIC-BarDisplay](https://github.com/Hiold/AIC-BarDisplay) 的 [面板驱动](https://github.com/Hiold/AIC-BarDisplay/blob/main/bsp/artinchip/drv/display/panel/panel_dsi_fl7707_av092k5u_b.c) 明确写：
  - 面板：`AV092K5U-N10`
  - 驱动 IC：`FL7707N`
  - 分辨率：462 × 1920，4-lane MIPI-DSI
  - 时序：htotal 720、vtot 1960；初始化和时序来自 2023-04-13 的 `FL7707N_AV092K5U-N10` 文件
- [OSHWHub 的 9.2 寸 USB 机箱副屏](https://oshwhub.com/an_ye/project_tebvlwzd) 也把 AV092K5U、BOE1126、TXW935003B 列为支持面板。

公开数据手册的限制：

- [JD9365DA-H3 数据手册](datasheets/JD9365DA-H3_Data_Sheet_V0.01_20200819.pdf)（封面标注 `Confidential`）：最大 **800RGB × 1280 dots**，MIPI DSI，支持 2/3/4 data lane。
- [FL7707N 数据手册](datasheets/FL7707N_Data_Sheet_Customer_20230324.pdf)：最大 **800RGB × 2047 dots**，MIPI DSI，支持 GIP。

这里的关键矛盾是：

- 这块面板有 **1920 行**；
- 公开的 JD9365DA-H3 手册标称最大 1280 行，**从行数看不匹配**；
- FL7707N 标称最大 2047 行，**从行数看匹配**；
- AV092K5U-N10 的供应商商品页还写 COG 驱动 IC 可能是 **SC7706、SC7707、ICN9707、NV3051F** 等（商业页面，非原厂规格书）。

因此，**“LCD 面板是 AV092K5U，所以驱动 IC 就是 JD9365DA”这一推论并不能成立。** 更准确的说法是：

- 面板玻璃/模组名在 Trofeo 项目和其他项目里都是 **AV092K5U 系列**；
- Trofeo 项目把这个模组称为 JD9365DA，并且它的初始化序列在本机可用；
- 但公开的 JD9365DA-H3 数据手册与 1920 行面板不匹配，另有 AV092K5U-N10 模组明确使用 FL7707N；
- 具体这颗模组的 COG 驱动 IC 仍需要看面板 COF/FPC 上的芯片丝印，或向模组供应商查询 `T1066P22-01` / `BL-T1066P22-01V0` 这两个料号。

### 面板标签与外观

屏幕背面白色标签：

```text
T1066P22-01 RZW
BL-T1066P22-01V0    20260821  011918
HXG
```

- 本机标签不包含 `AV092K5U` 或 `JD9365DA` 字样；这两个型号来自开源项目和其他项目的记录，需要结合面板 COF/FPC 丝印确认。
- `BL-` 前缀很可能表示 backlight（背光）；`T1066P22-01` 可能是屏/背光组件料号。
- 公开搜索未找到这两个编号与原厂 AV092K5U 数据手册之间的对应关系。
- 供应商页面把 AV092K5U-N10 描述为约 **9.2 寸**、462 × 1920、60 Hz、16.7M 色、85/85/85/85 视角、ADS 常黑、透射式，工作温度 -20 ~ 70°C，外形约 58.042 × 233.853 × 1 mm。这些是商业商品页参数，不是原厂规格书。

## USB 身份（补充）

USB 描述符由固件定义，不能用来判断 SoC 型号，但可以用于确认当前固件和接口形态。实机开放固件 `0416:540f` 的描述符：

- `idVendor = 0x0416`，`idProduct = 0x540f`，`bcdDevice = 0.10`，`bcdUSB = 2.00`
- `iManufacturer = OpenTrofeo`
- `iProduct = Trofeo Open Display`
- `iSerialNumber = TDOF20260001`
- Device class 0，Interface class 255（Vendor Specific），1 个配置、1 个接口
- Bulk IN `0x81`、Bulk OUT `0x09`，wMaxPacketSize 512，High-Speed 480 Mb/s
- Linux 侧没有内核类驱动，使用 `usbfs`（libusb 访问）

原厂固件为 `0416:5408`，字符串为 `USBDISPLAY`。`lsusb` 显示的 `Winbond Electronics Corp.` 来自 USB ID 数据库对 VID `0x0416` 的解析，不是设备自己的 iManufacturer，也不代表主控厂牌是 Winbond；本机主控按硬件资料是 Generalplus。

## 未决问题

1. **U1 具体后缀**：GP328520A 目前最符合（LQFP128、513/171 MHz、128Mb DDR）；GP328525C 的 LFBGA108 封装已基本排除。仍需清晰的主控顶部丝印或原厂确认。
2. **DDR 是 8 MiB 还是 16 MB**：需要原厂资料或固件实际内存映射；不把 8 MiB 当作芯片物理容量结论。
3. **面板 COG 驱动 IC**：需要拍清面板 COF/FPC 上的驱动 IC 丝印，确认 JD9365DA、FL7707N 还是其他型号。
4. **屏/背光料号映射**：`T1066P22-01`、`BL-T1066P22-01V0` 需要向模组/背光供应商确认。
5. **Flash 位号和具体后缀**：核对 `HARDWARE.md` 的 U2 与照片中疑似 U7 的差异；读取芯片表面丝印确认 P25D16SH 还是 P25D16H/P25Q16SH 等型号。没有找到标题为 `P25D16SH` 的独立公开 PDF，本目录收录了 P25Q16SH 和 P25D16H 作为候选参考。
6. **MIPI DSI 时序规格**：若需要驱动该面板到其他平台，需确认原厂支持的 462 × 1920 时序和驱动 IC 初始化序列；不能直接套用 JD9365DA-H3 手册的 800 × 1280 上限。

## 数据来源

本仓库内：

- [HARDWARE.md](HARDWARE.md)
- [jd9365da_init.h](../firmware/include/jd9365da_init.h)
- [gp328xxa_regs.h](../firmware/include/gp328xxa_regs.h)
- [USB_PROTOCOL.md](USB_PROTOCOL.md)
- [数据手册目录](datasheets/README.md)

Generalplus：

- [GP328520A 产品页](https://www.generalplus.com/GP328520A-Jp18V6-phLVMg5I2LN4990SVpnSNproduct_detail)
- [GP328520A Data Sheet V1.3](datasheets/Generalplus_GP328520A_Data_Sheet_V1.3_20251126.pdf)
- [GP328525C 产品页](https://www.generalplus.com/GP328525C-ITxox-phLV47b7LN4991SVpnSNproduct_detail)
- [GP328525C Data Sheet V1.0](datasheets/Generalplus_GP328525C_Data_Sheet_V1.0_20210827.pdf)
- [GP328503A 产品页](https://www.generalplus.com/GP328503A-CQrzw-phLVuhr9LN4996SVpnSNproduct_detail)
- [GP328520A 代理商规格页](https://www.vtac.com.tw/productdetail_tw.php?id=111)

驱动 IC / 面板：

- [JD9365DA-H3 数据手册](datasheets/JD9365DA-H3_Data_Sheet_V0.01_20200819.pdf)
- [FL7707N 数据手册](datasheets/FL7707N_Data_Sheet_Customer_20230324.pdf)
- [Hiold/AIC-BarDisplay](https://github.com/Hiold/AIC-BarDisplay)
- [AIC-BarDisplay 的 AV092K5U 面板驱动](https://github.com/Hiold/AIC-BarDisplay/blob/main/bsp/artinchip/drv/display/panel/panel_dsi_fl7707_av092k5u_b.c)
- [OSHWHub 9.2 寸 USB 机箱副屏](https://oshwhub.com/an_ye/project_tebvlwzd)
- [AV092K5U-N10 商品页](https://italian.lcddisplay-panel.com/sale-46805747-9-2-inch-462-1920-av092k5u-n10-lcd-screen-for-stretched-bar-lcd.html)

SPI Flash：

- [PUYA P25Q16SH Data Sheet V1.9](datasheets/PUYA_P25Q16SH_Data_Sheet_V1.9.pdf)
- [PUYA P25D16H Data Sheet 2018](datasheets/PUYA_P25D16H_Data_Sheet_20180306.pdf)
- [PUYA P25D16H-SSH-IT（立创）](https://item.szlcsc.com/583132.html)
- [PUYA P25D16H-SSH-IT（JLCPCB）](https://jlcpcb.com/partdetail/PUYA-P25D16H_SSHIT/C559215)
- [PUYA P25D16SH 系列商品页](https://www.sekorm.com/Web/Search/channel?searchWord=NML%20series&tab=4)
- [spiflash 兼容资料](https://spiflash.readthedocs.io/en/latest/chips/856015.html)
