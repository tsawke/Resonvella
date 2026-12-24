# Windows 驱动签名流程与 Resonvella 准备情况

核查日期：2026-11-15（Asia/Shanghai）。适用目标是 Resonvella 自有 Windows 11 x64 内核虚拟音频驱动。本文依据 Microsoft 官方文档和证书厂商的当前产品页；区分签名资格、兼容性认证、实际运行验证与本工作区已完成事项。

## 结论与路线

正式面向普通用户发布，应规划 Microsoft 硬件开发者账户、有效的 EV（Extended Validation，扩展验证）代码签名证书、目标系统的兼容性测试和 Microsoft 返回的签名驱动包。仅用自己购买的证书签一下 SYS，不能代替当前 Windows 对新内核驱动的门户签名要求；旧教程中的交叉签名例外不作为本产品发布路线。[Microsoft 驱动签名政策](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/kernel-mode-code-signing-policy--windows-vista-and-later-)

| 路线 | 主要用途 | 测试与系统条件 | 对 Resonvella 的意义 |
| --- | --- | --- | --- |
| 本地测试签名 | 早期内核调试 | 自建测试证书、隔离测试目标及相应启动信任配置 | 用于开发；保留日常工作机当前安全配置 |
| Attestation signing，证明签名 | Microsoft 当前文档明确定位的测试场景 | Hardware 开发者账户及关联 EV，免交完整 HLK 测试结果 | 可评估用于受控验证；不能称为 Windows Certified，也不能面向零售用户发布到 Windows Update |
| Preproduction signing，预生产签名 | 保持 Secure Boot 的受控早期验证 | 测试设备需显式配置信任预生产签名 | 可评估接近正常安全配置的测试；普通零售设备默认不信任 |
| WHCP 正式兼容性路线 | 普通用户发布与可选的 Windows Update 分发 | WHCP（Windows Hardware Compatibility Program，Windows 硬件兼容性计划）及 HLK（Hardware Lab Kit，硬件实验室工具包）对应测试 | 作为自有驱动正式发行目标；测试项由目标版本、设备类型与门户要求决定 |

上述用途以 2026-04-14 更新的 [Microsoft 签名选项](https://learn.microsoft.com/en-us/windows-hardware/drivers/dashboard/driver-signing-offerings) 为准。WHQL（Windows Hardware Quality Labs，Windows 硬件质量实验室）是相关认证语境中的常见名称；EV 证书、Microsoft 签名和通过兼容性测试分别解决发布者身份、Windows 信任与质量证据，三个阶段分别核验。

## 发布主体与账户

Microsoft 注册流程以组织身份为基础：准备 Microsoft Entra ID 组织目录的全局管理员、可验证的法定主体名称与地址、可代表该主体接受协议的联系人、能收外部邮件的联系邮箱，以及 EV 证书。D-U-N-S（Data Universal Numbering System，邓白氏全球编码系统）号码可辅助查询公司信息，官方也提供无该号码时手动填写的流程，不能把它列为绝对必需条件。注册中还需完成企业问卷及账户审批。[官方注册步骤](https://learn.microsoft.com/en-us/windows-hardware/drivers/dashboard/hardware-program-register)

硬件计划自 2025-10-16 起推进强制账户验证，官方公告要求主联系人使用可收发的实名工作邮箱，政府证件姓名与联系人匹配，并在收到身份验证请求后 30 天内完成。账户已买证书仍需通过身份与业务核验，信息变更也可能触发复核。[硬件计划验证公告](https://techcommunity.microsoft.com/blog/hardware-dev-center/action-required-account-verification-for-windows-hardware-program-begins-october/4455452)，[Partner Center 验证说明](https://learn.microsoft.com/en-us/partner-center/enroll/understand-the-verification-process)

当前品牌 Resonvella 本身不能替代合法发布主体。证书厂商 SSL.com 确实列有 Sole Proprietor EV 产品，因此不宜笼统断言个人开发者绝无路径；其产品资格与 Microsoft 对具体国家／地区、账户和业务信息的审核仍需分别确认。在明确主体之前，先确认可接受的材料与门户资格，再决定采购。[厂商个人经营者 EV 页面](https://www.ssl.com/products/software-integrity/code-signing/ev-sole-proprietor/)

## 证书与密钥要求

Hardware 账户必须关联至少一张提交时仍有效的 EV 代码签名证书。Microsoft 允许提交包使用账户已登记的 Authenticode 代码签名证书，并强烈推荐 EV；不能把“账户需要 EV”误写为“每个文件只能用 EV 签名”。当前要求使用 SHA-2；SignTool 的文件摘要参数为 `/fd sha256`。[官方代码签名要求](https://learn.microsoft.com/en-us/windows-hardware/drivers/dashboard/code-signing-reqs)

CA（Certificate Authority，证书颁发机构）会核验申请者身份。私钥应保存在供应商支持的硬件令牌或 HSM（Hardware Security Module，硬件安全模块）／云签名服务中，不把导出 PFX 私钥作为当前采购前提。普通网站证书与代码签名证书是不同产品。以 SSL.com 当前页面为例，单年 EV 证书标价为 349 美元，个人经营者版本为 359 美元；这不包含全部令牌、云签名订阅、税费与测试成本。页面还提示部分令牌选项可能不满足驱动用途，采购前应明确要求支持 Microsoft Hardware 提交。[EV 当前价格与密钥选项](https://www.ssl.com/products/software-integrity/code-signing/ev/)

证书套餐年限与每张证书的有效期分开管理。SSL.com 2026 年更新说明单张代码签名证书改为最多 458 天，多年套餐通过后续重签发履行；本项目应维护到期提醒、门户证书更新与签名时间戳，不能把多年订单理解为一张多年有效证书。[厂商验证与有效期说明](https://www.ssl.com/how-to/validation-process-for-document-signing-code-signing-and-ev-code-signing-certificates/)

## 工程与提交步骤

先在隔离目标验证驱动功能与稳定性，再准备正式的兼容性测试环境。选定支持的 Windows 版本与架构，使用对应 HLK、测试列表和更新过滤条件。虚拟驱动也要根据设备分类运行适用测试，不能预设免测。官方提供控制器虚拟机以简化部署；常规 HLK 客户端要求专用测试机，不能把控制器可虚拟化扩大为全部认证测试都支持虚拟机。[当前 HLK 下载与版本对应](https://learn.microsoft.com/en-us/windows-hardware/test/hlk/)，[HLK 环境要求](https://learn.microsoft.com/en-us/windows-hardware/test/hlk/getstarted/windows-hlk-prerequisites)

内存完整性兼容性应独立验证。HVCI（Hypervisor-protected Code Integrity，虚拟机监控程序保护的代码完整性）要求可执行页与可写页分离等行为；准备 Driver Verifier 的代码完整性检查、内存完整性开启时的功能测试及对应 HLK 项。编译、Inf2Cat 通过和签名通过都不能代替这些运行测试。本轮保持主机启动和安全配置原状。[Microsoft 内存完整性兼容性说明](https://learn.microsoft.com/en-us/windows-hardware/test/hlk/testref/driver-compatibility-with-device-guard)

正式兼容性提交由 HLK Studio 生成并签署测试结果包，通常为 `.hlkx`，提交到 Partner Center，处理失败时修复后重提，成功后下载 Microsoft 返回的签名包。发布前在干净目标机复测安装、设备枚举、音频、卸载、升级与故障恢复。Windows Update 的分发配置是后续独立步骤。Microsoft 提交文档给出受人工审查影响的处理时间说明，不应将其当作证书申请、测试返工到产品发布的总工期。[硬件提交说明](https://learn.microsoft.com/en-us/windows-hardware/drivers/dashboard/hardware-submission-create)

Attestation 测试提交通常使用 CAB（Cabinet，微软 Cabinet 压缩归档）封装驱动子目录，包含 SYS 驱动二进制、INF 安装信息、CAT 目录文件和 PDB（Program Database，程序数据库）调试符号。文件放在子目录而非 CAB 根目录；提交包先用已登记证书签名，门户会重新生成签名目录。此测试包不能代替正式 HLK 认证结果包。[官方证明签名打包流程](https://learn.microsoft.com/en-us/windows-hardware/drivers/dashboard/code-signing-attestation)

## 当前项目准备情况

自有驱动已能构建 SYS、PDB，并通过 Inf2Cat。未签名开发包位于 `dist/driver-development/`。新增 `scripts/prepare-driver-submission.ps1` 生成 `build/driver-submission/ResonvellaVad-x64-unsigned.cab`，已检查四个成员位于 `ResonvellaVad/` 子目录；来源与构建日志保存在工作区。该 CAB 是测试提交草稿，尚未签名或上传；没有在本工作区配置 EV 或 Hardware 账户，没有代用户注册、购买证书或接受外部协议。用户已有的证书和组织资产尚未核实。

下一步工程工作是自有驱动隔离加载、回环、停止重启、并发与内存完整性验证；发行准备则需要确定合法发布主体、证书方案及专用认证环境，两条工作可以并行推进。当前 VB-CABLE 仅用于独立安装后的应用链路验证，不进入 Resonvella 发行包，也不替代自有驱动认证。

## 面向个人开发者的补充解释

个人可以独立完成开发与测试。SSL.com 的 Sole Proprietor EV 页面明确宣传无需注册公司，并声称支持个人进入微软硬件开发流程；这是证书厂商的资格描述。微软官方开户页仍按组织、工作账户与业务验证说明，尚未查到对“无营业执照的中国大陆自然人”保证准入的官方条款。采购前应分别确认个人证书签发和微软账户批准，不能将两者合并为同一个结论。

成本示例按 2026-11-15 页面报价：个人 EV 证书 359 美元／年；若另选 SSL.com 入门 EV 云签名年付套餐，服务为 900 美元／年、120 次签名，两者合计 1,259 美元／年。硬件令牌是另一种密钥保管方案，需要确认驱动用途兼容性并单独询价。上述价格未计税费、测试设备、系统授权、主体准备及人工返工，也不代表市场最低报价。[个人证书报价](https://www.ssl.com/products/software-integrity/code-signing/ev-sole-proprietor/)，[云签名报价](https://www.ssl.com/guide/esigner-pricing-for-code-signing/)

签名可理解为“发布者身份证明＋文件防篡改封条”：证书绑定身份与公钥，私钥对文件摘要生成签名，接收端用公钥核验摘要与信任链。Windows 内核驱动再叠加微软签名与系统加载政策。兼容性测试另外验证驱动行为；有签名并不等于软件没有缺陷。同一个已签名发布包可以分发给多个用户，更新签名覆盖的内容后要重新签名。[Microsoft 数字签名原理](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/digital-signatures)

## 具体准入材料与新发现的口径冲突

继续核查时取得 SSL.com 实际链接的 [EV Sole Proprietor Form](https://legal.ssl.com/documents/SSLcom-EV-Sole-Proprietor-Form.pdf)。表格要求有效政府照片证件、金融和非金融辅助证明各一份，并由认可的公证人、律师或注册会计师当面核验并见证声明；材料使用本人法定姓名。中国材料、见证人资格与译本的具体接受规则仍需厂商确认。

SSL.com 个人产品页宣称无需注册组织，但其 [通用验证帮助页](https://www.ssl.com/how-to/validation-process-for-document-signing-code-signing-and-ev-code-signing-certificates/) 又写 EV 仅签发给注册组织，实际表格也仍含 Business Entity 措辞。该帮助页的普通个人清单包括证件正反面和手持证件照片，不能自动视为个人 EV 的全部材料。上述不一致应由厂商提供适用于当前个人产品的正式清单澄清，尤其是中国大陆无商业登记申请人的资格。

微软标准流程分别核验身份、邮箱、业务关联和业务存在性；要求适用的政府证件、工作邮箱、注册商域名资料及商业登记证明等。若使用身份验证凭据流程，还需 Microsoft Authenticator，证件姓名与账户姓名须同语言且匹配。个人身份证如何替代业务登记证明，现有公开流程没有给出明确答案。[微软核验项目](https://learn.microsoft.com/en-us/partner-center/enroll/understand-the-verification-process)，[身份材料与操作要求](https://learn.microsoft.com/en-us/partner-center/enroll/complete-identity-verification)，[可接受的业务与域名证据](https://learn.microsoft.com/en-us/partner-center/enroll/submit-verification-appeal)
