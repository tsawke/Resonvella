# 第三方组件

Resonvella 自有实现使用根目录 MIT 许可证。`references/` 保留原始研究快照，构建使用单独审核并记录来源的依赖目录与驱动派生目录。原始参考快照不直接参与构建。

| 组件 | 用途 | 授权与记录 |
| --- | --- | --- |
| nlohmann/json 3.12.0 | 原生引擎控制消息解析 | MIT，原始头文件和许可证位于 `third_party/nlohmann_json/`，下载摘要位于同目录 `provenance.json` |
| React、Vite、TypeScript | 控制界面和构建 | MIT；确切版本见 `apps/desktop/package-lock.json` |
| Tauri 2 与 dialog 插件 | Windows 桌面窗口与伴奏文件选择 | MIT／Apache-2.0；确切版本见 `apps/desktop/src-tauri/Cargo.lock` |
| Manrope 字体 | 自托管英文字体 | SIL Open Font License 1.1，许可证位于 `apps/desktop/public/fonts/OFL.txt` |
| SpeexDSP 1.2.1 | 无模型权重包的环境降噪 | BSD-3-Clause，`third_party/speexdsp/COPYING`；固定提交 `1b28a0f61bc31162979e1f26f3981fc3637095c8` |
| Signalsmith Stretch 1.3.2 | 移调、共振峰塑形与补偿 | MIT，`third_party/signalsmith-stretch/LICENSE.txt`；固定提交 `88061fd4eda56a2353c5d65c74aa3f4ccf76f9da` |
| Signalsmith Linear | Stretch 使用的内置 FFT 与流处理 | MIT，`third_party/signalsmith-linear/LICENSE.txt`；固定提交 `7bb1c8f36794d6980080ce817c91f8da8fe56a66` |

传递依赖以锁文件和各软件包 LICENSE 为准；发行前生成完整依赖清单。当前构建未链接参考目录中的 GPL 实现、模型文件或虚拟驱动。

原生构建只选择 SpeexDSP 的预处理、滤波器组、残余回声依赖及自带 KISS FFT；没有把回声消除作为产品能力启用。Signalsmith 使用自身 MIT FFT 后端，不开启 Accelerate／IPP／PFFFT 等可选后端。原始源码保持不变，SHA-256 文件清单位于各目录 `provenance.json`。发行物中的 `licenses/speexdsp/source-notices.txt` 保留所收集的源文件版权与许可头，包括 KISS FFT 的原作者声明。

新版 RNNoise 独立权重包的许可仍有上游未澄清事项，因此当前发行不包含 RNNoise 或其模型权重；工程决策与一手来源见 [0.2 开发记录](docs/development-0.2.md)。

## 独立驱动开发包

`drivers/windows/resonvella-vad/` 派生自 MicDeck 固定提交 `4ec7e53c0ac37291187d92f3d75bf88af469895c`，遵循其 MIT 许可证。上游版权与授权完整保存在 `LICENSE.upstream`，源文件摘要和变更见同目录 `provenance.json`。该实现独立编译为未签名驱动开发包 `dist/driver-development/`，不链接到桌面 EXE；后续分发该驱动时须一并保留上游版权与许可。VB-CABLE 是用户可另行安装的专有过渡组件，本轮已按用户授权单独安装用于链路验证，未打包进 Resonvella，许可遵循厂商自己的条款。
