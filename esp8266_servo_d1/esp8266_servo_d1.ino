// esp8266_servo_d1.ino - Firmware ESP8266 dieu khien Servo (D1/GPIO5) va LED (D8/GPIO15) qua UART (v1.1.0) - 2026-12-23
#include <Arduino.h>
#include <Servo.h>

#define SERVO_D1_PIN 5   // D1 tren NodeMCU / Wemos D1 Mini = GPIO5 (day tin hieu Servo)
#define LED_D8_PIN   15  // D8 = GPIO15 (Active-HIGH, LED bonus)

#define UART_BUF_SIZE 64
#define SWEEP_INTERVAL_MS 20
#define SWEEP_STEP_DEG 2

Servo g_servo;
int g_angle = 90;
bool g_sweep = false;
int g_sweep_dir = 1;
unsigned long g_last_sweep_ms = 0;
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
 * @brief Xu ly mot dong lenh UART hoan chinh.
 */
static void handle_uart_line(char* raw_line) {
  char* cmd = trim_inplace(raw_line);
  if (cmd[0] == '\0') {
    return;
  }

  if (strncmp(cmd, "SERVO:", 6) == 0) {
    int deg = atoi(cmd + 6);
    if (deg < 0) deg = 0;
    if (deg > 180) deg = 180;
    g_sweep = false;
    g_angle = deg;
    g_servo.write(g_angle);
    Serial.print("OK:SERVO=");
    Serial.println(g_angle);
  } else if (strcmp(cmd, "SWEEP:1") == 0) {
    g_sweep = true;
    g_last_sweep_ms = millis();
    Serial.println("OK:SWEEP=1");
  } else if (strcmp(cmd, "SWEEP:0") == 0) {
    g_sweep = false;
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
    Serial.print("OK:SERVO=");
    Serial.print(g_angle);
    Serial.print(",SWEEP=");
    Serial.print(g_sweep ? 1 : 0);
    Serial.print(",LED=");
    Serial.println(g_led_state ? 1 : 0);
  } else {
    Serial.print("ERR:UNKNOWN_CMD=");
    Serial.println(cmd);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_D8_PIN, OUTPUT);
  digitalWrite(LED_D8_PIN, LOW);

  g_servo.attach(SERVO_D1_PIN, 500, 2400);  // Ho tro du 0..180 do cho SG90/MG90S/MG996R
  g_servo.write(g_angle);

  Serial.println("OK:BOOT=esp8266_servo_d1_v1.1.0,ANGLE=90");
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
