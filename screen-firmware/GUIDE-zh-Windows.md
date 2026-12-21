# Ceratek 车床触摸屏固件：一步一步操作指南（Windows 10）

这份指南假设你**不懂驱动、不懂固件**，照着做就行。每一步都写了"应该看到什么"和"不对怎么办"。
遇到任何报错，把黑色窗口里**最后 50 行**复制给 Claude，不用自己判断。

整个过程分四段：

1. 在电脑上装工具、编译固件（第 1–4 步，不碰板子）
2. 烧录，点亮屏幕，检查显示和触摸（第 5–8 步）。注意：现在的包默认 `allow_motion: true`，烧录后屏幕就能让电机动
3. 打开运动功能，在台架上做安全测试（第 9–11 步）
4. 随时可以退回原来的固件（第 12 步）

---

## 0. 开始前准备

- 一台 Windows 10 电脑，能上网。
- 主控板 MKS DLC32、TS35 屏、12 V 电源、USB 线、限位开关、急停开关（接在 "X" 限位插座上）。
- 屏幕排线：**EXP1 对 EXP1、EXP2 对 EXP2**。插拔排线前先拔 12 V 电源。2026-11-21 实测：屏幕背面朝上、蜂鸣器在**右下角**时，屏幕**上面**的插座接主控板**靠外边**（离 ESP32 远）的插座，**下面**的插座接**紧挨 ESP32** 的插座。插反了屏幕全黑，蜂鸣器不一定响。
- 撕掉屏幕上的保护膜（不撕也能用，但触摸会不准）。
- 第 1–8 步**不用接电机**；接了也没关系，这几步固件不会让电机动。

---

## 1. 安装三样东西（只做一次）

### 1.1 Python

1. 打开 <https://www.python.org/downloads/>，点黄色的 "Download Python 3.x" 按钮。
2. 运行下载的安装程序。**第一页最下面一定要勾上 "Add python.exe to PATH"**，然后点 "Install Now"。

### 1.2 Git

1. 打开 <https://git-scm.com/download/win>，下载 "64-bit Git for Windows Setup"。
2. 运行安装程序，**所有选项都用默认值**，一路点 "Next"，最后 "Install"。

### 1.3 主控板的 USB 驱动（CH340）

主控板上的 USB 芯片叫 CH340。Windows 10 一般会自动装好它的驱动，先检查一下：

1. 接上**12 V 电源**（这块板子只插 USB 不会工作，电脑也看不到它），再插 USB 线。
2. 在开始菜单上**点右键**，选"设备管理器"。
3. 展开"端口 (COM 和 LPT)"。
   - 如果看到 **"USB-SERIAL CH340 (COM5)"** 这样的一行：驱动已经好了。**记下括号里的 COM 号**，后面会用到。
   - 如果没有"端口"这一项，或者在"其他设备"里有一个带黄色感叹号的"USB2.0-Serial"：需要装驱动。到 CH340 芯片厂家沁恒的官网 <https://www.wch.cn/downloads/CH341SER_EXE.html> 下载 `CH341SER.EXE`，运行后点"安装"，然后拔掉 USB 再插上，回到第 3 步检查。

---

## 2. 放好文件夹，下载 FluidNC（只做一次，要联网）

1. 把 `ceratek-screen-firmware.zip` 解压到你的项目文件夹，例如：

   `J:\deepseekharness\workspace\deepseek-harness\default-workspace\fluidnc_modifedversion\ceratek-screen-firmware`

   放在哪里都可以，**路径里最好不要有中文和空格**。

2. **编译用的文件会放在另一个短文件夹里：同一个盘的根目录下的 `ctk`**，比如项目在 J 盘，就是 `J:\ctk`。脚本会自动创建它。
   - 原因：FluidNC 编译时会在里面再建很深的文件夹，加上你项目文件夹本身的长路径，会超过 Windows 的路径长度上限（260 个字符），编译器就会报莫名其妙的错。
   - 这个文件夹大约占 **2 GB**（编译工具、FluidNC 源码）。项目结束后可以整个删掉。
   - 编译好的固件仍然会放回你的项目文件夹里的 `output\`。
   - 如果 J 盘根目录不能写、或者想换个地方，在黑色窗口里先输入 `set CERATEK_WORK=C:\ctk`，再运行后面的命令（每次新开黑色窗口都要先输入一次）。

3. 打开 `ceratek-screen-firmware` 这个文件夹，**点一下窗口上方的地址栏**，输入 `cmd`，按回车。会弹出一个黑色窗口（命令提示符），它已经在这个文件夹里了。后面所有命令都在这个黑色窗口里输入。

4. 输入下面的命令，按回车：

   ```
   lathe setup
   ```

**应该看到**：最后一行是 `==> Setup done. Next: lathe build`。这一步会装编译工具 PlatformIO，并下载 FluidNC v4.1.1 源码，大约 3–10 分钟。

**如果提示找不到 Python 或 Git**：说明第 1 步没装好，或者装 Python 时没勾 "Add python.exe to PATH"。重新运行 Python 安装程序，选 "Modify" 或重装并勾上那一项。装完以后**关掉黑色窗口，重新打开一个**再试。

---

## 3. 编译固件

```
lathe build
```

- **第一次**会自动下载 ESP32 的编译工具，可能要 10–20 分钟，期间会滚很多字，这是正常的。
- **应该看到**：最后几行有 `SUCCESS`，然后是 `==> Built: output\firmware-ceratek.bin`。
- **如果最后出现 `ERROR`、`FAILED` 或 `error:`**：这是我（Claude）写的代码第一次在真正的 ESP32 编译器上编译，可能有小错误。把最后 50 行复制给 Claude（在黑色窗口里用鼠标选中，按回车就复制了），修好后从这一步重来。这一步不碰板子，不会有任何影响。

（电脑上的逻辑测试我已经跑过，40 个全部通过，Windows 上不用再跑。）

---

## 4. 关掉占用串口的程序

烧录之前，关掉其他可能在用主控板串口的程序：`python -m lathe monitor`、Arduino、串口助手、LaserGRBL 等。

---

## 5. 烧录固件

1. 接好 12 V 电源（板子上 `VIN`、`5V`、`3V3` 三个灯都要亮），再接 USB。
2. 在黑色窗口里输入：

   ```
   lathe flash
   ```

   这一步会：写入新固件，再写入配置文件 `config\config_screen.yaml`。速度设成了 115200（之前备份时发现这根 USB 线速度更快会丢数据），所以需要几分钟。

**应该看到**：两次 `SUCCESS`，最后一行 `==> Done. Unplug the 12 V supply ...`。

**如果提示找不到串口，或电脑上有好几个串口**：用第 1.3 步记下的 COM 号，这样运行：

```
lathe flash -Port COM5
```

（把 `COM5` 换成你的。）后面所有带串口的命令都可以加 `-Port COM5`。

**如果提示 `Failed to connect to ESP32`**：拔掉 USB 再插上，重试一次。

---

## 6. 重新上电，看屏幕

拔掉 12 V 电源，等 5 秒，再插上。

**应该看到的顺序**：

1. 屏幕亮起，显示 `Ceratek tube lathe`、`Starting...`。
2. 第一次会进入**触摸校准**：屏幕角上依次出现箭头，用指甲或触控笔**用力点箭头尖**，一共 4 个角。
3. 进入主页面：
   - 顶部状态栏左边是红色的 `Alarm`（正常：FluidNC 开机要求先回零），旁边是 X、Y、Z 坐标和 `Inputs: none`。
   - 右上角有一个每秒闪一下的小白点，说明屏幕程序在运行。
   - 一行黄字 `Motion is off: allow_motion is false in config.yaml.`（正常，这一阶段故意不让机器动）。
   - 下面四个按钮：`Locate` 和 `Start new tube` 现在是灰色、点不了；`Speeds` 和 `Manual` 可以点（`Manual` 里的 `Calibrate` 用来重新校准触摸）。

**如果屏幕不对，按下表处理。** 每次改完配置都运行 `lathe config`，然后拔 12 V 重新上电：

| 看到的现象 | 改哪里（文件 `config\config_screen.yaml`） |
|---|---|
| 屏幕完全黑，连背光都不亮 | 先断电，在**主控板那一头**把两根排线互换（2026-11-21 实测就是这个原因）；还不行，把 `backlight_pin: gpio.5:low` 改成 `backlight_pin: gpio.5` 试试 |
| 背光亮了，但全白或全黑，没有字 | `lcd_spi_hz: 40000000` 改成 `20000000`；还不行就断电，把排线拔下重新插紧 |
| 有字，但黑白颠倒 | `invert_colors: false` 改成 `true` |
| 红色显示成蓝色 | `swap_red_blue: false` 改成 `true` |
| 画面方向不对 / 倒过来 | `rotation: 1` 改成 `3`（或 `0`、`2`），改完点 `Manual` → `Calibrate` 重新校准 |
| 点按钮的位置不准 | 点 `Manual` → `Calibrate` 重新校准；或者开机时一直按着屏幕，也会进入校准 |
| 屏幕黑、蜂鸣器嘀嗒响 | 排线插反了：断电，EXP1 对 EXP1、EXP2 对 EXP2 |

**怎么改配置**：在文件夹里进入 `config`，在 `config_screen.yaml` 上点右键 →"打开方式"→"记事本"。只改冒号后面的值，**不要动行首的空格**，然后保存（Ctrl+S）。

---

## 7. 看控制器的日志（把结果发给 Claude）

```
lathe monitor
```

窗口里输入 `$SS` 按回车，会打印开机日志。找到这几行，复制给 Claude：

- `Lathe screen: SCK gpio.18 ...`
- `Lathe screen: backlight on (...)`
- `Lathe screen: started, free heap ...`
- `Lathe screen: ready, free heap ...`
- 如果有 `ERR` 开头的行，也一起复制。

再输入 `$Heap` 按回车，把结果也复制过来。按 **Ctrl+C** 退出。

---

## 8. 屏幕测试 S1–S3（电机还不会动）

| 测试 | 怎么做 | 通过标准 |
|---|---|---|
| S1 显示 | 看第 6 步的主页面 | 字清楚、方向对、颜色对 |
| S3 触摸 | 点 `Manual` → `Calibrate` 重新校准一次，然后点按钮的四个角和中间 | 每次都点中，不会点到旁边 |
| 输入显示 | 分别按 Y 限位、Z 限位、急停开关 | 状态栏 `Inputs:` 分别显示 `Y`、`Z`；按急停时整个状态栏变红，显示 `STOP SWITCH PRESSED` |

再做一次原来的 T3：在**团队仓库**的文件夹里打开命令提示符，运行 `py -m lathe monitor`，依次按 Y、Z、急停。结果应该和 `records\20261114_t3_monitor_fluidnc.txt` 一样，因为屏幕固件不改变任何输入行为。

全部通过后，把结果（照片、数字）发给 Claude，并按团队规定在 `records\` 里新建记录，旧记录不要改。

---

## 9. 打开运动功能

> **2026-11-21 起，固件包里的 `config_screen.yaml` 默认就是 `allow_motion: true`**（台架测试 S1–S3 已经通过）。烧录后屏幕就能控制电机，不用再手动改。想让屏幕不能动机器，就把它改成 `false`。

**只有第 8 步全部通过才做这一步。**

1. 用记事本打开 `config\config_screen.yaml`，把 `allow_motion: false` 改成 `allow_motion: true`，保存。
2. 运行 `lathe config`，然后拔 12 V 重新上电。
3. 主页面的黄字消失，`Locate` 变成可以点（Locate 之后 `Start new tube` 也能点）。

从这一步起，**机器完全靠屏幕控制，不需要接电脑**，USB 线可以拔掉。电脑只在以后要更新固件或改配置时才用。

### 屏幕上能做的事（2026-11-30 起，Kou 设计的界面）

界面照 Kou 做的 HTML（Ceratek-DEMO）改的，浅色，英文或法文（Preference 里换）。

| 页面 | 能做什么 |
|---|---|
| 开机 | Logo 小动画（`Powering on…`、`Starting system…`），然后**自动校准**：屏幕显示 `Calibrating…`，`Y-axis` ✓、`Z1-axis` ✓、`Z2-axis` ✓ 一个一个打勾（2026-12-01 起；X 不用校准）。Y 退到开关 B 打第一个勾，Z 退到开关 C 打第二个，再沿管子走到开关 A（量出 C 到 A 有多远）打第三个，最后回到原点（下面写 `Back to the origin…`）。完成后自动进主菜单。右上角 `Stop` 可以中途停下 |
| 主菜单 | `Recalibration`：重新校准；`New Job`：车一根管；`Manual Control`：手动移刀；`Preference`：设置。没校准时左上角亮黄色警告标志，**点它**会显示为什么没校准：上次停机的原因、急停按着、`allow_motion` 关着，或者开机以来还没校准完 |
| New Job | 右上角一直有 `Abort`；左上角写着 `Step 几 / 6` |
| Manual Control | 上下左右四个键移刀；`Back to zero`：点一下回到上次校准的原点（先 Y 退离管子，再 Z 沿管子回去），回的途中按钮变成 `Stop`，再按就停在当时的位置；`X-motor test`：单独试 X 电机；`Touch calibration`：重新校准触摸；`Main Menu` 回主菜单 |
| Preference | `Spindle Speed`（管子转速，rev/min，范围 1–240）、`Gantry Speed`（车削时沿管子走刀的速度，mm/min）、`Language`（English / Français）、`BEEP`（按按钮时嘀一声，开 / 关）。框上方右边写着范围。转速超过上限时框马上变黄、键盘上方出警告，按 `Main Menu` 也不会存。按 `Main Menu` 时检查数值并存进板子，断电不丢 |
| 任何时候 | 红色急停开关随时有效；按下时屏幕顶上出现红条 `STOP SWITCH PRESSED` |

**箭头键怎么用：** 点一下走一小步（上下 0.1 mm，左右 1 mm）；按住不放就一直走，松手就停。按住 1.5 秒以后会加速，但往管子方向（上）永远不加速。

**方向：** 屏幕上的图按人站在机器前看到的样子画：原点（开关 C）在管子右端，开关 A 在左端，刀在管子下面。如果和实际机器左右反了，把 config 里的 `switch_c_on_right` 改成 `false`，图和左右键都会跟着反过来。

**Abort：** 一按，机器马上暂停，屏幕问 `Abort this job?`。`Yes, abort`：等机器停稳再结束，位置不丢，回主菜单；`Continue job`：接着刚才的地方继续。确认页显示期间机器不会开始新的移动。

---

## 10. 台架测试：按新流程走一遍（2026-11-30 起）

**接线**（插拔前先拔 12 V）：
- 横向丝杆的电机（刀靠近 / 离开管子）→ `Y1-Motor`；竖向丝杆的电机 C（刀沿管子走）→ `Z-Motor`。
- 开关 B（横向起点）→ Y 限位插座；开关 C（竖向起点）→ Z 限位插座；开关 A（竖向另一头）→ X 限位插座。
- 原点 = B、C 都被碰到的位置。

**注意：开机就会自动校准，机器会自己动。** 上电前确认刀附近没有手和东西。在桌上测的时候，开机后用手依次按开关 B（Y 在找它）、开关 C（Z 在找它）、开关 A（Z 往另一头走时）。没按的话，找不到开关就会停下，屏幕显示出了什么事，按 `Recalibration` 再来。校准量出 A 的位置以后，箭头键和车削都会停在 A 前面 1 mm，不会再撞上 A。

**管子旋转（X）：只在车削时转，车完自动停。** 转速用 Preference 里的 `Spindle Speed`（上限 240 rev/min）。想单独试 X 电机，用 Manual Control 里的 `X-motor test`。

**`X-motor test`（Manual Control 里，2026-12-01 照 Kou 的草图重做）：** 单独测试 X 电机。开机报警状态下也能用（会先解除控制器的锁定；Y、Z 仍然要校准才能车管子）。
- 左边两个框：`Test Duration`（5–60 s）和 `Spindle Speed`（1–240 rev/min）。点一个框，再用右边的键盘输入。超过上限时框变黄，键盘上方出警告。
- `Counter-clockwise` / `Clockwise`：按输入的时间和转速转，转完自己停（圈数 = 转速 × 时间 ÷ 60，最多 240 圈）。转的时候这两个按钮变成一个大的 `Stop`。按 `Back` 离开这一页也会停。
- 键盘上方写着正在怎么转，转完写控制器数到了多少圈。
- 方向：`Clockwise` = X 正转（车削时管子转的方向）。如果看到的方向反了，把 config 里的 `x_forward_clockwise` 改成 `false`。
- 判断：低速（比如 10 rev/min）都只抖不转 → 电机两组线圈接错（调换插头中间两根线）；慢的能转、快了抖 → 速度太高或驱动电流太小；完全没反应 → 查 `X-Motor` 插头和驱动模块。

**完整走一遍（New Job）：**
1. **Step 1**：用上下键把刀移到管子右端，靠近管子（可以点一下一点点挪），按 `Next`。
2. **Step 2**：用左右键把刀沿管子移到最左边（管子的另一头），按 `Next`。机器记下两头，就知道管子多长。最远只能走到 A 前面 1 mm（`switch_a_margin_mm`）；万一还是碰到了 A（比如丢步），长度就算到 A 前面 1 mm，机器重新校准一次，再把刀送回刚才的位置。
3. **Step 3**：输入这一刀比上一刀再往管子里进多少 **µm**（微米，1 mm = 1000 µm；2026-12-01 起），第一刀从 Step 1 的位置算，按 `Confirm`。输入框下面写着范围：最少 10 µm，一刀最多 `max_pass_mm`（现在是 1 mm = 1000 µm）；输入的数不行时，这一行换成红色的原因，再按数字键范围就回来。只能输整数 µm，位数最多和上限一样（现在 4 位），多按的数字不会进框（2026-12-03 起）。
4. **车削**：刀进到深度，管子转起来，刀从右往左车完整个长度，再退出来回到右端。屏幕上管子的条纹在转，刀在走，下面有进度条和"已走 / 总长 mm"。
5. **Step 4**：`Please make sure the blade is touching the tube`。没碰到按 `NO, go back`，回到 Step 3 再输一个数；碰到了按 `YES`。
6. **Step 5**：用卡尺量外径，输入现在的外径（Current）和想要的外径（Target），单位是 **µm**（2026-12-03 起，比如 9.87 mm 输 9870），只能输整数，最多 5 位（1–99999 µm，框下面写着范围），按 `Confirm`。机器自己算还要进多少（(现在 − 目标) ÷ 2）；超过 `max_pass_mm` 就自动分几刀车。目标比现在大时框会变黄，写着 `Target exceeds current.`。两个数一样时不车，直接跳到 Step 6 问是否到了目标（2026-12-01 起）。
7. **Step 6**：`Is the outer diameter at your target?`。不够按 `NO, go back`，回 Step 5 再量再输（两个框里还是上次的数）；到了按 `YES`，刀回原点，回主菜单。

**蜂鸣器和警告：**
- 计划内碰到开关不响：校准时碰 B、C、A；Step 2 碰 A。
- 不该碰的时候碰到开关（车削、回原点、手动移动的时候），或者校准失败：响 3 声，屏幕显示 `The machine stopped` 和出了什么事，下面 `Main Menu` 和 `Recalibration`。这跟 Preference 里的 `BEEP` 开关无关，一定会响。
- 自己按 `Abort` 或校准时按 `Stop`，不算警告。
- 第一次用时检查一次：校准完、机器停着的时候，用手按一下开关 B。屏幕应该显示停机页，并响 3 声。
  - 一直响：把 `beeper_pin` 改成 `I2SO.7:low`。
  - 不响：改成 `NO_PIN`，并告诉组里。

**要改的数字**（在 `config\config_screen.yaml` 里，改完运行 `lathe config -Port COM7`）：
- `max_pass_mm`：一刀最多比上一刀深多少 mm（现在是 1.0）。
- `cut_feed_mm_per_min`：走刀速度的初始值（Preference 里存过数的话用存的数）。
- `tube_rpm`：管子转速的初始值（现在是 180；Preference 里存过数的话用存的数）。
- `switch_a_margin_mm`：Step 2 碰到 A 时，长度停在 A 前面多少 mm（现在是 1.0）。
- `jog_feed_mm_per_min`：箭头键的速度（现在是 120；按住一会儿变成 4 倍，但朝管子方向不加快）。
- `travel_feed_mm_per_min`：每刀前后的进退（退出、回起点）、做完回原点的速度（现在是 480）。
- `switch_a_feed_mm_per_min`：校准时沿管子找开关 A 的速度（现在是 360）。
- `calibration_return_feed_mm_per_min`：校准完从 A 回原点的速度（现在是 960）。
- `y:` 和 `z:` 下面 `homing:` 里的 `seek_mm_per_min`：校准时找开关 B、C 的速度（现在是 240）。
- `switch_c_on_right`：原点（开关 C）在管子右端（现在是 `true`，和实际机器一致）。
- `x_forward_clockwise`：X 测试的 `Clockwise` 是不是 X 正转（现在是 `true`）。看到的方向反了就改成 `false`。
- `x:` 下面的 `max_rate_mm_per_min`：管子转速上限（现在是 240 rev/min）。Preference 和 X 测试都不让超过它。
- `y:` 和 `z:` 下面的 `steps_per_mm`（丝杆导程）和 `max_travel_mm`（能走多远）。

---

## 11. 记录结果

每个测试都按团队习惯写进 `records\`：日期、做了什么、看到了什么。屏幕上的现象可以拍照。
T3、T7、T8 必须重测，因为固件换了（安全规则第 3 条）。

---

## 12. 随时退回原来的固件

任何时候觉得不对，都可以一条命令退回 11 月 14 日测过的 FluidNC v4.1.1（带 Wi-Fi）和原来的配置：

```
lathe restore
```

完成后拔 12 V 重新上电。屏幕会像以前一样黑着，电脑上的 `py -m lathe run` 照常可用。

**注意**：原版 FluidNC 不认识 `lathe_screen:` 这一段配置，会直接报配置错误锁住机器。所以退回时一定要用 `restore`，它会同时写回原来的配置，不要只换固件。

---

## 13. 想保留 Wi-Fi 网页的话

默认的固件**没有 Wi-Fi**：内存更宽裕，也不会再开那个用默认密码的 `FluidNC` 热点。
如果想同时保留 Wi-Fi 网页：

```
lathe flash wifi
```

- 这个版本用的是板子完整的 8 MB 闪存布局，因为屏幕代码加 Wi-Fi 放不进原来的 4 MB 布局。
- 以后改配置用 `lathe config wifi`。
- 想换回无 Wi-Fi 版本，运行 `lathe flash` 即可。
- Wi-Fi 版本开机会开一个名叫 `FluidNC` 的热点，密码是默认的。展示时附近的人都能连上来控制机器，**用之前一定要改密码**（问 Claude 怎么改）。

---

## 14. 出问题时发给 Claude 的东西

- 黑色窗口里最后 50 行（编译或烧录出错时）
- `lathe monitor` 里 `$SS` 和 `$Heap` 的结果
- 屏幕的照片
- 你做到了第几步、改过配置里的哪些值

---

## 附：Mac 或 Linux

如果组里有人用 Mac 或 Linux，命令完全一样，只是写法换成 `./lathe.sh`，串口用环境变量指定：

```bash
./lathe.sh setup
./lathe.sh build
./lathe.sh flash          # 或 PORT=/dev/cu.usbserial-130 ./lathe.sh flash
./lathe.sh config
./lathe.sh monitor
./lathe.sh restore
./lathe.sh test           # 电脑上的逻辑测试，需要 g++ 或 clang++
```

Mac 上缺 git 或 python3 时，在终端里运行 `xcode-select --install` 安装。
