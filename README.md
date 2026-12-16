# robot-training-portfolio

Robot competition hardware portfolio — Sesame 8-DOF quadruped (四足机器狗).

## Team project

- Team repository: https://github.com/AAC927/SEA
- My pull requests:
  - #1 ESP8266 + PCA9685 single-servo unit test
  - #2 ESP32 SSD1306 OLED + INMP441 microphone unit test
  - #7 W3 wiring check, assembly acceptance and power measurement — https://github.com/AAC927/SEA/pull/7
- My issues:
  - #8 整机峰值 11A 超出 5V/5A 降压额定，母线跌至 3.0V — https://github.com/AAC927/SEA/issues/8
- Upstream baseline: https://github.com/dorianborian/sesame-robot

## Role and my own work

- 岗位：结构与制造主责
- 本人负责工作：
  - 3D 打印件设计修改
  - 整机装配、机械结构调试、布线
  - **整机接线、焊接与线束整理**
  - 硬件测试、关节角度测量
  - 故障记录、结构优化修改

> 固件代码由队友负责，本仓库不提交他人代码；个人证据只包含我本人完成的结构件、接线焊接、装配照片、测量数据与复盘记录。

## Repository layout

| 目录 | 内容 |
|---|---|
| `photos/` | 装配、焊接、布线、整机照片、接线总图 |
| `docs/` | 接线与焊接记录 |
| `tests/` | 关节角度、尺寸、质量、供电等测量记录 |
| `reports/` | 故障复盘 |
| `data/` | 原始数据索引 |
| `scripts/` | 个人训练与数据分析脚本（已有） |

## Evidence index

| 证据 | 文件 | 状态 |
|---|---|---|
| 焊接 / 装配工作台照片 | `photos/assembly_welding_workbench.jpg` | 已提交 |
| 整机接线布线特写 | `photos/robot_wiring_closeup.jpg` | 已提交 |
| 中心接线总图（团队仓 hardware/接线图 v1.0） | `photos/wiring_diagram_sea_v0.4.jpg` | 已提交 |
| 接线与焊接记录（含 8 路通道表、I2C/I2S、电源分配） | `docs/wiring_solder_record.md` | 已提交 |
| 关节与整机测量、供电实测 | `tests/joint_measurements.md` | 已提交（零位待标定） |
| 故障复盘：11A 峰值击穿 5A 降压 | `reports/issue_review.md` | 已提交 |
| 结构件变更说明（改动机架/底盖/上壳，腿件未改） | `docs/assembly_change_notes.md` | 已提交 |
| 打印件清单与装配记录（11 件） | `docs/print_log.md` | 已提交 |
| 结构件 CAD | 团队仓 `cad/`（见下） | 只放链接 |
| 演示视频（扬声器测试 + 整机通电自检） | https://b23.tv/XNZ4j5Y （Bilibili，外部链接，不进仓库） | 已上传 |
| 视频证据说明（测试条件 / 安全措施 / 覆盖范围 / 局限） | `docs/evidence_video.md` | 已提交 |
| W4 八关节零位与行程标定记录 | `tests/servo_calibration_record.md` | 模板已提交，数据待填 |
| W4 个人成果卡（C2） | `reports/W4_weekly_card.md` | 已提交 |
| W4 舵机 PWM 软启动 + 角度限幅（岗位交叉学习，本人自研，非团队固件） | `tests/softstart_pwm/servo_softstart_test.ino` | 已提交 |
| W4 软启动 / 硬跳对照测试记录（含原始串口日志） | `tests/softstart_pwm/softstart_test_record.md` | 模板已提交，对照数据待填 |
| 八路标定入口（固件自带功能，非本人编写） | 控制台 v1.1「八路实测标定」页面 | 团队仓 `docs/10-固件与控制台/` |
| 固件基线归档 `SEA_FULL_S3_v1.1.0` | 团队仓 `firmware/releases/v1.1.0/` | 只放链接（含 SHA-256） |

### 结构件与 CAD

CAD 文件按团队约定留在团队仓，不在个人仓复制：
- 团队仓 CAD 目录：https://github.com/AAC927/SEA
- 我对结构件的改动：3D 打印件按手册 v0.4 装配关系修改（机架 / 底盖 / 上壳 / 8 件腿件的干涉与孔位微调），打印件共 11 件。

### 手册依据

- `SEA v0.4 逐页拼装手册 v1.1`（40 页，团队仓装配说明目录）
- 接线依据：第 21 页电源分配、第 22 页 I2C、第 23 页 I2S、第 24 页舵机通道
- 验收依据：第 38–39 页分项检查与装配验收表

## 关键结论（W4，2026-12-16）

- 8 路舵机通道与固件标签一致：左前 CH0/CH1、右前 CH2/CH3、右后 CH4/CH5、左后 CH6/CH7。
- W3 旧 5V/5A 模块：峰值 11A、母线跌至 3.0V；更换 CR3520 5V/20A 模块并换 18AWG 主干线后，复测最低母线 **4.9V**、峰值 **11A**，舵机无明显升温。
- 整机实测：质量 **0.8 kg**；机身 **长 10 × 高 11.5 × 宽 7.5 cm**，腿高 **6.5 cm**。
- 8 关节零位标定未完成（固件要求 8 个实测校准 + IMU 水平零位 + 传感器自检健康才 arm）。
- 已如实记录未完成项，不补造数据。

## AI tool usage

- 工具：豆包（网页版对话）
- 解决的问题：
  1. Win8.1 32 位环境下 Git / GitHub 提交推送流程不熟（git status / add / commit / push 及报错排查）
  2. MAX98357A 功放无声排查（RTTTL 方案否决，改用官方 PlayAACFromPROGMEM 示例才出声）
  3. SSD1306 OLED 与 ESP8266 的 I2C 测试程序与接线方案
  4. 个人仓库证据目录结构与接线 / 测量 / 复盘文档模板
- 采纳的建议：
  - I2S 引脚按库固定值 LRC=GPIO2、BCLK=GPIO15、DIN=GPIO3
  - 仓库分 `photos/docs/tests/reports/data` 目录，视频不入库只放链接
  - 手册要求"失败片段也保留""不补造数据"，按此如实标注未完成项
- 本人核实方式：
  - 所有 Git 命令均为本人在 Git Bash 中逐条执行，结果用 `git status`、`git log --oneline` 亲自核对
  - 接线全部对照接线总图与拼装手册第 21–24 页，并逐根用万用表通断档确认
  - 文档中的电压 / 电流 / 通道数据均为我本人实测或手册明文，未测项标注"待测"，不采用 AI 推测值

> （注：部分内容由豆包 AI 生成）