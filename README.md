[English](README.en.md)

# Resonvella

Windows 优先的本地声音工作室，整合人声美化、伴奏混音及后续虚拟声卡与变声能力。当前开发预览优先直播与唱歌场景，使用 MIT 许可证。

## 运行

构建后的程序位于 `dist/windows/Resonvella.exe`，同目录保留 `resonvella-engine.exe`。开发预览需要 Windows x64、WebView2 Runtime 和 Visual C++ x64 Runtime。打开后选择麦克风和监听输出，点击 Start audio（启动音频）；人声默认静音，监听默认关闭。连接耳机后再按需开启人声和监听。关闭窗口将停止本预览的音频进程。

人声处理包含环境降噪、±12 半音移调、±6 半音共振峰与音色补偿，以及 80 Hz 高通、温暖／清晰／空气感三段均衡、3:1 压缩、基础混响、机器人效果和 −1 dBFS 采样限幅。降噪与移调默认关闭，启停这些模块前先停止音频。移调页显示算法缓冲，实时耳返可保持移调关闭。选择 WAV 伴奏后启动音频，可独立调整人声和伴奏音量。支持单／双声道 PCM16 或 float32 WAV、8–192 kHz，加载时转成内部 48 kHz；文件最长 5 分钟、最大 160 MB，更换伴奏前需停止音频。

当前为 0.3.0，默认英文，顶部 Language 可切换简体中文并保存。Virtual microphone 区域可选择已安装虚拟线的播放端点，与耳机监听分开控制发送和伴奏；直播软件选择配对的录音端点。自有驱动已编译成独立未签名开发包，尚未安装／加载；本机已按用户授权单独安装 VB-CABLE，当前会话的虚拟回环与 OBS 接收通过；安装器要求重启，重启后持久性仍待复测。自动音高校正、神经模型变声及应用声音捕获仍待实现。完整范围见 [开发状态](docs/development-status.md)，发送与驱动进展见 [0.3 记录](docs/development-0.3.md)，效果缓冲见 [0.2 记录](docs/development-0.2.md)。

## 构建

需要 PowerShell 7、Node.js 22.12 或之后版本、Visual Studio 2022 C++ Build Tools、Windows SDK 与 Rust MSVC 工具链。此工作区的 Rust 工具链安装在 `work/toolchains/`，缓存与输出均保存在项目内。

```powershell
pwsh -NoProfile -File ./scripts/setup-rust.ps1
pwsh -NoProfile -File ./scripts/build.ps1
```

已有 Rust 环境可调整脚本中 `CARGO_HOME` 与 `RUSTUP_HOME` 的取值；默认脚本保持此工作区的可复现配置。开发模式运行 `scripts/dev.ps1`。仅验证前端可在 `apps/desktop` 运行 `npm run dev`，浏览器版明确标记预览，不采集和处理音频。

```powershell
pwsh -NoProfile -File ./scripts/build-engine.ps1 -Test
python ./scripts/verify-engine.py
python ./scripts/verify-effects.py
cd ./apps/desktop
npm run test:ui
```

`verify-engine.py --hardware` 另外进行短时真实端点测试，全程人声静音且监听关闭，只保存端点、状态与计数，不保存麦克风录音。

## 目录

| 路径 | 内容 |
| --- | --- |
| `apps/desktop/` | React／TypeScript 界面和薄 Rust 桌面桥 |
| `engine/` | C++20 WASAPI、DSP、WAV 伴奏与 JSON Lines 控制协议 |
| `drivers/windows/` | 自有虚拟线驱动源码、许可、构建状态与验证门槛 |
| `third_party/` | 实际编译使用的第三方源码与授权 |
| `scripts/` | 构建、开发与验证脚本 |
| `docs/` | 功能、整体架构、许可与开发记录 |
| `references/` | 8 个上游源码快照及体验包，独立保存，不参与产品构建 |
| `work/`、`build/`、`dist/` | 证据／缓存、构建中间文件、可运行产物 |

产品事实见 [PRODUCT.md](PRODUCT.md)，长期架构见 [整体设计](docs/architecture.md)，授权见 [第三方说明](THIRD_PARTY_NOTICES.md)。

最新实测见 [虚拟麦克风验证](docs/virtual-microphone-validation-2026-11-15.md)，发行准备见 [驱动签名调查](docs/windows-driver-signing-2026-11-15.md)。
