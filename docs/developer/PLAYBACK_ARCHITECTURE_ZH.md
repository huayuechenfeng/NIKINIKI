# NIKINIKI 播放器架构

> 状态：Active
> 适用版本：1.1 正式版与 1.2 开发主线
> 验证基线：Nokia 603 / Nokia Belle
> 本页职责：播放器当前实现的唯一结构说明

## 产品策略

播放器优先使用固件 MMF 硬件路径；Broadcom 插件明确拒绝真实 H.264 header 时，才使用
手机本机 H.264 软件解码。应用不使用桥接、远端重封装或远端转码。

```text
Bilibili progressive MP4
        │
        ├─ bounded header/AU prefetch
        │        │
        │        └─ Broadcom GetHeaderInformationL()
        │                 ├─ accept → MMF video + audio
        │                 └─ reject → FFmpeg video + MMF AAC/audio clock
        │
        └─ prefetch/preflight failure → conservative MMF attempt
```

一个会话只允许一次有方向的后端选择，不在清晰度、CDN 和后端之间循环。

## 用户播放策略

设置页保存两个彼此独立的点播 MP4 策略；点击设置卡片会进入三项单选列表，选择后立即保存、
从下一次播放生效，不再通过反复点击卡片循环切换。默认值仍是原有的“流式播放 + 自动选择”，
升级安装不会改变既有播放行为。

| 设置 | 选项 | 实际路径 |
|---|---|---|
| 播放方式 | 流式播放 | MMF 直接 `OpenUrlL()`。初代设备的连接失败处理见下文。其他情况下原有 URL 全部失败后仍可做一次完整下载回退 |
| 播放方式 | OpenFile 流式播放 | 以 `EFileShareReadersOrWriters` 写入临时 MP4。达到 8 MiB 后先刷新，再由 MMF 以相同共享模式调用 `OpenFileL(RFile)`。不足 8 MiB 的短文件在下载完成后打开 |
| 播放方式 | 下载后播放 | 完整下载临时 MP4 后再调用 `OpenFileL()`；准备和下载期间由现有 ARGB overlay 显示文件大小、已下载量、百分比和进度条 |
| 解码方式 | 自动选择 | 保留 Broadcom header preflight：接受走 MMF，明确拒绝走 FFmpeg |
| 解码方式 | 全程硬解 | 跳过 header preflight，直接走所选 MMF 传输路径，绝不进入 FFmpeg；固件不支持时允许失败或黑屏 |
| 解码方式 | 全程软解 | 跳过 Broadcom 能力决定，MP4 Range 解析后直接启动 FFmpeg 视频；MMF 在 `Prepare` 后、`Play` 前尽力执行 `SetVideoEnabledL(false)`，AAC/时钟仍由 MMF 提供；旧 controller 拒绝关闭原生视频轨时继续使用上层不透明软件表面，只有解析或软件初始化失败才显示 `SWERR`，不暗中切回 MMF 视频 |

使用初代设备紧凑窗口布局时，内置点播按以下规则处理网络和文件读写。

- 远程打开前用 `RConnection` 枚举活动连接。仅有一条且能取得有效 IAP 时将它传给
  `OpenUrlL()`，其余情况沿用系统默认值。应用不建立或切换接入点。遇到
  `KErrCouldNotConnect (-34)` 时单向转为边下边播，后续备用地址只在本地下载路径内尝试。
- 边下边播起播后，Qt 网络应答的读取缓冲上限设为 256 KiB，每 100 ms 最多追加 48 KiB。
  起播前先同步刷新文件。起播后由 `CActive` 管理 `RFile` 的异步写入和最终刷新，同一时刻
  最多一笔文件请求。网络应答结束后读完剩余字节，等最后一笔写入和刷新成功才关闭写端。
  下载完成或取消时停止独立定时器，已在播放的媒体不重开。下载期间控制栏可按正常超时隐藏。
  其他设备沿用 500 ms 轮询和每批追加后刷新。

播放会话开始时锁定当次策略，设置变更从下一次播放生效。两种 `OpenFileL()` 路径共用单一、
有 96 MiB 上限的临时缓存，关闭播放器时删除。当前 Range/FFmpeg 管线只支持 progressive MP4；
直播首先使用 `OpenUrlL()` + MMF，若选择了不适用于直播的策略会记录
`PLAYER_POLICY_LIVE_USES_OPENURL_MMF`，不会伪装成已经执行。

直播选源沿用上游 wiliwili 的 `getRoomPlayInfo`、`g_qn_desc` 和重新请求画质语义，但只接受
AVC。V2 地址按 HTTP-stream/FLV、HLS/TS、HLS/fMP4 排序，并保留 CDN 与 HTTP/HTTPS 备用；
旧 FLV 接口只在 V2 解析失败时使用。首个 FLV 源依次尝试 `video/flv`、`video/x-flv`、空 MIME。
2026-09-01 Nokia 603 CODA 证明前两者在 `OpenUrlL()` 完成回调返回 `KErrNotSupported (-5)`，
空 MIME 虽 open 成功却在 `Prepare` 返回 `-12008`；同一会话的后续 FLV/HLS 地址重复得到
`-5/-34`，所以不能把 CDN 数量误当作容器支持。当前状态机在首个 FLV 的三种远程探测均失败后
立即单向进入手机本机增长文件 `OpenFileL()`，不再先遍历十二条远程地址。第二轮 CODA 在下载到
8,432,361 字节时记录 `NATIVE_MMF_FILE_HANDLE share-read-write 0`，随后本地 FLV 的
`NATIVE_MMF_OPEN_COMPLETE -5`。因此共享冲突已排除，该固件缺少可用 FLV controller，增长
FLV→MMF 路线已被否定。当前候选在手机本地增量解析 FLV tag，从 AVCDecoderConfigurationRecord
取出 SPS/PPS 和 NAL 长度，把每个 AVC 包转成完整 Annex-B access unit 交给现有 FFmpeg/RGB565
视频表面；AAC sequence header 转为 ADTS 头，raw AAC 写入已有共享 `RFile` 增长文件，MMF 只负责
音频和主时钟。起播条件是约 96 KiB AAC 且至少 45 个由 IDR 开始的视频 AU。解析、缓冲和
视频待处理队列都有硬上限，AAC 临时文件上限为 64 MiB；HTTP 30x 最多跟随三次，当前
CDN 失败后只向后续 FLV CDN 前进。
该路径不使用远程桥接、远程重封装或转码；GCCE Debug/Release 已编译通过，但共享增长 ADTS 的
MMF controller 接受、持续读取和真机音画同步仍是发布前验收门。

`OpenFileL()` 边下边播是为区分旧机型 MMF streaming controller 与本地 controller 而加入的
产品可选路径。最初的 `QFile` 写入 + 按路径 `OpenFileL()` 已在 Nokia 603 真机复现
`KErrInUse (-14)`；当前实现改为读写双方显式共享的 `RFile` 句柄。Nokia 603 已确认该版本可以
打开持续增长的文件并播放，全程软解的 best-effort 视频轨关闭也不再提前进入 `SWERR`。603 在
2 MiB 起播时仍有开头卡顿，因此当前阈值提高到 8 MiB；该体验调整仍需真机确认。N8/X7/C7
是否因此解决“有声无画”仍必须分别真机验证，不能从系统播放器能播放本地完整文件直接推断。

## Header preflight

`Mp4AvcProbeReader` 通过有界 HTTP Range 获取 MP4 `moov/avcC`、SPS/PPS 和首个同步 AU，
构造与真机控制实验一致的 Annex-B 输入。只读 preflight 使用 Broadcom decoder UID
`0x10204C21` 和 `video/h264` 输入格式调用 `GetHeaderInformationL()`。

preflight 不调用 Configure、Initialize、Start、DSA、post-processor 或 coded-data write；
临时 DevVideo 对象在返回前销毁。它是固件能力查询，不是第二套播放器。

## 可选 ref7 扩展边界

H.264 ref7 研究已经证明两条正确路径，但它们与当前主线的集成程度不同。

### 手动 admission patch

深度破解设备可以手动启用 `symbian/patches/h264-ref7/` 中的 RomPatcher+ 补丁。补丁只把 IVE
host AVC parser 的第一道 `cmp refs,#6` 改为 `cmp refs,#7`。主程序仍把真实 SPS/PPS/AU 交给
preflight 和 MMF：

```text
real header -> patched HwDevice accepts -> existing MMF path
```

应用不安装、探测或自动启用补丁。补丁不随 SIS 分发；未启用时的 MMF/FFmpeg 单向回退完全不变。
目前只有 Nokia 603 SW113 真机通过，其他固件的静态特征匹配不能视为设备支持。

### Direct Header/Submit split

独立 probe 已在同一 DevVideo 会话中用 fake-ref3 完成 Header/Configure，随后提交未经修改的
ORIGINAL_R7 全部 100 AU，并得到 99/99 PC-golden 匹配 picture。该方法是成功的第二条解锁路径，
但不能直接放进当前临时 preflight：preflight 对象会在返回前销毁，随后 MMF 建立的新 decoder 会话
不会继承其 admission 状态。

若未来产品化，必须建立由应用持有的 Direct DevVideo decoder、memory-picture 显示、AAC 主时钟、
seek 和生命周期后端。只伪造当前 preflight，或把 fake SPS 持续送入 MMF/decoder，均不是正确实现；
full-SPS fake 已从第 7 帧开始稳定 corruption。

最终证据和术语见
[H.264 ref7 结题报告](../research/player/H264_REF7_HARDWARE_DECODE_FINAL_REPORT_ZH.md)。

## MMF 路径

Broadcom 接受 header 或 preflight 无法安全完成时，媒体交给
`CVideoPlayerUtility2`：

- MMF 负责容器、H.264/AAC、播放状态和 position；
- `KErrMMPartialPlayback (-12017)` 触发轨道检查，而不是统一视为致命错误；
- 视频可用时继续原生硬件播放；只有音频可用且 preflight 已拒绝时进入软件视频路径；
- MMF `RWindow` 不旋转，直接使用物理横屏坐标。

N8、E7、X7、C7、C6-01 和 T7 系列使用轻量布局。先读取 `SysUtil::GetSWVersion` 中的产品字段，
未命中时再读取 `GetDeviceTypeInfoL` 提供的型号代码和名称。按完整字段匹配，忽略大小写、
行首尾空白和可选的 Nokia 前缀，不匹配固件版本号。识别规则见
[`first_generation_video.h`](../../symbian/include/platform/first_generation_video.h)，
主机样例见[型号测试](../../tools/test_first_generation_video.cpp)。无法识别时沿用原生子视频窗。

轻量布局使用持久的同组原生顶层视频窗，位置在透明控制层下方。
播放器外壳保留全屏窗口和焦点职责，省去独立光栅黑底。物理 640×360 确认后，后方的主 QGL 窗
缩到 64×64，保留映射和首页 NanoVG 资源。退出时在恢复竖屏前解绑当前媒体并关闭其 MMF
控制器，释放视频缓冲。播放器对象、MMF utility、观察者和窗口继续复用，竖屏恢复后主窗再全屏。

采用轻量布局时，在进入横屏后、打开媒体前，把浏览页图标、封面占位图和缩略图的原始 RGBA 像素
暂存到应用内存，最多 6 MiB。
用 1×1 的新纹理替换旧的 GLES 对象并释放旧对象，保留 NanoVG 的图像编号、逻辑尺寸、字库和上下文。
读取失败或超过预算的缩略图保持原状。返回时，在第一次绘制浏览页之前按原尺寸上传像素。
这一处理不改动视频、弹幕和控制层，也不要求重新下载图片。

在这些设备上，下载和渐进播放的临时媒体优先写入 E 盘的 `E:/Data/NIKINIKI/PlaybackCache`。
目录无法创建时使用系统临时目录。“清理缓存”同时检查这两个目录，正常退出沿用既有清理逻辑。

轻量布局的透明层在弹幕首次可见时测量宽度，并用 768 KiB 的位图缓存复用文字和描边。
弹幕延续每帧 18 条的上限、原有轨道、字号和颜色。
弹幕与控制共用每 500 ms 校准一次的 MMF 位置，降低 UI 线程的同步查询频率。
播放位置未推进时不重复提交弹幕帧。每次更新清空并重绘整个透明层，避免旧文字残留。
触摸与控制显隐直接触发刷新，下载进度由播放器轮询更新。
内置 MMF 硬解时，弹幕重画允许 4 ms 的计时偏差，避免 40 ms 定时器稍早触发就跳过一帧。
相邻两个校准区间的总进度低于预期的 90%，或单个区间进度不足一半时，重画间隔增加 20 ms，
最慢为 120 ms。每连续四次稳定采样缩短 20 ms，直至 40 ms。弹幕位置和寿命仍按媒体时钟计算，
输入处理和解码不受这一间隔限制。播放中定位时先暂停 MMF，设置位置后恢复，原先暂停的会话保持暂停。

## FFmpeg 软件路径

软件回退只接管 H.264 视频：

- 裁剪的 PPSSPP-FFmpeg/libavcodec 由 GCCE 4.4.1 从固定源码重建；
- 解码线程消费 Annex-B access unit，并保留 MP4 `ctts` version 0/1 产生的 DTS 与 PTS；
- AAC 继续由 MMF 播放，MMF position 是主时钟；
- 软件视频路由在 MMF `Prepare` 完成后尽力禁用 MMF video track；旧 controller 拒绝时继续
  FFmpeg 与不透明软件表面，不能把这一优化当作软件解码准入条件；
- 队列有界，消费端先选择 stale/drop 后的目标帧，再转换为 RGB565；
- 转换使用 CPU YUV420P→RGB565 LUT2X2；
- 当前普通构建启用 ARMv6/VFP、ARM assembly、`-Os`，禁用 NEON；
- `ffmpeglatedrop1` 只用于历史诊断，不属于产品包。

ARM1176 没有 NEON 或 ARMv6T2。FFmpeg 3.0.2 的主要 H.264 qpel、chroma、prediction、
weighted prediction、deblock、IDCT 和 CABAC 快路径因此大多仍为 generic C。不能仅凭“assembly
enabled”宣称整个 H.264 hot path 已硬件优化。

## 显示分层

横屏窗口从下到上为：

```text
MMF native video RWindow 或 opaque RGB565 native surface
                           ↓
single transparent ARGB overlay: danmaku + controls + input
```

- 软件视频表面是持久、原生、`WA_NativeWindow`、不透明的 640×360 子窗口；
- ARGB overlay 不再绘制整帧视频；
- 完整下载模式在开始播放前复用同一个 ARGB overlay 绘制准备状态、文件大小、已下载量、
  百分比和进度条，不创建额外顶层窗口；
- 弹幕、控制和触摸直接使用 640×360 坐标；
- XML mode 1 普通弹幕从右向左，mode 6 反向弹幕从左向右，mode 4/5 底部/顶部弹幕保持居中；
  滚动弹幕以首次实际绘制的媒体位置作为显示锚点，网络晚到或 UI 长帧不会让第一可见帧从屏幕
  中央开始；除上述轻量布局的按需测量路径外，文字宽度在弹幕列表到达时预计算；
- 播放器右侧提供与控制栏一致的暗色/粉色竖向音量滑块；播放器方向键及主页实体音量键共用
  `player/volume` 持久音量；
- 当控制、下载进度和当前时间窗内弹幕都不可见时，ARGB overlay 保持透明但停止无意义的
  25 fps 整屏清除；内容消失时仍额外重绘一帧清除残留；
- `overlayIntermediateMs` 和 `overlayRotateMs` 应为 0；
- 历史 GLES 三平面上传和整帧 90° ARGB 旋转不在普通路径中。

## 横屏状态机

进入播放器：

```text
portrait main QGL fullscreen
→ main QGL showMaximized(), keep AVKON panes constructed
→ wait for stable portrait work area
→ request landscape
→ wait workAreaResized() and physical 640×360
→ show persistent player top-level fullscreen
→ show video surface and overlay, then open media
```

退出播放器：

```text
stop/park media and decoder
→ hide overlay, video surface and player top-level
→ request portrait
→ wait for physical 360×640
→ dynamically restore main QGL fullscreen
→ release foreground guard
```

每个等待阶段有保护超时。失败时结束本次播放并尝试恢复主页，不回退到虚拟旋转。

## 外部播放器交接

“交给系统播放器”不是第三个内置后端，也不改变 native MMF/FFmpeg 默认值。它仅适用于点播，
设置页按内置/系统播放器各列出流式、边下边播和下载后三种选择。

系统流式：

```text
固定请求并核对 Q16 / 360P progressive MP4
→ 停止并清空内置媒体，取消内部网络/Range 回调
→ 隐藏播放器并按既有状态机恢复物理 360×640
→ 清空内部 Cookie、Referer 和源地址列表
→ AppArc StartDocument(signed HTTP(S) URL, video/mp4)
```

AppArc 只能收到签名 URL，不能继承 NIKINIKI 的 Cookie 或 Referer；因此需要额外请求头、
设备 TLS 不兼容或交接前已经过期的地址会失败。完整地址只在本次交接的短生命周期内保存，
不写日志，并在调用后立即清除。

系统边下边播与系统下载后播放均按完整本地文件处理：

```text
完整下载到私有临时 MP4
→ 核对响应完成、实际/声明大小和 ISO BMFF ftyp
→ 停止并清空内置媒体，取消网络/Range 回调
→ 隐藏播放器并按既有状态机恢复物理 360×640
→ 清空 Cookie、Referer、签名 URL
→ AppArc StartDocument(local filename)
```

`StartDocument()` 返回0只表示系统接受交接请求。应用分别记录
`EXTERNAL_PLAYER_HANDOFF_ACCEPTED`、后续 `EXTERNAL_PLAYER_APPLICATION_LEFT` 和
`EXTERNAL_PLAYER_RETURNED`；所有标记都带有“播放未验证”的语义，外部画面/声音只能由真机验收。
无文件关联、启动错误、下载/写入/大小/文件头失败会在恢复主界面后显示明确提示。外部应用使用期间
保留本地 MP4；返回后播放器对象仍可重新进入，下一媒体会先清理旧临时文件。旧候选设置
`player/backend_mode=1` 和旧枚举值3一次性迁移为“系统下载后播放”；无旧键时仍默认内置
native `OpenUrlL`。直播没有 progressive MP4 地址，仍沿既有内置直播路径，不套用系统模式。

## 会话生命周期

以下对象创建一次并存活到应用退出：

- `VideoPlayerWidget` controller；
- MMF native QWidget/CCoeControl/RWindow host；
- soft RGB565 native surface；
- backend、observer 和 `CVideoPlayerUtility2`；
- 单一 ARGB overlay。

关闭播放只停止、解绑、清空会话数据并隐藏；再次进入复用原生对象身份，只关闭和重新打开媒体。
这一边界修复了原来在第二次 `PLAYER_REBUILD_BEGIN` 之前发生的确定性 data abort。

## 时钟和可观测性

soft 路径每 500 ms 校准一次 MMF `PositionL()`，中间按单调时间和播放倍速外推。
pause、seek、倍速、媒体会话变化会使缓存失效。普通 MMF 播放保持原有直接行为。

关键验证标记包括：

- 设置与传输：`PLAYER_POLICY`、`PLAYER_DECODER_ROUTE`、`PLAYER_LOCAL_ROUTE`、
  `PLAYER_LOCAL_OPEN`、`NATIVE_MMF_FILE_HANDLE`、`NATIVE_MMF_OPEN`；
- 选路：`DEVVIDEO_HEADER_PREFLIGHT_ACCEPT/REJECT/ROUTE`；
- 横屏：`PLAYER_NATIVE_LANDSCAPE_640X360_READY`、`PLAYER_NATIVE_LANDSCAPE_VISIBLE`；
- soft：`FFMPEG_SOFT_READY ... RGB565_LUT2X2`、`SOFT_SURFACE_ACTIVE`、
  `SOFT_SURFACE_FIRST_PAINT`；
- 返回：`PLAYER_NATIVE_PORTRAIT_FULLSCREEN_READY`；
- 外部交接：`EXTERNAL_PLAYER_URL_READY` / `EXTERNAL_PLAYER_LOCAL_READY`、
  `EXTERNAL_PLAYER_HANDOFF_ACCEPTED`
  （不是播放成功）、`EXTERNAL_PLAYER_APPLICATION_LEFT`、`EXTERNAL_PLAYER_RETURNED`；
- 聚合性能：`SOFT_STATS`。

逐帧日志会显著干扰旧设备时序，普通验证优先使用聚合计数。

## 失败与回退

- Range 或 preflight 获取失败：记录原因并保守尝试 MMF；
- 直播 FLV/HLS 的远程 `OpenUrlL()` 和本地 FLV `OpenFileL()` 都已在 Nokia 603 上得到容器级
  `-5`；不再重试这两条 MMF 容器路线。手机本地解复用失败时只沿剩余 FLV CDN 单向重试，
  不能回到 HLS/远程 MMF 形成循环，也不能把 GCCE 编译通过记成设备可播放；
- 全程软解时 Range/MP4 解析失败：显示 `SWERR`，不回退 MMF 视频；
- OpenFile 下载失败：按备用 URL 单向尝试，全部失败后显示 `DLERR`；
- MMF 硬件视频不可用且 preflight 已拒绝：进入本机 FFmpeg；
- 软件解码初始化、内存、编码或性能不可接受：显示明确错误；系统播放器交接可由用户明确选择，
  但不是内置后端的自动回退；
- 任何失败都不得泄露 Cookie、完整签名 URL 或触发无限重试。

## 证据入口

当前决定见 `docs/decisions/`；完整控制实验、第二次进入分析、GLES 测量、原生横屏日志和
发布后硬件研究见[播放器研究索引](../research/README_ZH.md)。这些研究文档用于证明边界，
不再各自维护一份“当前实现”。
