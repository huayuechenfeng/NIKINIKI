# NIKINIKI 1.6.0 LGPL 重链接材料

`NIKINIKI_1.6.0_relink_materials.zip` 包含未签名 SIS、`v1.6.0` 的完整产品源码、固定版本
`b87f7c6d522d1edba77cfc4fac96ce48a236f806` 的 PPSSPP-FFmpeg 源码、许可证及 `SHA256SUMS.txt`。

## 重建

1. 按 `SHA256SUMS.txt` 核对材料后解压两个源码归档。使用 Git 取得同一 FFmpeg 提交也可。
2. 若从随包 FFmpeg 源码归档重建，在解压目录初始化 Git 并提交源码，以便脚本核验其工作树。将
   `-ExpectedSourceCommit` 指向这次本地快照提交。直接使用上游 Git checkout 时使用脚本内置提交值。
3. 在 Qt 4.7.4 / `Symbian3Qt474` 环境中，从产品源码根目录运行以下命令。将 `$ffmpegSource` 设为
   FFmpeg 源码目录，再按第 2 步选择期望提交。

   ```powershell
   $ffmpegCommit = 'b87f7c6d522d1edba77cfc4fac96ce48a236f806'
   .\symbian\third_party\ppsspp_ffmpeg\Build-Gcce-H264.ps1 -SourceDirectory $ffmpegSource -ExpectedSourceCommit $ffmpegCommit -EnableArmAssembly
   .\symbian\Build-App.ps1 -Configuration release
   ```

4. 用自己的签名材料签署重新生成的 SIS。

NIKINIKI 使用 GPL-3.0。静态链接的 FFmpeg 部分使用 LGPL 2.1 或更高版本，许可文本随包提供。
