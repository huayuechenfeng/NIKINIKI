# NIKINIKI 1.6.1

1.6.1 将 1.6.0 在 E7 上使用的内置 MMF 硬解黑屏修复扩展到初代 Symbian³ 机型，
取消对 `111.040.1511` 固件版本的要求。播放器根据产品标识自动选择轻量视频窗口。

**这项修复仅在 Nokia E7（RM-626，Belle Refresh `111.040.1511`）上做过实机测试。**
实测使用 1.6.0，1.6.1 的播放回归尚未完成。其他机型和固件的播放效果仍需验证。
详见[设备测试矩阵](../reference/DEVICE_TEST_MATRIX.md#e7-1-6-1-mmf)。

## 启用范围

| 机型 | 产品代码 |
|---|---|
| Nokia N8 | RM-596 |
| Nokia E7 | RM-626 |
| Nokia X7 | RM-707、RM-659 |
| Nokia C7、Astound、Oro | RM-675、RM-691、RM-749 |
| Nokia C6-01 | RM-601、RM-718 |
| Nokia T7 | RM-679 |

产品代码缺失时还会尝试匹配系统报告的型号。未识别的设备和后续 Belle 机型沿用原有播放布局。
安装升级后保留已有播放设置。此前使用系统播放器的用户可在“设置 → 播放方式”切回内置播放器。

轻量布局在横屏时释放浏览页图片占用的图形内存，返回时恢复图片。弹幕缓存、刷新节奏、
进度条定位和 E 盘优先缓存沿用 E7 方案。播放仍可能偶发短暂停顿。系统解码器的参考帧限制不变，
建议使用自动解码。应用不安装、探测或启用 ref7 补丁。

## 安装包

| 项目 | 值 |
|---|---|
| GitHub Release | [v1.6.1](https://github.com/huayuechenfeng/NIKINIKI/releases/tag/v1.6.1) |
| 正式 SIS | `NIKINIKI_1.6.1_release.sis` |
| 大小 | 9,909,680 字节 |
| SHA-256 | `6FFEFA8B9577152CB047597900454F193C555FF010593ED7241581CCD75D938D` |
| 产品 UID | `0xE000B100` |
| 构建目标 | ARMv5 / GCCE 4.4.1 / Qt 4.7.4 / `Symbian3Qt474` |
| 签名 | 沿用 1.6.0 的 NIKINIKI 证书，有效期 2026-09-02 至 2036-08-30 |
| LGPL 重链接材料 | `NIKINIKI_1.6.1_relink_materials.zip` · [内容与重建方法](RELEASE_1.6.1_RELINK_MATERIALS_ZH.md) |
