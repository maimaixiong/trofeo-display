# Trofeo Vision 9.16″ 关键芯片数据手册

本目录收集与 Thermalright Trofeo Vision 9.16″ 硬件识别相关的主控、SPI Flash 和面板驱动 IC 数据手册，供 `docs/HARDWARE_ANALYSIS.md` 的结论核对使用。

> [!IMPORTANT]
> 这些是第三方厂商文档，**不属于本仓库 Apache-2.0 许可的覆盖范围**。版权和保密权归各自厂商所有；其中多份带有 `Proprietary & Confidential` 或 `Confidential` 标记。文件来自厂商公开下载页、公开数据手册镜像或分销商公开资料，仅用于硬件识别与维修研究。若你是权利人或需要移除文件，请提出 issue。
>
> 厂商可能更新文档；正式设计请以厂商最新版本和授权渠道为准。

## 文件清单

| 文件 | 芯片 | 版本 / 日期 | 页数 | 说明 |
|---|---|---|---|---|
| [Generalplus_GP328520A_Data_Sheet_V1.3_20251126.pdf](Generalplus_GP328520A_Data_Sheet_V1.3_20251126.pdf) | Generalplus GP328520A | V1.3 / 2025-11-18 | 24 | 当前最匹配的主控候选：LQFP128、513/171 MHz、Embedded 128Mb DDR、4-lane MIPI DSI |
| [Generalplus_GP328525C_Data_Sheet_V1.0_20210827.pdf](Generalplus_GP328525C_Data_Sheet_V1.0_20210827.pdf) | Generalplus GP328525C | V1.0 / 2021-08-27 | 23 | 同为 513/171 MHz、128Mb DDR，但封装为 **LFBGA108**，并带 2Gb SLC NAND；与照片中的 LQFP U1 不符 |
| [PUYA_P25Q16SH_Data_Sheet_V1.9.pdf](PUYA_P25Q16SH_Data_Sheet_V1.9.pdf) | PUYA P25Q16SH | V1.9 / 修订记录 2025-01-06 | 103 | 16 Mbit、2.3–3.6 V，X1/X2/X4、QPI、DTR 多 I/O；与 P25D16SH/P25Q16H 在 JEDEC `85 60 15` 组中列为相关型号 |
| [PUYA_P25D16H_Data_Sheet_20180306.pdf](PUYA_P25D16H_Data_Sheet_20180306.pdf) | PUYA P25D16H | 2018-03-06 | 65 | 16 Mbit、Standard/Dual I/O（不支持 Quad）；作为较旧型号参考 |
| [JD9365DA-H3_Data_Sheet_V0.01_20200819.pdf](JD9365DA-H3_Data_Sheet_V0.01_20200819.pdf) | JADARD JD9365DA-H3 | V0.01 / 2020-08-19 | 204 | 面板驱动 IC 候选；封面标注 `Confidential`；最大 800RGB × 1280 |
| [FL7707N_Data_Sheet_Customer_20230324.pdf](FL7707N_Data_Sheet_Customer_20230324.pdf) | FL7707N | 文件元数据 V0.2 / 2023-03-24；封面写 V0.1 Preliminary / 2021-07 | 199 | 另一面板驱动 IC 候选；最大 800RGB × 2047 |

校验：

```bash
sha256sum -c SHA256SUMS
```

校验文件：[SHA256SUMS](SHA256SUMS)。

## 未找到的文档

- **PUYA P25D16SH**：没有找到以 `P25D16SH` 为标题的独立 PDF。项目 `HARDWARE.md` 写的是 P25D16SH；本目录收录了同系列/相关型号的 P25Q16SH 和 P25D16H。
- **AV092K5U 面板原厂规格书**：没有找到公开 PDF；目前只有面板商品页和开源项目的驱动代码可作为参考。
- **Generalplus GP328xxA 其他变体**：本目录只收录了与当前设备最相关的 GP328520A 和 GP328525C。

## 来源

### Generalplus

- [GP328520A 产品页](https://www.generalplus.com/GP328520A-Jp18V6-phLVMg5I2LN4990SVpnSNproduct_detail)
- [GP328520A Data Sheet 下载](https://www.generalplus.com/pLVfLN12939SVpfSNnormal_download)
- [GP328525C 产品页](https://www.generalplus.com/GP328525C-ITxox-phLV47b7LN4991SVpnSNproduct_detail)
- [GP328525C Data Sheet 下载](https://www.generalplus.com/pLVfLN12640SVpfSNnormal_download)

### PUYA

- [P25Q16SH Data Sheet V1.9（PUYA 官方）](https://www.puyasemi.com/download_path/%E6%95%B0%E6%8D%AE%E6%89%8B%E5%86%8C/Flash/P25Q16SH_Datasheet_V1.9.pdf)
- [P25D16H Data Sheet（立创数据手册镜像）](https://datasheet.lcsc.com/datasheet/pdf/8c3aa245fac4ccda9f86c82ba6d63204.pdf?productCode=C559215)
- [spiflash 兼容型号资料](https://spiflash.readthedocs.io/en/latest/chips/856015.html)

### 面板驱动 IC

- [JD9365DA-H3 Data Sheet（Espressif 公开镜像）](https://dl.espressif.com/AE/esp-iot-solution/JD9365DA-H3_DS_V0.01_20200819.pdf)
- [FL7707N 文档（benklop/screen-adapter）](https://github.com/benklop/screen-adapter/blob/main/720x720-dsi-fl7707n-doc/FL7707N.pdf)
- [Hiold/AIC-BarDisplay](https://github.com/Hiold/AIC-BarDisplay)（使用 AV092K5U-N10 + FL7707N 的面板驱动）

## 与结论文档的关系

- 主控封装信息来自 GP328520A V1.3 和 GP328525C V1.0 数据手册；这支持将 GP328525C 从候选名单中排除，并把 **GP328520A** 列为主要匹配项。
- 数据手册中的 MIPI DSI 最大分辨率仍是 1280 × 720 / 720 × 1280；设备实际使用 462 × 1920 面板这一矛盾仍需进一步解释。
- `HARDWARE.md` 记录的 8 MiB DDR 与 GP328520A 数据手册的 Embedded 128Mb（16 MB）不一致；需要原厂/固件映射确认。
- 面板驱动 IC 仍不能确认；本目录同时保留 JD9365DA-H3 和 FL7707N 两个候选，不把其中任何一个当作已确认型号。
