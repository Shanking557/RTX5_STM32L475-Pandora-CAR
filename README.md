# STM32L475 潘多拉小车主控

## v0.2.0-autocal · 2026-12-14

与 [MSPM0G3507 循迹板同版本固件](https://github.com/Shanking557/Track_Project/tree/v0.2.0-autocal) 配套。当前运行的是停车校准和串口显示程序，电机保持关闭，尚未启用自动行驶。

用 Keil MDK 打开 `RTX5_STM32L476.uvprojx`，选择 Target 1。目录名带 L475，Keil 工程配置为 STM32L476VETx，保留实测时的配置。实际芯片型号请以板上丝印为准。已用 Arm Compiler 6.24 编译。VS Code 配置含本机路径，迁移时请调整。

潘多拉 PA9 接循迹板 PA31，PA10 接 PA28，两板共地，115200 8N1。LCD 从左至右显示 S8 到 S1，1 表示黑线。航向角单位为度。

使用小车供电，保持实际安装高度。将八路探头放在白底上，长按 KEY0 两秒。WHITE 阶段保持静止两秒，SWEEP 阶段用八秒手推小车横扫黑线，让每个探头都经过黑线。SAVED 表示保存成功，RETRY S 后的数字表示需重测的通道。实际校准值存在循迹板 Flash 中，Git 不包含设备现场数据。

显示和按键见 `src/Task/test_task.c`，通信见 `src/Driver/track_rx.c`。恢复时两套工程都选用同名标签。
