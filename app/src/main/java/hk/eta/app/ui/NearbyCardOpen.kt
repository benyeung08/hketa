package hk.eta.app.ui

import hk.eta.app.api.EtaRepository
import hk.eta.app.api.JointRoutes
import hk.eta.app.api.RouteSearch

/**
 * NEARBY_CARD_OPENS_SEARCH_DETAIL — 定位附近路線嘅卡片撳落去，改為開
 * **「搜尋」結果撳入去嗰個路線詳情頁**（紅頂「12 往 海麗邨」、站序由
 * 官方第一站開始、標題唔帶附近站號），而唔係由附近站 id 直接開。
 *
 * 之前 openCard() 傳 card.stopId / card.stopName / card.dest 但**冇 bound**：
 *   - buildTitle() 會加 " (366341F6311738C5)"
 *   - auto-select 揀咗附近嗰個站，唔係路線第一站
 *   - loadStops(..., "") 載全部方向
 * 同搜尋頁 openHistoryItem() 嘅參數集唔一致。
 *
 * 而家由**已預載嘅官方目錄列**（vm.state.searchResults，零 IO、零網絡）
 * 揀一列，重用 openDetail() 嘅同一組 EXTRA。純 Kotlin、可離線測。
 */
object NearbyCardOpen {

    data class Target(
        val route: String,
        val company: String,
        val dest: String,
        val bound: String
    )

    /** "往 尖沙咀東(麼地道)" 同 card.dest "尖沙咀東(麼地道)" 要可比。 */
    fun normalizeDest(s: String): String = s.removePrefix("往 ").trim()

    /** 聯營卡（城巴/九巴）可以配對返 KMB 或 CTB 嘅官方目錄列。 */
    fun companyMatches(cardCompany: String, rowCompany: String): Boolean =
        cardCompany == rowCompany ||
            (JointRoutes.isJointCompany(cardCompany) &&
                (rowCompany == EtaRepository.KMB ||
                    rowCompany == EtaRepository.CTB))

    /**
     * 揀一列官方搜尋結果：
     *  ① 優先揀**目的地同卡片唔同**嘅方向 —— 圖一「往 尖沙咀東(麼地道)」
     *     嘅附近卡 -> 圖二「12 往 海麗邨」嘅搜尋詳情頁；
     *  ② 單方向／循環線只有一列，就用該列（唔捏造第二個方向）；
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
        val opposite = candidates.firstOrNull {
            normalizeDest(it.dest) != wanted
        }
        val row = opposite ?: candidates.first()
        return Target(
            row.route, row.company,
            normalizeDest(row.dest), row.bound
        )
    }

    /** 目錄未載入／搵唔到：如實降級，仍然唔帶附近站號、唔揀附近站。 */
    fun fallback(route: String, company: String, cardDest: String): Target =
        Target(route, company, normalizeDest(cardDest), "")
}
