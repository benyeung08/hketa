package hk.eta.app.ui

/**
 * NEARBY_SOURCE_CARD — 「撳定位附近路線嘅其中一條路線」之後，喺路線詳情頁
 * （第一張圖）如实顯示返頭先撳嗰張「附近站 ETA 卡」（第二張圖：
 * `1. 天后站 (001363)` + `車資 —` + `6 分鐘 13:44` / `31 分鐘 14:09`）。
 *
 * 純 Kotlin、零 Android／零網絡、可離線測：
 *  - 數字全部嚟自 [RouteCard.trips]，即「定位附近路線」已經查過嘅
 *    **官方即時 ETA**，唔重新查、唔快取成新時間、唔捏造班次；
 *  - [Trip.label] 可以係分鐘數 / "-" 剛到站 / "—" 沒有服務 / "HH:mm"，
 *    原樣帶過去；[Trip.clock] 係 `13:44 HKT`，只拆走尾綴 " HKT" 還原
 *    對照圖嘅 `13:44`，唔改時間本身；
 *  - 搜尋頁開詳情頁唔帶呢份 packed，對照卡就 GONE，行為完全不變。
 *
 * packed 同 HketaCodec 一致：US(\u001F) 分欄、RS(\u001E) 分班次。
 */
object NearbySourceCard {

    private const val US = '\u001F'
    private const val RS = '\u001E'

    /** 一列「藍色分鐘數 + 分鐘 + 時鐘」，對應對照圖嘅一行。 */
    data class Row(val minutes: String, val clock: String)

    /** 由已顯示嘅官方附近卡轉做對照卡嘅列，唔 truncate、唔補假班次。 */
    fun rows(card: RouteCard): List<Row> =
        card.trips.map { t ->
            Row(
                t.label.trim(),
                t.clock.removeSuffix(" HKT").trim()
            )
        }

    /** Intent EXTRA 用嘅純文字（無 Bundle／無 Parcelable 依賴）。 */
    fun pack(card: RouteCard): String =
        rows(card).joinToString(RS.toString()) { it.minutes + US + it.clock }

    /** 空 / 壞 packed 一律如實返回空列，唔捏造「—」以外嘅嘢。 */
    fun unpack(s: String): List<Row> {
        if (s.isEmpty()) return emptyList()
        return s.split(RS.toString())
            .filter { it.isNotEmpty() }
            .mapNotNull { raw ->
                val f = raw.split(US.toString())
                val m = f.getOrElse(0) { "" }
                if (m.isEmpty()) null
                else Row(m, f.getOrElse(1) { "" })
            }
    }

    /** 站名標題：用既有官方格式 `天后站 (001363)`，唔加假站序「1.」。 */
    fun stopLabel(name: String, id: String): String =
        App1933Format.stopLabel(name, id)
}
