# keycrl 模块（按键控制）

本目录用于存放按键（KEY）相关的源码文件，按项目约定：
- `keycrl/` 只放 keycrl（按键控制）有关的文件
- `led/` 只放 LED 有关的文件
- `beep/` 只放 beep（蜂鸣器）有关的文件

当前工程尚未添加按键控制模块代码，目录先保留占位。
后续添加按键驱动时，请将 `bsp_key.c` / `bsp_key.h` 等文件放入本目录，
并在 Keil 工程的 IncludePath 中确认包含 `..\..\User\keycrl`（已配置）。
