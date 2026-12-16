# FreeRTOS 内核目录说明

本目录存放 FreeRTOS 内核源码，来源与协议见下方。

## 组件来源与协议（商用必读）

| 项目 | 内容 |
|------|------|
| 组件 | FreeRTOS Kernel **V10.5.1** |
| 版权 | (c) Amazon.com, Inc. or its affiliates. |
| 协议 | **MIT License**（SPDX: MIT），可商用，须保留版权声明（见 `LICENSE`） |
| 来源 | https://github.com/FreeRTOS/FreeRTOS-Kernel （tag V10.5.1） |

## 目录结构

```
FreeRTOS/
├── LICENSE                          MIT 协议原文
└── Source/
    ├── tasks.c queue.c list.c       内核核心
    ├── include/                     内核头文件（含 FreeRTOS.h/task.h/queue.h 等）
    ├── portable/
    │   ├── Keil/ARMCM3/
    │   │   ├── port.c               移植层 C 部分（栈初始化、SysTick、临界区）
    │   │   ├── portmacro.h          移植层宏（ARMCC v5 语法）
    │   │   └── portasm.s            上下文切换汇编（SVC/PendSV/启动首任务）
    │   └── MemMang/heap_4.c         动态内存管理
```

## 【重要】移植层适配说明

官方 V10.5.1 内核仓库**只提供 GCC/ARM_CM3 port**（GAS 内联汇编），
而本工程用 Keil AC5（armcc 5.05），不兼容 GAS 语法。因此 `portable/Keil/ARMCM3/`
下的三个文件是为 ARMCC **专门适配**的版本：

1. 把 GCC port 的 SVC / PendSV / 启动首任务三段内联汇编，抽到独立汇编文件 `portasm.s`，
   用 Keil armasm 语法重写（AREA / EXPORT / IMPORT）。
2. `port.c` 只保留 C 代码：任务栈初始化 `pxPortInitialiseStack`、SysTick 节拍、
   临界区嵌套、BASEPRI 操作。
3. `portmacro.h` 用 ARMCC 的 `__asm { }` / `__forceinline` 语法实现 BASEPRI 操作。
4. 逻辑与官方 port 完全一致，仅语法层适配，不影响 FreeRTOS 功能与协议。

## 商用版权声明模板

```
This product includes FreeRTOS Kernel V10.5.1.
Copyright (c) Amazon.com, Inc. or its affiliates. All Rights Reserved.
Licensed under the MIT License (SPDX-License-Identifier: MIT).
Source: https://github.com/FreeRTOS/FreeRTOS-Kernel
```
