# ESP Cloud OTA Firmware Repository

Cloud OTA firmware repository for **ESP32 Master Hub** & **ESP8266 Target** (`minhkaiyo/esp-ota-firmware`).

## Phát hành bản firmware mới (OTA Update)

1. Build file `.bin` cho ESP32 (`esp_cloud_ota_hub.bin`) hoặc ESP8266 (`esp8266_demo.ino.bin`) với số phiên bản mới.
2. Tạo GitHub Release mới (ví dụ `v1.0.1`) và đính kèm file `.bin`:
   ```powershell
   gh release create v1.0.1 ./esp_cloud_ota_hub.bin --repo minhkaiyo/esp-ota-firmware --title "v1.0.1" --notes "Release notes"
   ```
3. Cập nhật `version` và `url` tương ứng trong `manifest.json` trên nhánh `main` rồi commit & push:
   - `esp32.url`: link tải trực tiếp từ Release (https://github.com/minhkaiyo/esp-ota-firmware/releases/download/<TAG>/<FILE>.bin)
   - `esp8266.url`: link tải `.bin` ESP8266 và `address` (mặc định `"0x00000"`).