# 开发预览控制协议

版本：1，2026-11-15。当前协议用于桌面 Rust 控制桥与 C++ 引擎之间的私有标准输入／输出。引擎以 `resonvella-engine.exe --serve` 启动，消息为 UTF-8 编码的逐行 JSON（JavaScript Object Notation，JavaScript 对象表示法），即 JSON Lines，每行一个完整请求或响应；虚拟驱动桥和网络接口另行设计。

## 消息和生命周期

请求包含 `id`、`method` 与可选 `params` 对象，成功响应包含相同 `id`、`ok: true` 与 `result`；失败包含 `ok: false` 与 `error`。单行请求上限为 64 KiB。解析和参数校验在控制线程完成，音频线程不等待请求。

```json
{"id":1,"method":"status","params":{}}
{"id":2,"method":"parameters","params":{"warmth_db":2.5,"reverb":0.07}}
{"id":3,"method":"stop","params":{}}
```

状态为 `stopped`、`preparing`、`running` 或 `faulted`。`start` 异步准备设备，调用返回 preparing 不代表准备已成功；随后读取 status 获取结果。设备错误使人声静音并关闭监听，显式 stop 清理线程，之后可以重试。标准输入结束或 shutdown 结束引擎。当前桌面版关闭窗口即发送停止／退出请求，尚无托盘常驻生命周期。

## 命令

| method | params | 返回与约束 |
| --- | --- | --- |
| devices | 空对象 | 当前 active 录音／播放端点列表，包含 id、name、direction、is_default、virtual_peer_id（已知名称配对建议）；不更改系统默认设备 |
| status | 空对象 | 状态、参数、电平、队列计数、伴奏进度及能力标记 |
| parameters | 下表字段的子集 | 全部字段验证成功后发布更新，失败保持原有参数 |
| start | capture_id、render_id、monitor、broadcast_id | 显式指定端点身份；已运行时须先 stop，monitor 缺省 false；broadcast_id 缺省空，设置时必须与 render_id 不同 |
| stop | 空对象 | 停止采集、渲染和伴奏播放，保留人声参数与已加载伴奏 |
| load_music | path | 停止状态下解码本地 WAV，成功后替换伴奏；损坏文件保持原伴奏 |
| music_transport | playing、loop | 播放／暂停及循环策略；非循环播放结束后再次播放从头开始 |
| shutdown | 空对象 | 清理并结束引擎；桌面前端不直接暴露此命令 |

桌面 `engine_request` 仅允许上述前七项，Rust 固定启动同目录引擎，不把用户输入拼接为 shell 命令。当前 UI 的 WAV 文件由明确的本地文件选择对话框选取。

## 参数

| 字段 | 类型和范围 | 缺省值与含义 |
| --- | --- | --- |
| gain_db | 数值 −24…24 | 0，人声处理前增益 |
| warmth_db | 数值 −6…6 | 1.5，180 Hz 峰值均衡 |
| presence_db | 数值 −6…6 | 2，3.2 kHz 峰值均衡 |
| air_db | 数值 −6…6 | 1，9 kHz 峰值均衡 |
| reverb | 数值 0…0.35 | 0.12，基础混响干湿比 |
| music_db | 数值 −60…0 | −12，伴奏增益 |
| muted | 布尔 | true，人声链末端静音，包含混响尾音；伴奏单独播放 |
| highpass | 布尔 | true，80 Hz 高通 |
| compressor | 布尔 | true，−18 dB 阈值、3:1 压缩 |
| robot | 布尔 | false，70 Hz 环形调制 |
| monitor | 布尔 | false，物理播放端点总监听开关 |
| music_loop | 布尔 | true，伴奏循环 |
| noise_suppression | 布尔 | false，启用 SpeexDSP 环境降噪；需停止音频后切换 |
| noise_suppress_db | 数值 −40…−6 | −18，降噪抑制上限，按整数 dB 设置 |
| pitch_enabled | 布尔 | false，启用移调／共振峰处理；需停止音频后切换 |
| pitch_semitones | 数值 −12…12 | 0，整体移调半音数 |
| formant_semitones | 数值 −6…6 | 0，共振峰塑形半音数 |
| formant_compensation | 布尔 | true，减少移调带来的共振峰偏移 |

未知参数、错误类型和非有限／超范围数值被拒绝。增益和混响量进行逐采样平滑；均衡系数按输出块更新，其过渡音质仍需专项试听。

## 状态解释

`meters.input_db` 为输入采样峰值的衰减显示，`voice_db` 为处理后且执行人声静音后的峰值，`output_db` 为物理监听实际提交的峰值。显示底限为 −120 dBFS，即 Decibels Relative to Full Scale，数字满刻度相对分贝；这不是响度值。监听关闭时 output_db 归底，人声静音时 voice_db 归底。

`sample_rate` 48000 表示引擎流格式；设备硬件的混合格式由 Windows 转换，不应据此宣称硬件本身原生使用 48 kHz。采集／播放缓冲、输入队列、欠载帧、溢出事件、输入不连续、已处理帧数与漂移速率分别报告，均不等于端到端延迟。漂移补偿的 ppm 为 Parts Per Million，百万分比，表示当前读取速率的微小修正。

0.2 的能力表将环境降噪、移调与共振峰设为 true，将自有虚拟驱动、RNNoise 与神经模型变声设为 false。`effect_buffers` 提供固定配置的 noise_samples、pitch_samples 与 combined_samples，供启动前展示缓冲取舍；`metrics.algorithm_latency_samples` 记录实际准备后的算法缓冲，−1 表示尚未准备或配置已改变。`processing_peak_us` 为当前会话输出块处理阶段的耗时峰值，单位微秒，包含渲染缓冲读写而不包含采集事件等待；它不等于完整端到端延迟。

已有系统虚拟线可被枚举为普通端点，它的存在不表示 Resonvella 自有驱动已实现。自然移调／共振峰、按调式自动音高校正与模型音色转换是不同能力；当前提供前者，后两者仍待接入。

## 0.3 发送扩展

新增布尔参数 `broadcast_enabled` 与 `broadcast_music`，默认均为 false。前者控制独立输出，后者控制伴奏是否进入发送。运行中没有发送目标时拒绝开启发送；启动时发送已开启但目标为空、目标不存在或与监听重复也会拒绝。已知配对录音端点被选择为输入时拒绝显式自反馈。

`meters.broadcast_db` 表示发送线程实际提交的峰值。`broadcast` 包含 render_id、state、underrun_frames 和 overflow_frames，发送缺少目标时状态保持 stopped。`capabilities.broadcast_routing` 为 true 表示应用发送功能存在；`virtual_driver` 仍为 false，表明自有驱动尚未加载资格验证。devices 的名称配对建议不证明连接关系。

发送使用独立 WASAPI 线程、固定单生产者／单消费者队列、有界速率修正和线性插值，拒绝超过 100 ms 或旧代次的数据。发送输出失效使整个会话故障并关闭发送、监听及人声。当前处理节奏依赖有效的监听端点，关闭监听仍需选择该端点。实际虚拟麦克风接收、延迟及故障行为需要安装驱动后的回环验证。
