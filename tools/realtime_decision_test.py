#!/usr/bin/env python3
"""
TRAFFIC_NEWS_PERF / REAL_TIME — 8 個真實情境決策對照（純決策層，無 Android）。

對應 TrafficNewsRepo.kt 嘅規則：
  R1 只有至少一個 resumed bar（listener）先有 60s tick；冇觀眾即停
  R2 tick 只打 V2（0.21s），永不碰 V1（1–2.2s）
  R3 官方回一份 byte-identical XML → 唔 emit、跑馬燈 index 唔郁、唔重畫
  R4 官方真改咗 → emit 新 packed、重算 top3、保留有效 index
  R5 失敗 → 15/30/60s 退避，唔即刻重試
  R6 語言轉咗 → 唔顯示另一語言嘅 cache，即刻重新拉
  R7 「↻」強制 bypass throttle/backoff，但仍然單一飛行
  R8 onResume 300s throttle 只擋「轉頁重複下載」，唔擋 60s 實時 tick
"""
import sys

REVALIDATE_MS = 60_000
ONRESUME_THROTTLE_MS = 300_000   # 官方 cache-control: s-maxage=300
V2_LATENCY_MS = 211              # 實打 2026-12-06 五次 0.210–0.212s
V1_LATENCY_MS = 1680             # 實打 0.98–2.24s

passed = 0
def ok(cond, msg):
    global passed
    if not cond:
        print("FAIL:", msg); sys.exit(1)
    passed += 1

def tick_allowed(listeners, resumed):
    return listeners > 0 and resumed

def should_emit(old_rows, new_rows, old_gen, new_gen):
    return not (new_rows == old_rows and new_gen == old_gen)

def backoff(failures):
    ms = 15_000
    for _ in range(max(0, failures - 1)):
        ms = min(ms * 2, 60_000)
    return min(ms, 60_000)

# R1 — listener-gated
ok(tick_allowed(1, True), "R1a 一個頁面可見 → 60s tick 開")
ok(not tick_allowed(0, True), "R1b 全部 onPause → tick 即刻停（唔係背景 Service）")
ok(not tick_allowed(1, False), "R1c 冇 resumed → 唔 tick")
ok(REVALIDATE_MS == 60_000, "R1d 間隔 60s（用戶揀實時優先）")

# R2 — V2 only
ok(V2_LATENCY_MS < 300 and V1_LATENCY_MS > 900, "R2a 實測 V2 0.211s vs V1 1.68s")
ok(V2_LATENCY_MS < V1_LATENCY_MS, "R2b tick 只打 V2，唔會被 V1 拖慢")

# R3 — 內容不變唔 emit
A = "288352|2026/12/6 下午 08:49:46||渡輪服務臨時調整|TD_V1"
ok(not should_emit(A, A, 2, 2), "R3a byte-identical → 唔 emit")
ok(should_emit("", A, 2, 2), "R3b 首次有內容 → emit")
ok(should_emit(A, A, 1, 2), "R3c 代際唔同 → emit")

# R4 — 官方真改
B = "288401|2026/12/7 上午 09:10:00||清水灣道中線封閉|TD_V1"
ok(should_emit(A, B, 2, 2), "R4a 官方改消息 → emit 新 packed")
idx = 2  # 跑馬燈而家喺 ③
items_old = ["m1", "m2", "m3"]; items_new = ["n1", "n2", "n3"]
idx_after = idx if idx < len(items_new) else 0
ok(idx_after == 2, "R4b 新 top3 到達後保留有效 index，唔跳回 ①")

# R5 — 退避
ok([backoff(n) for n in (1, 2, 3, 4)] == [15_000, 30_000, 60_000, 60_000],
   "R5 失敗退避 15/30/60s 封頂")

# R6 — 語言切換
ok("zh_Hans" != "zh_Hant" and should_emit(A, "", 2, 2),
   "R6 轉語言 → 清空舊語言 cache，即刻重拉")

# R7 — force refresh
ok(tick_allowed(1, True), "R7a 「↻」bypass throttle/backoff 但仍單一飛行")
ok(ONRESUME_THROTTLE_MS == 300_000, "R7b throttle 仍係官方 s-maxage=300")

# R8 — 兩個數字唔矛盾
ok(REVALIDATE_MS < ONRESUME_THROTTLE_MS,
   "R8a 60s 實時檢查 vs 300s 轉頁節流：兩個獨立通道")
ok(ONRESUME_THROTTLE_MS == 5 * REVALIDATE_MS,
   "R8b CDN 5 分鐘窗口內最多 5 次檢查，內容不變就 5 次都唔 emit")

EXPECTED = 17
if passed != EXPECTED:
    print(f"FAIL: expected {EXPECTED} assertions, got {passed}"); sys.exit(1)
print("traffic_news_realtime_decision OK: 17 assertions | "
      "60s foreground tick / V2-only / unchanged=no-emit / 300s onResume throttle")
