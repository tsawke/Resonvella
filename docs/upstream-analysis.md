# 上游项目源码分析

审阅日期：2026-11-13。范围为已下载的固定源码快照，版本见 `references/manifest.json`；证据位置和摘录由 `work/collect_design_evidence.py` 生成，记录在 `work/source-evidence.json`。本文没有把上游安装包版本与默认分支快照混为同一份代码。

## 总体结论

这些项目覆盖了完整产品需要的大部分技术领域，但组合方式需要重新设计。最有价值的参考是 AudioRouter 的可编译处理图与时钟处理、EasyEffects 的效果链与预设、Equalizer APO 的设备级滤波、MicDeck 的原生进程与驱动结构，以及 VCClient 的分块声音转换。宽松许可的产品主线优先评估 RNNoise 原库、MicDeck 中确认授权清楚的独立部分和另行核对的宽松许可组件。

| 项目 | 快照或版本 | 源码观察 | 对 Resonvella 的采用建议 |
| --- | --- | --- | --- |
| AudioRouter | `8794a7968868`，体验包 0.0.28 | Rust workspace 分离领域、控制、协议、引擎、Windows 适配、录音、插件和驱动辅助模块 | 参考模块边界、图校验、时钟与恢复设计；GPL-3.0-only 主程序实现不进入宽松许可核心 |
| Equalizer APO | 1.4.2 | C++ 滤波工厂、设备上下文、配置切换与系统效果接入 | 参考滤波能力和配置可解释性；首版不采用其 APO 注入方式及源码 |
| Peace | 1.6.9.11 | AutoIt 控制界面管理 Equalizer APO 配置 | 参考预设、快捷操作、基础／高级分层；自主实现界面和配置模型 |
| MicDeck | `4ec7e53c0ac3`，体验包 3.0.1 | C++ 原生引擎、共享内存桥、Rust 音效封装和自研 WaveRT 驱动 | 拆分评估原生部件；驱动是候选参考，不能作为现成发布级驱动 |
| VCClient | `d8ef15799470` | Python 声音转换编排、分块缓存、上下文、拼接和多模型支持 | 参考转换流水线；先在独立实验适配器中验证，产品只纳入完成授权审阅的模型链 |
| EasyEffects | `8ff3695a9d4f` | C++／Qt 与 PipeWire 的效果链、输入输出流管理、各效果预设 | 参考产品能力与效果组织；Linux 适配属于后续平台任务 |
| Noise Suppression for Voice | `9c4e5c28d895`，体验包 1.22 | 将 RNNoise 封装为插件，处理任意主机块长、语音活动阈值和缓冲 | 插件可供本地比较；产品内重新封装 BSD 许可的 RNNoise 原库 |
| RNNoise | `70f1d256acd4`，另存 0.2 发布包 | C 接口、降噪状态与帧处理函数，BSD 三条款许可 | 优先进行直接集成原型，确认模型文件、采样约定与实际延迟 |

## AudioRouter：架构参考价值最高，主程序授权与发布驱动需要分开看

`Cargo.toml` 第 1—11 行给出了模块化 workspace 与 `GPL-3.0-only` 许可。`crates/engine/src/lib.rs` 第 1—46 行描述预分配的处理与队列边界；`crates/windows-audio/src/drift.rs` 第 1—30 行明确处理不同设备时钟的偏差，并采用队列深度和插帧／缩帧策略。`latency_compensation.rs` 将路径延迟补偿独立组织。证据：AR01—AR04。

源码中的时钟方案说明，“设备都配置为 48 kHz”不能代替长期时钟同步。Resonvella 应独立实现设备适配与漂移控制，同时记录队列深度和修正量，避免跨设备长期运行时缓冲持续增减。该结论是工程设计判断，不是对本机稳定性的测量。

`drivers/audiorouter-virtual/README.md` 第 1—30 行将驱动明确定义为 Microsoft 音频示例派生的原型；文件后部仍列生产签名、干净系统验证和加载后的生命周期工作。主程序发布页存在可用安装包，并不等于该驱动已随包完成发布。驱动目录的 MS-PL 文件与主程序 GPL 许可分别审阅。证据：AR05，以及该驱动 README 的 Current limits 段。

采用方式为参考能力与边界、自主实现宽松许可核心。不能直接复制其 Rust 音频引擎、DSP 实现或 React 界面后再给整个产品改标 MIT。插件隔离与网络控制是有价值的进阶能力，首版不必完整复制其功能面。

## Equalizer APO：设备级处理能力成熟，接入方式与新产品目标有差异

`FilterEngine.cpp` 第 78—102 行注册了设备、条件、表达式、通道、均衡、增益、延迟、卷积和插件等滤波工厂；第 147—162 行包含配置切换的过渡长度。代码说明其核心价值是系统效果链中的滤波处理，而不是独立提供任意应用可选择的新麦克风端点。证据：EQ01—EQ02。

其源码许可头允许 GPL 第 2 版或之后版本。首版应以自有虚拟端点加用户态处理引擎实现可观察的声音链路，避免同时增加 APO 安装、已有设备驱动配置和虚拟声卡三套生命周期。未来如有系统级透明处理需求，再单独评估 APO 后端。证据：EQ03；平台职责见 [Microsoft 低延迟音频说明](https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/low-latency-audio)。

## Peace：控制界面与配置管理参考

源码包主程序实际为 `Peace/Peace.au3`，文件第 9—16 行的产品版本为 1.6.9.11；第 417—423 行定义 `config.txt` 等配置状态。Peace 为 Equalizer APO 提供更易用的控制层，不是第二个独立音频处理引擎。证据：PE01—PE02。

Resonvella 采用“少量直观音色控制＋可展开的精确参数”、场景预设和快捷键等产品思想，自主设计统一会话模型。无需把 AutoIt 界面嵌进新程序，也不让用户同时维护两套配置文件。官方项目页列 GPLv2，附带库和资源仍有各自条款。

## MicDeck：最接近完整 Windows 路径，但驱动证据存在明确缺口

`native-audio/README.md` 描述 UI、Rust 桌面壳、共享内存桥和 C++ 原生引擎的分工，包含 48 kHz、事件驱动采集／播放和状态计数。该快照还描述引擎依赖 UI 心跳而退出。Resonvella 借鉴原生数据路径，但选择“窗口关闭后继续处理、明确退出才结束”的生命周期，使语音会话不受窗口崩溃影响。证据：MD05。

`native-audio/dsp/src/lib.rs` 第 4—98 行以 480 个采样点组成 48 kHz 的 10 ms 处理帧，并在归一化浮点与 32768 幅度约定之间转换。`Cargo.toml` 的依赖为 `aec3` 和 `nnnoiseless`，不能仅凭 MicDeck 根目录 MIT 许可判定整条音效依赖链都能直接采用。证据：MD04、MD06。

驱动 `virtual_cable.cpp` 第 42—89 行把播放侧数据写入流水线，再从录音侧读取，是虚拟音频线的传输结构；它并未自动实现 Resonvella 所需的独立桌面输入、处理后的麦克风输出与多总线路由策略。Resonvella 需要独立定义双向用户态桥，或采用两个隔离的虚拟音频线；不能把一个简单播放→录音直通环误当作完整调音台。证据：MD03。

更关键的是 `VALIDATION_V3.json` 自报 `windows_wdk_build_performed_here=false`、`windows_e2e_performed_here=false`、`production_ready=false`。这些字段描述上游记录中的环境；本机虽然是 Windows，也没有因此补上验证。`docs/KNOWN_GAPS.md` 继续列出 WDK 接口、描述符、PnP 和签名工作。证据：MD01—MD02。

结论为保留 MicDeck 作为 MIT 候选和验证夹具参考，先做独立驱动构建与加载原型，再决定是否继承其内核代码。预案以 Microsoft 官方示例为基线，单独保留派生文件的 MS-PL 授权。

## VCClient：有真实的转换编排实现，模型链需要单独评估

`server/voice_changer/RVC/RVC.py` 第 85—140 行实际构造历史音频、特征和音高缓存，转换长度包含当前块、交叉淡化、拼接搜索与额外上下文。该实现说明实时模型转换的延迟由整条处理链决定，不能用单次推理耗时作为端到端延迟。证据：VC01。

`VoiceChanger.py` 的异常分支可能返回短静音数组；Resonvella 的适配器必须重新约束固定输出长度、时间戳和丢帧行为，不能原样沿用网络／实验接口当作实时引擎接口。该观察并非断言全部模型或版本都有相同行为。证据：VC02。

根目录含 MIT 声明，而 `LICENSE-NOTICE` 对部分声码器与 Beatrice 另列说明。默认分支还保留多套历史模型代码，不能仅根据当前 README 的版本名认定所有内容是最新推理链。产品首选独立模型工作进程和有明确许可的模型包，实验适配器可先比较 Python 路径，正式版再决定是否移植为原生 ONNX 推理。证据：VC03。

## EasyEffects：效果链和产品能力参考，Windows 后端需重建

`src/effects_base.cpp` 第 40—81 行包含降噪、均衡、动态处理、混响、音高等效果模块；`stream_input_effects.cpp` 第 18—37 行直接依赖 PipeWire 链接接口。其输入／输出效果、效果顺序和预设体系值得参考，但不能通过换桌面壳直接获得 Windows 音频后端。证据：EE01—EE02。

主线不直接复用 GPL 效果实现与 Qt／PipeWire 管理层。未来 Linux 适配可以实现同一端点与音频图接口，再判断采用 PipeWire 的方式；保持平台后端独立，并不代表当前架构已经跨平台验证。

## Noise Suppression for Voice 与 RNNoise：区分插件壳和原始算法库

插件封装明确使用 480 点与 48 kHz 的降噪帧，并用缓存适配不同主机块长。`RnNoiseCommonPlugin.cpp` 第 60—99 行还可看到动态容器增长及输出块分配路径，适合作为行为参考，不宜未经审阅就当作严格实时路径的模板。证据：NS01—NS02。

插件根许可为 GPL-3.0；RNNoise 原库 `COPYING` 为 BSD 三条款，两者授权不同。Resonvella 首选原始 C 接口，自主实现预分配帧适配器，初始化时查询 `rnnoise_get_frame_size()`，并对采样率、幅度约定与启停过渡进行单独验证。预训练模型、模型来源和分发文件一并记录。证据：RN01—RN02。

## 本轮验证范围

本轮没有执行下载的二进制、构建上游工程、运行性能测试或加载虚拟音频驱动。源码中的注释和验证 JSON 均按其证据类型记录；它们提供设计依据，不能替代 Resonvella 自己的构建、硬件测试和产品资格验证。
