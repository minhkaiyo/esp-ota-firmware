/**
 * @file esp8266_blink_d8.ino
 * @brief ESP8266 Slave firmware nháy LED ngoài tại chân D8 (GPIO15, Active-HIGH) chu kỳ 500ms.
 * @date 2026-12-23
 *
 * Phần cứng:
 * - NodeMCU / Wemos D1 Mini: D8 = GPIO15 (Active-HIGH).
 * - Đấu nối: D8 -> điện trở 220-330 Ohm -> Anode LED -> Cathode LED -> GND.
 */

#include <Arduino.h>

#define LED_D8_PIN 15 // D8 trên NodeMCU / Wemos D1 Mini = GPIO15 (Active-HIGH)

static unsigned long g_cycle_count = 0;

void setup() {
    Serial.begin(115200);
    pinMode(LED_D8_PIN, OUTPUT);
    digitalWrite(LED_D8_PIN, LOW);
    Serial.println("\n[ESP8266] Blink D8 (GPIO15) v1.0.0 started!");
}

void loop() {
    digitalWrite(LED_D8_PIN, HIGH);
    delay(500);
    digitalWrite(LED_D8_PIN, LOW);
    delay(500);

    g_cycle_count++;
    // Cứ mỗi 2 chu kỳ (2 giây) in trạng thái ra Serial
    if (g_cycle_count % 2 == 0) {
        Serial.print("[ESP8266] Blink D8 (GPIO15) alive - cycles: ");
        Serial.println(g_cycle_count);
    }
}
