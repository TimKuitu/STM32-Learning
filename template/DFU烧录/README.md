# DFU 烧录

按住 BOOT0，按一下 RESET，松开 RESET 再松开 BOOT0。按 Ctrl+Shift+B 执行 Build + USB DFU Flash。构建成功后，脚本枚举 USB DFU，将 ELF 转换成 HEX，下载并校验，再从 0x08000000 启动应用。移用到其他 Flash 起始地址的工程时，修改 .vscode/usb-dfu.ps1 中的启动地址。

在 Tasks: Run Task 中可运行 USB DFU Detect，也可选择 ST-Link 烧录任务。断点调试通过运行和调试面板中的 ST-Link 或 OpenOCD 配置启动。
## 移用

1. 将模板中的 .vscode 配置复制到已有的 STM32 HAL CMake 工程根目录。如果已有同名配置，合并需要的任务、调试项和设置。
2. 工程需要提供 Debug 配置和构建预设，输出目录为 build/Debug。模板默认 ELF 名与工程目录同名。如果实际目标不同，在 .vscode/tasks.json 和 .vscode/launch.json 中将 ${workspaceFolderBasename}.elf 改成实际文件名。构建目录不同也要同步修改相关路径。
3. VS Code 需能通过 PATH 调用 cmake、Ninja 和 ARM GCC。ST-Link 烧录任务还通过 PATH 调用 STM32_Programmer_CLI。换电脑时，按工具的实际安装目录调整 .vscode/settings.json 中的 CubeProgrammer 路径和 .vscode/launch.json 中的 SVD 路径。换 MCU 时同步检查调试设备型号、SVD、OpenOCD target，以及 Flash 启动地址。
4. Project.code-workspace、.clang-format、.clangd 和 .gitignore 可按需复制。
