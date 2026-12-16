# 《静默漂移》First Light v95

本仓库归档《静默漂移》Windows 2.5D 日漫开放世界冒险的 **v95 候选包**。完整发行文件保存在本仓库的 [`v95` Release](https://github.com/dongdongxuyang4-wq/SilentDrift-FirstLight-v95/releases/tag/v95)。

`main` 分支根目录保存了与 `SilentDrift-FirstLight-v95-source.zip` 一致的 v95 源码快照，可直接查看、检索和比较。

完整创作历史见 [《静默漂移》创造全史：从一句设想到 First Light v95](./创作过程.md)，也可下载排版后的 [Word 版创造全史](./静默漂移-创造全史-FirstLight-v95.docx)（A4，22 页，含封面、目录、页眉页脚与页码）。

## 版本范围

- 版本：v95
- 范围：`package-only`
- 内部商业发行验收：**81.5 / 112，约 72.8%**
- 建议用途：定向试玩双线主程、岸线回走，以及检查战斗、交互与已知问题。
- 限制：当前仍缺实际目标设备、前台视听和长时性能验证，**不构成正式发行结论**。

## 下载内容

请从 Release 下载：

- `SilentDrift-FirstLight-v95-Windows.zip`：Windows 试玩包，包含 EXE、外置资源和校验文件。
- `SilentDrift-FirstLight-v95-source.zip`：v95 源码包。
- `release-manifest.json`：原始发行清单。
- `SHA256SUMS.txt`：归档文件校验值。

## 已核验的原始文件

| 文件 | 字节数 | SHA-256 |
| --- | ---: | --- |
| `Play/SilentDrift-FirstLight-v95.exe` | 229763584 | `1dbdab24edf323d08b0593d97348956f81e702c71034e130d218c20e272529d3` |
| `SilentDrift-FirstLight-v95-source.zip` | 270329481 | `141fff1f7c6a68ccbd48f8fe84ba2056461131c092930c357d601f6a251457d4` |
| `Play/BorrowedSecond-v2.sdb` | 32373940 | `b5e58ce846cad8d008d038f20e76ce723a09161360e39aa93a35af9dd45ae970` |
| `Play/Unaddressed-v1.sdr` | 12241576 | `23e48a137dc58856b9b39e56c12ad27378229c817c9b58e6edec406c4842454e` |

上传前已逐项核对本地文件大小与 SHA-256，结果均与 `release-manifest.json` 一致。

## 运行

1. 下载并解压 `SilentDrift-FirstLight-v95-Windows.zip`。
2. 进入 `Play` 目录。
3. 运行 `SilentDrift-FirstLight-v95.exe`。

若 Windows 首次运行提示来源验证，请先核对上述 SHA-256，再自行决定是否继续。

## v95 状态摘要

- 岸线回走中原先的跳变与硬裁问题已处理，原有跟随、交互和战斗交还保持，A04 恢复计分。
- 远距补盾提示已能区分自身补盾和靠近补舱；完整冷却后再次补盾的流程仍未走完。
- 渡口铜环仍有槽内悬隙。
- 单机持续运行中，V94 的两处尖峰未重现，但超过 50 毫秒的帧间隔由 36 次增至 69 次。

本仓库默认设为私有，供项目归档与协作使用；如需公开，请先确认源码和游戏资源的发布范围。
