# LINE 即時影像安全通知系統

雲端物聯網開發課程期末專題（2026.01）

ESP32-CAM 定時拍攝門口影像並推播到 LINE，使用者在聊天室回覆「安全／不安全」，裝置上的紅綠 LED 就會即時顯示判斷結果。全程不需另外安裝 App。

## 運作流程

```
ESP32-CAM ──拍照上傳──▶ Cloudinary
    │                      │ 圖片網址
    └──GET /notify ──▶ Cloudflare Worker ──Push API──▶ LINE 使用者
                              ▲                          │
                              └──── Webhook（回覆文字）◀──┘
                              │
                        Cloudflare KV（safe／danger）
                              │
ESP32-CAM ◀──每 3 秒 GET /status── 依結果點亮紅／綠 LED
```

## 技術重點

- **LINE Messaging API**：Worker 以 Push API 傳送照片與提示文字，再由 Webhook 接收使用者回覆。
- **簽章驗證**：Webhook 以 HMAC-SHA256 驗證 `x-line-signature`，拒絕非 LINE 發出的請求。
- **裝置驗證**：`/notify`、`/status` 需帶 `x-api-key` 標頭，避免他人觸發推播或讀取狀態。
- **狀態儲存**：使用 Cloudflare KV 保存最新判斷，ESP32 以輪詢取得。
- **硬體**：ESP32-CAM（AI Thinker）以 HTTPS 上傳 Cloudinary 未簽章上傳端點。

## 目錄

```
worker/
  worker.js                 Cloudflare Worker（/notify、/status、/line/webhook）
  wrangler.example.toml     部署設定範本
esp32-cam/
  esp32-cam.ino             ESP32-CAM 主程式（Arduino）
  camera_pins.h             AI Thinker 腳位定義
  secrets.example.h         Wi-Fi、Worker、Cloudinary 設定範本
```

## 部署

**Cloudflare Worker**

1. 複製 `worker/wrangler.example.toml` 為 `wrangler.toml`，建立 KV namespace 並填入 id。
2. 設定機密：
   ```bash
   wrangler secret put LINE_CHANNEL_ACCESS_TOKEN
   wrangler secret put LINE_CHANNEL_SECRET
   wrangler secret put LINE_USER_ID
   wrangler secret put DEVICE_API_KEY
   ```
3. `wrangler deploy`，並在 LINE Developers 將 Webhook URL 設為 `https://<你的 worker>/line/webhook`。

**ESP32-CAM**

1. 複製 `esp32-cam/secrets.example.h` 為 `secrets.h`，填入 Wi-Fi、Worker 網址、`DEVICE_API_KEY` 與 Cloudinary 設定。
2. Arduino IDE 安裝 ESP32 開發板與 `UrlEncode` 函式庫，開發板選 AI Thinker ESP32-CAM 後燒錄。
3. 紅色 LED 接 GPIO 15、綠色 LED 接 GPIO 12。

## 前身

期中專題「ESP32 人臉偵測開鎖系統」以 MQTT 傳送影像，並以 App Inventor 製作手機端；期末改用 LINE，讓使用者免安裝 App 即可操作。
