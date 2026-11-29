# NIKINIKI 1.6.0

本版修复 Nokia E7 RM-626（Belle Refresh `111.040.1511`）内置播放器进入 MMF 硬解后黑屏的问题。
应用为该固件自动采用轻量的原生视频窗布局，保留首页渲染、透明控制层和退出后重新进入的流程。

## 安装包

| 项目 | 值 |
|---|---|
| GitHub Release | [v1.6.0](https://github.com/huayuechenfeng/NIKINIKI/releases/tag/v1.6.0) |
| 正式 SIS | `NIKINIKI_1.6.0_release.sis` |
| 大小 | 9,899,192 字节 |
| SHA-256 | `580620DA2EB5AAAB4C99250939DCD38A83FA12D234732DC1D82AF7130B6E0AD1` |
| 产品 UID | `0xE000B100` |
| 构建目标 | ARMv5 / GCCE 4.4.1 / Qt 4.7.4 / `Symbian3Qt474` |
| 签名 | 沿用 1.3.0 的 NIKINIKI 证书，有效期 2026-09-02 至 2036-08-30 |
| LGPL 重链接材料 | `NIKINIKI_1.6.0_relink_materials.zip` · [内容与重建方法](RELEASE_1.6.0_RELINK_MATERIALS_ZH.md) |

## 兼容范围

- E7 真机测试使用同一份本地 MP4，确认 Broadcom 硬解持续显示画面。用户观察到偶发短暂停顿后继续播放。
- 修复仅对上述型号及固件启用。其他 E7 固件和 N8、X7、C7 的内置播放仍需逐机验证。
- 内置播放仍为默认方式。需要时可在“设置 → 播放方式”选择系统播放器。

实机证据见[设备测试矩阵](../reference/DEVICE_TEST_MATRIX.md#e7-1-6-mmf)。
