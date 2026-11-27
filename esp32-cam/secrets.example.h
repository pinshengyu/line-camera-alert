// 複製成 secrets.h 後填入自己的設定；secrets.h 已列入 .gitignore，不會上傳。
#pragma once

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Cloudflare Worker 網址與裝置 API key（需與 Worker 的 DEVICE_API_KEY 相同）
const char* WORKER_BASE    = "https://YOUR-WORKER.YOUR-SUBDOMAIN.workers.dev";
const char* DEVICE_API_KEY = "YOUR_DEVICE_API_KEY";

// Cloudinary 未簽章上傳設定
const char* CLOUDINARY_UPLOAD_PATH   = "/v1_1/YOUR_CLOUD_NAME/image/upload";
const char* CLOUDINARY_UPLOAD_PRESET = "YOUR_UNSIGNED_PRESET";
