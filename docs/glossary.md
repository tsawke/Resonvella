# 术语与缩写

| 术语 | 英文全称 | 中文名称与本文含义 |
| --- | --- | --- |
| WASAPI | Windows Audio Session API | Windows 音频会话接口，用于采集、播放及回环采集 |
| ASIO | Audio Stream Input/Output | 音频流输入／输出接口，常用于专业音频软硬件；首版不全面接管该路径 |
| UI | User Interface | 用户界面，负责操作与展示，音频样本不经过界面脚本处理 |
| MVP | Minimum Viable Product | 最小可行产品，本文指打通核心流程的首个受限功能版本 |
| WAV | Waveform Audio File Format | 波形音频文件格式，首版录音候选容器 |
| APO | Audio Processing Object | 音频处理对象，运行在 Windows 系统效果基础设施中的处理组件 |
| DSP | Digital Signal Processing | 数字信号处理，包含均衡、动态控制、降噪与音色效果 |
| EQ | Equalizer／Equalization | 均衡器／均衡处理，调整不同频率的增益 |
| AEC | Acoustic Echo Cancellation | 声学回声消除，使用播放参考降低麦克风录入的扬声器回声 |
| AGC | Automatic Gain Control | 自动增益控制，使输入响度或电平趋于目标；需避免泵动和底噪被放大 |
| VAD | Voice Activity Detection | 语音活动检测，判断当前是否有人声；MicDeck VAD 驱动名中的 VAD 是上游产品标识，本文不把它当作该缩写的展开 |
| PCM | Pulse-Code Modulation | 脉冲编码调制，本文指未压缩的采样音频 |
| dB | Decibel | 分贝，对比增益或幅度的对数单位 |
| dBFS | Decibels relative to Full Scale | 相对数字满刻度的分贝；样本峰值上限与真峰值不是同一测量 |
| dBTP | Decibels relative to True Peak | 相对数字满刻度的真峰值分贝，需考虑重建波形的采样间峰值 |
| RMS | Root Mean Square | 均方根，反映一段音频幅度的能量水平 |
| LUFS | Loudness Units relative to Full Scale | 相对满刻度的响度单位，用于感知响度测量；不是采样峰值 |
| F0 | Fundamental Frequency | 基频，通常与感知音高相关；无声及清辅音不应强制推定音高 |
| RVC | Retrieval-based Voice Conversion | 基于检索的声音转换，一类结合模型与检索特征的音色转换方法 |
| ONNX | Open Neural Network Exchange | 开放神经网络交换格式；ONNX Runtime 是执行此类模型的运行时名称 |
| VST | Virtual Studio Technology | 虚拟录音室技术，本文主要指 VST 3 音效插件接口 |
| SDK | Software Development Kit | 软件开发工具包，包含接口、头文件、库或示例 |
| WDK | Windows Driver Kit | Windows 驱动程序开发工具包 |
| WDM | Windows Driver Model | Windows 驱动程序模型，音频驱动相关基础框架 |
| WaveRT | Wave Real Time | 波形实时端口模型，用于 Windows 音频缓冲、时钟与通知 |
| PortCls | Port Class | Windows 音频端口类系统驱动，配合音频微端口实现工作 |
| PnP | Plug and Play | 即插即用，包含设备到达、移除及相关生命周期 |
| KS | Kernel Streaming | 内核流，Windows 多媒体流与属性机制 |
| IOCTL | Input/Output Control | 输入／输出控制请求，常用于驱动与用户态间的控制协议 |
| MMCSS | Multimedia Class Scheduler Service | 多媒体类计划程序服务，为音频等任务管理线程调度优先级 |
| QPC | QueryPerformanceCounter | 高精度性能计数器接口，可作时间戳基准，不替代独立设备时钟 |
| ASRC | Asynchronous Sample Rate Conversion | 异步采样率转换，使不同物理时钟的音频流长期同步 |
| IPC | Inter-Process Communication | 进程间通信，本文区分控制消息与音频共享内存传输 |
| ABI | Application Binary Interface | 应用程序二进制接口，约定不同模块的数据布局与调用边界 |
| SPSC | Single Producer, Single Consumer | 单生产者、单消费者队列，只适用于该并发前提确实成立的边界 |
| DAG | Directed Acyclic Graph | 有向无环图，首版音频路由图的拓扑约束 |
| FFT | Fast Fourier Transform | 快速傅里叶变换，用于频域处理及部分移调算法 |
| PDC | Plugin Delay Compensation | 插件延迟补偿，本文也泛指处理节点之间的路径延迟对齐 |
| AI | Artificial Intelligence | 人工智能，产品中主要指模型驱动的音色转换 |
| CPU／GPU | Central Processing Unit／Graphics Processing Unit | 中央处理器／图形处理器，承担普通运算或模型加速 |
| COM | Component Object Model | 组件对象模型，Windows 部分音频接口采用的对象与线程约定 |
| ACL | Access Control List | 访问控制列表，限定谁能连接本地管道、驱动接口或共享内存 |
| HVCI | Hypervisor-protected Code Integrity | 虚拟机监控程序保护的代码完整性，常与 Windows 内存完整性功能相关 |
| HLK | Hardware Lab Kit | 硬件实验室工具包，用于驱动与硬件兼容性资格测试 |
| WHQL | Windows Hardware Quality Labs | Windows 硬件质量实验室，常用于指代微软驱动兼容性认证／签名体系 |
| EV | Extended Validation | 扩展验证，本文指驱动提交相关的代码签名证书身份要求 |
| GPL | GNU General Public License | GNU 通用公共许可证，属于有条件的 copyleft 许可家族 |
| MIT | Massachusetts Institute of Technology License | 麻省理工学院许可证，宽松软件许可名称 |
| BSD | Berkeley Software Distribution | 伯克利软件发行版，本文的 BSD-3-Clause 指三条款许可 |
| MS-PL | Microsoft Public License | 微软公共许可证，官方 Windows 驱动示例所用许可 |
| SBOM | Software Bill of Materials | 软件物料清单，记录发行版本的组件及版本来源 |
| P50／P95／P99 | 50th／95th／99th Percentile | 第 50／95／99 百分位数，描述典型值与尾部延迟 |
| JSON | JavaScript Object Notation | JavaScript 对象表示法，本文用作配置及控制消息格式 |
| UTF-8 | Unicode Transformation Format, 8-bit | 8 位 Unicode 转换格式，文档及会话文本的编码 |

RNNoise、Tauri、WebView2、Signalsmith、Beatrice 和 Resonvella 是项目或产品名称，不在本文中虚构缩写展开。RVC、F0、VST 3 等名称代表算法／接口类别，不代表所有具体模型和实现具有相同授权。
