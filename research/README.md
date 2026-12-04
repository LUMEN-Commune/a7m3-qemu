# 2026-12-04 触摸研究源码

这里保存 MENU18、Fn36、Runtime48 与对应 carrier 的源码快照。它们是研究候选，不是完整安装程序，也不是可直接刷写的固件。现场通过项和未完成项见 [阶段记录](../docs/releases/2026-12-04.md)。

## 不接相机即可运行的主机测试

Windows PowerShell，需要已安装的 Zig（本次验证为 0.16.0）：

```powershell
./menu-pending-categorized-v18/run_host_tests.ps1
./fn-combined-v36/run_host_tests.ps1
```

测试使用合成对象和边界条件，不能替代原厂界面或真机验证。测试输出保存在各目录的 `host/` 或 `out/`，不属于公开源码。

## ARM 构建输入

`build.ps1` / `build_menu_resume.ps1` 保留原实验编译流程及精确固件摘要检查。根据脚本要求设置 `A7M3_STOCK_UI_LIB_DIR`、`A7M3_STOCK_LIBGCC` 或 `A7M3_STOCK_LIBGCC_DIR`，指向你自行解包的匹配 4.04 库。Fn 的链接阶段还需要 `A7M3_WSL_DISTRO`、`A7M3_LAB_ROOT`，以及实验根内的 ARM GNU 工具链和 chroot；公开包没有这些私有运行输入。路径参数化后的完整 ARM 重建本次未重新执行。

carrier 源码中嵌入组件的声明由本地构建时生成；公开包不附带其专有库输入或已配置载荷。源码包含运行时安装接口，但没有可直接运行的相机部署或刷写入口。模拟器的源码范围、基线入口与实验版本依赖见 [实验室构建说明](../docs/LAB-BUILD.md)。

## 来源与许可

保留仓库原有许可证及所有文件中的署名。新编写的适配源码沿用仓库 MIT 许可；衍生或第三方代码仍受其原许可约束。历史菜单代码所附的 `robin code` MIT 通知保存在 [third_party/Sony_A7M3_LICENSE.txt](third_party/Sony_A7M3_LICENSE.txt)，其公共仓库 URL/提交尚未核实，因此不声称已与某个公开版本逐字比对。PMCA、驱动包、预编译组件和 Sony 原厂库均未随此研究包分发。
