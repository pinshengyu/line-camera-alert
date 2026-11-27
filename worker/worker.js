export default {
  async fetch(request, env) {
    const url = new URL(request.url);

    if (request.method === "GET" && url.pathname === "/") {
      return new Response("OK", { status: 200 });
    }

    if (request.method === "GET" && url.pathname === "/notify") {
      return await handleNotify(request, env, url);
    }

    if (request.method === "GET" && url.pathname === "/status") {
      return await handleStatus(request, env);
    }

    if (request.method === "POST" && url.pathname === "/line/webhook") {
      return await handleLineWebhook(request, env);
    }

    return new Response("Not Found", { status: 404 });
  },
};

// ===== API KEY 驗證 =====
function requireApiKey(request, env) {
  const key = request.headers.get("x-api-key");
  return key && key === env.DEVICE_API_KEY;
}

// ===== /notify：推送圖片 =====
async function handleNotify(request, env, url) {
  if (!requireApiKey(request, env)) {
    return new Response("Unauthorized", { status: 401 });
  }

  const imageUrl = url.searchParams.get("image_url");
  if (!imageUrl) {
    return new Response("Bad Request", { status: 400 });
  }

  // ❌ 不要在這裡動 status

  // 只負責傳圖片
  await fetch("https://api.line.me/v2/bot/message/push", {
    method: "POST",
    headers: {
      "Content-Type": "application/json",
      Authorization: `Bearer ${env.LINE_CHANNEL_ACCESS_TOKEN}`,
    },
    body: JSON.stringify({
      to: env.LINE_USER_ID,
      messages: [
        { type: "image", originalContentUrl: imageUrl, previewImageUrl: imageUrl },
        { type: "text", text: "請回覆：安全 或 不安全" },
      ],
    }),
  });

  return new Response("OK", { status: 200 });
}

// ===== /status：回傳狀態 =====
async function handleStatus(request, env) {
  if (!requireApiKey(request, env)) {
    return new Response("Unauthorized", { status: 401 });
  }

  const v = (await env.STATUS_KV.get("status")) || "pending";
  return new Response(v, { status: 200 });
}

// ===== LINE webhook：接收你回的文字 =====
async function handleLineWebhook(request, env) {
  console.log("LINE WEBHOOK HIT");   // ← 一定要看到這行

  const bodyText = await request.text();
  console.log("RAW BODY:", bodyText);

  const signature = request.headers.get("x-line-signature") || "";
  const ok = await verifyLineSignature(
    bodyText,
    signature,
    env.LINE_CHANNEL_SECRET
  );
  if (!ok) {
    console.log("SIGNATURE FAIL");
    return new Response("Bad signature", { status: 401 });
  }

  let body;
  try {
    body = JSON.parse(bodyText);
  } catch {
    return new Response("OK", { status: 200 });
  }

  const events = body.events || [];
  for (const ev of events) {
    if (ev.type === "message" && ev.message?.type === "text") {
      const t = ev.message.text.trim();
      console.log("LINE TEXT =", t);

      if (t.includes("安全")) {
        await env.STATUS_KV.put("status", "safe");
        console.log("KV SET -> safe");
      }

      if (t.includes("不安全")) {
        await env.STATUS_KV.put("status", "danger");
        console.log("KV SET -> danger");
      }
    }
  }

  return new Response("OK", { status: 200 });
}

// ===== LINE 簽章驗證 =====
async function verifyLineSignature(bodyText, signature, channelSecret) {
  if (!signature || !channelSecret) return false;

  const enc = new TextEncoder();
  const key = await crypto.subtle.importKey(
    "raw",
    enc.encode(channelSecret),
    { name: "HMAC", hash: "SHA-256" },
    false,
    ["sign"]
  );
  const sigBuf = await crypto.subtle.sign("HMAC", key, enc.encode(bodyText));
  return arrayBufferToBase64(sigBuf) === signature;
}

function arrayBufferToBase64(buf) {
  let binary = "";
  const bytes = new Uint8Array(buf);
  for (let i = 0; i < bytes.length; i++) {
    binary += String.fromCharCode(bytes[i]);
  }
  return btoa(binary);
}
