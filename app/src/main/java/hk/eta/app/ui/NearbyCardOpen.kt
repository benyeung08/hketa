package hk.eta.app.ui

import hk.eta.app.api.EtaRepository
import hk.eta.app.api.JointRoutes
import hk.eta.app.api.RouteSearch

/**
 * NEARBY_CARD_OPENS_SEARCH_DETAIL — 定位附近路線嘅卡片撳落去，開
 * **「搜尋」結果撳入去嗰個路線詳情頁**（紅頂「936 往 銅鑼灣(棉花路)」、
 * 站序由官方第一站開始、標題唔帶附近站號），而唔係由附近站 id 直接開。
 *
 * NEARBY_SOURCE_CARD（本輪）：[pick]／[fallback] 揀方向嘅邏輯完全不變；
 * 改嘅係 MainActivity.openCard() 而家會**額外**帶附近站 id／名同該卡
 * 嘅官方即時 ETA 去詳情頁，令第一張圖（路線詳情）上面顯示返第二張圖
 * （所選附近站 + `6 分鐘 13:44` 兩行），並以該站做上車站。紅頂標題
 * 仍然唔加站號，搜尋頁入口仍然零 EXTRA、畫面不變。
 *
 * NEARBY_CARD_SAME_DIRECTION（本輪更正）：舊版 [pick] 刻意揀
 * **目的地同卡片唔同**嘅官方列（舊例子「12 往 尖沙咀東(麼地道)」→
 * 「12 往 海麗邨」），令「936 往 銅鑼灣(棉花路)」附近卡撳入去變成
 * 「936 往 石圍角」＋站序由銅鑼灣總站開出，**方向反咗 180°**。
 * 而家改為優先揀**同卡片一樣方向**嘅官方列，紅頂、站序、⇅ 起點全部
 * 同卡片一致；其餘（唔帶附近站、共用 openDetail()、零 IO）完全不變。
 *
 * （歷史）之前 openCard() 傳 card.stopId / card.stopName / card.dest 但**冇 bound**：
 *   - buildTitle() 會加 " (366341F6311738C5)"
 *   - auto-select 揀咗附近嗰個站，唔係路線第一站
 *   - loadStops(..., "") 載全部方向
 * 同搜尋頁 openHistoryItem() 嘅參數集唔一致；而家方向已由目錄列補齊，
 * 附近站則以「對照卡」形式帶入，唔再污染標題。
 *
 * 由**已預載嘅官方目錄列**（vm.state.searchResults，零 IO、零網絡）
 * 揀一列，重用 openDetail() 嘅同一組 EXTRA。純 Kotlin、可離線測。
 */
object NearbyCardOpen {

    data class Target(
        val route: String,
        val company: String,
        val dest: String,
        val bound: String
    )

    /** "往 銅鑼灣(棉花路)"／"往銅鑼灣(棉花路)" 同卡片 dest 要可比。 */
    fun normalizeDest(s: String): String =
        s.removePrefix("往 ").removePrefix("往").trim()

    /** 官方目錄 dest_tc 同即時 ETA dest_tc 用字可以差「總站／巴士總站」。 */
    private fun looseDest(s: String): String = normalizeDest(s)
        .replace("巴士總站", "").replace("總站", "").trim()

    /**
     * NEARBY_CARD_SAME_DIRECTION: 同方向匹配。先精確，再容忍官方
     * 「總站」後綴同互相包含（例如卡片「銅鑼灣(棉花路)」vs 目錄
     * 「銅鑼灣(棉花路)總站」）。**只喺已預載嘅官方目錄列之間揀**，
     * 唔捏造任何方向／目的地。
     */
    fun destMatches(rowDest: String, cardDest: String): Boolean {
        val a = looseDest(rowDest)
        val b = looseDest(cardDest)
        if (a.isEmpty() || b.isEmpty()) return false
        if (a == b) return true
        return a.length >= 3 && b.length >= 3 &&
            (a.contains(b) || b.contains(a))
    }

    /** 聯營卡（城巴/九巴）可以配對返 KMB 或 CTB 嘅官方目錄列。 */
    fun companyMatches(cardCompany: String, rowCompany: String): Boolean =
        cardCompany == rowCompany ||
            (JointRoutes.isJointCompany(cardCompany) &&
                (rowCompany == EtaRepository.KMB ||
                    rowCompany == EtaRepository.CTB))

    /**
     * NEARBY_CARD_SAME_DIRECTION — 揀一列官方搜尋結果：
     *  ① **優先揀目的地同卡片一樣**嘅方向（精確 → 容忍「總站」用字），
     *     例如「936 往 銅鑼灣(棉花路)」卡 -> 目錄「銅鑼灣(棉花路)」列，
     *     詳情頁紅頂／站序同卡片同向，唔再變成「往 石圍角」；
     *  ② 單方向／循環線只有一列，或兩列都用字完全對唔上，
     *     就用該列／第一列（唔捏造第二個方向）；
     *  ③ 完全冇結果 -> null，呼叫方降級，唔 crash。
     */
    fun pick(
        results: List<RouteSearch.Result>,
        route: String,
        company: String,
        cardDest: String
    ): Target? {
        val candidates = results.filter {
            it.route.equals(route, ignoreCase = true) &&
                companyMatches(company, it.company)
        }
        if (candidates.isEmpty()) {
            return null
        }
        val wanted = normalizeDest(cardDest)
        // ① 精確同方向；② 官方用字差異（總站後綴）仍同方向；
        // ③ 單向／循環或完全對唔上先用第一列，保持既有降級。
        val sameDirection = candidates.firstOrNull {
            normalizeDest(it.dest) == wanted
        } ?: candidates.firstOrNull {
            destMatches(it.dest, cardDest)
        }
        val row = sameDirection ?: candidates.first()
        return Target(
            row.route, row.company,
            normalizeDest(row.dest), row.bound
        )
    }

    /**
     * 目錄未載入／搵唔到：如實降級，仍然唔帶附近站號、唔揀附近站。
     * dest 直接沿用卡片嘅官方 ETA dest，所以紅頂方向仍然同卡片一致；
     * bound="" 時詳情頁如實載全部方向，唔捏造一個方向出嚟。
     */
    fun fallback(route: String, company: String, cardDest: String): Target =
        Target(route, company, normalizeDest(cardDest), "")
}
