# -*- coding: utf-8 -*-
"""基于裸机工程生成 FreeRTOS 版 Keil 工程（保留原工程不动）"""
import re, io, os

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "iSO-STM32.uvprojx.baremetal.bak")
DST = os.path.join(HERE, "iSO-STM32-FreeRTOS.uvprojx")

with io.open(SRC, "r", encoding="utf-8") as f:
    s = f.read()

# 0) 保持 AC5(armcc)：已提供 ARMCC 专用 port（Keil/ARMCM3），无需 armclang
s = s.replace("<uAC6>1</uAC6>", "<uAC6>0</uAC6>")

# 1) 工程/输出改名
s = s.replace("<TargetName>代码模板</TargetName>", "<TargetName>FreeRTOS</TargetName>")
s = s.replace("<OutputName>Hex_ZH</OutputName>", "<OutputName>FreeRTOS_Demo</OutputName>")
s = s.replace("<OutputDirectory>..\\..\\Output\\</OutputDirectory>",
              "<OutputDirectory>..\\..\\Output_FreeRTOS\\</OutputDirectory>")

# 2) Include 路径：只替换 C 编译器(Cads)段里那个真实的路径（含 keycrl 的一行）
new_inc = (r"..\..\Libraries\CMSIS;..\..\User;"
           r"..\..\User\beep;..\..\User\led;..\..\User\key;..\..\User\uart;..\..\User\dht11;"
           r"..\..\Libraries\FWlib\inc;"
           r"..\..\FreeRTOS\Source\include;..\..\FreeRTOS\Source\portable\Keil\ARMCM3")
old_c_inc = r"..\..\Libraries\CMSIS;..\..\User;..\..\User\beep;..\..\User\led;..\..\User\keycrl;..\..\User\dht11;..\..\Libraries\FWlib\inc"
assert old_c_inc in s, "未找到原 C 编译器 IncludePath"
s = s.replace(old_c_inc, new_inc, 1)

# 2b) FreeRTOS group 里额外插入汇编文件 portasm.s
PORTS_ASM = ("            <File>\n"
             "              <FileName>portasm.s</FileName>\n"
             "              <FileType>2</FileType>\n"
             "              <FilePath>..\\..\\FreeRTOS\\Source\\portable\\Keil\\ARMCM3\\portasm.s</FilePath>\n"
             "            </File>\n")

# 3) 重建 Groups 段
def file_entry(name, ftype, path):
    return ("            <File>\n"
            "              <FileName>%s</FileName>\n"
            "              <FileType>%d</FileType>\n"
            "              <FilePath>%s</FilePath>\n"
            "            </File>\n" % (name, ftype, path))

def group(name, files):
    ret = "        <Group>\n          <GroupName>%s</GroupName>\n          <Files>\n" % name
    for fn, ft, fp in files:
        ret += file_entry(fn, ft, fp)
    return ret + "          </Files>\n        </Group>\n"

groups = ""
groups += group("STARTUP", [("startup_stm32f10x_hd.s", 2,
             r"..\..\Libraries\CMSIS\startup\startup_stm32f10x_hd.s")])
groups += group("CMSIS", [
    ("core_cm3.h", 5, r"..\..\Libraries\CMSIS\core_cm3.h"),
    ("stm32f10x.h", 5, r"..\..\Libraries\CMSIS\stm32f10x.h"),
    ("system_stm32f10x.c", 1, r"..\..\Libraries\CMSIS\system_stm32f10x.c"),
    ("system_stm32f10x.h", 5, r"..\..\Libraries\CMSIS\system_stm32f10x.h"),
])
groups += group("FWLB", [
    ("misc.c", 1, r"..\..\Libraries\FWlib\src\misc.c"),
    ("stm32f10x_gpio.c", 1, r"..\..\Libraries\FWlib\src\stm32f10x_gpio.c"),
    ("stm32f10x_rcc.c", 1, r"..\..\Libraries\FWlib\src\stm32f10x_rcc.c"),
])
# 按用户给出的相册格式分组：FreeRTOS(内核) / PORT(移植层) / USER(main+task) / TASK(业务任务)
groups += group("FreeRTOS", [
    ("heap_4.c", 1, r"..\..\FreeRTOS\Source\portable\MemMang\heap_4.c"),
    ("list.c", 1, r"..\..\FreeRTOS\Source\list.c"),
    ("queue.c", 1, r"..\..\FreeRTOS\Source\queue.c"),
    ("tasks.c", 1, r"..\..\FreeRTOS\Source\tasks.c"),
    ("timers.c", 1, r"..\..\FreeRTOS\Source\timers.c"),
])
groups += group("PORT", [
    ("port.c", 1, r"..\..\FreeRTOS\Source\portable\Keil\ARMCM3\port.c"),
    ("portasm.s", 2, r"..\..\FreeRTOS\Source\portable\Keil\ARMCM3\portasm.s"),
])
groups += group("USER", [
    ("main.c", 1, r"..\..\User\main.c"),
    ("task.c", 1, r"..\..\User\task.c"),
    ("app_task.h", 5, r"..\..\User\app_task.h"),
    ("FreeRTOSConfig.h", 5, r"..\..\User\FreeRTOSConfig.h"),
])
groups += group("TASK", [
    ("LED_task.c", 1, r"..\..\User\led\LED_task.c"),
    ("LED_task.h", 5, r"..\..\User\led\LED_task.h"),
    ("beep_task.c", 1, r"..\..\User\beep\beep_task.c"),
    ("beep_task.h", 5, r"..\..\User\beep\beep_task.h"),
    ("key_task.c", 1, r"..\..\User\key\key_task.c"),
    ("key_task.h", 5, r"..\..\User\key\key_task.h"),
    ("uart_task.c", 1, r"..\..\User\uart\uart_task.c"),
    ("uart_task.h", 5, r"..\..\User\uart\uart_task.h"),
    ("dht11_task.c", 1, r"..\..\User\dht11\dht11_task.c"),
    ("dht11_task.h", 5, r"..\..\User\dht11\dht11_task.h"),
])

s = re.sub(r"([ \t]*)<Groups>.*?([ \t]*)</Groups>",
           lambda m: m.group(1) + "<Groups>\n" + groups + m.group(2) + "</Groups>", s,
           count=1, flags=re.S)

with io.open(DST, "w", encoding="utf-8") as f:
    f.write(s)

print("生成工程:", DST)
print("Group 数:", s.count("<GroupName>"))
print("源文件数(FileType=1):", s.count("<FileType>1</FileType>"))
