# ILCE-7M3 4.04 菜单触摸覆盖对照

## 2026-12-04 20:45 当前结论

完整菜单验收尚未完成。以下为新增的固定实例结果；下文较早记录保留其原版本范围。

- **Peaking／Marker 内部项：** Runtime45 完成六行四向与选项重开；Aspect 后续独立对照完成两次触摸改为 4:3、三次重开保持和恢复 Off。旧摘要差异未复现，仍保留失败记录。六行结果（未公开原始记录：`../categorized-full-v45/root-closed-review.json`）、Aspect 对照（未公开原始记录：`../marker-aspect-compare-v1/closed-comparison.json`）。
- **专页返回后的首次触摸：** Runtime46／MENU18 已在原厂键返回、接收器失活的精确前态下，用一次触摸重开 Aspect Off。该实例另有模型进入子页但画面未刷新的问题；独立未安装对照未复现，原因未确定。[首次触摸验收](../pending-date-live-v46/pending-return-acceptance.json)、画面差异（未公开原始记录：`../pending-date-live-v46/reentry-render-mismatch.json`）。
- **日期页：** Fn31 Cancel 触摸与原厂 Back 行为相符；有效日期下 Confirm 触摸失败。原厂代码分析确认其整字读取错误包含了填充字节，修正候选尚待现场验证。原厂 Enter 后退出重开日期归零是另一项 PC 后端问题。日期关闭核验（未公开原始记录：`../date-clock-backend-v1/root-closed-review-v46.json`）、原厂字段布局（未公开原始记录：`../date-clock-backend-v1/footer-profile-audit/original-render-layout.json`）。
- **My Menu：** Runtime47／Fn32 的 Add 页第二行单次触摸未被组件接管，也未改变画面。Fn35 已完成离线拒绝原因探针，尚无新现场结果；Sort 与内部滑动未通过。失败及正常关闭证据（未公开原始记录：`../mymenu-touch-live-v47/root-closed-review.json`）。
- **PP 深层页：** 已完成原厂键进入、三个位置的原始模型取证和 Off 恢复。十八个嵌入图标的矩形均为零，不能作为触摸区域；实际布局仍在分析，尚无深层触摸通过结论。[原厂对照与关闭](../fn-pp-deep-v33/pp-root-closed-review.json)。

以上私有模拟器均已正常关闭。相机没有加载本轮候选，持久安装未开始；自定义快门音与最终安装器仍未完成。

## 2026-12-04 后续验证补充

以下证据补充原矩阵，原 Runtime32 统计与失败记录保留：

- Runtime44 的 **AF Drive Speed（C2P2R1）** 已在同一实例完成触摸选 0、恢复 1，以及原厂键选 0、恢复 1。每项均经两次独立原生重开帧和各三次被动采样确认；最终恢复原值 1。此结果不解释 Runtime43 的旧失败原因，也不代表所有选项均已通过。见 同实例核验（未公开原始记录：`../menu-options-live-v44/root-verification.json`）。
- Runtime44 的 **Peaking Settings 与 Marker Settings** 已补齐触摸进入、原厂 Back 返回和下一普通行首次触摸重绑。Peaking 返回后打开 Focus Magnifier Time，Marker 返回后打开 Wind Noise Reduction；均未改变子选项。内部子行触摸与滑动仍待验。见 独立验收（未公开原始记录：`../dedicated-return-plan-v1/root-acceptance.json`）。
- Runtime42 的旧 DriveC 后端中，Network 返回后原始准备标志从 1 变为 0，随后 Fn 超时；触摸换类和原厂键翻页两条路径均复现。单纯长时间停留 MENU 的对照 Fn 通过。未安装对照因模型与画面不同步，在 C2P1 边界停止，未取得 Network/Fn 结论。见 原厂键对照（未公开原始记录：`../root-v42-key-network/acceptance.json`）、空菜单等待对照（未公开原始记录：`../root-v42-wait-review/acceptance.json`） 与 未安装边界（未公开原始记录：`../fn-stock-network-v1/BOUNDARY-REPORT.md`）。
- 原厂 Network 返回发送 EE4090 模式 0，DriveC 只接受模式 1。只增加模式 0 的 DriveD 已通过原厂指令、报文边界和主机测试核验。保持相同 Runtime42 组件、32 步操作、22 次点按及约 957 秒后，首次安装后 Fn 正常打开，六个检查点的准备标志均为 1。最新 Runtime44 组件另一个独立实例也完成同路径回归并通过。这支持该已复现路径的 PC 后端原因，不能替代完整菜单或真机验收。见 [Runtime42 独立验收](../root-v42-drive-d-review/acceptance.json)、[Runtime44 独立验收](../root-v44-drive-d-review/acceptance.json) 与 [后端差异复核](../network-return-backend-v4/root-review.json)。
- Marker Center 已完成四向滑动与 Back 后 Off 保持的独立检查；上下移动高亮，左右保持，保存值没有改变。新 Runtime44 的 Peaking Display 已完成四向、Off→On 和首次重开读回。原厂 Back 后行组进入 mode2，第二次触摸重开被前态检查拦截；现已用原厂 Enter 重开并触摸恢复 Off，原始模型和画面均确认 Off／Mid／White，恢复后行组为 mode0。Back 路径缺陷及其余六行仍待修复验证。见 已归档方向结果（未公开原始记录：`../categorized-full-v44/old-runtime44-terminal/acceptance.json`）。

My Menu 新独立 Runtime44 已验证原厂 Add 页上下移动、进入位置选择、确认添加以及退出后 My Menu 1 的单项 File Format 读回；这些是原厂按键基准，尚无内部触摸验收。完整 PC 验收、真机临时加载验收、自定义快门音和最终安装器仍未完成。

原 Runtime32／MENU14 测了 **38 页、192 个主菜单行位置**，其中 151 个观察到原定义结果、30 个失败或未结算、11 个因条件或安全范围留空。后续只对其中 **2 个**原未结算条目补齐了同一行的触摸、子选项读回和返回证据。152 个主菜单方向均已结算，76 次翻页、31 次移动焦点、45 次预期边界无变化。十个早期上滑以实际行框纠正起点后才通过。以上各次使用不同固定私有 PC 病例。Runtime44 的完整主菜单和真机仍无总体验收。 原矩阵（未公开原始记录：`../native-menu-sweep-v32p/MENU-COVERAGE-MATRIX.csv`） · 方向逐项复核（未公开原始记录：`../native-menu-sweep-v32v/MENU-SWIPE-RECONCILIATION.json`）

## 原 30 项逐行对照

下表的代号采用原报告的一基分类、页、行。完整矩阵保留每项最初触点、回退、对应原厂 PNG 和后续证据。警告类别通过实际画面核对，其中 12 项的原厂通用警告中心区域逐像素一致。特定条件只按实际提示归类，保留未确定的外部前提。 逐项来源和 SHA-256（未公开原始记录：`coverage-matrix.json`） · 核验脚本（未公开原始记录：`build_matrix.py`）

| 后续证据 | 数量 | 原行与实际结论 |
| --- | ---: | --- |
| 同行触摸补齐 | 2 | **C1P7R2 Eye Start AF** 在 B2，**C2P2R6 Audio Level Display** 在 C2。每条实际进入、四向、两项重开读回和恢复均通过。C2 的 Back 即时仍 family2，随后独立帧 0045/0046 明确 family1/C2P2 后才继续。两例仍是 Runtime32／MENU14 与 v38-ee V2 后端。 |
| 同一原厂条件复现 | 4 | **C1P3R4 MR Recall、C1P6R2 Center Lock-on AF、C4P1R1 Protect、C4P1R2 Rotate**。原厂 Enter 警告后 Back 也到 Shooting。C1P6R2 的限制项是 Touch Shutter，实际菜单行是 Center Lock-on AF。Playback 两项另有未安装原厂键对照。 同一 u 原键对照（未公开原始记录：`../native-menu-sweep-v32v/REPORT.md`） · 独立无安装对照（未公开原始记录：`../native-menu-stock-o/REPORT.md`） |
| 已明确原厂专页按键行为 | 1 | **C1P11R2 Flash Compensation**。一次原厂 Back 留在 `ViewFlashLevel`，原厂 Enter 确认画面 ±0.0 后退到 Shooting。MENU 入口的触摸调整、确认和恢复仍需同行验证。 |
| 明确的原厂状态条件 | 7 | **C3P1R4 View on TV、C3P2R5 Import Root Certificate、C4P2R1 Copy、C4P4R1 Cont. PB Interval** 提示无卡。**C3P3R1 Bluetooth Remote Control** 提示 Bluetooth 关闭。**C6P1R2 Sort My Menu、C6P1R3 Delete Item** 提示 My Menu 无项目。旧 v9 填充后可触摸打开 Sort，但内部点按和四向未生效。Delete Item 后续删除受原测试范围限制。 旧 v9 My Menu 现场（未公开原始记录：`../date-row-adapter-v1/V9-PP-MYMENU.md`） |
| 通用不可用提示 | 9 | **C4P1R4/R6、C4P2R2/R3/R6、C4P3R2/R3、C5P3R3、C5P6R2**。原厂显示当前功能无效，尚无同项目原厂键对照或经验证的可用前态。 |
| 打开专页，返回或内部仍未结算 | 4 | **C1P13R1 Focus Magnifier、C1P13R6 Peaking Settings、C1P14R2 Face Registration、C2P3R4 Marker Settings**。Focus Magnifier 原厂键 Back 可回 MENU，旧触摸前序不同。Peaking 原厂 Back 画面回 MENU 但接收器仍 inactive。Face Registration 和 Marker 都有真实首帧，尚缺触摸专页和完整返回。 |
| 外部进程未结算 | 1 | **C3P2R4 Edit Device Name** 到达 Wi‑Fi 准备中画面。继续状态和 Cancel 触摸待证。 |
| 无清晰功能结果 | 2 | **C2P9R1 Dial EV Comp** 记录 commit 增量，但原厂画面未变，适用状态未明。**C3P1R2 Save to PC** 只观察到测试图卡及触摸状态失活，业务结果未确认。 |

原 11 个未执行项仍保留在矩阵。包括 FTP 外部服务、网络重置、删除、格式化、文件夹／媒体维护、重置、清洁模式、隐私政策和 My Menu 删除。C6P1R3 的空菜单告警已观察到，删除本身未执行。 原条件与禁止项（未公开原始记录：`coverage-matrix.json`）

## 子弹窗与确认框

| 固定范围 | 实际执行与读回 |
| --- | --- |
| v38-ee A，Runtime32／MENU14，EE V2 | 12 组、48 次滑动。31 项触摸确认已关闭，18 项读回匹配，4 组全部匹配。 A 结果（未公开原始记录：`../native-nested-sweep-v38-ee/coverage-summary.json`） |
| v38-ee B2/B3，同代码和后端、不同私有实例 | 27 个不重复组、108 次滑动，65 项触摸被接受并关闭，60 项即时读回匹配、27 项原值恢复。初次 5 个不匹配的旧记录在下一输入前缺独立帧。随后 Runtime43 单独确认两个 AF Drive Speed 和一个 AF Track Sensitivity 选项稳定不保留。B3 原厂键另有可保留对照，多个版本语义和时序差异仍需区分。 B2/B3 对照（未公开原始记录：`../native-nested-sweep-v38-ee-b3/REPORT.md`） · Runtime43 独立分析（未公开原始记录：`../options-retention-audit-v2/REPORT.md`） |
| v38-ee C2，同代码和后端 | 25 个完成组，100 次滑动符合方向，59 项均匹配并恢复。温度为第 26 个单独条目，早期四向均观察到效果或预期边界、Standard 保留，High 进入确认框后未在本病例确认。 C2 汇总（未公开原始记录：`../native-nested-sweep-v38-ee-c2/coverage-summary-c2.json`） · 温度初始证据（未公开原始记录：`../native-nested-sweep-v38-ee-c2/TEMPERATURE-WARNING.md`） |
| Runtime44／MENU16／Fn30 | 对同一温度条目独立补验确认阶段。7 个错误位置或滑动无动作，Cancel 单次触摸保持 Standard，Confirm 单次触摸保存 High，重开读回 High，最终恢复 Standard。原 A/B/C 通用解析器完成集仍为 64/65 个不重复组，温度由两段不同版本证据覆盖。 [Runtime44 温度确认](../confirm-live-v44/confirmation-acceptance.json) |

Runtime42／MENU15 另有六个分类从 mode2 恢复并成功换类的实测。Runtime43／MENU16、Runtime44 对温度前景的测试证明了这些原厂场景中下层控件未提交。其他原厂警告使用不同视图或原因，仍按实际场景验收。 [六分类独立结果](../header-live-v42/header-acceptance.json)

## Fn 与独立专页

| 功能 | 最新已取证范围 | 仍缺 |
| --- | --- | --- |
| Drive 二级 | Runtime41c／Fn29，八个可见 Drive 家族，30 个手势中 28 次预期变化和 2 次单张预期无变化，16 次确认，原单张恢复。使用 PC Drive C 完成模型。 实测结果（未公开原始记录：`../native-regression-v2/v41c-fn-drive/drive-full-acceptance.json`） | 其余子值和真实机身驱动状态。 |
| Creative Style 二级 | Runtime40／Fn28，Standard 23 个触点，14 次预期变化、9 次预期无变化，恢复并重开 0/0/0。 实测结果（未公开原始记录：`../native-regression-v2/v40-fn-style/style-acceptance.json`） | 其它样式的参数层。 |
| 白平衡二级 | Runtime37／Fn24，22 个触点覆盖 AWB 微调、色温、滤镜，17 次单步动作及 5 次占有的预期无动作，AWB 与轴零值复原重开。 实测结果（未公开原始记录：`../native-regression-v2/v37-fn-wb/wb-acceptance.json`） | Custom Set 及其它白平衡预设的独立编辑路径。 |
| ISO AUTO 上下限 | Runtime35／Fn22。两种原厂标志下各一次箭头进入，12 个字段动作，四向和左右边界，恢复 100/12800。 实测结果（未公开原始记录：`../native-pointer-runtime-v35/LIVE.md`） | 保留此限定的 AUTO 子页结果。 |
| Fn 选项与警告 | Runtime28 支持九类当前/有效相邻值确认和恢复，WB 与 Style 主带逐项往返，Focus Area 灰起点方向及灰点按拒绝有证据。Runtime40／Fn28 对 Slot 2、reason `0xf82` 单独验证 6 个触点，5 个保持警告，1 次有效确认关闭。 主带（未公开原始记录：`../native-pointer-runtime-v28/REPORT.md`） · Slot 2 警告（未公开原始记录：`../native-regression-v2/v40-fn-style/caution-acceptance.json`） | Focus Mode 灰 AF-C 例没有重现；其它警告、其余独立 Fn 控件和整体长菜单后 Fn 仍有缺口。 |
| DateSet | Runtime19 夏令时两向确认与拖动取消；Runtime24 四种日期显示格式；Runtime26 两处空白、跨空白长滑、字段与箭头局部往返。 DST（未公开原始记录：`../fn-dst-timeout-v13/REPORT.md`） · 格式（未公开原始记录：`../fn-date-fields-blank-v17/REPORT-v24.md`） · 编辑器空白（未公开原始记录：`../fn-date-blank-underlay-v18/REPORT-v26.md`） | 挂起中抢先 Back 的实际时序和最终日期保存仍需单独证明。 |
| PP 和 My Menu | 旧 Runtime9 PP 外层 11 值双向和回绕，My Menu 普通页双向。旧 PP 点按和原厂键实际读回都保留 OFF，已填充 My Menu 的 Add/Sort 内部触摸无效。 旧现场证据（未公开原始记录：`../date-row-adapter-v1/V9-PP-MYMENU.md`） | PP 参数编辑，My Menu 内部选择／目标页触摸和重排。旧结果仍待现候选复测。 |

## 优先补验的最小动作

1. **Date／My Menu／PP。** 验证日期字段宽度修正后的确认、取消与边界；用 My Menu 首次拒绝探针定位失败后再改行为；从原厂布局和实际绘制节点建立 PP 深层触点。修正后再做统一候选回归，保留各旧候选失败。
2. **Dial EV Comp。** 在同一明确模式和原厂设置下，用一次原厂 Enter 对照画面灰色、模型 `gray=0` 与触摸 commit 无行为的差异。先核对实际可用条件，再决定是否需要新候选。Flash Compensation 可用独立一组安全触摸 `一档往返→原厂 Enter或核实的确认→重新打开` 核对 MENU 入口，避免将 Fn 同类值层当成此行通过。
3. **有条件项取一个代表。** 播放菜单先用确认可读的私有媒体测试无修改的 Image Index，将通用不可用与缺卡提示分开。My Menu 先在有现成项目的私有设置中测试 Sort 内部方向、目标取消与顺序读回。网络准备及涉及删除、格式化或写入的路径保留现有范围。

Runtime42 长路径后的首次 Fn 复现及 Runtime44 选项保留对照已有独立证据。这份矩阵整理本身不增加任何现场动作。

