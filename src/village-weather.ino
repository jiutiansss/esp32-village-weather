// 村口天气牌 · ESP32 Village Weather Board
// 原创小项目：ESP32 + DHT22 + SSD1306 OLED，显示时间、温湿度、赶集倒计时
// 硬件：ESP32 开发板，OLED SDA=21 SCL=22，DHT22=GPIO4，按键=GPIO0，LED=GPIO2
// 依赖库：Adafruit SSD1306, Adafruit GFX, DHT sensor library, Adafruit Unified Sensor
// 时间同步：NTP，时区 Asia/Shanghai（UTC+8）

#include <WiFi.h>
#include <time.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// ---------- 改这里 ----------
const char* WIFI_SSID = "your-wifi";
const char* WIFI_PASS = "your-password";
// 赶集周期：每 3 天一次，从这个日期开始算（2026-12-09 是赶集日）
const int MARKET_START_YEAR  = 2026;
const int MARKET_START_MONTH = 12;
const int MARKET_START_DAY   = 9;
// --------------------------

#define OLED_W 128
#define OLED_H 64
#define OLED_ADDR 0x3C
#define DHT_PIN 4
#define DHT_TYPE DHT22
#define BTN_PIN 0
#define LED_PIN 2

Adafruit_SSD1306 display(OLED_W, OLED_H, &Wire, -1);
DHT dht(DHT_PIN, DHT_TYPE);

const char* NTP_SERVER = "ntp.aliyun.com";
const long GMT_OFFSET = 8 * 3600;   // UTC+8
const int DAYLIGHT = 0;

enum Page { PAGE_TIME, PAGE_WEATHER, PAGE_MARKET, PAGE_COUNT };
Page page = PAGE_TIME;

float temperature = NAN;
float humidity = NAN;
bool sensorOk = false;
bool wifiOk = false;
bool useFahrenheit = false;

unsigned long lastSensorMs = 0;
unsigned long lastPageMs = 0;
unsigned long btnDownMs = 0;
bool btnPressed = false;
unsigned long lastLedMs = 0;
bool ledState = false;

// 把年月日转成自 1970-01-01 的天数（Howard Hinnant 算法，公历）
static long daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const long era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (long)doe - 719468;
}

// 今天离下一个赶集日还有几天（0 = 今天就是赶集日）
static int daysToMarket(struct tm& t) {
  long start = daysFromCivil(MARKET_START_YEAR, MARKET_START_MONTH, MARKET_START_DAY);
  long today = daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
  long diff = (today - start) % 3;
  if (diff < 0) diff += 3;
  return (int)((3 - diff) % 3);
}

static void showCenter(const char* line1, const char* line2) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10);
  display.println(line1);
  display.setCursor(0, 30);
  display.setTextSize(2);
  display.println(line2);
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED 初始化失败");
    while (true) delay(1000);
  }
  dht.begin();
  showCenter("村口天气牌", "启动中...");

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) delay(500);
  wifiOk = (WiFi.status() == WL_CONNECTED);
  Serial.println(wifiOk ? "WiFi 已连接" : "WiFi 连接失败，将只显示传感器数据");

  if (wifiOk) {
    configTime(GMT_OFFSET, DAYLIGHT, NTP_SERVER);
    struct tm t;
    if (!getLocalTime(&t, 5000)) Serial.println("NTP 对时失败");
  }
}

void loop() {
  unsigned long now = millis();

  // 每 10 秒读一次温湿度
  if (now - lastSensorMs > 10000) {
    lastSensorMs = now;
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    sensorOk = !isnan(h) && !isnan(t);
    if (sensorOk) { humidity = h; temperature = t; }
    Serial.printf("传感器 %s 温度 %.1f 湿度 %.1f\n",
                  sensorOk ? "OK" : "失败", temperature, humidity);
  }

  // 按键：短按切页，长按 2 秒切换 摄氏/华氏
  int btn = digitalRead(BTN_PIN);
  if (btn == LOW && !btnPressed) {
    btnPressed = true;
    btnDownMs = now;
  } else if (btn == HIGH && btnPressed) {
    btnPressed = false;
    if (now - btnDownMs >= 2000) {
      useFahrenheit = !useFahrenheit;
    } else {
      page = (Page)((page + 1) % PAGE_COUNT);
      lastPageMs = now;
    }
  }

  // 15 秒自动翻页
  if (now - lastPageMs > 15000) {
    lastPageMs = now;
    page = (Page)((page + 1) % PAGE_COUNT);
  }

  // 赶集日 LED 慢闪，否则熄灭
  struct tm t;
  bool timeOk = getLocalTime(&t);
  int toMarket = timeOk ? daysToMarket(t) : -1;
  if (toMarket == 0) {
    if (now - lastLedMs > 500) {
      lastLedMs = now;
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState ? HIGH : LOW);
    }
  } else {
    digitalWrite(LED_PIN, LOW);
  }

  // ---------- 画屏 ----------
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  if (page == PAGE_TIME) {
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println(wifiOk ? "时间 (NTP)" : "时间 (未联网)");
    if (timeOk) {
      char buf[32];
      display.setTextSize(2);
      display.setCursor(0, 16);
      snprintf(buf, sizeof(buf), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
      display.println(buf);
      display.setTextSize(1);
      display.setCursor(0, 44);
      snprintf(buf, sizeof(buf), "%04d-%02d-%02d 星期%d",
               t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
               t.tm_wday == 0 ? 7 : t.tm_wday);
      display.println(buf);
    } else {
      display.setTextSize(2);
      display.setCursor(0, 20);
      display.println("对时失败");
    }
  } else if (page == PAGE_WEATHER) {
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("温湿度 (DHT22)");
    if (sensorOk) {
      float shown = useFahrenheit ? temperature * 9.0 / 5.0 + 32 : temperature;
      char buf[32];
      display.setTextSize(2);
      display.setCursor(0, 16);
      snprintf(buf, sizeof(buf), "%.1f %c", shown, useFahrenheit ? 'F' : 'C');
      display.println(buf);
      display.setTextSize(1);
      display.setCursor(0, 44);
      snprintf(buf, sizeof(buf), "湿度 %.0f%%  长按切换单位", humidity);
      display.println(buf);
    } else {
      display.setTextSize(2);
      display.setCursor(0, 20);
      display.println("传感器失败");
    }
  } else {  // PAGE_MARKET
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("赶集 (3天一次)");
    display.setTextSize(2);
    display.setCursor(0, 16);
    if (toMarket == 0) {
      display.println("今天赶集!");
    } else if (toMarket > 0) {
      char buf[32];
      snprintf(buf, sizeof(buf), "%d 天后赶集", toMarket);
      display.println(buf);
    } else {
      display.println("对时失败");
    }
    display.setTextSize(1);
    display.setCursor(0, 44);
    display.println("短按切页 长按换单位");
  }

  display.display();
  delay(200);
}
