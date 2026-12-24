# 依赖选型与宽松许可路线

用户已确认采用宽松许可证并保留后续商业发布灵活性。下表是工程选型策略与授权核对清单，不构成对全部文件、商标、模型或发行渠道的最终授权结论。具体软件版本、许可证文件、传递依赖与分发文件必须在纳入产品时固定。

## 原则与建议

新写的应用、控制协议和音频核心已采用 MIT。第三方文件保留原许可和版权声明，`references/` 继续单独保留上游许可；直接派生的驱动示例文件保留其要求的许可。0.2 实际接入 SpeexDSP、Signalsmith Stretch／Linear，固定提交、文件摘要及选用后端见 [0.2 开发记录](development-0.2.md)。

主程序默认依赖只接受经核对的宽松许可实现。GPL 参考代码不复制、翻译或改名后放入核心；隔离为进程不会自动改变其授权条件。用户自行安装的插件、模型的载入能力也不等于产品可以打包再分发这些内容。

## 候选与边界

| 部件 | 推荐候选 | 已查到的许可线索 | 采用边界与需要补齐的证据 |
| --- | --- | --- | --- |
| 桌面壳 | Tauri 2，薄 Rust 适配层 | 上游提供 MIT／Apache 双许可；本轮读取 MIT 文件 | 固定版本，检查应用实际用到的插件、WebView2 分发方式和前端依赖 |
| 原生引擎 | 自主 C++20 实现 | 新写代码建议 MIT | 基础增益、均衡、路由、动态处理和恢复逻辑自主实现；不移植 GPL DSP |
| 环境降噪 | SpeexDSP 预处理 | BSD-3-Clause | 0.2 已接入，不依赖模型包；选用内置 KISS FFT，保留各源文件原作者声明 |
| 神经降噪候选 | RNNoise 原库 | 本地 `COPYING` 为 BSD-3-Clause，独立模型包条款仍有上游待澄清事项 | 当前不纳入构建或发行物，代码和模型授权分别审查 |
| 重采样 | SpeexDSP resampler 候选 | 上游 COPYING 的 BSD 三条款文本 | 固定实际使用文件及构建选项，验证分数采样率更新是否满足漂移控制；必要时在非实时线程重建状态 |
| 移调／共振峰 | Signalsmith Stretch 候选 | 上游为 MIT，支持移调及共振峰补偿 API | 同时审阅 Signalsmith Linear 和选择的 FFT 后端；报告真实算法延迟，质量不足时保留替换接口 |
| 模型运行时 | ONNX Runtime 候选 | 上游 LICENSE 为 MIT | CPU 作为可运行后端基线，图形加速包按实际支持与许可选择；不等于已确定模型可发布 |
| 模型转换编排 | VCClient 中经审阅的文件／自主适配器 | 根目录含 MIT，但有单独模型与声码器声明 | 逐文件检查，固定依赖闭包；实验进程与正式原生后端分开标记 |
| 虚拟驱动 | Microsoft 官方音频示例基线；MicDeck 部分代码候选 | 官方示例 MS-PL；MicDeck 自有驱动文件声明 MIT | 优先核查来源、构建和运行资格；禁止复制 AudioRouter 自有 GPL 扩展；派生 MS-PL 文件单独保留许可 |
| 第三方效果扩展 | 新版 MIT 许可的 VST 3 SDK | Steinberg 官方现行许可为 MIT | 固定实际 MIT 版本；旧 SDK 不按新许可倒推；插件自身授权和商标使用分别核对 |
| 录音 | 自主 WAV 写入，后续使用经审阅编码库 | 由实际实现决定 | 首版只承诺 WAV；压缩格式、专利与具体发行组件待需求明确后加入 |

相关一手来源：[Tauri MIT 文件](https://raw.githubusercontent.com/tauri-apps/tauri/dev/LICENSE-MIT)、[SpeexDSP COPYING](https://raw.githubusercontent.com/xiph/speexdsp/master/COPYING)、[Signalsmith Stretch](https://github.com/Signalsmith-Audio/signalsmith-stretch)、[ONNX Runtime LICENSE](https://github.com/microsoft/onnxruntime/blob/main/LICENSE)、[Microsoft 驱动示例许可](https://raw.githubusercontent.com/microsoft/Windows-driver-samples/main/LICENSE)、[Steinberg VST 许可说明](https://www.steinberg.net/developers/vstsdk/)。检索日期均为 2026-11-13。以上动态分支只用于本轮调研，真正集成时必须改为固定提交和文件校验值。

## 已下载但不进入默认产品的实现

| 项目或实现 | 处理方式 |
| --- | --- |
| AudioRouter GPL-3.0-only 主程序、引擎与 DSP | 保留本地参考；自主实现产品核心 |
| Equalizer APO GPL-2.0-or-later | 保留对照测试与架构参考；不作为必装组件或链接库 |
| Peace GPLv2 项目 | 参考操作习惯和配置体验；自主实现界面与会话模型 |
| EasyEffects GPL-3.0-or-later | 参考效果链和预设能力；不移植其实现到宽松许可核心 |
| Noise Suppression for Voice GPL 插件 | 可供开发比较；产品使用 RNNoise 原库封装 |
| JUCE 的 GPL／商业许可路径、其他不满足选定策略的版本 | 不作为首选产品框架；如日后确需采用，单独评估商业授权和成本 |
| VB-CABLE、Voicemeeter | 可由测试人员自行提供作外部端点测试；专有组件不打包到开源参考或产品安装包 |

## 模型包是独立供应链

每个模型包必须包含代码运行许可、模型权重许可、训练／基础模型来源、说话人授权范围、商业用途与再分发条款、输入输出格式及校验值。缺失字段时可以保留为实验导入材料，但不能作为可分发的默认模型。Beatrice、预训练内容编码器、音高提取器和声码器分别检查，不能仅凭 VCClient 的 MIT 根许可推断整个链路。

插件或模型进程提供故障边界，而不是完整安全沙箱。需要把可信来源、文件校验、有限资源、导入确认和最小权限结合起来；正式模型导入优先选择无任意 Python 代码加载的受限格式，禁用未审阅的自定义算子及远端代码执行路径。

## 进入依赖清单的最低记录

每项依赖登记 `name`、`upstream_url`、固定版本／提交、文件校验值、许可证文件位置、版权声明、传递依赖、构建选项、发行包中携带的文件和审核状态。输出软件物料清单与第三方声明，并把实际发行内容作为检查对象；本地参考目录不直接进入发行包。

驱动、界面和模型分别有可发布状态。应用程序可以先进入无自有驱动的开发预览，但只有虚拟设备和兼容性验证完成后，才把对应构建称为完整虚拟调音台。
