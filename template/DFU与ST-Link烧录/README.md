# STM32 DFU 与 ST-Link 一键编译烧录

将此模板的 `.vscode` 放入已有 STM32 HAL CMake 工程根目录。有同名配置时，合并任务和设置。`Project.code-workspace`、`.clang-format`、`.clangd` 和 `.gitignore` 可按需复制。

在 VS Code 按 **Ctrl+Shift+B**，选择 **ST-Link** 或 **DFU**。任务执行 Debug 配置和编译，编译成功后通过所选通道烧录并校验。

- **ST-Link**：接好 SWD，保持 BOOT0 为低电平。烧录后复位运行。
- **DFU**：按住 BOOT0，按下并释放 RESET，然后松开 BOOT0。任务要求只连接一台 DFU 设备，将 ELF 转换成 HEX，烧录后按 ELF 的中断向量表地址启动应用。也可先运行 **USB DFU Detect** 检查连接。
- 只编译时，运行 **1. 编译 (Debug)**。断点调试可从「运行和调试」选择 ST-Link 或 OpenOCD 配置。

工程需要名为 `Debug` 的 CMake 配置及构建预设，默认使用唯一的 Debug ELF。需要让脚本选择特定 ELF 时，可在对应任务的参数中追加 `-Elf` 和文件路径。VS Code 所用环境需要 CMake、Ninja、Arm GNU 工具链和 STM32CubeProgrammer CLI。可将 CubeProgrammer 的 bin 目录加入 PATH。

模板中的调试选项使用 STM32F407VET6 和对应 SVD，并默认在 `build/Debug` 中查找与工程目录同名的 ELF。移用时按实际芯片、工具路径和 ELF 路径检查 `.vscode/launch.json` 与 `.vscode/settings.json`。
