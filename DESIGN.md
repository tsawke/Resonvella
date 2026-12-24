---
name: Resonvella
description: "演出场刊与排练笔记秩序中的本地声音工作台"
colors:
  accent: "#a64c32"
  accent-hover: "#8e3f2a"
  accent-text: "#fff7ef"
  violet: "#625482"
  green: "#346a57"
  background: "#f5f2ec"
  paper: "#fffdf9"
  ink: "#302c39"
  plum: "#302c39"
  muted: "#706b74"
  line: "#e0dbd3"
  device-ground: "#eee9e1"
  secondary-ground: "#ebe5dc"
  secondary-hover: "#dfd5c7"
  selected-ground: "#f6e9e0"
  selected-border: "#b67155"
  selected-ink: "#8d432c"
  nav-active: "#f1ded1"
  nav-active-ink: "#4e342e"
  nav-text: "#cfc4d0"
  stop-ground: "#eedbd3"
  stop-ink: "#8b3d2b"
typography:
  display:
    fontFamily: "Manrope, \"Microsoft YaHei UI\", \"Microsoft YaHei\", sans-serif"
    fontSize: "27px"
    fontWeight: 750
    lineHeight: 1.3
    letterSpacing: "-0.025em"
  headline:
    fontFamily: "Manrope, \"Microsoft YaHei UI\", \"Microsoft YaHei\", sans-serif"
    fontSize: "16px"
    fontWeight: 750
    lineHeight: 1.4
    letterSpacing: "-0.015em"
  body:
    fontFamily: "Manrope, \"Microsoft YaHei UI\", \"Microsoft YaHei\", sans-serif"
    fontSize: "14px"
    fontWeight: 400
  title:
    fontFamily: "Manrope, \"Microsoft YaHei UI\", \"Microsoft YaHei\", sans-serif"
    fontSize: "13px"
    fontWeight: 650
  label:
    fontFamily: "Manrope, \"Microsoft YaHei UI\", \"Microsoft YaHei\", sans-serif"
    fontSize: "12px"
    fontWeight: 650
  detail:
    fontFamily: "Manrope, \"Microsoft YaHei UI\", \"Microsoft YaHei\", sans-serif"
    fontSize: "11px"
    fontWeight: 400
  micro:
    fontFamily: "Manrope, \"Microsoft YaHei UI\", \"Microsoft YaHei\", sans-serif"
    fontSize: "10px"
    fontWeight: 400
  readout:
    fontFamily: "Manrope, \"Microsoft YaHei UI\", \"Microsoft YaHei\", sans-serif"
    fontSize: "20px"
    fontWeight: 600
    letterSpacing: "-0.025em"
rounded:
  panel: "12px"
  control: "7px"
  navigation: "8px"
  channel: "5px"
  listen: "6px"
  switch: "9px"
  track: "3px"
spacing:
  tight: "8px"
  compact: "12px"
  related: "16px"
  group: "20px"
  gutter: "22px"
  panel: "24px"
  detail: "28px"
  wide: "30px"
  main-x: "36px"
  main-y: "35px"
components:
  button-primary:
    backgroundColor: "{colors.accent}"
    textColor: "{colors.accent-text}"
    typography: "{typography.label}"
    rounded: "{rounded.control}"
    padding: "9px 15px"
  button-primary-hover:
    backgroundColor: "{colors.accent-hover}"
  button-secondary:
    backgroundColor: "{colors.secondary-ground}"
    textColor: "{colors.ink}"
    typography: "{typography.label}"
    rounded: "{rounded.control}"
    padding: "9px 15px"
  button-secondary-hover:
    backgroundColor: "{colors.secondary-hover}"
  button-stop:
    backgroundColor: "{colors.stop-ground}"
    textColor: "{colors.stop-ink}"
    typography: "{typography.label}"
    rounded: "{rounded.control}"
    padding: "9px 15px"
  button-text:
    backgroundColor: "transparent"
    textColor: "{colors.accent}"
    typography: "{typography.detail}"
    padding: "4px 0"
  panel:
    backgroundColor: "{colors.paper}"
    textColor: "{colors.ink}"
    rounded: "{rounded.panel}"
    padding: "{spacing.panel}"
  nav-item:
    backgroundColor: "transparent"
    textColor: "{colors.nav-text}"
    rounded: "{rounded.navigation}"
    padding: "14px 15px"
  nav-item-active:
    backgroundColor: "{colors.nav-active}"
    textColor: "{colors.nav-active-ink}"
  preset:
    backgroundColor: "transparent"
    textColor: "{colors.ink}"
    rounded: "{rounded.control}"
    padding: "12px 11px"
  preset-selected:
    backgroundColor: "{colors.selected-ground}"
    textColor: "{colors.selected-ink}"
  device-select:
    backgroundColor: "transparent"
    textColor: "{colors.ink}"
    padding: "6px 22px 6px 0"
  listen-button:
    backgroundColor: "{colors.device-ground}"
    textColor: "{colors.ink}"
    rounded: "{rounded.listen}"
    padding: "9px 11px"
---

# Design System: Resonvella

## Overview

**Creative North Star: "演出场刊与排练笔记"**

暖纸色工作区承载声音参数，深梅色导航形成稳定的阅读起点；陶土色用于主要操作，紫色用于参数调整，绿色表达实际运行与电平。这套系统把演出场刊的层级与排练笔记的紧凑秩序落在标准工作软件控件上，让直播与演唱中的设备选择、人声塑形和伴奏平衡保持可辨认的操作顺序。

本记录于 2026-11-15 从已实现的 React 界面、样式和桌面／浏览器截图提取，延续现有 DESIGN.md 的配色、字体和密度。方向契约为实现后补录；界面由代码直接构建，没有已批准的位图效果图或 QUALITY BAR 图片。0.3 在既有人声处理与混音结构中增加独立虚拟麦克风发送区，并提供默认英文与持久化中文切换。截图中的本机尚未安装支持的虚拟端点，自有驱动仍未签名、安装或完成端到端验证；发送控件的存在与实际可用状态分别记录。

**Key Characteristics:**

- 暖纸底色与深梅导航构成稳定的工作界面。
- 陶土操作、紫色参数、绿色运行各有明确职责。
- 紧凑双语标签配合等宽数字读数与细线分隔。
- 标准输入控件、可见键盘焦点和真实信号状态共同组织操作。

## Colors

配色取自现有实现中的暖纸、深梅、陶土、柔紫与沉绿；规范值以上方 frontmatter 为准，组件中的单次状态色按源代码保存。

### Primary

陶土操作色（`accent`）用于启动、保存等主动动作，悬停使用较深的 `accent-hover`；`accent-text` 保持主按钮的暖浅色文字。

### Secondary

柔紫参数色（`violet`）用于推子、滑块、开关、相关图标及键盘焦点，连起可调参数与当前输入位置。

### Tertiary

沉绿运行色（`green`）用于引擎运行标记和主电平；设备已连接、引擎正在运行、监听已开启分别保留自己的文字说明。

### Neutral

暖纸工作底（`background`）、纸面区域（`paper`）和设备底（`device-ground`）形成三层轻微色差。墨色（`ink`）用于正文，同值深梅色（`plum`）用于导航背景；灰紫次级文字（`muted`）用于解释、单位与推子刻度，浅暖分隔色（`line`）用于区域边界。次级按钮、预设选中、当前导航和停止动作分别保留 frontmatter 中对应的状态色。

**The Role Before Accent Rule.** 陶土色承载主要操作，紫色承载可调整参数，绿色承载运行与信号反馈；新增状态沿用这些职责。

## Typography

**Display Font:** 自托管 Manrope，可变字重范围（200–800）；中文回退到 Microsoft YaHei UI、Microsoft YaHei 和 sans-serif。

**Body Font:** 与标题共享上述字体栈；基础字号由根元素指定（14 px）。没有另设等宽字体，数值以 `font-variant-numeric: tabular-nums` 对齐。

字体呈现紧凑而清楚的工具感。主页面标题采用 `display`，区域标题采用 `headline`，次级标题采用 `title`；操作与主要参数采用 `label`，说明和单位采用 `detail`／`micro`，混音通道数字采用 `readout`。未在 frontmatter 声明的行高和字距沿用浏览器正常值，避免补造统一排版比例。

窄于或等于移动断点时，页面标题收为（23 px），区域标题收为（15 px）；较宽桌面中的参数主标签增至（13 px）。桌面参数读数（15 px）与窄布局参数读数（13 px）按现有媒体规则切换。界面目前还包含（8–10 px）的辅助标记；这些是当前密度的记录，新增阅读性正文仍应按实际内容选择清楚的字号和对比度。

**The Numeric Alignment Rule.** 音量、参数、时间与诊断读数使用等宽数字，让变化发生在数值而非对齐位置上。

## Layout

桌面由固定深梅导航和可滚动主工作区组成。默认导航宽（206 px），主区对应留出左侧空间，主区最大宽（1800 px）；默认内边距为上（35 px）、左右（36 px）。设备条位于标题之后；工作台和路由页在设备条下保留独立虚拟麦克风发送区。工作台随后采用人声区域与混音区域的双列网格（1.65fr : 1fr，右列最小 300 px），间距引用 `gutter`，主面板内边距引用 `panel`；伴奏区域横跨主内容宽度。

间距是源代码中的局部节奏，包含紧凑控件、关联内容、区域间隔与主区留白；frontmatter 的命名取自这些用途。它们不构成统一倍数刻度。默认人声参数行使用标签、滑轨、右对齐读数三列（123 px / minmax(65 px, 1fr) / 61 px），同一区域中的标签与单位保持一致排列。

响应式断点按实际 CSS 保存于 sidecar：大于或等于（1600 px）增加主区留白与左列比例；小于或等于（1190 px）将导航缩为（180 px）并压缩网格；小于或等于（960 px）将人声和混音堆叠；小于或等于（640 px）将导航改为顶部横排、主区左右留白收为（16 px）。390 px 浏览器预览使用纵向滚动，仍保留双通道混音。原生窗口最小尺寸为（960 × 700 px），是桌面窗口约束，与浏览器窄屏预览分别记录。

顶部语言选择与引擎状态、启动操作共享右侧操作区；操作区允许换行，窄屏语言选择持续可见。小于或等于（640 px）时，预设改为单列横向内容行，名称与说明并列；信号链允许换行，单个节点文字保持完整。发送区仍位于设备条之后、人声和混音之前，内部标签与选择框按窄屏空间缩排。

降噪开关与抑制量在同一行组成关联组；移调与共振峰沿用标签、滑轨、数值三列结构，桌面滑块区域最大宽（790 px）。小于或等于（640 px）时，移调组标题与处理开关、补偿开关与缓冲说明分别纵向排列，保持名称、操作与反馈的阅读顺序。

## Elevation & Depth

工作区主要依靠纸色差、单像素暖色边框和空白建立层次。常驻面板保持平面，滑块手柄使用小幅阴影表达可拖动位置，底部浮动反馈使用扩散阴影脱离工作面；阴影的实际值在 sidecar 的 `shadows` 中保存。

**The Flat Work Surface Rule.** 常驻工作区域依靠底色、细边框和间距区分层级；投影只服务浮动反馈与可拖动的滑块手柄。

状态反馈采用短过渡：按钮颜色（0.16 s）、开关位移（0.15 s）、电平缩放（0.1 s，linear）。电平通过 transform 更新；系统请求减少动态时关闭过渡与动画。除真实信号变化外，空闲界面保持静止。

## Shapes

主要工作区域采用柔和圆角 `panel`，按钮与预设采用 `control`，导航、监听条与通道按钮保留各自较小的源代码圆角。细滑轨与窄电平条采用紧凑端部，开关与手柄采用圆形几何。线性图标由内联 SVG 构成（常规描边 1.7、圆端和圆连接），尺寸依控件为（15–24 px）；品牌标记有独立的矢量路径。

## Components

### Buttons

主要按钮是紧凑而明确的动作面，默认最小高度（38 px），图标与文字间距（8 px），标准内边距和颜色见 `button-primary`。运行后同一位置切换为 `button-stop`。次级按钮使用暖灰底，文字操作保持透明底与陶土文字，并在悬停时显示下划线。移动主要按钮最小高度收为（36 px）；禁用控件透明度为（0.48），同时使用不可用光标。键盘焦点统一为紫色轮廓（2 px）和外偏移（4 px）。

### Inputs / Fields

设备使用原生 select，与可见输入／输出标签一起放在设备条中；选择框保持透明底和无独立边框，连接、运行或等待操作时依据实际可用状态禁用。已选择设备暂不可用时保留该选项并明确提示。参数采用原生 range，横向轨道高度（4 px），紫色已选段、暖灰未选段，手柄有纸色环；每行保留名称、解释、输出值和单位。

开关由真实 checkbox 与视觉轨道组成，轨道尺寸（29 × 17 px），圆形手柄直径（11 px），选中后向右移动（12 px）；焦点显示在视觉轨道上。循环播放仍使用原生小复选框，避免把所有二元选项都变成同一种开关。

降噪抑制量保留原生 select，采用纸色底、暖色细边框、较小圆角（6 px）和紧凑内边距（7 px 8 px）；其外部标签持续可见。移调和共振峰复用既有紫色 range，半音读数包含正负号与单位。

语言选择同样采用纸色底、暖色细边框和原生 select，位于每页顶部，保留可访问名称；其标签在视觉上隐藏，选项自身显示 English 与简体中文。默认最小高度（34 px），窄屏收为（30 px），沿用既有紫色键盘焦点。首次使用默认英文，用户选择单独存入本地，重开界面沿用已存语言；中文与英文共享相同的配色、字体栈和控件结构。

### Cards / Containers

人声、混音、路由与扩展区域使用 `panel` 的纸色、圆角和细边框；混音默认左右内边距为（20 px），细节页内边距为（28 px），均为当前布局变体。预设是可按下的选择按钮，桌面三列等宽排列，移动布局改为单列并将最小高度收为（52 px）；选中后通过暖浅底、陶土边框、较深文字与勾选图标共同表达状态，辅助说明仍使用次级文字色。

### Navigation

桌面导航是固定侧栏中的纵向按钮，未选中使用浅灰紫文字，当前页面使用暖浅底和深棕文字，并带 `aria-current`。悬停背景略微提亮。移动布局转为顶部横排，当前页面底色与主工作底连续；隐藏侧栏说明和版本区，以保留主要导航宽度。

### Processing Groups

降噪与移调的启用开关和各自参数组成可辨认的处理组。准备或运行音频时，两个启用开关通过真实 `disabled` 状态锁定，整行透明度降为（0.5），说明改为“停止音频后切换”；等待操作完成时也保持禁用。已启用处理的抑制量、移调／共振峰数值及音色补偿可继续调整。关闭降噪时禁用抑制量，关闭移调时禁用两条半音滑块及音色补偿；移调滑块的禁用透明度为（0.45）。

移调区的算法缓冲提示与音色补偿并列，使用次级文字和自然换行，窄屏移至其下。数值取自引擎配置所对应的处理组合；诊断页在准备前显示“启动后显示”，准备后显示实际算法样本数换算的毫秒值。说明保留算法缓冲与真实端到端延迟的区别，并提供实时耳返可关闭移调的操作建议。

### Mixer and Signal Chain

双通道混音以相同结构排列人声与伴奏：名称、等宽读数、垂直推子、状态／电平和通道操作。中间细线区分通道，麦克风输入、处理后人声、监听电平三条独立读数及监听按钮位于其下。每条电平保留名称、等宽 dBFS 数值和绿色细轨，分别绑定引擎的输入、人声及输出字段；相邻电平间距为（14 px），窄屏增至（16 px），低于读数下限时显示“−∞”。人声静音与耳机监听使用独立按钮和文字状态；可用性与连接状态由实际引擎决定。

人声区域底部的细线信号链随实际启用状态显示降噪和移调节点，与既有低切／均衡、压缩、混响及人声输出共同说明当前处理路径；其下文字入口显示移调启用状态或半音值，并前往既有变声页。路由页使用同一 SVG 语言和清楚的文字显示声音流向。当前预览已接入环境降噪、移调／共振峰、音色补偿及原有美化、伴奏和机器人效果；自有虚拟音频端点、神经降噪、自动音高校正、模型变声和多总线继续使用明确的开发状态说明。

### Virtual Microphone Send

发送区复用纸面容器、细暖边框和既有开关，默认内边距为（20 px 24 px），窄屏收为（18 px 16 px）。标题与发送开关并列，下方通过细线隔开虚拟线播放端点选择和包含伴奏开关；设备选择框使用既有设备底色与较小圆角（6 px）。发送开关、包含伴奏与耳机监听分别呈现，发送电平复用绿色细轨与等宽读数，桌面最大宽（400 px），绑定独立发送字段。

端点选择只列出已枚举且带配对信息的虚拟播放设备；缺少目标或引擎不可用时，发送开关使用真实禁用状态。没有支持的虚拟设备时，容器内持续显示缺少端点说明和静止电平；有配对建议时显示直播软件应选择的录音设备，并保留名称匹配需回环确认的说明。原生截图中的缺失状态如实保留，既有驱动开发提示继续呈现安装与验证进展。

## Do's and Don'ts

### Do:

- Do 保留暖纸工作区、深梅导航和既有操作／参数／运行配色职责。
- Do 沿用输入标签、数值读数、单位和键盘焦点共同构成的控件结构。
- Do 让电平与运行标记反映实际引擎状态，空闲时保持真实的零信号。
- Do 在窄屏保持设备、独立发送、人声、混音、伴奏的纵向顺序，保留可见语言选择，并明确标注开发中的能力。

### Don't:

- Don't 用装饰性投影替代常驻工作区域的细边框与底色分层。
- Don't 把静音、耳机监听、独立发送和引擎连接合并为一个含混的视觉状态。
- Don't 用随机电平动画、虚构设备或已完成的样式包装尚在开发的能力。
- Don't 用较浅刻度色重新引入已修正的小字号对比度问题。
