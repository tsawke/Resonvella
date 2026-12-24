# Windows 虚拟音频驱动开发包

状态：2026-11-15，0.3.0。已在本工作区编译 `ResonvellaVad.sys`，并通过 Inf2Cat 的安装包可签名性检查，生成未签名目录文件。尚未签名、安装、加载或完成虚拟麦克风回环验证。`dist/driver-development/` 是独立的未签名开发产物。

## 实现与许可

`resonvella-vad/` 从 MicDeck 固定提交 `4ec7e53c0ac37291187d92f3d75bf88af469895c` 的 MIT 驱动源码派生。上游版权保留在 `LICENSE.upstream`，逐文件来源摘要见 `provenance.json`。变更包括产品标识、硬件 ID、私有属性 GUID、端点名称和 INF 版本；另外提供内核编译所需的最小 `stdint.h` 兼容头。没有把参考项目中的 GPL 实现放入该驱动。

驱动通过 Windows PortCls／WaveRT 提供 `Resonvella Input` 播放端点与 `Resonvella Microphone` 录音端点，内部队列转送音频。Resonvella 用户态引擎把处理后的声音写入播放端点，直播软件读取录音端点。当前派生实现采用标准音频端点转送，取代早期架构草案中的专用用户态注入桥；美化、混响、变声和文件读取继续在用户态处理。

## 本工作区构建

工具为 Visual Studio 2022 Build Tools、Windows SDK 10.0.26100 和项目内 Microsoft.Windows.WDK.x64 10.0.26100.6584 NuGet 包。Windows Driver Kit（WDK，Windows 驱动程序开发工具包）的 Microsoft 作者签名与 NuGet 仓库签名通过 `dotnet nuget verify --all`；没有全局安装 WDK。首次准备需联网，路径与签名证据保存在 `work/toolchains/` 和 `work/wdk-signature-verification.log`。

```powershell
pwsh -NoProfile -File ./scripts/prepare-driver-tools.ps1
cmd /c scripts\build-driver.cmd
pwsh -NoProfile -File ./scripts/package-driver.ps1
```

在项目根目录执行。`build-driver.cmd` 内部使用 MSVC 官方批处理初始化编译环境；它只编译、链接，不安装驱动。输出为 `build/driver/ResonvellaVad.sys`；打包脚本将 SYS、INF、未签名 CAT、许可和来源复制至 `dist/driver-development/`，并生成 `work/verification/phase3/driver-report.json`。

便携测试位于 `resonvella-vad/tests/`，本轮在 `build/driver-tests/` 构建后，两项 CTest 通过。它们检验用户态编译的队列与线缆算法，覆盖范围不包括 Windows 内核加载和真实端点。

## 加载与发布门槛

Inf2Cat 成功只说明本次指定系统目标的安装包通过其检查，并生成目录；它不提供数字签名，也不证明驱动运行正确。下一步需要隔离 Windows 测试目标、受控签名／加载、真实 render-to-capture 回环、故障静音、停止重启、拔插／睡眠和长时间运行验证；正式发布还需适用的 Microsoft 驱动签名与兼容性流程。

本轮未修改启动安全策略、测试签名模式、证书、默认音频设备或内存完整性，自有未签名驱动保持未安装。本机进程非管理员；此前仅检查内存完整性配置开关，后续 Win32_DeviceGuard 未显示代码 2 的服务正在运行，当前结果不能视为内存完整性运行验证。官方 VB-CABLE 已按用户最新授权单独安装并通过当前会话回环，重启后复测待完成。第三方 VB-CABLE 只作为用户可另行选择的过渡方案，不随 Resonvella 打包；许可按 VB-Audio 条款执行。

## 2026-11-15 签名准备更新

已为驱动构建启用调试信息并生成 PDB。运行 `scripts/prepare-driver-submission.ps1` 可生成含 SYS／INF／CAT／PDB 子目录的未签名 Attestation 测试提交草稿，位置为 `build/driver-submission/ResonvellaVad-x64-unsigned.cab`。它尚未签名或上传，不替代正式 HLK 结果包。当前签名要求与主体／证书准备见 [签名调查](../../docs/windows-driver-signing-2026-11-15.md)。
