# Sony α7 III QEMU 实验室

在电脑上的隔离 QEMU 中运行 **Sony ILCE-7M3 4.04 原厂界面**，研究 MENU、Fn、设置事务和实验性触摸输入。这里发布模拟器适配源码、验证记录，以及 2026-12-04 的菜单触摸研究阶段成果。

界面由原厂应用生成，桌面窗口显示其绘图结果；取景区域使用合成测试图卡。项目目前适合开发与复现，真实 CMOS、镜头、对焦、拍照录像和成片没有实现，触摸候选也尚未完成真机验收。

**公开下载：[Releases](https://github.com/LUMEN-Commune/a7m3-qemu/releases)**

| 下载 | 内容 |
| --- | --- |
| `a7m3-qemu-lab-2026.12.04-source.zip` | 模拟器基础源码、后续实验适配、构建说明和修复清单 |
| `a7m3-touch-research-2026.12.04-public.zip` | MENU18／Fn36／Runtime48 研究源码、选定测试源码和脱敏阶段证据；不含可刷写安装包 |
| `SHA256SUMS` | 发布附件校验值 |

Sony 原厂更新包、解包程序和资源、回滚库、虚拟卡、私人设备记录不随公开包分发；使用者需自行准备匹配的固件输入。

## 模拟器修复了哪些

在保留上游 A7M3 启动与原厂 UI 移植工作的基础上，后续工作集中在：

- **输入行为**：记录完整按下、移动和松开过程，避免拖远再返回起点被误认为点击；核对原厂按键与 UI 线程处理结果。
- **显示与取帧**：保留原厂渲染，核对图像区、清屏、原生像素快照及新帧摘要，区分输入回执、内部模型和真正显示出来的画面。
- **PC 服务事务**：为已验证的画质／文件格式、部分 Drive 模式和 Network 返回路径补齐限定模拟事务；修复了特定长菜单路径返回后首次 Fn 无法打开的 PC 后端问题。
- **运行与关闭**：修复启动器换行／执行属性问题，隔离每次运行的镜像与虚拟卡；核对正常退出和进程终态。

详细触发条件、版本和验证范围见 [模拟器修复与限制](docs/EMULATOR-FIXES.md)。各项结论针对记录中的固定场景，不表示整个相机硬件已被完整模拟。

## 今天的触摸菜单成果

- MENU18：特定菜单返回状态下，首次触摸重开 Marker Aspect 弹窗已有通过记录。
- Fn36：合并日期按钮字段读取修正及 My Menu 诊断。日期页间隙、外边缘检查通过；本次确认／取消按钮的实测尚未完成。
- My Menu：首次触摸拒绝已定位到错误的直接父级假设。原厂代码显示中间父对象，修复候选尚未完成。
- PP 深层页：已保存原厂按键、状态和行结构研究；深层触摸与滑动尚未完成。

历史主菜单扫描覆盖 38 页、192 个行位置，其中包含失败、条件限制和未执行项。不同版本的通过记录不能合并宣称“全菜单已通过”。详情见 [2026-12-04 阶段报告](docs/releases/2026-12-04.md)。

## 构建与使用

面向 Linux x86_64／WSL。上游基础运行环境的准备流程见 [构建文档](docs/setup.md)，新增实验适配的输入与复现范围见 [实验室说明](docs/LAB-BUILD.md)。

```bash
git clone https://github.com/LUMEN-Commune/a7m3-qemu.git
cd a7m3-qemu
# 先按 docs/setup.md 准备依赖、匹配固件和编译产物
./start.sh
```

`start.sh` 是继承的基础入口。后续实验使用的配置和源码在实验室说明中单独列出；直接启动基础入口不代表已启用全部候选改动。

## 感谢原作者

特别感谢 **[@chocotan](https://github.com/chocotan)**：本仓库直接基于 [a7m3-qemu](https://github.com/chocotan/a7m3-qemu) 的原始移植，并继承其对 [zve10-qemu](https://github.com/chocotan/zve10-qemu) 和 [a7c2-qemu](https://github.com/chocotan/a7c2-qemu) 的参考。上游贡献包括 A7M3 板级／内核适配、原厂应用启动及软件绘图基础；这些不是本分支从零完成的工作。

感谢 **[@ma1co](https://github.com/ma1co)** 的 [fwtool.py](https://github.com/ma1co/fwtool.py) 与 [Sony-PMCA-RE](https://github.com/ma1co/Sony-PMCA-RE)，以及 Sony OSS、QEMU、Bootlin 和各依赖项目的贡献者。完整来源和许可证见 [SOURCES.md](SOURCES.md) 与 [THIRD-PARTY.md](THIRD-PARTY.md)。

本分支由 **LUMEN-Commune** 整理维护，开发过程中使用 Codex 辅助实现、分析与文档整理。公开结论以对应版本的验证记录为依据。原始移植说明保存在 [上游 2026-11-04 文档](docs/UPSTREAM-2026-11-04.md)。
