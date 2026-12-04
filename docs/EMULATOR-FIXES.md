# 模拟器修复与验证边界

这个工程在 Linux x86_64／WSL 的隔离 QEMU 中运行 Sony α7 III（ILCE-7M3）4.04 原厂界面。原厂应用生成拍摄视图、MENU、Fn 和设置对话框；桌面窗口显示原厂绘图结果。取景测试使用合成图卡，用于检查 HUD、输入和设置变化。使用者需自行准备对应的固件输入。 [准备与编译](setup.md) · [固件与源码来源](../SOURCES.md)

## 上游基线 · 2026-11-04

@chocotan 的原始 A7M3 移植用该型号的 Linux 3.0.27 源码重建内核，适配 QEMU `a7m3` 机型及原厂应用启动。基线修复了应用停在空白根视图、UART 控制台过滤输入和 MENU 调度缺失的问题，实测打开拍摄视图及 MENU，并验证确认、返回和重开。图像区映射、整面清屏、原生 RGBA4444 取帧以及 QMP 断线后的关闭处理也已在上游完成。 [原始提交](https://github.com/chocotan/a7m3-qemu/commit/5019327f2773eb4e1dd9138df105823687655e4b) · [上游验收说明](UPSTREAM-2026-11-04.md) · [技术报告](../report/2026-11-04-a7m3-qemu-bringup/README.md)

感谢 @chocotan 的 A7M3、ZV-E10 和 A7C II QEMU 工作；后两者分别提供板级／内核适配及软件绘图参考。感谢 @ma1co 提供 fwtool.py 及宿主工具所使用的 Sony-PMCA-RE。 [ZV-E10 QEMU](https://github.com/chocotan/zve10-qemu) · [A7C II QEMU](https://github.com/chocotan/a7c2-qemu) · [fwtool.py](https://github.com/ma1co/fwtool.py) · [Sony-PMCA-RE](https://github.com/ma1co/Sony-PMCA-RE) · [第三方许可](../THIRD-PARTY.md)

## 后续修复 · 2026-12-03 至 2026-12-04

| 范围 | 实际修复与验证 |
| --- | --- |
| WSL 启动器 | Windows 写入时引入 CRLF，Linux 因而无法执行原本具备执行权限的启动器。修正后保留 LF 和执行权限，并独立核对归档和虚拟卡。 [启动器对照](evidence/native-nested-sweep-v38-ee-c2/independent-verification-c2.json) |
| 桌面输入与画面 | 记录按下、移动和松开，拖远后回到起点仍按拖动处理，避免误提交。在设置回归中独立核对输入回执、原厂模型、原厂新帧与重开后的值。旧 Runtime46 的 Marker 重进曾出现模型已进专页而显示仍停在上一级；匹配预热步骤的未安装对照正常，画面差异原因待查。 [指定场景返回](evidence/pending-date-live-v46/pending-return-acceptance.json) · [原厂重进对照](evidence/stock-prewarm-render-v2/closed-comparison.json) |
| 画质与图像尺寸 | 在 PC 端补齐原厂应用等待的指定 EE4036 设置事务。原厂按键对照确认 JPEG 画质、文件格式、RAW 压缩及 JPEG 图像尺寸 L↔M 可重开读回，并恢复初值。图像尺寸 S 待测。 [画质、格式与压缩](evidence/native-regression-v2/v28-ee4036-v2-stock/run-evidence.json) · [尺寸 L↔M](evidence/native-regression-v2/v28-ee4036-size-v3-stock/terminal-proof.json) |
| 驱动模式 | 以 PC 合成完成模型回应原厂应用的指定 EE401b 事务。原厂按键对照验证指定驱动模式确认、重开读回和单张模式恢复。 [驱动模式原厂对照](evidence/native-regression-v2/v41c-fn-drive/stock-comparator-acceptance.json) |
| Network 返回与 Fn | PC 服务补齐原厂 Network 返回实际使用的 EE4090 模式 0，保留模式 1。相同长菜单历史下，Runtime42 对照与另一 Runtime44 实例均能在返回后首次打开 Fn，已检查的拍摄准备标志保持为 1。 [模拟服务变更](evidence/network-return-backend-v4/root-review.json) · [Runtime42](evidence/root-v42-drive-d-review/acceptance.json) · [Runtime44](evidence/root-v44-drive-d-review/acceptance.json) |
| 日期诊断 | 对指定原厂队列报告做只读采集，完整保留 34,177 字节原始数据并核对 SHA-256。原厂报告为 `BUSY_SNAPSHOT`，队列占用仍未知，日期保存问题尚未解决。 [诊断记录](evidence/stock-prewarm-render-v2/clock-recovery.json) |
| 退出与恢复 | Runtime48 实验实例和原厂对照实例分别回到拍摄视图并单次正常退出，独立核对 viewer、QEMU 和进程终态。 [实验实例](evidence/date-footer-live-v48/closed-proof.json) · [原厂对照实例](evidence/stock-prewarm-render-v2/closed-comparison.json) |

这里的验收范围是隔离 PC 的原厂界面和指定模拟事务。真实传感器、镜头、对焦、拍照录像、成片、实机触摸及持久安装均待独立验证。菜单触摸候选与现场限制见 [2026-12-04 阶段记录](releases/2026-12-04.md)。
