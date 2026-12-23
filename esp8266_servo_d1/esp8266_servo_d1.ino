// esp8266_servo_d1.ino - Firmware ESP8266 dieu khien Servo 360/180 (D1/GPIO5) va LED (D8/GPIO15) qua UART (v1.2.0) - 2026-12-23
#include <Arduino.h>
#include <Servo.h>

#define SERVO_D1_PIN 5   // D1 tren NodeMCU / Wemos D1 Mini = GPIO5 (day tin hieu Servo)
#define LED_D8_PIN   15  // D8 = GPIO15 (Active-HIGH, LED bonus)

#define UART_BUF_SIZE 64
#define SWEEP_INTERVAL_MS 20
#define SWEEP_STEP_DEG 2
#define PULSE_MIN_MS 30
#define PULSE_MAX_MS 5000

Servo g_servo;
int g_angle = 90;
int g_speed = 0;
bool g_sweep = false;
int g_sweep_dir = 1;
unsigned long g_last_sweep_ms = 0;
bool g_pulse_active = false;
unsigned long g_pulse_end_ms = 0;
bool g_led_state = false;

char g_rx_buf[UART_BUF_SIZE];
uint8_t g_rx_len = 0;

/**
 * @brief Cat khoang trang dau/cuoi chuoi C tai cho.
 */
static char* trim_inplace(char* str) {
  while (*str == ' ' || *str == '\t' || *str == '\r' || *str == '\n') {
    str++;
  }
  size_t len = strlen(str);
  while (len > 0 && (str[len - 1] == ' ' || str[len - 1] == '\t' || str[len - 1] == '\r' || str[len - 1] == '\n')) {
    str[--len] = '\0';
  }
  return str;
}

/**
 * @brief Dam bao Servo da duoc attach vao chan D1/GPIO5 truoc khi phat xung.
 */
static void ensure_servo_attached(void) {
  if (!g_servo.attached()) {
    g_servo.attach(SERVO_D1_PIN, 500, 2400);  // Ho tro ca 0..180 do va xung 1000..2000us cho 360
  }
}

/**
 * @brief Dung cung Servo: reset trang thai, dua xung ve 1500us, detach va keo LOW tuyet doi.
 */
static void stop_servo_hard(void) {
  g_sweep = false;
  g_pulse_active = false;
  g_speed = 0;
  if (g_servo.attached()) {
    g_servo.writeMicroseconds(1500);
    delay(15);
    g_servo.detach();
  }
  pinMode(SERVO_D1_PIN, OUTPUT);
  digitalWrite(SERVO_D1_PIN, LOW);
}

/**
 * @brief Xu ly mot dong lenh UART hoan chinh.
 */
static void handle_uart_line(char* raw_line) {
  char* cmd = trim_inplace(raw_line);
  if (cmd[0] == '\0') {
    return;
  }

  if (strcmp(cmd, "STOP") == 0) {
    stop_servo_hard();
    Serial.println("OK:STOPPED");
  } else if (strncmp(cmd, "SPIN:", 5) == 0) {
    int speed = atoi(cmd + 5);
    if (speed < -100) speed = -100;
    if (speed > 100) speed = 100;
    if (speed == 0) {
      stop_servo_hard();
      Serial.println("OK:SPIN=0(STOPPED)");
    } else {
      g_sweep = false;
      g_pulse_active = false;
      g_speed = speed;
      ensure_servo_attached();
      int us = 1500 + speed * 5;
      g_servo.writeMicroseconds(us);
      Serial.print("OK:SPIN=");
      Serial.println(speed);
    }
  } else if (strncmp(cmd, "PULSE:", 6) == 0) {
    char* colon = strchr(cmd + 6, ':');
    if (colon == NULL) {
      Serial.println("ERR:BAD_PULSE");
      return;
    }
    int speed = atoi(cmd + 6);
    long ms = atol(colon + 1);
    if (speed < -100) speed = -100;
    if (speed > 100) speed = 100;
    if (ms < PULSE_MIN_MS) ms = PULSE_MIN_MS;
    if (ms > PULSE_MAX_MS) ms = PULSE_MAX_MS;

    if (speed == 0) {
      stop_servo_hard();
      Serial.println("OK:STOPPED");
    } else {
      g_sweep = false;
      g_speed = speed;
      ensure_servo_attached();
      int us = 1500 + speed * 5;
      g_servo.writeMicroseconds(us);
      g_pulse_active = true;
      g_pulse_end_ms = millis() + (unsigned long)ms;
      Serial.print("OK:PULSE=");
      Serial.print(speed);
      Serial.print(",");
      Serial.print(ms);
      Serial.println("ms");
    }
  } else if (strncmp(cmd, "SERVO:", 6) == 0) {
    int deg = atoi(cmd + 6);
    if (deg < 0) deg = 0;
    if (deg > 180) deg = 180;
    g_sweep = false;
    g_pulse_active = false;
    g_speed = 0;
    ensure_servo_attached();
    g_angle = deg;
    g_servo.write(deg);
    Serial.print("OK:SERVO=");
    Serial.println(deg);
  } else if (strcmp(cmd, "SWEEP:1") == 0) {
    g_pulse_active = false;
    g_speed = 0;
    ensure_servo_attached();
    g_sweep = true;
    g_last_sweep_ms = millis();
    Serial.println("OK:SWEEP=1");
  } else if (strcmp(cmd, "SWEEP:0") == 0) {
    stop_servo_hard();
    Serial.println("OK:SWEEP=0");
  } else if (strcmp(cmd, "LED:1") == 0) {
    g_led_state = true;
    digitalWrite(LED_D8_PIN, HIGH);
    Serial.println("OK:LED=1");
  } else if (strcmp(cmd, "LED:0") == 0) {
    g_led_state = false;
    digitalWrite(LED_D8_PIN, LOW);
    Serial.println("OK:LED=0");
  } else if (strcmp(cmd, "PING") == 0) {
    Serial.print("OK:VER=1.2.0,ATTACHED=");
    Serial.print(g_servo.attached() ? 1 : 0);
    Serial.print(",ANGLE=");
    Serial.print(g_angle);
    Serial.print(",SPEED=");
    Serial.println(g_speed);
  } else {
    Serial.print("ERR:UNKNOWN_CMD=");
    Serial.println(cmd);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_D8_PIN, OUTPUT);
  digitalWrite(LED_D8_PIN, LOW);

  // Mac dinh khi boot: KHONG attach() servo, giu chan D1 o muc LOW de servo dung im 100%
  pinMode(SERVO_D1_PIN, OUTPUT);
  digitalWrite(SERVO_D1_PIN, LOW);

  Serial.println("OK:BOOT=esp8266_servo_d1_v1.2.0,ATTACHED=0");
}

void loop() {
  // Doc UART khong block theo tung dong ket thuc '\n'
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n') {
      g_rx_buf[g_rx_len] = '\0';
      handle_uart_line(g_rx_buf);
      g_rx_len = 0;
    } else if (c != '\r') {
      if (g_rx_len < UART_BUF_SIZE - 1) {
        g_rx_buf[g_rx_len++] = c;
      } else {
        // Tran buffer -> reset de tranh ket dong sau
        g_rx_len = 0;
      }
    }
  }

  // Tu dong dung sau khoang thoi gian PULSE
  if (g_pulse_active && (long)(millis() - g_pulse_end_ms) >= 0) {
    stop_servo_hard();
  }

  // Sweep servo moi 20ms, tang/giam 2 do, dao chieu o 0 va 180
  if (g_sweep) {
    unsigned long now = millis();
    if (now - g_last_sweep_ms >= SWEEP_INTERVAL_MS) {
      g_last_sweep_ms = now;
      g_angle += g_sweep_dir * SWEEP_STEP_DEG;
      if (g_angle >= 180) {
        g_angle = 180;
        g_sweep_dir = -1;
      } else if (g_angle <= 0) {
        g_angle = 0;
        g_sweep_dir = 1;
      }
      g_servo.write(g_angle);
    }
  }
}
