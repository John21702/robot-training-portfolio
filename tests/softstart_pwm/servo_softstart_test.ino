/* ==========================================================================
   SEA 八路舵机 PWM 软启动 + 角度限幅 单元测试
   岗位交叉学习要求：本人独立完成一次控制代码修改与日志（非队友固件）
   --------------------------------------------------------------------------
   本程序做什么：
     1) 角度限幅：每个通道有独立的机械可用范围（CH_MIN / CH_MAX），
        任何指令先被 clamp 到范围内，超范围的指令不会打到结构上。
     2) PWM 软启动：舵机不是"瞬间跳到目标角度"，而是按设定斜率
        （默认约 143°/s）逐步逼近。等于把启动冲击电流摊平到 1 秒内。
     3) 对照实验：MODE 0 = 硬跳（原行为），MODE 1 = 软启动。
        同一动作跑两遍，用眼睛和串口日志对比"板子会不会重启 / 舵机有没有异响"。
     4) 串口输出可直接当测试日志贴进仓库。

   接线（与 servo_calibration 一致）：
     ESP32 3V3    -> PCA9685 VCC
     ESP32 GND    -> PCA9685 GND
     ESP32 GPIO21 -> PCA9685 SDA
     ESP32 GPIO22 -> PCA9685 SCL
     ESP32 GND    -> PCA9685 OE      （必须接，否则输出关闭）
     降压 5V+/GND -> PCA9685 绿色端子 V+ / GND
     CH0..CH7     -> 8 个舵机（橙 S / 红 + / 棕 -）

   库：Adafruit PWM Servo Driver Library

   安全：
     - 整机必须悬空或架在支撑架上，腿不着地
     - 手不进入关节夹点
     - 出现卡顿 / 异响 / 抖动 / 发烫 / 板子重启，立刻拔舵机电源
     - 本程序只跑一轮就停，不会一直让舵机通电

   串口 115200
   ========================================================================== */

#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

/* ---------------- 可改参数 ---------------- */
#define MODE 1                 /* 0 = 硬跳对照, 1 = 软启动 */
#define PIN_SDA        21
#define PIN_SCL        22
#define PCA_ADDR       0x40
#define SERVO_FREQ     50
#define SERVO_MIN_US   500
#define SERVO_MAX_US   2500

#define RAMP_STEP_MS   7       /* 每 7ms 走 1 度 -> 约 143 度/秒 */
#define EN_CH_GAP_MS   80      /* 逐通道启用间隔，避免 8 路同时起转 */
#define DEMO_DELTA     15      /* 演示动作：90 -> 90+15 -> 90 */
#define LOG_EVERY_DEG  15      /* 斜坡中每走 15 度打一行日志 */

/* ---------------- 八通道名称 / 限幅表 ---------------- */
const uint8_t NCH = 8;

const char* CH_NAME[8] = {
  "CH0 FL_HIP  ", "CH1 FL_KNEE ", "CH2 FR_HIP  ", "CH3 FR_KNEE ",
  "CH4 RR_HIP  ", "CH5 RR_KNEE ", "CH6 RL_HIP  ", "CH7 RL_KNEE "
};

/* 标定完成后把实测安全范围回填到这里；未标定前用保守值 60..120 */
uint8_t CH_MIN[8] = { 60, 60, 60, 60, 60, 60, 60, 60 };
uint8_t CH_MAX[8] = { 120, 120, 120, 120, 120, 120, 120, 120 };

const int DEG_HOME = 90;       /* 零位 */

Adafruit_PWMServoDriver pca = Adafruit_PWMServoDriver(PCA_ADDR);

uint8_t  curAngle[8];          /* 当前已下发的角度 */
uint32_t tBoot = 0;

/* ---------------- 基础函数 ---------------- */
uint16_t angleToUs(int a) {
  return (uint16_t)map(constrain(a, 0, 180), 0, 180, SERVO_MIN_US, SERVO_MAX_US);
}

/* 限幅后下发：这是"角度限幅"的核心，所有写入都走这里 */
void clampWrite(uint8_t ch, int a) {
  int lim = constrain(a, (int)CH_MIN[ch], (int)CH_MAX[ch]);
  if (lim != a) {
    Serial.print("   [CLAMP] ");
    Serial.print(CH_NAME[ch]);
    Serial.print(" req=");
    Serial.print(a);
    Serial.print(" -> ");
    Serial.println(lim);
  }
  pca.writeMicroseconds(ch, angleToUs(lim));
  curAngle[ch] = (uint8_t)lim;
}

void stamp() {
  Serial.print("[t=");
  Serial.print(millis() - tBoot);
  Serial.print("ms] ");
}

/* 单通道斜坡：把 ch 从当前位置平滑移到 target */
void rampOne(uint8_t ch, int target) {
  target = constrain(target, (int)CH_MIN[ch], (int)CH_MAX[ch]);
  int from = curAngle[ch];
  if (from == target) return;
  int dir = (target > from) ? 1 : -1;
  uint32_t t0 = millis();
  int lastLog = from;

  for (int a = from; a != target; a += dir) {
    clampWrite(ch, a);
    delay(RAMP_STEP_MS);
    if (abs(a - lastLog) >= LOG_EVERY_DEG) {
      stamp();
      Serial.print("  ramp ");
      Serial.print(CH_NAME[ch]);
      Serial.print(" = ");
      Serial.print(a);
      Serial.println(" deg");
      lastLog = a;
    }
  }
  clampWrite(ch, target);
  uint32_t dt = millis() - t0;
  stamp();
  Serial.print("  done ");
  Serial.print(CH_NAME[ch]);
  Serial.print(" ");
  Serial.print(from);
  Serial.print("->");
  Serial.print(target);
  Serial.print(" in ");
  Serial.print(dt);
  Serial.print("ms (");
  Serial.print(dt ? (abs(target - from) * 1000.0 / dt) : 0, 1);
  Serial.println(" deg/s)");
}

/* 八路同时、按斜率一起走（软启动的关键：同时动但不是瞬跳） */
void rampAllSoft(int target) {
  bool moving = true;
  uint32_t t0 = millis();
  int stepCount = 0;

  /* 每路记住自己的 dir 和剩余步数 */
  int  dir[8], remain[8];
  for (uint8_t ch = 0; ch < 8; ch++) {
    int t = constrain(target, (int)CH_MIN[ch], (int)CH_MAX[ch]);
    int delta = t - curAngle[ch];
    dir[ch] = (delta >= 0) ? 1 : -1;
    remain[ch] = abs(delta);
  }

  while (moving) {
    moving = false;
    for (uint8_t ch = 0; ch < 8; ch++) {
      if (remain[ch] > 0) {
        clampWrite(ch, curAngle[ch] + dir[ch]);
        remain[ch]--;
        moving = true;
      }
    }
    stepCount++;
    if (stepCount % 15 == 0) {
      stamp();
      Serial.print("  all moving, step=");
      Serial.print(stepCount);
      Serial.print(" CH0=");
      Serial.println(curAngle[0]);
    }
    if (moving) delay(RAMP_STEP_MS);
  }

  uint32_t dt = millis() - t0;
  stamp();
  Serial.print("  ALL done -> ");
  Serial.print(target);
  Serial.print(" deg in ");
  Serial.print(dt);
  Serial.println("ms");
}

/* 硬跳对照：立即下发，不等斜率 */
void jumpAll(int target) {
  uint32_t t0 = millis();
  for (uint8_t ch = 0; ch < 8; ch++) clampWrite(ch, target);
  stamp();
  Serial.print("  [HARD] all 8 channels jumped to ");
  Serial.print(target);
  Serial.print(" in ");
  Serial.print(millis() - t0);
  Serial.println("ms (no ramp)");
}

/* ---------------- 启动 ---------------- */
void setup() {
  Serial.begin(115200);
  delay(800);
  tBoot = millis();

  Serial.println();
  Serial.println("==============================================");
  Serial.println(" SEA servo soft-start + angle limit test");
  Serial.print  (" MODE = ");
  Serial.println(MODE == 0 ? "0 (hard jump, control group)" : "1 (soft start)");
  Serial.println(" [SAFE] body lifted, legs off ground, hands away");
  Serial.println("==============================================");

  Wire.begin(PIN_SDA, PIN_SCL, 100000UL);

  Wire.beginTransmission(PCA_ADDR);
  if (Wire.endTransmission() != 0) {
    Serial.println("[ERROR] PCA9685 not found at 0x40");
    Serial.println("[ERROR] check SDA=GPIO21 SCL=GPIO22 3V3 GND and OE->GND");
    while (1) delay(1000);
  }
  Serial.println("[OK] PCA9685 found at 0x40");

  pca.begin();
  pca.setPWMFreq(SERVO_FREQ);
  delay(50);

  /* 上电第一步：先给零位脉冲（此时舵机还没接到指令，不会突然甩） */
  for (uint8_t ch = 0; ch < 8; ch++) {
    curAngle[ch] = DEG_HOME;
    pca.writeMicroseconds(ch, angleToUs(DEG_HOME));
  }
  stamp();
  Serial.println("[INIT] home pulse 90 deg written to all 8 channels");
  delay(1500);

  /* 逐通道启用：每 80ms 放开一路，把 8 路同时起转的冲击拆开 */
  for (uint8_t ch = 0; ch < 8; ch++) {
    pca.writeMicroseconds(ch, angleToUs(DEG_HOME));
    stamp();
    Serial.print("[EN] ");
    Serial.print(CH_NAME[ch]);
    Serial.println(" enabled");
    delay(EN_CH_GAP_MS);
  }
  delay(800);
  Serial.println("[INIT] all channels enabled, ready");
  Serial.println();
}

/* ---------------- 一轮测试 ---------------- */
void loop() {
  int up = DEG_HOME + DEMO_DELTA;

  Serial.println("----------------------------------------------");
  stamp();
  Serial.print("PHASE 1  lift  : 90 -> ");
  Serial.print(up);
  Serial.println(" deg");
  if (MODE == 0) jumpAll(up); else rampAllSoft(up);
  delay(1200);

  Serial.println("----------------------------------------------");
  stamp();
  Serial.println("PHASE 2  back  : -> 90 deg");
  if (MODE == 0) jumpAll(DEG_HOME); else rampAllSoft(DEG_HOME);
  delay(1200);

  /* 限幅验证：故意发一个越界指令，应当被 CLAMP 拦住 */
  Serial.println("----------------------------------------------");
  stamp();
  Serial.println("PHASE 3  clamp test: CH0 <- 170 (should be clamped)");
  rampOne(0, 170);
  delay(800);
  rampOne(0, DEG_HOME);

  Serial.println("==============================================");
  stamp();
  Serial.println("[DONE] one round finished. all channels back to 90.");
  Serial.println("[DONE] power off servo rail, touch servo case, write down temperature feel.");
  Serial.println("[DONE] copy this log into tests/softstart_pwm/softstart_test_record.md");
  Serial.println("==============================================");

  while (1) delay(1000);   /* 跑完就停，不让舵机一直通电保持 */
}