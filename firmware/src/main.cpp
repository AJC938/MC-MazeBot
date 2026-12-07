/*
 * =====================================================================
 *  روبوت حل المتاهة (قاعدة اليد اليسرى) + لاين فولور (PID)
 *  + صفحة ويب للمعايرة من الجوال
 * ---------------------------------------------------------------------
 *  المتحكم: ESP32-S3
 *  في Arduino IDE: Board = "ESP32S3 Dev Module"
 *  ولو موصل على منفذ USB (مو UART) خل: Tools > USB CDC On Boot = Enabled
 *  الحساسات: ألترا سونيك قدام - IR يسار - YL-70 (4 قنوات) للخط
 *  الموتورات: DC مع L298N (بدون إنكودر -> اللفات بالوقت)
 * =====================================================================
 *
 *  صفحة المعايرة:
 *   1) شغلوا الروبوت
 *   2) من الجوال اتصلوا بشبكة WiFi اسمها  MazeBot   (الباسورد: 12345678)
 *   3) افتحوا المتصفح على:  http://192.168.4.1
 *
 *  الأولوية في المتاهة (اليد اليسرى):  يسار > قدام > يمين > رجوع
 *  زر BOOT على البورد = يبدأ المتاهة (أو اللاين فولور - من الإعدادات)
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "web_page.h"

// =====================================================================
//  ⚠️⚠️ مفتاح المسابقة ⚠️⚠️
//  false = تدريب: الواي فاي وصفحة المعايرة شغالين
//  true  = مسابقة: الواي فاي مطفي بالكامل (القاعدة 4.2 - المخالفة = استبعاد)
//  عايروا واحفظوا من الصفحة أول، بعدين خلوها true وارفعوا الكود
//  (القيم المحفوظة تبقى - بس لا تفعّلون Erase All Flash وقت الرفع)
// =====================================================================
const bool COMPETITION_MODE = true;

// =====================================================================
//  الشبكة
// =====================================================================
const char* WIFI_SSID = "MazeBot";
const char* WIFI_PASS = "12345678";   // لازم 8 أحرف أو أكثر

// =====================================================================
//  الأطراف (Pins) - ESP32-S3
// =====================================================================
//  لا تستخدمون في الـ S3:
//   26-32  -> الفلاش
//   33-37  -> الـ PSRAM (في بوردات N8R8 / N16R8)
//   19, 20 -> USB
//   43, 44 -> Serial (UART0)
//   0, 3, 45, 46 -> Strapping (تأثر على الإقلاع)
//   48 (أو 38) -> غالبا عليه RGB LED في بورد DevKitC-1
// =====================================================================
// موتور يسار (L298N: ENA, IN1, IN2)
const int PIN_ENA = 9;
const int PIN_IN1 = 10;
const int PIN_IN2 = 11;
// موتور يمين (L298N: ENB, IN3, IN4)
const int PIN_ENB = 12;
const int PIN_IN3 = 13;
const int PIN_IN4 = 14;

// ألترا سونيك (HC-SR04) - VCC على 5V
// تنبيه: ECHO يطلع 5V -> لازم مقسم جهد (1k + 2k) قبل ما يدخل الـ ESP32-S3
const int PIN_TRIG = 15;
const int PIN_ECHO = 16;

// IR اليسار (ديجيتال) - حساس الجدار
const int PIN_IR_LEFT = 17;

// YL-70 (4 قنوات) من يسار الروبوت ليمينه (وانتم واقفين وراه)
// انتبهوا: من تحت الروبوت الترتيب يطلع معكوس!
// غذّوا الموديول على 3.3V عشان خرجه ما يزيد عن 3.3V
const int PIN_LINE[4] = {4, 5, 6, 7};

// زر البداية: زر BOOT اللي على بورد الـ ESP32
const int PIN_START_BTN = 0;

// =====================================================================
//  إعدادات ثابتة (ما تتغير من الموقع)
// =====================================================================
// الألترا سونيك
const unsigned long US_TIMEOUT_US = 12000;   // ~2 متر
const float         US_MAX_CM     = 200.0;

// PWM
const int PWM_FREQ = 1000;
const int PWM_RES  = 8;
const int PWM_CH_LEFT  = 0;  // للنسخ القديمة من مكتبة ESP32
const int PWM_CH_RIGHT = 1;

// =====================================================================
//  كل القيم اللي تتعدل من صفحة الويب
//  (القيم هنا افتراضية - اللي تحفظونها من الصفحة تنحفظ في الذاكرة)
// =====================================================================
// ---- اللاين فولور ----
float LINE_KP         = 4.0;
float LINE_KI         = 0.0;
float LINE_KD         = 25.0;
float LINE_BASE_SPEED = 150;
float LINE_MIN_SPEED  = 90;
float LINE_SLOWDOWN   = 2.5;
float LOST_SPIN_SPEED = 140;
float LOST_TIMEOUT_MS = 1500;

// ---- المتاهة ----
float BASE_SPEED        = 160;
float TURN_SPEED        = 170;
float LEFT_TRIM         = 1.00;
float RIGHT_TRIM        = 1.00;
float TURN_LEFT_90_MS   = 330;
float TURN_RIGHT_90_MS  = 330;
float SETTLE_MS         = 120;
float LEFT_CLEAR_MS     = 180;
float ENTER_CORRIDOR_MS = 350;
float FRONT_STOP_CM     = 7.0;
float FRONT_OPEN_CM     = 15.0;
bool  WALL_HUG          = true;    // يمشي لاصق في الجدار اليسار
float HUG_STEER         = 25;      // قوة التصحيح لما يقرب أو يبعد عن الجدار
float SEEK_STEER        = 35;      // قوة البحث عن الجدار بعد اللفات
float SEEK_MAX_MS       = 1200;    // أقصى وقت يدور فيه على الجدار بعد اللفة

// ---- الحساسات والهاردوير ----
bool  IR_ACTIVE_LOW      = true;   // أغلب موديولات IR تعطي LOW لما تشوف جسم
float IR_OPEN_CONFIRM_MS = 250;    // الفتحة لازم تستمر كذا عشان نصدقها (أطول من التمايل العادي)
float IR_MAX_MM          = 73;     // أقصى مسافة يشوفها الـ IR (للحساب في الموقع بس)
float CORRIDOR_MM        = 400;    // عرض الممر (للحساب في الموقع بس)
float ROBOT_WIDTH_MM     = 195;    // عرض الروبوت (للحساب في الموقع بس)
bool  LINE_BLACK_IS_HIGH = true;   // YL-70 غالبا يعطي HIGH على الأسود
float LINE_MIN_CHANNELS  = 1;      // كم حساس لازم يشوف الخط عشان يتحول للاين فولور
float LINE_CONFIRM_MS    = 40;     // الخط لازم يستمر كذا عشان نتحول
float LINE_POS_MM[4]     = {-25.0, -7.5, 7.5, 25.0}; // مكان كل حساس خط من نص الروبوت
bool  LEFT_MOTOR_INVERT  = false;  // لو موتور يمشي بالعكس
bool  RIGHT_MOTOR_INVERT = false;
float US_INTERVAL_MS     = 30;     // بين كل قراءة ألترا سونيك والثانية

// ---- متقدم ----
float MAX_LEFT_STREAK  = 4;        // كم لفة يسار ورا بعض = يدور حول نفسه
float STREAK_RESET_MS  = 1500;     // مشي مستقيم كذا يصفر العداد
float LINE_PID_MS      = 5;        // كل كم ملي ثانية نحسب الـ PID
float LINE_I_LIMIT     = 1000;     // حد التكامل (Anti-windup)
float TEST_STRAIGHT_MS = 2000;     // مدة اختبار المشي المستقيم
float END_CONFIRM_MS   = 300;      // كل الحساسات على أسود كذا = مربع النهاية
float END_INSIDE_MS    = 350;      // يكمل كذا بعد ما يشوف مربع النهاية عشان يصير جواه بالكامل
float LINE_START_IGNORE_MS = 2500; // يتجاهل الأسود الكامل أول كذا (مربع البداية)

struct Param {
  const char* key;    // اسم قصير (للذاكرة والرابط) - أقل من 15 حرف
  const char* label;  // الاسم اللي يطلع في الصفحة
  const char* group;  // line / maze / sens / adv
  char type;          // 'f' رقم  -  'b' نعم/لا
  float* f;
  bool*  b;
  float def, minV, maxV, step;
};

#define PF(k, l, g, p, d, mn, mx, st) {k, l, g, 'f', p, nullptr, d, mn, mx, st}
#define PB(k, l, g, p, d)             {k, l, g, 'b', nullptr, p, (float)(d), 0, 1, 1}

Param PARAMS[] = {
  // ---------------- اللاين فولور ----------------
  PF("kp",     "Kp - الاستجابة للانحراف",            "line", &LINE_KP,         4.0,  0,   30,    0.1),
  PF("ki",     "Ki - تصحيح الانحراف المستمر",         "line", &LINE_KI,         0.0,  0,   2,     0.01),
  PF("kd",     "Kd - يخفف التمايل",                  "line", &LINE_KD,         25.0, 0,   200,   0.5),
  PF("lbase",  "السرعة الأساسية",                     "line", &LINE_BASE_SPEED, 150,  0,   255,   1),
  PF("lmin",   "أقل سرعة في المنعطف",                 "line", &LINE_MIN_SPEED,  90,   0,   255,   1),
  PF("lslow",  "تخفيف السرعة لكل 1 ملي انحراف",       "line", &LINE_SLOWDOWN,   2.5,  0,   10,    0.1),
  PF("lspin",  "سرعة اللف لما يضيع الخط",             "line", &LOST_SPIN_SPEED, 140,  0,   255,   1),
  PF("llost",  "لما يضيع الخط: يغير اتجاه البحث كل (ms)", "line", &LOST_TIMEOUT_MS, 1500, 200, 10000, 100),
  PF("endc",   "تأكيد مربع النهاية (ms)",             "line", &END_CONFIRM_MS,  300,  50,  2000,  10),
  PF("endin",  "يكمل جوا مربع النهاية (ms)",          "line", &END_INSIDE_MS,   350,  0,   2000,  10),
  PF("lstign", "يتجاهل مربع البداية أول (ms)",        "line", &LINE_START_IGNORE_MS, 2500, 0, 10000, 100),

  // ---------------- المتاهة ----------------
  PF("mbase",  "سرعة المشي",                          "maze", &BASE_SPEED,        160,  0,   255,  1),
  PF("mturn",  "سرعة اللف",                           "maze", &TURN_SPEED,        170,  0,   255,  1),
  PF("ltrim",  "تصحيح الموتور اليسار",                "maze", &LEFT_TRIM,         1.0,  0.5, 1.5,  0.01),
  PF("rtrim",  "تصحيح الموتور اليمين",                "maze", &RIGHT_TRIM,        1.0,  0.5, 1.5,  0.01),
  PF("t90l",   "وقت لفة 90 يسار (ms)",                "maze", &TURN_LEFT_90_MS,   330,  50,  1500, 5),
  PF("t90r",   "وقت لفة 90 يمين (ms)",                "maze", &TURN_RIGHT_90_MS,  330,  50,  1500, 5),
  PF("settle", "وقفة بعد اللفة (ms)",                 "maze", &SETTLE_MS,         120,  0,   500,  10),
  PF("lclear", "يكمل قبل اللفة يسار (ms)",            "maze", &LEFT_CLEAR_MS,     180,  0,   1000, 10),
  PF("enter",  "يتجاهل الـ IR بعد اللفة (ms)",         "maze", &ENTER_CORRIDOR_MS, 350,  0,   1500, 10),
  PF("fstop",  "يوقف قبل الجدار (سم)",                "maze", &FRONT_STOP_CM,     7.0,  2,   30,   0.5),
  PF("fopen",  "يعتبر الطريق مفتوح فوق (سم)",          "maze", &FRONT_OPEN_CM,     15.0, 5,   60,   0.5),
  PB("hug",    "امشِ لاصق في الجدار اليسار",           "maze", &WALL_HUG,          true),
  PF("hugst",  "قوة التصحيح عن الجدار",               "maze", &HUG_STEER,         25,   0,   150,  1),
  PF("seekst", "قوة البحث عن الجدار بعد اللفة",        "maze", &SEEK_STEER,        35,   0,   150,  1),
  PF("seekmx", "أقصى وقت بحث عن الجدار (ms)",         "maze", &SEEK_MAX_MS,       1200, 0,   5000, 50),

  // ---------------- الحساسات والهاردوير ----------------
  PF("irmax",  "أقصى مسافة يشوفها الـ IR (ملي)",       "sens", &IR_MAX_MM,          73,   10,  300,  1),
  PF("corr",   "عرض الممر (ملي)",                     "sens", &CORRIDOR_MM,        400,  50,  600,  5),
  PF("rwidth", "عرض الروبوت (ملي)",                   "sens", &ROBOT_WIDTH_MM,     195,  50,  400,  1),
  PB("irlow",  "الـ IR يعطي LOW لما يشوف الجدار",      "sens", &IR_ACTIVE_LOW,      true),
  PF("irconf", "تأكيد الفتحة يسار (ms)",              "sens", &IR_OPEN_CONFIRM_MS, 250,  0,   1500, 10),
  PB("lhigh",  "حساسات الخط تعطي HIGH على الأسود",    "sens", &LINE_BLACK_IS_HIGH, true),
  PF("lp1",    "مكان حساس الخط 1 - أقصى اليسار (ملي)", "sens", &LINE_POS_MM[0],    -25,  -80, 80,   0.5),
  PF("lp2",    "مكان حساس الخط 2 (ملي)",              "sens", &LINE_POS_MM[1],     -7.5, -80, 80,   0.5),
  PF("lp3",    "مكان حساس الخط 3 (ملي)",              "sens", &LINE_POS_MM[2],     7.5,  -80, 80,   0.5),
  PF("lp4",    "مكان حساس الخط 4 - أقصى اليمين (ملي)", "sens", &LINE_POS_MM[3],    25,   -80, 80,   0.5),
  PB("linv",   "اعكس اتجاه الموتور اليسار",           "sens", &LEFT_MOTOR_INVERT,  false),
  PB("rinv",   "اعكس اتجاه الموتور اليمين",           "sens", &RIGHT_MOTOR_INVERT, false),
  PF("usint",  "الوقت بين قراءات الألترا سونيك (ms)",  "sens", &US_INTERVAL_MS,     30,   15,  200,  5),

  // ---------------- متقدم ----------------
  PF("streak", "كم لفة يسار ورا بعض = يدور بمكانه",   "adv",  &MAX_LEFT_STREAK,    4,    1,   20,    1),
  PF("strst",  "مشي مستقيم يصفر عداد اللفات (ms)",    "adv",  &STREAK_RESET_MS,    1500, 100, 10000, 100),
  PF("pidms",  "كل كم ms نحسب الـ PID",               "adv",  &LINE_PID_MS,        5,    1,   50,    1),
  PF("ilim",   "حد التكامل Ki (Anti-windup)",        "adv",  &LINE_I_LIMIT,       1000, 0,   10000, 50),
  PF("tstr",   "مدة اختبار المشي السيدا (ms)",        "adv",  &TEST_STRAIGHT_MS,   2000, 200, 10000, 100),
};
const int PARAM_COUNT = sizeof(PARAMS) / sizeof(PARAMS[0]);

float getParam(const Param& p) { return p.type == 'b' ? (*p.b ? 1.0f : 0.0f) : *p.f; }

void setParam(Param& p, float v) {
  v = constrain(v, p.minV, p.maxV);
  if (p.type == 'b') *p.b = (v >= 0.5f);
  else               *p.f = v;
}

Preferences prefs;
WebServer server(80);

// =====================================================================
//  الحالات (State Machine)
// =====================================================================
enum State {
  IDLE,            // واقف ينتظر أمر
  FORWARD,         // يمشي سيدا ويراقب
  LEFT_APPROACH,   // شاف فتحة يسار، يكمل لين يصير في نصها
  TURN_LEFT,       // يلف يسار 90
  ENTER_CORRIDOR,  // يدخل الممر الجديد ويتجاهل الـ IR
  FRONT_BLOCKED,   // قدامه جدار، يوقف ويقرر
  TURN_RIGHT,      // يلف يمين 90
  CHECK_RIGHT,     // يقيس بعد اللفة يمين: مفتوح ولا مسدود؟
  TURN_BACK,       // يلف يمين 90 ثانية (U-turn كامل)
  LINE_FOLLOW,     // يمشي على الخط
  LINE_END,        // وصل مربع النهاية، يدخل جواه ويوقف
  TEST_STRAIGHT,   // اختبار: يمشي سيدا ثانيتين
  TEST_TURN_L,     // اختبار: لفة 90 يسار
  TEST_TURN_R      // اختبار: لفة 90 يمين
};

const char* stateName(State s) {
  switch (s) {
    case IDLE:           return "IDLE";
    case FORWARD:        return "FORWARD";
    case LEFT_APPROACH:  return "LEFT_APPROACH";
    case TURN_LEFT:      return "TURN_LEFT";
    case ENTER_CORRIDOR: return "ENTER_CORRIDOR";
    case FRONT_BLOCKED:  return "FRONT_BLOCKED";
    case TURN_RIGHT:     return "TURN_RIGHT";
    case CHECK_RIGHT:    return "CHECK_RIGHT";
    case TURN_BACK:      return "TURN_BACK";
    case LINE_FOLLOW:    return "LINE_FOLLOW";
    case LINE_END:       return "LINE_END";
    case TEST_STRAIGHT:  return "TEST_STRAIGHT";
    case TEST_TURN_L:    return "TEST_TURN_L";
    case TEST_TURN_R:    return "TEST_TURN_R";
  }
  return "?";
}

State state = IDLE;
unsigned long stateStart = 0;

void setState(State s) {
  state = s;
  stateStart = millis();
  Serial.print("[");
  Serial.print(millis());
  Serial.print("] -> ");
  Serial.println(stateName(s));
}

float inStateMs() { return (float)(millis() - stateStart); }

// =====================================================================
//  الموتورات
// =====================================================================
void pwmSetup() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_ENA, PWM_FREQ, PWM_RES);
  ledcAttach(PIN_ENB, PWM_FREQ, PWM_RES);
#else
  ledcSetup(PWM_CH_LEFT, PWM_FREQ, PWM_RES);
  ledcSetup(PWM_CH_RIGHT, PWM_FREQ, PWM_RES);
  ledcAttachPin(PIN_ENA, PWM_CH_LEFT);
  ledcAttachPin(PIN_ENB, PWM_CH_RIGHT);
#endif
}

void pwmWrite(int pin, int channel, int duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  (void)channel;
  ledcWrite(pin, duty);
#else
  (void)pin;
  ledcWrite(channel, duty);
#endif
}

void setOneMotor(int en, int ch, int inA, int inB, int speed, bool invert) {
  if (invert) speed = -speed;
  speed = constrain(speed, -255, 255);
  if (speed > 0) {
    digitalWrite(inA, HIGH);
    digitalWrite(inB, LOW);
  } else if (speed < 0) {
    digitalWrite(inA, LOW);
    digitalWrite(inB, HIGH);
  } else {
    digitalWrite(inA, LOW);
    digitalWrite(inB, LOW);
  }
  pwmWrite(en, ch, abs(speed));
}

// السرعات من -255 إلى 255
void drive(int left, int right) {
  setOneMotor(PIN_ENA, PWM_CH_LEFT,  PIN_IN1, PIN_IN2, (int)(left * LEFT_TRIM),   LEFT_MOTOR_INVERT);
  setOneMotor(PIN_ENB, PWM_CH_RIGHT, PIN_IN3, PIN_IN4, (int)(right * RIGHT_TRIM), RIGHT_MOTOR_INVERT);
}

void forward()   { drive((int)BASE_SPEED, (int)BASE_SPEED); }
void spinLeft()  { drive(-(int)TURN_SPEED, (int)TURN_SPEED); }
void spinRight() { drive((int)TURN_SPEED, -(int)TURN_SPEED); }

// فرملة: نفس الإشارة على طرفي الموتور = يوقف فورا بدل ما يكمل بالزخم
void brake() {
  digitalWrite(PIN_IN1, HIGH); digitalWrite(PIN_IN2, HIGH);
  digitalWrite(PIN_IN3, HIGH); digitalWrite(PIN_IN4, HIGH);
  pwmWrite(PIN_ENA, PWM_CH_LEFT, 255);
  pwmWrite(PIN_ENB, PWM_CH_RIGHT, 255);
}

void stopMotors() { drive(0, 0); }

// =====================================================================
//  الألترا سونيك (Median لآخر 3 قراءات)
// =====================================================================
float usBuf[3] = {US_MAX_CM, US_MAX_CM, US_MAX_CM};
int usIdx = 0;
unsigned long lastUsRead = 0;

float readUltrasonicOnce() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long us = pulseIn(PIN_ECHO, HIGH, US_TIMEOUT_US);
  if (us == 0) return US_MAX_CM;  // ما رجع صدى = ما فيه جدار قريب
  return us / 58.0f;
}

float median3(float a, float b, float c) {
  if (a > b) { float t = a; a = b; b = t; }
  if (b > c) { float t = b; b = c; c = t; }
  if (a > b) { float t = a; a = b; b = t; }
  return b;
}

void updateUltrasonic() {
  if (millis() - lastUsRead < US_INTERVAL_MS) return;
  lastUsRead = millis();
  usBuf[usIdx] = readUltrasonicOnce();
  usIdx = (usIdx + 1) % 3;
}

float frontCm() { return median3(usBuf[0], usBuf[1], usBuf[2]); }

// قياس جديد كامل (يستخدم والروبوت واقف بعد اللفة)
float measureFrontNow() {
  for (int i = 0; i < 3; i++) {
    usBuf[i] = readUltrasonicOnce();
    delay((unsigned long)US_INTERVAL_MS);
  }
  lastUsRead = millis();
  return frontCm();
}

// =====================================================================
//  IR اليسار (مع Debounce بالوقت)
// =====================================================================
bool leftWallRaw() {
  int v = digitalRead(PIN_IR_LEFT);
  return IR_ACTIVE_LOW ? (v == LOW) : (v == HIGH);
}

unsigned long leftOpenSince = 0;  // 0 = فيه جدار
bool leftOpenConfirmed = false;

void updateLeftIR() {
  if (leftWallRaw()) {
    leftOpenSince = 0;
    leftOpenConfirmed = false;
  } else {
    if (leftOpenSince == 0) leftOpenSince = millis();
    leftOpenConfirmed = (millis() - leftOpenSince >= IR_OPEN_CONFIRM_MS);
  }
}

void resetLeftIR() {
  leftOpenSince = 0;
  leftOpenConfirmed = false;
}

// ---------------------------------------------------------------------
//  المشي لاصق في الجدار اليسار
//  الـ IR يشوف لين ~73 ملي بس، والممر 40 سم -> لو مشى في النص ما يشوف الجدار.
//  فنخليه يتمايل على حد مدى الـ IR:
//    يشوف الجدار  -> يبعد شوي (يمين)
//    ما يشوفه     -> يقرب شوي (يسار)
//  والفتحة الحقيقية = "مفتوح" يستمر أطول من IR_OPEN_CONFIRM_MS
// ---------------------------------------------------------------------
void hugForward(float steer) {
  if (!WALL_HUG) { forward(); return; }
  int b = (int)BASE_SPEED, k = (int)steer;
  if (leftWallRaw()) drive(b + k, b - k);   // قريب من الجدار -> يبعد
  else               drive(b - k, b + k);   // بعيد -> يقرب
}

// =====================================================================
//  YL-70 (كشف الخط)
// =====================================================================
bool lineOnBlack(int i) {
  int v = digitalRead(PIN_LINE[i]);
  return LINE_BLACK_IS_HIGH ? (v == HIGH) : (v == LOW);
}

int lineChannelsOnBlack() {
  int n = 0;
  for (int i = 0; i < 4; i++) if (lineOnBlack(i)) n++;
  return n;
}

unsigned long lineSince = 0;

bool lineConfirmed() {
  if (lineChannelsOnBlack() >= LINE_MIN_CHANNELS) {
    if (lineSince == 0) lineSince = millis();
    return millis() - lineSince >= LINE_CONFIRM_MS;
  }
  lineSince = 0;
  return false;
}

// يرجع true لو فيه حساس يشوف الخط، ويحط مكان الخط (بالملي) في pos
bool readLinePosition(float &pos) {
  float sum = 0;
  int n = 0;
  for (int i = 0; i < 4; i++) {
    if (lineOnBlack(i)) { sum += LINE_POS_MM[i]; n++; }
  }
  if (n == 0) return false;
  pos = sum / n;
  return true;
}

// =====================================================================
//  الحماية من الدوران في المكان
// =====================================================================
int leftTurnStreak = 0;
unsigned long straightSince = 0;

// =====================================================================
//  سجل الخطأ (للرسم البياني في صفحة الويب)
// =====================================================================
const int ERR_BUF_SIZE = 256;
int8_t errBuf[ERR_BUF_SIZE];
uint32_t errSeq = 0;           // عدد العينات الكلي
const int8_t ERR_LOST = 127;   // علامة "ضاع الخط"

void recordError(int8_t e) {
  errBuf[errSeq % ERR_BUF_SIZE] = e;
  errSeq++;
}

// =====================================================================
//  اللاين فولور (PID)
// =====================================================================
//  الخطأ = متوسط مكان الحساسات اللي تشوف أسود (بالملي)
//    0   = الخط في النص بالضبط
//    سالب = الخط على يسار الروبوت -> يلف يسار
//    موجب = الخط على يمين الروبوت -> يلف يمين
//  لو ضاع الخط (زاوية 90 مثلا) يلف في مكانه باتجاه آخر مكان شافه فيه
// =====================================================================
float lineLastError = 0;
float linePrevError = 0;
float lineIntegral  = 0;
unsigned long lineLastPid = 0;
unsigned long lineLostSince = 0;
unsigned long allBlackSince = 0;

void lineFollowStep() {
  if (millis() - lineLastPid < LINE_PID_MS) return;
  lineLastPid = millis();

  float error;
  if (!readLinePosition(error)) {
    // ---- ضاع الخط ----
    recordError(ERR_LOST);
    lineIntegral = 0;
    if (lineLostSince == 0) lineLostSince = millis();
    // يلف باتجاه آخر مكان شاف فيه الخط، ولو طول يعكس الاتجاه (ما يوقف أبدا:
    // الوقوف أكثر من 3 ثواني يخصم نقطة)
    unsigned long lost = millis() - lineLostSince;
    bool flip = ((unsigned long)(lost / (unsigned long)max(1.0f, LOST_TIMEOUT_MS))) % 2 == 1;
    bool goLeft = (lineLastError < 0) != flip;
    int s = (int)LOST_SPIN_SPEED;
    if (goLeft) drive(-s, s);
    else        drive(s, -s);
    return;
  }
  lineLostSince = 0;

  // ---- مربع النهاية: كل الحساسات على أسود فترة كافية (بعد ما طلع من مربع البداية) ----
  if (lineChannelsOnBlack() == 4) {
    if (allBlackSince == 0) allBlackSince = millis();
    if (inStateMs() > LINE_START_IGNORE_MS && millis() - allBlackSince >= (unsigned long)END_CONFIRM_MS) {
      Serial.println("END SQUARE");
      setState(LINE_END);
      return;
    }
  } else {
    allBlackSince = 0;
  }

  recordError((int8_t)constrain((int)roundf(error), -100, 100));

  // ---- PID ----
  float derivative = error - linePrevError;
  linePrevError = error;
  // نحفظ الاتجاه بس لو الخط مو في النص (عشان نعرف وين نلف لو ضاع)
  if (error != 0) lineLastError = error;

  lineIntegral += error;
  if (lineIntegral >  LINE_I_LIMIT) lineIntegral =  LINE_I_LIMIT;
  if (lineIntegral < -LINE_I_LIMIT) lineIntegral = -LINE_I_LIMIT;

  float correction = LINE_KP * error + LINE_KI * lineIntegral + LINE_KD * derivative;

  // يخفف السرعة في المنعطفات
  int base = (int)(LINE_BASE_SPEED - fabsf(error) * LINE_SLOWDOWN);
  if (base < (int)LINE_MIN_SPEED) base = (int)LINE_MIN_SPEED;

  drive(base + (int)correction, base - (int)correction);
}

void startLineFollow() {
  lineLastError = 0;
  linePrevError = 0;
  lineIntegral  = 0;
  lineLostSince = 0;
  lineLastPid   = 0;
  allBlackSince = 0;
  setState(LINE_FOLLOW);
}

void startMaze() {
  resetLeftIR();
  leftTurnStreak = 0;
  lineSince = 0;
  straightSince = millis();
  setState(FORWARD);
}

// =====================================================================
//  حفظ وتحميل القيم
// =====================================================================
void loadParams() {
  prefs.begin("robot", true);
  for (int i = 0; i < PARAM_COUNT; i++) {
    setParam(PARAMS[i], prefs.getFloat(PARAMS[i].key, PARAMS[i].def));
  }
  prefs.end();
}

void saveParams() {
  prefs.begin("robot", false);
  for (int i = 0; i < PARAM_COUNT; i++) {
    prefs.putFloat(PARAMS[i].key, getParam(PARAMS[i]));
  }
  prefs.end();
  Serial.println("Params saved.");
}

void defaultParams() {
  for (int i = 0; i < PARAM_COUNT; i++) setParam(PARAMS[i], PARAMS[i].def);
}

// =====================================================================
//  سيرفر الويب
// =====================================================================
String jsonNum(float v) {
  if (isnan(v) || isinf(v)) return "null";
  return String(v, 3);
}

// GET /params -> قائمة القيم مع حدودها
void handleParams() {
  String s = "[";
  for (int i = 0; i < PARAM_COUNT; i++) {
    const Param& p = PARAMS[i];
    if (i) s += ",";
    s += "{\"k\":\"";  s += p.key;
    s += "\",\"l\":\""; s += p.label;
    s += "\",\"g\":\""; s += p.group;
    s += "\",\"t\":\""; s += (p.type == 'b') ? "b" : "f";
    s += "\",\"v\":";   s += jsonNum(getParam(p));
    s += ",\"d\":";     s += jsonNum(p.def);
    s += ",\"min\":";   s += jsonNum(p.minV);
    s += ",\"max\":";   s += jsonNum(p.maxV);
    s += ",\"st\":";    s += jsonNum(p.step);
    s += "}";
  }
  s += "]";
  server.send(200, "application/json", s);
}

// GET /set?kp=4.5&kd=20 -> يغير القيم فورا (بدون حفظ)
void handleSet() {
  int changed = 0;
  for (int a = 0; a < server.args(); a++) {
    String name = server.argName(a);
    for (int i = 0; i < PARAM_COUNT; i++) {
      if (name == PARAMS[i].key) {
        setParam(PARAMS[i], server.arg(a).toFloat());
        changed++;
      }
    }
  }
  server.send(200, "application/json", String("{\"changed\":") + changed + "}");
}

// GET /cmd?c=... -> أوامر
void handleCmd() {
  String c = server.arg("c");
  bool ok = true;
  if      (c == "stop")          { stopMotors(); setState(IDLE); }
  else if (c == "start_line")    { startLineFollow(); }
  else if (c == "start_maze")    { startMaze(); }
  else if (c == "test_straight") { setState(TEST_STRAIGHT); }
  else if (c == "test_left")     { setState(TEST_TURN_L); }
  else if (c == "test_right")    { setState(TEST_TURN_R); }
  else if (c == "save")          { saveParams(); }
  else if (c == "defaults")      { defaultParams(); }
  else if (c == "reload")        { loadParams(); }
  else ok = false;
  server.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

// GET /status?since=N -> قراءات الحساسات + عينات الخطأ الجديدة
void handleStatus() {
  uint32_t since = (uint32_t)server.arg("since").toInt();
  uint32_t from = since;
  if (errSeq > ERR_BUF_SIZE && from < errSeq - ERR_BUF_SIZE) from = errSeq - ERR_BUF_SIZE;
  if (from > errSeq) from = errSeq;

  float pos;
  bool hasLine = readLinePosition(pos);

  String s = "{\"state\":\"";
  s += stateName(state);
  s += "\",\"front\":"; s += jsonNum(frontCm());
  s += ",\"irL\":";     s += leftWallRaw() ? "1" : "0";
  s += ",\"line\":[";
  for (int i = 0; i < 4; i++) { if (i) s += ","; s += lineOnBlack(i) ? "1" : "0"; }
  s += "],\"pos\":";    s += hasLine ? jsonNum(pos) : String("null");
  s += ",\"seq\":";     s += errSeq;
  s += ",\"err\":[";
  for (uint32_t k = from; k < errSeq; k++) {
    if (k != from) s += ",";
    s += (int)errBuf[k % ERR_BUF_SIZE];
  }
  s += "]}";
  server.send(200, "application/json", s);
}

void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void setupWeb() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_SSID, WIFI_PASS);
  Serial.print("WiFi: ");
  Serial.print(WIFI_SSID);
  Serial.print("  ->  http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/params", handleParams);
  server.on("/set", handleSet);
  server.on("/cmd", handleCmd);
  server.on("/status", handleStatus);
  server.begin();
}

// =====================================================================
//  setup
// =====================================================================
void setup() {
  Serial.begin(115200);

  pinMode(PIN_IN1, OUTPUT); pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_IN3, OUTPUT); pinMode(PIN_IN4, OUTPUT);
  pwmSetup();
  stopMotors();

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_IR_LEFT, INPUT);
  for (int i = 0; i < 4; i++) pinMode(PIN_LINE[i], INPUT);
  pinMode(PIN_START_BTN, INPUT_PULLUP);

  loadParams();
  if (COMPETITION_MODE) {
    WiFi.mode(WIFI_OFF);
    Serial.println("COMPETITION MODE: WiFi OFF");
  } else {
    setupWeb();
  }

  Serial.println("Robot ready. Press BOOT: on the black square = line, else = maze.");
  setState(IDLE);
}

// =====================================================================
//  loop - الـ State Machine
// =====================================================================
void loop() {
  if (!COMPETITION_MODE) server.handleClient();

  // في اللاين فولور ما نقرأ الألترا سونيك عشان ما يأخر الـ PID
  if (state != LINE_FOLLOW) updateUltrasonic();
  updateLeftIR();

  // ملاحظة: المرحلتين منفصلات في القواعد، فما فيه انتقال تلقائي من المتاهة للخط
  // (وفي المتاهة فيه دوائر مرسومة على الأرض ممكن تلخبط حساسات الخط)

  switch (state) {

    case IDLE:
      // فرملة أول 300ms عشان يوقف فورا، وبعدها يفك الموتورات
      if (inStateMs() < 300) brake(); else stopMotors();
      if (digitalRead(PIN_START_BTN) == LOW) {
        delay(1000);  // ثانية عشان تشيل يدك
        // يعرف المرحلة بنفسه: لو واقف على مربع البداية الأسود = لاين فولور
        if (lineChannelsOnBlack() >= 3) startLineFollow();
        else                            startMaze();
      }
      break;

    // ---------------------------------------------------------------
    case FORWARD:
      // 1) الأولوية الأولى: فتحة يسار
      if (leftOpenConfirmed) {
        if (leftTurnStreak >= MAX_LEFT_STREAK) {
          // كثرت اللفات يسار ورا بعض -> غالبا يدور في مكانه، نتجاهل هذي الفتحة
          Serial.println("Left streak limit -> ignoring this opening");
          leftTurnStreak = 0;
          resetLeftIR();
          setState(ENTER_CORRIDOR);
          break;
        }
        setState(LEFT_APPROACH);
        break;
      }
      // 2) قدامه جدار
      if (frontCm() < FRONT_STOP_CM) {
        brake();
        setState(FRONT_BLOCKED);
        break;
      }
      // 3) يكمل سيدا (لاصق في الجدار اليسار)
      hugForward(HUG_STEER);
      if (millis() - straightSince > STREAK_RESET_MS) leftTurnStreak = 0;
      break;

    // ---------------------------------------------------------------
    case LEFT_APPROACH:
      // يكمل لقدام لين يصير في نص الفتحة (عشان ما يضرب طرف الجدار)
      if (frontCm() < FRONT_STOP_CM || inStateMs() >= LEFT_CLEAR_MS) {
        brake();
        setState(TURN_LEFT);
        break;
      }
      forward();
      break;

    // ---------------------------------------------------------------
    case TURN_LEFT:
      if (inStateMs() < SETTLE_MS / 2) {
        brake();                        // يوقف الزخم قبل اللفة
      } else if (inStateMs() < SETTLE_MS / 2 + TURN_LEFT_90_MS) {
        spinLeft();
      } else if (inStateMs() < SETTLE_MS / 2 + TURN_LEFT_90_MS + SETTLE_MS) {
        brake();
      } else {
        leftTurnStreak++;
        resetLeftIR();
        setState(ENTER_CORRIDOR);
      }
      break;

    // ---------------------------------------------------------------
    case ENTER_CORRIDOR:
      // يمشي جوا الممر الجديد ويتجاهل الفتحات عشان ما يلف مرتين على نفس الفتحة.
      // وفي نفس الوقت يدور على الجدار اليسار (بعد الرجوع للخلف مثلا يكون بعيد عنه)
      resetLeftIR();
      if (frontCm() < FRONT_STOP_CM) {
        brake();
        setState(FRONT_BLOCKED);
        break;
      }
      if (inStateMs() >= ENTER_CORRIDOR_MS) {
        // خلص وقت التجاهل: لو لقى الجدار أو خلص وقت البحث يرجع للمشي العادي
        if (!WALL_HUG || leftWallRaw() || inStateMs() >= ENTER_CORRIDOR_MS + SEEK_MAX_MS) {
          straightSince = millis();
          setState(FORWARD);
          break;
        }
      }
      hugForward(SEEK_STEER);
      break;

    // ---------------------------------------------------------------
    case FRONT_BLOCKED:
      // يوقف شوي عشان القراءات تثبت، وبعدين يقرر
      brake();
      if (inStateMs() < SETTLE_MS) break;
      if (!leftWallRaw()) setState(TURN_LEFT);   // يسار مفتوح
      else                setState(TURN_RIGHT);  // يسار وقدام مسدودين -> نجرب اليمين
      break;

    // ---------------------------------------------------------------
    case TURN_RIGHT:
      if (inStateMs() < TURN_RIGHT_90_MS) {
        spinRight();
      } else {
        brake();
        leftTurnStreak = 0;
        setState(CHECK_RIGHT);
      }
      break;

    // ---------------------------------------------------------------
    case CHECK_RIGHT: {
      if (inStateMs() < SETTLE_MS) { brake(); break; }
      float d = measureFrontNow();
      Serial.print("Right check: ");
      Serial.print(d, 1);
      Serial.println(" cm");
      resetLeftIR();
      if (d > FRONT_OPEN_CM) setState(ENTER_CORRIDOR);  // اليمين مفتوح
      else                   setState(TURN_BACK);       // طريق مسدود -> يكمل للخلف
      break;
    }

    // ---------------------------------------------------------------
    case TURN_BACK:
      if (inStateMs() < TURN_RIGHT_90_MS) {
        spinRight();
      } else if (inStateMs() < TURN_RIGHT_90_MS + SETTLE_MS) {
        brake();
      } else {
        resetLeftIR();
        setState(ENTER_CORRIDOR);
      }
      break;

    // ---------------------------------------------------------------
    case LINE_FOLLOW:
      lineFollowStep();
      break;

    case LINE_END:
      // يدخل جوا مربع النهاية بالكامل (القاعدة 10.6) وبعدين يوقف
      if (inStateMs() < END_INSIDE_MS) drive((int)LINE_MIN_SPEED, (int)LINE_MIN_SPEED);
      else setState(IDLE);
      break;

    // ---------------------------------------------------------------
    //  اختبارات المعايرة (من صفحة الويب)
    // ---------------------------------------------------------------
    case TEST_STRAIGHT:
      if (inStateMs() < TEST_STRAIGHT_MS) forward();
      else { brake(); setState(IDLE); }
      break;

    case TEST_TURN_L:
    case TEST_TURN_R:
      if (inStateMs() < (state == TEST_TURN_L ? TURN_LEFT_90_MS : TURN_RIGHT_90_MS)) {
        if (state == TEST_TURN_L) spinLeft(); else spinRight();
      } else {
        brake();
        setState(IDLE);
      }
      break;
  }
}
