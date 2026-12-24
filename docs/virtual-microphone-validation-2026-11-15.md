# Windows 虚拟麦克风链路验证

日期：2026-11-15。用户已明确批准先单独安装官方 VB-CABLE 验证应用链路，并继续开发自有 Resonvella 驱动。当前会话已完成虚拟端点回环与 OBS 接收；安装器提示重启，尚未执行重启后的复测。

## 安装与主机状态

官方 Pack46 下载原包、解压文件、散列和签名记录保存在 `work/third-party/VB-CABLE-Pack46/`。安装器签名有效，Windows 10/11 目录文件由 Microsoft 签名。系统实际列出的驱动为 VB-Audio Virtual Cable 3.5.2.0，签名者 Microsoft Windows Hardware Compatibility Publisher，安装信息为 oem194.inf。用户确认安装完成并提示重启；本轮没有重启系统，也没有安装自有未签名驱动。[官方安装说明](https://vb-audio.com/Cable/)

安装后出现 CABLE Input、CABLE Output 和额外的 16 声道播放端点。当前验证选择普通 CABLE Input／CABLE Output 配对。安装过程把默认录音设备切至 CABLE Output，随后恢复为安装前唯一活动的 Realtek 麦克风，耳机默认保持 MOMENTUM 4。恢复记录位于 `work/verification/phase4/default-restoration.json`，实际桌面报告再次确认了物理麦克风默认。

此前只据配置注册表记录内存完整性开关；本轮进一步读取 Win32_DeviceGuard，未报告代码 2 的内存完整性服务正在运行，Secure Boot 配置值为 0。因此本轮结果不能称为 Secure Boot／内存完整性实际开启条件下的兼容性验证。安全策略保持原状。

## 实际验证

原生捕获探针只读取已识别的虚拟录音端点，在内存中计算峰值、均方根及 440 Hz 分量，输出统计 JSON。保存的 WAV 是生成的 440 Hz 合成测试音，没有保存真实麦克风录音。

| 检查 | 实际结果 |
| --- | --- |
| 发送开启、耳机监听关闭 | CABLE Output 收到合成音，均方根约 0.03455 |
| 关闭直播发送 | CABLE Output 均方根归零 |
| 人声静音、排除伴奏 | CABLE Output 均方根归零 |
| 重新包含伴奏 | 均方根约 0.03551，信号恢复 |
| 真实麦克风处理链 | 降噪、均衡、压缩、混响启用，虚拟捕获端观察到非零信号；耳机输出保持静音 |
| OBS 32.1.2 接收 | 独立便携配置的输入源绑定 CABLE Output；发送开关对应非零／零／非零电平 |
| OBS 接收真实处理后麦克风 | 43 次输入电平事件，最高均方根约 0.00401；处理及发送电平非零 |
| 桌面设置恢复 | 物理麦克风、耳机和 CABLE Input 已保存，重载后保持；默认英文、人声静音、监听和发送关闭 |

OBS 测试只使用项目内复制的程序与独立配置，没有更改用户原有 OBS 配置，没有录音、推流或开启虚拟摄像头。该结果证明当前会话的设备和软件接收链路，音质、延迟、长时运行、睡眠恢复和生产资格仍需专项验证。

## 使用与复测

打开 `dist/windows/Resonvella.exe`，设备选择已保存。点击 Start audio，按需解除 Voice muted 并开启 Broadcast send。直播软件选择 **CABLE Output (VB-Audio Virtual Cable)** 作为音频输入；Include music 决定是否包含伴奏，耳机监听独立控制。关闭本开发版会停止音频。

先保存其他工作，按官方安装器要求手动重启 Windows。重启后可运行：

```powershell
pwsh -NoProfile -File ./scripts/verify-after-reboot.ps1
```

该脚本会确认启动时间晚于安装开始，重新执行虚拟录音与 OBS 检查，并保存 `work/verification/phase4/post-reboot-report.json`。它不重启系统、不更改安全配置、不开始录音或推流。当前原始证据为同目录 `installation-state.json`、`virtual-route-report.json`、`obs-route-report.json`、`desktop-cable-report.json` 和 `resonvella-cable-ready.png`。
