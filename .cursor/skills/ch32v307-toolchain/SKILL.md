---
name: ch32v307-toolchain
description: CH32V307 项目编译下载工具链路径及使用方法。当需要编译、构建、下载 CH32V307 固件，或使用 RISC-V GCC、Make、OpenOCD、WCH-Link 等工具时使用此 skill。
---

# CH32V307 工具链

编译下载 CH32V307 项目所需工具均在 `D:\MounRiver_Studio_Setup_V240\MounRiver_Studio2` 目录下。

## 工具路径汇总

| 工具 | 路径 |
|------|------|
| RISC-V GCC 编译器 | `D:\MounRiver_Studio_Setup_V240\MounRiver_Studio2\resources\app\resources\win32\components\WCH\Toolchain\RISC-V Embedded GCC\bin\riscv-none-embed-gcc.exe` |
| Make 构建工具 | `D:\MounRiver_Studio_Setup_V240\MounRiver_Studio2\resources\app\resources\win32\others\Build_Tools\Make\bin\make.exe` |
| OpenOCD 下载工具 | `D:\MounRiver_Studio_Setup_V240\MounRiver_Studio2\resources\app\resources\win32\components\WCH\OpenOCD\OpenOCD\bin\openocd.exe` |
| WCH-Link 配置文件 | `D:\MounRiver_Studio_Setup_V240\MounRiver_Studio2\resources\app\resources\win32\components\WCH\OpenOCD\OpenOCD\bin\wch-riscv.cfg` |
| 项目 Makefile | `D:\MounRiver_Studio_Setup_V240\CH32V307Project\DF\obj\makefile` |
| 输出 ELF 文件 | `D:\MounRiver_Studio_Setup_V240\CH32V307Project\DF\obj\LED.elf` |
| 链接脚本 | `D:\MounRiver_Studio_Setup_V240\CH32V307Project\DF\Ld\Link.ld` |

## 编译命令

在项目目录下使用 Make 构建：

```bash
"D:\MounRiver_Studio_Setup_V240\MounRiver_Studio2\resources\app\resources\win32\others\Build_Tools\Make\bin\make.exe" -C "D:\MounRiver_Studio_Setup_V240\CH32V307Project\DF\obj" -j
```

## 下载命令

使用 OpenOCD 配合 WCH-Link 下载固件：

```bash
"D:\MounRiver_Studio_Setup_V240\MounRiver_Studio2\resources\app\resources\win32\components\WCH\OpenOCD\OpenOCD\bin\openocd.exe" -f "D:\MounRiver_Studio_Setup_V240\MounRiver_Studio2\resources\app\resources\win32\components\WCH\OpenOCD\OpenOCD\bin\wch-riscv.cfg" -c "program D:\MounRiver_Studio_Setup_V240\CH32V307Project\DF\obj\LED.elf verify reset exit"
```
