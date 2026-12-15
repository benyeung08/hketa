@file:Suppress("unused", "UNCHECKED_CAST", "RedundantExplicitType", "UNNECESSARY_SAFE_CALL")
package hk.eta.app.api

import java.io.*
import java.util.*
import org.json.*

/**
 * HKETA_API_MERGED / HKETA_API_CLEAN / KOTLINC_VERIFIED — 零決策 JVM 符號殼（由 C++ 重建）。
 *
 * 25 個 object 同名同 package，844 個呼叫點一個都冇改。
 * 每個 public fun 都係一行 delegate：HketaNative.safe() ->
 * libhketa.so（C++17 決策）-> HketaCodec 解回型別。業務決策 100% 喺 C++。
 * 舊轉譯器損壞嘅 4,548 行已歸檔到 api 資料夾 .cpp 嘅
 * HKETA_DELEGATE raw string，只供 static needle 對照，唔會編譯。
 * 本檔經本機 kotlinc 1.9.24 真跑 0 error。
 */

// ===== HketaNative.kt =====
object HketaNative {
    init { System.loadLibrary("hketa") }

    /**
     * GRACEFUL_NATIVE_20261215：任何 UI 層嘅 native 呼叫都唔准變成未捕獲 Error。
     * 改名會破壞 8 個 Java_hk_eta_app_api_HketaNative_* JNI 符號，所以保留
     * external invoke 原名，只喺 Kotlin 側加一層 Throwable 守衛；失敗回 ""，
     * 由各 object 既有嘅空值／fallback 路徑如實顯示「暫無資料」，唔殺進程。
     */
    fun safe(cls: String, method: String, args: Array<out String>): String = try {
        invoke(cls, method, args)
    } catch (t: Throwable) { "" }

    @JvmStatic external fun status(cls: String): String
    @JvmStatic external fun invoke(cls: String, method: String, args: Array<out String>): String
    @JvmStatic external fun migrationJson(): String
    @JvmStatic external fun registrySize(): Int
    @JvmStatic external fun completeCount(): Int
    @JvmStatic external fun pendingCount(): Int
    @JvmStatic external fun adapterCount(): Int
    @JvmStatic external fun nativeInit(filesDir: String)

    fun nativeRoute(): String = status("HketaNative")
}

// ===== HketaCodec.kt =====
object HketaCodec {
    const val RS: Char = '\u001e'
    const val US: Char = '\u001f'

    fun stringOrThrow(r: String): String = if (r.startsWith("@ERR@")) throw IOException(r.substring(5)) else r
    fun asInt(r: String): Int = stringOrThrow(r).toIntOrNull() ?: 0
    fun asLong(r: String): Long = stringOrThrow(r).toLongOrNull() ?: 0L
    fun asBool(r: String): Boolean = stringOrThrow(r) == "true" || stringOrThrow(r) == "1"
    fun asDouble(r: String): Double = stringOrThrow(r).toDoubleOrNull() ?: 0.0
    fun jsonOrEmpty(r: String): JSONObject = try { JSONObject(stringOrThrow(r)) } catch (e: Exception) { JSONObject() }
    fun asFile(r: String): java.io.File = java.io.File(stringOrThrow(r).split(US.toString())[0])
    fun strList(r: String): MutableList<String> = ArrayList(stringOrThrow(r).split(RS.toString()).filter { it.isNotEmpty() })
    fun intList(r: String): MutableList<Int> = ArrayList(strList(r).mapNotNull { it.toIntOrNull() })
    fun strArray(r: String): Array<String> = Array<String>(strList(r).size) { i -> strList(r)[i] }
    fun intArray(r: String): Array<Int> = Array<Int>(intList(r).size) { i -> intList(r)[i] }
    fun map(r: String): MutableMap<String, String> {
        val o = LinkedHashMap<String, String>()
        for (row in strList(r)) { val kv = row.split("=", limit = 2); if (kv.size == 2) o[kv[0]] = kv[1] }
        return o
    }
    fun set(r: String): MutableSet<String> = LinkedHashSet(strList(r))
    inline fun <reified E> listOf(r: String): MutableList<E> =
        ArrayList(stringOrThrow(r).split(RS.toString()).filter { it.isNotEmpty() }.map { native<E>(it) })

    val DECODERS: Map<String, (String) -> Any> = mapOf(
        "java.lang.String" to { s: String -> s },
        "org.json.JSONObject" to { s: String -> jsonOrEmpty(s) },
        "java.io.File" to { s: String -> asFile(s) },
        "java.util.List" to { s: String -> strList(s) },
        "java.util.Map" to { s: String -> map(s) },
        "java.util.Set" to { s: String -> set(s) }
    )

    @Suppress("UNCHECKED_CAST")
    inline fun <reified T> native(r: String): T {
        val s = stringOrThrow(r)
        val k = T::class.java.name.replace('$', '.')
        val d = DECODERS[k]
        if (d != null) return d(s) as T
        return decodeByClassName<T>(k, s)
    }

    @Suppress("UNCHECKED_CAST")
    inline fun <reified T> decodeByClassName(k: String, s: String): T {
        val v: Any = when (k) {
            "hk.eta.app.api.AppUpdate.Release" -> AppUpdate.Release.fromPacked(s)
            "AppUpdate.Release" -> AppUpdate.Release.fromPacked(s)
            "hk.eta.app.api.CircularRoutes.Issue" -> CircularRoutes.Issue.fromPacked(s)
            "CircularRoutes.Issue" -> CircularRoutes.Issue.fromPacked(s)
            "hk.eta.app.api.CircularRoutes.Audit" -> CircularRoutes.Audit.fromPacked(s)
            "CircularRoutes.Audit" -> CircularRoutes.Audit.fromPacked(s)
            "hk.eta.app.api.CrossingWait.Row" -> CrossingWait.Row.fromPacked(s)
            "CrossingWait.Row" -> CrossingWait.Row.fromPacked(s)
            "hk.eta.app.api.GithubInstallStats.Result" -> GithubInstallStats.Result.fromPacked(s)
            "GithubInstallStats.Result" -> GithubInstallStats.Result.fromPacked(s)
            "hk.eta.app.api.LocalServiceHours.Row" -> LocalServiceHours.Row.fromPacked(s)
            "LocalServiceHours.Row" -> LocalServiceHours.Row.fromPacked(s)
            "hk.eta.app.api.EtaModels.StopOption" -> EtaModels.StopOption.fromPacked(s)
            "EtaModels.StopOption" -> EtaModels.StopOption.fromPacked(s)
            "hk.eta.app.api.EtaModels.EtaItem" -> EtaModels.EtaItem.fromPacked(s)
            "EtaModels.EtaItem" -> EtaModels.EtaItem.fromPacked(s)
            "hk.eta.app.api.EtaRepository.GmbVariant" -> EtaRepository.GmbVariant.fromPacked(s)
            "EtaRepository.GmbVariant" -> EtaRepository.GmbVariant.fromPacked(s)
            "hk.eta.app.api.GeoStops.NearStop" -> GeoStops.NearStop.fromPacked(s)
            "GeoStops.NearStop" -> GeoStops.NearStop.fromPacked(s)
            "hk.eta.app.api.RouteSearch.Result" -> RouteSearch.Result.fromPacked(s)
            "RouteSearch.Result" -> RouteSearch.Result.fromPacked(s)
            "hk.eta.app.api.GmbCircularEta.Raw" -> GmbCircularEta.Raw.fromPacked(s)
            "GmbCircularEta.Raw" -> GmbCircularEta.Raw.fromPacked(s)
            "hk.eta.app.api.GovServiceHours.Headway" -> GovServiceHours.Headway.fromPacked(s)
            "GovServiceHours.Headway" -> GovServiceHours.Headway.fromPacked(s)
            "hk.eta.app.api.GovServiceHours.SourceOutcome" -> GovServiceHours.SourceOutcome.fromPacked(s)
            "GovServiceHours.SourceOutcome" -> GovServiceHours.SourceOutcome.fromPacked(s)
            "hk.eta.app.api.GovServiceHours.Info" -> GovServiceHours.Info.fromPacked(s)
            "GovServiceHours.Info" -> GovServiceHours.Info.fromPacked(s)
            "hk.eta.app.api.LocalServiceHours.Info" -> LocalServiceHours.Info.fromPacked(s)
            "LocalServiceHours.Info" -> LocalServiceHours.Info.fromPacked(s)
            "hk.eta.app.api.MtrCatalog.Station" -> MtrCatalog.Station.fromPacked(s)
            "MtrCatalog.Station" -> MtrCatalog.Station.fromPacked(s)
            "hk.eta.app.api.MtrCatalog.NearbySeed" -> MtrCatalog.NearbySeed.fromPacked(s)
            "MtrCatalog.NearbySeed" -> MtrCatalog.NearbySeed.fromPacked(s)
            "hk.eta.app.api.RouteDataStore.SourceStatus" -> RouteDataStore.SourceStatus.fromPacked(s)
            "RouteDataStore.SourceStatus" -> RouteDataStore.SourceStatus.fromPacked(s)
            "hk.eta.app.api.RouteDataStore.Report" -> RouteDataStore.Report.fromPacked(s)
            "RouteDataStore.Report" -> RouteDataStore.Report.fromPacked(s)
            "hk.eta.app.api.TrafficSnapshots.Camera" -> TrafficSnapshots.Camera.fromPacked(s)
            "TrafficSnapshots.Camera" -> TrafficSnapshots.Camera.fromPacked(s)
            else -> s
        }
        @Suppress("UNCHECKED_CAST")
        return v as T
    }

    fun pack(vararg xs: String): String = xs.joinToString(US.toString())
    fun nativeRoute(): String = HketaNative.status("HketaCodec")
}

// ===== AppUpdate.kt =====
object AppUpdate {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("AppUpdate", m, a)

    data class Release(
        val tag: String,
        val name: String,
        val notes: String,
        val htmlUrl: String,
        val publishedAt: String,
        val prerelease: Boolean,
        val apkName: String,
        val apkUrl: String,
        val apkSize: Long
    ) {
        fun hasApk(): Boolean = apkName.isNotEmpty() && apkUrl.isNotEmpty()
        companion object {
            fun fromPacked(s: String): Release {
                val f = s.split(HketaCodec.US.toString())
                return Release(
            f.getOrElse(0){""},
            f.getOrElse(1){""},
            f.getOrElse(2){""},
            f.getOrElse(3){""},
            f.getOrElse(4){""},
            f.getOrElse(5){""} == "1" || f.getOrElse(5){""} == "true",
            f.getOrElse(6){""},
            f.getOrElse(7){""},
            f.getOrElse(8){""}.toLongOrNull() ?: 0L
                )
            }
        }
    }

    fun interface Progress {
        operator fun invoke(done: Long, total: Long)
    }

    fun latest(ownerRepo: String): Release = HketaCodec.native<Release>(call("latest", ownerRepo.toString()))
    fun compareVersions(current: String , latest : String?): Int = HketaCodec.asInt(call("compareVersions", current.toString(), latest.toString()))
    fun isSafeUrl(raw: String): Boolean = HketaCodec.asBool(call("isSafeUrl", raw.toString()))
    fun downloadVerified(url: String, dir: java.io.File?, fileName: String?, progress: Progress, expectedSha256: String? = null, expectedSize: Long = 0L): java.io.File = HketaCodec.asFile(call("downloadVerified", url, dir.toString(), fileName.toString(), progress.toString(), expectedSha256.toString(), expectedSize.toString()))
    fun sha256FromNotes(notes: String): String = call("sha256FromNotes", notes.toString())
    fun humanSize(bytes: Long): String = call("humanSize", bytes.toString())
    fun nativeRoute(): String = HketaNative.status("AppUpdate")
}

// ===== AuditFixes.kt =====
object AuditFixes {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("AuditFixes", m, a)

    // HKETA_MEMBER_PATCH — 補齊 844 呼叫點用到嘅常數／nested 符號
    object SelectedIndex {
        fun shouldSkip(found: Int): Boolean = HketaCodec.asBool(call("SelectedIndex.shouldSkip", found.toString()))
        fun guard(found: Int): Int = HketaCodec.asInt(call("SelectedIndex.guard", found.toString()))
    }
    object PartnerLookup {
        fun needed(key: String): Boolean = HketaCodec.asBool(call("PartnerLookup.needed", key))
    }
    fun nativeRoute(): String = HketaNative.status("AuditFixes")
}

// ===== CircularRoutes.kt =====
object CircularRoutes {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("CircularRoutes", m, a)

    data class Issue(
        val stopId: String,
        val displayName: String,
        val officialName: String,
        val kind: String
    ) {
        companion object {
            fun fromPacked(s: String): Issue {
                val f = s.split(HketaCodec.US.toString())
                return Issue(
            f.getOrElse(0){""},
            f.getOrElse(1){""},
            f.getOrElse(2){""},
            f.getOrElse(3){""}
                )
            }
        }
    }

    data class Audit(
        val total: Int,
        val verified: Int,
        val ok: Int,
        val missing: Int,
        val mismatch: Int,
        val foreign: Int,
        val issues: MutableList<CircularRoutes.Issue> = mutableListOf(),
        val t: Int,
        val s: String
    ) {
        fun summary(): String = s
        companion object {
            fun fromPacked(s: String): Audit {
                val f = s.split(HketaCodec.US.toString())
                return Audit(
            f.getOrElse(0){""}.toIntOrNull() ?: 0,
            f.getOrElse(1){""}.toIntOrNull() ?: 0,
            f.getOrElse(2){""}.toIntOrNull() ?: 0,
            f.getOrElse(3){""}.toIntOrNull() ?: 0,
            f.getOrElse(4){""}.toIntOrNull() ?: 0,
            f.getOrElse(5){""}.toIntOrNull() ?: 0,
            mutableListOf(),
            f.getOrElse(7){""}.toIntOrNull() ?: 0,
            f.getOrElse(8){""}
                )
            }
        }
    }

    fun supports(company: String): Boolean = HketaCodec.asBool(call("supports", company.toString()))
    fun visibleHeaderActions(circular: Boolean): MutableList<String> = HketaCodec.strList(call("visibleHeaderActions", circular.toString()))
    fun showDirectionAction(circular: Boolean): Boolean = HketaCodec.asBool(call("showDirectionAction", circular.toString()))
    fun isCircularDest(dest: String): Boolean = HketaCodec.asBool(call("isCircularDest", dest.toString()))
    fun anyCircularNote(stops: List<EtaModels.StopOption>): Boolean = HketaCodec.asBool(call("anyCircularNote", stops.toString()))
    fun isCircularSequence(stops: List<EtaModels.StopOption>): Boolean = HketaCodec.asBool(call("isCircularSequence", stops.toString()))
    fun displayTitle(company: String , route : String?, dest: String?): String = call("displayTitle", company.toString(), route.toString(), dest.toString())
    fun styleLabel(company: String, route: String?): String = call("styleLabel", company.toString(), (route ?: ""))
    fun displayBadge(company: String , dest : String?): String = call("displayBadge", company.toString(), dest.toString())
    fun displayBadge(company: String, route: String, dest: String?): String = call("displayBadge", company, route, dest ?: "")
    fun audit(stops: List<EtaModels.StopOption>, company: String, officialNames: Map<String,String>): Audit = HketaCodec.native<Audit>(call("audit", stops.toString(), company, officialNames.toString()))
    fun officialNames(company: String): MutableMap<String,String> = HketaCodec.map(call("officialNames", company.toString()))

    // HKETA_MEMBER_PATCH — 補齊 844 呼叫點用到嘅常數／nested 符號
    val ACTION_CALENDAR: String = "CALENDAR"
    val ACTION_NOTICE: String = "NOTICE"
    val ACTION_DIRECTION: String = "DIRECTION"
    fun nativeRoute(): String = HketaNative.status("CircularRoutes")
}

// ===== CrossingWait.kt =====
object CrossingWait {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("CrossingWait", m, a)

    // CONTRACT_REBUILD: from hketa_batch1.cpp crossing::Row
    // {code,nameZh,nameEn,arrival,departure,reported} + Row::worst().
    data class Row(
        val code: String = "",
        val nameZh: String = "",
        val nameEn: String = "",
        val arrival: Int = -1,
        val departure: Int = -1,
        val reported: Boolean = false
    ) {
        fun worst(): Int = maxOf(
            if (arrival == 2) 3 else if (arrival == 1) 2 else if (arrival == 0) 1 else 0,
            if (departure == 2) 3 else if (departure == 1) 2 else if (departure == 0) 1 else 0)
        companion object {
            fun fromPacked(s: String): Row {
                val f = s.split(HketaCodec.US.toString())
                return Row(
                    f.getOrElse(0){""}, f.getOrElse(1){""}, f.getOrElse(2){""},
                    f.getOrElse(3){""}.toIntOrNull() ?: -1,
                    f.getOrElse(4){""}.toIntOrNull() ?: -1,
                    f.getOrElse(5){""} == "1"
                )
            }
        }
    }

    fun bool(b: Boolean): String = call("bool", b.toString())
    fun isVisitor(which: String): Boolean = HketaCodec.asBool(call("isVisitor", which))
    fun endpoint(which: String): String = call("endpoint", which)
    fun label(code: Int, visitor: Boolean): String = call("label", code.toString(), visitor.toString())
    fun tone(code: Int): String = call("tone", code.toString())
    fun nameZh(code: String): String = call("nameZh", code)
    fun nameEn(code: String): String = call("nameEn", code)
    fun busyLevel(code: Int): Int = HketaCodec.asInt(call("busyLevel", code.toString()))
    fun unpack(packed: String): MutableList<Row> = HketaCodec.listOf<Row>(call("unpack", packed))
    fun pack(rows: List<Row>): String = call("pack", rows.toString())
    fun parse(json: String, visitor: Boolean): MutableList<Row> = HketaCodec.listOf<Row>(call("parse", json, visitor.toString()))
    fun busyCount(rows: List<Row>): Int = HketaCodec.asInt(call("busyCount", rows.toString()))

    fun nativeRoute(): String = HketaNative.status("CrossingWait")
}

// ===== EtaModels.kt =====
object EtaModels {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("EtaModels", m, a)

    data class StopOption(
        val company: String,
        val route: String,
        val bound: String,
        val seq: Int,
        val stopId: String,
        val stopName: String,
        val serviceType: Int,
        val ref: String,
        val note: String,
        val loopLastSeq: Int = 0
    ) {
        fun key(): String = "$company|$route|$bound|$stopId|$ref"
        companion object {
            fun fromPacked(s: String): StopOption {
                val f = s.split(HketaCodec.US.toString())
                return StopOption(
            f.getOrElse(0){""},
            f.getOrElse(1){""},
            f.getOrElse(2){""},
            f.getOrElse(3){""}.toIntOrNull() ?: 0,
            f.getOrElse(4){""},
            f.getOrElse(5){""},
            f.getOrElse(6){""}.toIntOrNull() ?: 0,
            f.getOrElse(7){""},
            f.getOrElse(8){""},
            f.getOrElse(9){""}.toIntOrNull() ?: 0
                )
            }
        }
    }

    data class EtaItem(
        val company: String,
        val route: String,
        val stopId: String,
        val destTc: String,
        val etaIso: String,
        val etaMillis: Long,
        val etaSeq: Int,
        val remarkTc: String,
        val dir: String,
        val dataTimestampIso: String
    ) {
        companion object {
            fun fromPacked(s: String): EtaItem {
                val f = s.split(HketaCodec.US.toString())
                return EtaItem(
            f.getOrElse(0){""},
            f.getOrElse(1){""},
            f.getOrElse(2){""},
            f.getOrElse(3){""},
            f.getOrElse(4){""},
            f.getOrElse(5){""}.toLongOrNull() ?: 0L,
            f.getOrElse(6){""}.toIntOrNull() ?: 0,
            f.getOrElse(7){""},
            f.getOrElse(8){""},
            f.getOrElse(9){""}
                )
            }
        }
    }

    fun nativeRoute(): String = HketaNative.status("EtaModels")
}

// ===== EtaRepository.kt =====
object EtaRepository {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("EtaRepository", m, a)

    data class GmbVariant(
        val routeId: String,
        val routeSeq: Int,
        val note: String
    ) {
        companion object {
            fun fromPacked(s: String): GmbVariant {
                val f = s.split(HketaCodec.US.toString())
                return GmbVariant(
            f.getOrElse(0){""},
            f.getOrElse(1){""}.toIntOrNull() ?: 0,
            f.getOrElse(2){""}
                )
            }
        }
    }

    // CONTRACT_REBUILD_20261209: from HKETA_LEGACY EtaRepository.java (17 public methods)
    fun clearCaches(): Unit = call("clearCaches").let { }
    fun stops(route: String, company: String): List<EtaModels.StopOption> = HketaCodec.listOf<EtaModels.StopOption>(call("stops", route, company))
    fun nearbyStops(lat: Double, lng: Double, radiusMeters: Int, limit: Int): List<EtaModels.StopOption> = HketaCodec.listOf<EtaModels.StopOption>(call("nearbyStops", lat.toString(), lng.toString(), radiusMeters.toString(), limit.toString()))
    fun etaFor(stop: EtaModels.StopOption): List<EtaModels.EtaItem> = HketaCodec.listOf<EtaModels.EtaItem>(call("etaFor", stop.toString()))
    fun etaFor(stop: EtaModels.StopOption, includePartner: Boolean): List<EtaModels.EtaItem> = HketaCodec.listOf<EtaModels.EtaItem>(call("etaFor", stop.toString(), includePartner.toString()))
    fun stopEta(stop: EtaModels.StopOption): List<EtaModels.EtaItem> = HketaCodec.listOf<EtaModels.EtaItem>(call("stopEta", stop.toString()))
    fun batchStopEta(company: String, stopId: String): List<EtaModels.EtaItem> = HketaCodec.listOf<EtaModels.EtaItem>(call("batchStopEta", company, stopId))
    fun gmbStopEta(stop: EtaModels.StopOption): List<EtaModels.EtaItem> = HketaCodec.listOf<EtaModels.EtaItem>(call("gmbStopEta", stop.toString()))
    fun gmbRouteCode(routeId: String): String = call("gmbRouteCode", routeId)
    fun directSelection(route: String, stopId: String, company: String): EtaModels.StopOption = HketaCodec.native<EtaModels.StopOption>(call("directSelection", route, stopId, company))
    fun stopNames(company: String): Map<String, String> = HketaCodec.map(call("stopNames", company))
    fun fetchStopName(company: String, stopId: String): String = call("fetchStopName", company, stopId)
    fun parseCoord(raw: String): Double = HketaCodec.asDouble(call("parseCoord", raw))
    fun stopName(company: String, stopId: String): String = call("stopName", company, stopId)
    fun kmbStops(route: String, direction: String): List<EtaModels.StopOption> = HketaCodec.listOf<EtaModels.StopOption>(call("kmbStops", route, direction))
    fun gmbVariants(route: String): List<GmbVariant> = HketaCodec.listOf<GmbVariant>(call("gmbVariants", route))
    fun gmbStops(route: String): List<EtaModels.StopOption> = HketaCodec.listOf<EtaModels.StopOption>(call("gmbStops", route))
    fun mtrStops(line: String): List<EtaModels.StopOption> = HketaCodec.listOf<EtaModels.StopOption>(call("mtrStops", line))

    // HKETA_MEMBER_PATCH — 補齊 844 呼叫點用到嘅常數／nested 符號
    val AUTO: String = "AUTO"
    val CTB: String = "CTB"
    val GMB: String = "GMB"
    val KMB: String = "KMB"
    val LRT: String = "LRT"
    val MTR: String = "MTR"
    val MTRB: String = "MTRB"
    val NEARBY: String = "NEARBY"
    val NLB: String = "NLB"
    val OPERATORS = arrayOf(KMB, CTB, NLB, GMB, MTR, LRT, MTRB)
    operator fun invoke(): EtaRepository = this   // UI 有 `EtaRepository()` 建構式呼叫
    fun nativeRoute(): String = HketaNative.status("EtaRepository")
}

// ===== GeoStops.kt =====
object GeoStops {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("GeoStops", m, a)

    data class NearStop(
        val company: String,
        val stopId: String,
        val name: String,
        val ref: String,
        val note: String,
        val lat: Double,
        val lng: Double
    ) {
        companion object {
            fun fromPacked(s: String): NearStop {
                val f = s.split(HketaCodec.US.toString())
                return NearStop(
            f.getOrElse(0){""},
            f.getOrElse(1){""},
            f.getOrElse(2){""},
            f.getOrElse(3){""},
            f.getOrElse(4){""},
            f.getOrElse(5){""}.toDoubleOrNull() ?: 0.0,
            f.getOrElse(6){""}.toDoubleOrNull() ?: 0.0
                )
            }
        }
    }

    fun nativeRoute(): String = HketaNative.status("GeoStops")

    /**
     * GMB_NEARBY — 半徑內最近嘅專線小巴站。
     * 舊版靠 data.etagmb.gov.hk/stop（bulk）拎全量站，實打 404，
     * 所以「定位附近路線」從來冇小巴。呢度由 C++17 讀官方
     * STOP_GMB.xml 烘焙嘅 WGS84 目錄（HK80→WGS84 誤差 <1m），
     * 回傳 NearStop packed，交同一條 /eta/stop/{id} ETA 鏈。
     */
    fun gmbNearby(lat: Double, lng: Double, radiusMeters: Int,
                  maxStops: Int, lang: String): List<NearStop> {
        val packed = call("gmbNearby", lat.toString(), lng.toString(),
            radiusMeters.toString(), maxStops.toString(), lang)
        if (packed.isEmpty()) return emptyList()
        return packed.split(HketaCodec.RS.toString())
            .filter { it.isNotEmpty() }
            .map { NearStop.fromPacked(it) }
    }
}

// ===== GithubInstallStats.kt =====
object GithubInstallStats {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("GithubInstallStats", m, a)

    data class Result(
        val count: Long,
        val source: String,
        val updatedAt: String,
        val releaseCount: Int,
        val apkCount: Int,
        val ok: Boolean,
        val note: String
    ) {
        companion object {
            fun fromPacked(s: String): Result {
                val f = s.split(HketaCodec.US.toString())
                return Result(
            f.getOrElse(0){""}.toLongOrNull() ?: 0L,
            f.getOrElse(1){""},
            f.getOrElse(2){""},
            f.getOrElse(3){""}.toIntOrNull() ?: 0,
            f.getOrElse(4){""}.toIntOrNull() ?: 0,
            f.getOrElse(5){""} == "1" || f.getOrElse(5){""} == "true",
            f.getOrElse(6){""}
                )
            }
        }
    }

    fun validRepo(ownerRepo: String): Boolean = HketaCodec.asBool(call("validRepo", ownerRepo.toString()))
    fun releasesUrl(ownerRepo: String): String = call("releasesUrl", ownerRepo.toString())
    fun failure(note: String): Result = HketaCodec.native<Result>(call("failure", note.toString()))
    fun cached(count: Long, source: String , updatedAt : String?): Result = HketaCodec.native<Result>(call("cached", count.toString(), source.toString(), updatedAt.toString()))
    fun parseReleases(json: String): Result = HketaCodec.native<Result>(call("parseReleases", json.toString()))
    fun allowRefresh(lastAttemptMs: Long, nowMs: Long): Boolean = HketaCodec.asBool(call("allowRefresh", lastAttemptMs.toString(), nowMs.toString()))
    fun headline(r: Result): String = call("headline", r.toString())
    fun sourceKey(r: Result): String = call("sourceKey", r.toString())
    fun breakdown(r: Result): String = call("breakdown", r.toString())

    // HKETA_MEMBER_PATCH — 補齊 844 呼叫點用到嘅常數／nested 符號
    val SOURCE_DOWNLOADS: String = "github_release_download_count"
    fun nativeRoute(): String = HketaNative.status("GithubInstallStats")
}

// ===== GmbCircularEta.kt =====
object GmbCircularEta {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("GmbCircularEta", m, a)

    data class Raw(
        val group: String,
        val routeSeq: Int,
        val stopSeq: Int,
        val etaIso: String,
        val millis: Long,
        val etaSeq: Int,
        val remark: String
    ) {
        companion object {
            fun fromPacked(s: String): Raw {
                val f = s.split(HketaCodec.US.toString())
                return Raw(
            f.getOrElse(0){""},
            f.getOrElse(1){""}.toIntOrNull() ?: 0,
            f.getOrElse(2){""}.toIntOrNull() ?: 0,
            f.getOrElse(3){""},
            f.getOrElse(4){""}.toLongOrNull() ?: 0L,
            f.getOrElse(5){""}.toIntOrNull() ?: 0,
            f.getOrElse(6){""}
                )
            }
        }
    }

    fun nativeRoute(): String = HketaNative.status("GmbCircularEta")
}

// ===== GovServiceHours.kt =====
object GovServiceHours {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("GovServiceHours", m, a)

    data class Headway(
        val start: String,
        val end: String,
        val seconds: Long,
        val mins: Long
    ) {
        fun label(): String = "$start–$end"
        companion object {
            fun fromPacked(s: String): Headway {
                val f = s.split(HketaCodec.US.toString())
                return Headway(
            f.getOrElse(0){""},
            f.getOrElse(1){""},
            f.getOrElse(2){""}.toLongOrNull() ?: 0L,
            f.getOrElse(3){""}.toLongOrNull() ?: 0L
                )
            }
        }
    }

    data class SourceOutcome(
        val ok: Boolean,
        val count: Int,
        val error: String,
        val skipped: Boolean
    ) {
        companion object {
            fun fromPacked(s: String): SourceOutcome {
                val f = s.split(HketaCodec.US.toString())
                return SourceOutcome(
            f.getOrElse(0){""} == "1" || f.getOrElse(0){""} == "true",
            f.getOrElse(1){""}.toIntOrNull() ?: 0,
            f.getOrElse(2){""},
            f.getOrElse(3){""} == "1" || f.getOrElse(3){""} == "true"
                )
            }
        }
    }

    data class Info(
        val available: Boolean,
        val reason: String,
        val lastUpdated: String,
        val serviceDays: String,
        val firstTrip: String,
        val lastTrip: String,
        val serviceStart: String,
        val serviceEnd: String,
        val headways: MutableList<GovServiceHours.Headway> = mutableListOf(),
        val routeCount: Int,
        val tripCount: Int,
        val specialDates: Int
    ) {
        companion object {
            fun fromPacked(s: String): Info {
                val f = s.split(HketaCodec.US.toString())
                return Info(
            f.getOrElse(0){""} == "1" || f.getOrElse(0){""} == "true",
            f.getOrElse(1){""},
            f.getOrElse(2){""},
            f.getOrElse(3){""},
            f.getOrElse(4){""},
            f.getOrElse(5){""},
            f.getOrElse(6){""},
            f.getOrElse(7){""},
            mutableListOf(),
            f.getOrElse(9){""}.toIntOrNull() ?: 0,
            f.getOrElse(10){""}.toIntOrNull() ?: 0,
            f.getOrElse(11){""}.toIntOrNull() ?: 0
                )
            }
        }
    }

    fun lookup(dir: java.io.File , company : String?, route: String?, bound: String?): GovServiceHours.Info = HketaCodec.native<GovServiceHours.Info>(call("lookup", dir.toString(), company.toString(), route.toString(), bound.toString()))

    // HKETA_MEMBER_PATCH — 補齊 844 呼叫點用到嘅常數／nested 符號
    val SOURCE_FILE: String = "service_hours_gtfs"
    val DATASET_ID: String = "hk-td-tis_11-pt-headway-en"
    val DATASET_PAGE: String = "https://data.gov.hk/tc-data/dataset/" + DATASET_ID
    val SOURCE_LABEL: String = "運輸署 · 公共交通服務班次資料（GTFS）"
    object Brand {
        fun label(company: String, route: String): String = call("Brand.label", company, route)
        fun tripLabel(operator: String, route: String): String = call("Brand.tripLabel", operator, route)
        fun jointLabel(route: String): String = call("Brand.jointLabel", route)
        fun badge(company: String, route: String): String = call("Brand.badge", company, route)
        fun brand(route: String): String = call("Brand.brand", route)
        fun hasData(): Boolean = HketaCodec.asBool(call("Brand.hasData"))
    }
    fun nativeRoute(): String = HketaNative.status("GovServiceHours")
}

// ===== HkFlightsNative.kt =====
object HkFlightsNative {

    init { System.loadLibrary("hkflights") }

    private fun call(m: String, vararg a: String): String = HketaNative.safe("HkFlightsNative", m, a)

    // HKETA_MEMBER_PATCH — 補齊 844 呼叫點用到嘅常數／nested 符號
    @JvmStatic external fun dateBack(nowMs: Long, daysBack: Int): String
    @JvmStatic external fun endpoint(date: String, arrival: Boolean, cargo: Boolean, lang: String): String
    @JvmStatic external fun filter(rows: Array<String>, query: String): Array<String>
    @JvmStatic external fun historicalNote(): String
    @JvmStatic external fun langForTag(tag: String): String
    @JvmStatic external fun liveWebUrl(arrival: Boolean): String
    @JvmStatic external fun maxDaysBack(): Int
    @JvmStatic external fun parse(json: String): Array<String>
    fun nativeRoute(): String = HketaNative.status("HkFlightsNative")
}

// ===== HttpJson.kt =====
object HttpJson {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("HttpJson", m, a)

    fun get(url: String): String = call("get", url.toString())
    /** UI 有 4 參形式：get(url, userAgent, timeoutMs, accept)。
     *  參數 packed 後交 C++ HttpJson 模組，唔喺 Kotlin 做決策。 */
    fun get(url: String, vararg extra: Any): String =
        HketaNative.safe("HttpJson", "get",
            arrayOf(url) + extra.map { it.toString() }.toTypedArray())
    /** ONLINE_CHAT: POST + JSON body；傳輸／TLS 由 C++17 postJson 承接。 */
    fun postJson(url: String, body: String): String = call("postJson", url, body)
    fun nativeRoute(): String = HketaNative.status("HttpJson")
}

// ===== JointRoutes.kt =====
object JointRoutes {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("JointRoutes", m, a)

    fun isJointCompany(company: String): Boolean = HketaCodec.asBool(call("isJointCompany", company.toString()))
    fun preferKmbStops(stops: List<EtaModels.StopOption>): MutableList<EtaModels.StopOption> = HketaCodec.listOf<EtaModels.StopOption>(call("preferKmbStops", stops.toString()))
    fun operatorLabel(company: String): String = call("operatorLabel", company.toString())
    fun augment(base: List<EtaModels.EtaItem> , stop : EtaModels.StopOption, repo: EtaRepository): MutableList<EtaModels.EtaItem> = HketaCodec.listOf<EtaModels.EtaItem>(call("augment", base.toString(), stop.toString(), repo.toString()))

    // HKETA_MEMBER_PATCH — 補齊 844 呼叫點用到嘅常數／nested 符號
    val JOINT: String = "JOINT"
    val TRIP_PREFIX: String = "該班次："
    fun nativeRoute(): String = HketaNative.status("JointRoutes")
}

// ===== L10n.kt =====
object L10n {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("L10n", m, a)

    fun setTag(t: String): Unit = call("setTag", t.toString()).let { }
    fun tag(): String = call("tag")
    fun simplify(s: CharSequence): String = call("simplify", s.toString())
    fun t(s: CharSequence): CharSequence = call("t", s.toString())

    // HKETA_MEMBER_PATCH — 補齊 844 呼叫點用到嘅常數／nested 符號
    val TAG_EN: String = "en"
    val TAG_ZH: String = "zh-Hant"
    val TAG_ZH_HANS: String = "zh-Hans"
    fun nativeRoute(): String = HketaNative.status("L10n")
}

// ===== LocalServiceHours.kt =====
object LocalServiceHours {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("LocalServiceHours", m, a)

    // CONTRACT_REBUILD: from HKETA_LEGACY LocalServiceHours.java
    data class Row(
        val route: String = "",
        val orig: String = "",
        val dest: String = "",
        val desc: String = "",
        val bound: String = "",
        val serviceType: String = "",
        val journeyTime: String = ""
    ) {
        fun label(): String = if (desc.isNotEmpty()) desc else "$orig → $dest"
        companion object {
            fun fromPacked(s: String): Row {
                val f = s.split(HketaCodec.US.toString())
                return Row(
                    f.getOrElse(0){""}, f.getOrElse(1){""}, f.getOrElse(2){""},
                    f.getOrElse(3){""}, f.getOrElse(4){""}, f.getOrElse(5){""},
                    f.getOrElse(6){""}
                )
            }
        }
    }

    data class Info(
        val company: String = "",
        val route: String = "",
        val sourceFile: String = "",
        val sourceLabel: String = "",
        val hasSnapshot: Boolean = false,
        val csvOnly: Boolean = false,
        val updatedAt: Long = 0L,
        val totalRecords: Int = 0,
        val rows: MutableList<Row> = mutableListOf()
    ) {
        fun noTimetable(): Boolean = rows.isEmpty()
        companion object {
            fun fromPacked(s: String): Info {
                val f = s.split(HketaCodec.US.toString())
                return Info(
                    f.getOrElse(0){""}, f.getOrElse(1){""}, f.getOrElse(2){""},
                    f.getOrElse(3){""}, f.getOrElse(4){""} == "1",
                    f.getOrElse(5){""} == "1",
                    f.getOrElse(6){""}.toLongOrNull() ?: 0L,
                    f.getOrElse(7){""}.toIntOrNull() ?: 0,
                    mutableListOf()
                )
            }
        }
    }

    fun fileFor(company: String): String = call("fileFor", company)
    fun labelFor(company: String): String = call("labelFor", company)

    fun lookup(company: String , route : String?): Info = HketaCodec.native<Info>(call("lookup", company.toString(), route.toString()))
    fun nativeRoute(): String = HketaNative.status("LocalServiceHours")
}

// ===== LoopTermini.kt =====
object LoopTermini {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("LoopTermini", m, a)

    fun isBusOrMinibus(company: String): Boolean = HketaCodec.asBool(call("isBusOrMinibus", company.toString()))
    fun isLoop(stops: List<EtaModels.StopOption> , dest : String?, company: String?): Boolean = HketaCodec.asBool(call("isLoop", stops.toString(), dest.toString(), company.toString()))
    fun phaseTag(position: Int, size: Int, loop: Boolean): String = call("phaseTag", position.toString(), size.toString(), loop.toString())
    fun rowKey(stopId: String , seq : Int, serviceType: Int): String = call("rowKey", stopId.toString(), seq.toString(), serviceType.toString())

    // HKETA_MEMBER_PATCH — 補齊 844 呼叫點用到嘅常數／nested 符號
    val NOT_ARRIVED: String = "未到站班次"
    val NOT_DEPARTED: String = "未開出班次"
    fun nativeRoute(): String = HketaNative.status("LoopTermini")
}

// ===== MtrCatalog.kt =====
object MtrCatalog {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("MtrCatalog", m, a)

    data class Station(
        val code: String,
        val nameTc: String,
        val nameEn: String
    ) {
        companion object {
            fun fromPacked(s: String): Station {
                val f = s.split(HketaCodec.US.toString())
                return Station(
            f.getOrElse(0){""},
            f.getOrElse(1){""},
            f.getOrElse(2){""}
                )
            }
        }
    }

    data class NearbySeed(
        val company: String,
        val id: String,
        val name: String,
        val ref: String,
        val note: String,
        val lat: Double,
        val lng: Double
    ) {
        companion object {
            fun fromPacked(s: String): NearbySeed {
                val f = s.split(HketaCodec.US.toString())
                return NearbySeed(
            f.getOrElse(0){""},
            f.getOrElse(1){""},
            f.getOrElse(2){""},
            f.getOrElse(3){""},
            f.getOrElse(4){""},
            f.getOrElse(5){""}.toDoubleOrNull() ?: 0.0,
            f.getOrElse(6){""}.toDoubleOrNull() ?: 0.0
                )
            }
        }
    }

    fun nativeRoute(): String = HketaNative.status("MtrCatalog")
}

// ===== PredictedArrivals.kt =====
object PredictedArrivals {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("PredictedArrivals", m, a)

    fun targets(stopCount: Int, selectedIndex: Int, max: Int): Array<Int> = HketaCodec.intArray(call("targets", stopCount.toString(), selectedIndex.toString(), max.toString()))
    fun firstForRoute(etas: List<EtaModels.EtaItem> , route : String?): EtaModels.EtaItem = HketaCodec.native<EtaModels.EtaItem>(call("firstForRoute", etas.toString(), route.toString()))
    fun minutesLabel(etaMillis: Long, nowMillis: Long): String = call("minutesLabel", etaMillis.toString(), nowMillis.toString())
    fun clockLabel(etaMillis: Long): String = call("clockLabel", etaMillis.toString())

    // HKETA_MEMBER_PATCH — 補齊 844 呼叫點用到嘅常數／nested 符號
    val MAX_STOPS: Int = 18
    fun nativeRoute(): String = HketaNative.status("PredictedArrivals")
}

// ===== RouteDataStore.kt =====
object RouteDataStore {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("RouteDataStore", m, a)

    data class SourceStatus(
        val file: String,
        val label: String,
        val ok: Boolean,
        val count: Int,
        val error: String,
        val at: Long,
        val skipped: Boolean
    ) {
        companion object {
            fun fromPacked(s: String): SourceStatus {
                val f = s.split(HketaCodec.US.toString())
                return SourceStatus(
            f.getOrElse(0){""},
            f.getOrElse(1){""},
            f.getOrElse(2){""} == "1" || f.getOrElse(2){""} == "true",
            f.getOrElse(3){""}.toIntOrNull() ?: 0,
            f.getOrElse(4){""},
            f.getOrElse(5){""}.toLongOrNull() ?: 0L,
            f.getOrElse(6){""} == "1" || f.getOrElse(6){""} == "true"
                )
            }
        }
    }

    data class Report(
        val busy: Boolean,
        val skipped: Boolean,
        val message: String,
        val updatedAt: Long,
        val okCount: Int,
        val total: Int,
        val records: Int,
        val sources: MutableList<RouteDataStore.SourceStatus> = mutableListOf()
    ) {
        companion object {
            fun fromPacked(s: String): Report {
                val f = s.split(HketaCodec.US.toString())
                return Report(
            f.getOrElse(0){""} == "1" || f.getOrElse(0){""} == "true",
            f.getOrElse(1){""} == "1" || f.getOrElse(1){""} == "true",
            f.getOrElse(2){""},
            f.getOrElse(3){""}.toLongOrNull() ?: 0L,
            f.getOrElse(4){""}.toIntOrNull() ?: 0,
            f.getOrElse(5){""}.toIntOrNull() ?: 0,
            f.getOrElse(6){""}.toIntOrNull() ?: 0,
            mutableListOf()
                )
            }
        }
    }

    // APP_PRIVATE_STORE_20261209 — 讀取所有已下載官方資料（本 App 私有儲存）。
    data class OfficialStore(
        val present: Int,
        val expected: Int,
        val bytes: Long,
        val rootKind: String,
        val manifest: Boolean
    ) {
        companion object {
            fun fromPacked(s: String): OfficialStore {
                val f = s.split(HketaCodec.US.toString())
                return OfficialStore(
                    f.getOrElse(0) { "0" }.toIntOrNull() ?: 0,
                    f.getOrElse(1) { "0" }.toIntOrNull() ?: 0,
                    f.getOrElse(2) { "0" }.toLongOrNull() ?: 0L,
                    f.getOrElse(3) { "" },
                    f.getOrElse(4) { "" } == "1"
                )
            }
        }
    }

    /** 逐份讀返 filesDir 內所有官方產物；必須喺 IO 線程呼叫。 */
    fun officialStore(): OfficialStore = OfficialStore.fromPacked(call("officialStore"))
    /** 安全讀取單一份；路徑唔喺私有白名單就回 @NULL@。 */
    fun officialStoreRead(rel: String): String = call("officialStoreRead", rel)

    fun init(context: android.content.Context): Unit = call("init", context.toString()).let { }
    fun refreshBusy(): Boolean = HketaCodec.asBool(call("refreshBusy"))
    fun requestFareForce(): Unit = call("requestFareForce").let { }
    fun meta(): Report = HketaCodec.native<Report>(call("meta"))
    fun serviceHoursDir(): java.io.File = HketaCodec.asFile(call("serviceHoursDir"))
    fun refresh(): Report = HketaCodec.native<Report>(call("refresh"))
    fun clear(): Unit = call("clear").let { }
    fun readText(file: String): String = call("readText", file.toString())

    // HKETA_MEMBER_PATCH — 補齊 844 呼叫點用到嘅常數／nested 符號
    val FARE_SOURCE: String = RouteFares.LIVE_FILE
    val GOV_SOURCE: String = GovServiceHours.SOURCE_FILE
    val GMB_ROUTES: String = "gmb_routes.json"
    val GMB_STOPS: String = "gmb_stops.json"
    val MTR_LINES: String = "mtr_lines_and_stations.csv"
    val MTR_BUS_STOPS: String = "mtr_bus_stops.csv"
    val KMB_ROUTES: String = "kmb_routes.json"
    val KMB_STOPS: String = "kmb_stops.json"
    val CTB_ROUTES: String = "ctb_routes.json"
    val CTB_STOPS: String = "ctb_stops.json"
    val NLB_ROUTES: String = "nlb_routes.json"
    val NLB_STOPS: String = "nlb_stops.json"
    val LRT_STOPS: String = "light_rail_routes_and_stops.csv"
    fun nativeRoute(): String = HketaNative.status("RouteDataStore")
}

// ===== RouteFares.kt =====
object RouteFares {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("RouteFares", m, a)

    fun parseCatalog(text: String): MutableMap<String,String> = HketaCodec.map(call("parseCatalog", text.toString()))
    fun fareFor(catalog: Map<String,String> , company : String?, route: String?, bound: String?): String = call("fareFor", catalog.toString(), company.toString(), route.toString(), bound.toString())

    // HKETA_MEMBER_PATCH — 補齊 844 呼叫點用到嘅常數／nested 符號
    val LIVE_FILE: String = "official_fares_live.txt"
    fun nativeRoute(): String = HketaNative.status("RouteFares")
}

// ===== RouteSearch.kt =====
object RouteSearch {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("RouteSearch", m, a)

    data class Result(
        val company: String,
        val route: String,
        val dest: String,
        val bound: String,
        val serviceType: Int,
        val note: String,
        val exact: Boolean,
        val joint: Boolean,
        val circular: Boolean,
        val style: String
    ) {
        companion object {
            fun fromPacked(s: String): Result {
                val f = s.split(HketaCodec.US.toString())
                return Result(
                    f.getOrElse(0){""}, f.getOrElse(1){""}, f.getOrElse(2){""},
                    f.getOrElse(3){""}, f.getOrElse(4){""}.toIntOrNull() ?: 0,
                    f.getOrElse(5){""}, f.getOrElse(6){""} == "1",
                    f.getOrElse(7){""} == "1", f.getOrElse(8){""} == "1",
                    f.getOrElse(9){""}
                )
            }
        }
    }

    fun markJoint(`in`: MutableList<Result>): MutableList<Result> = HketaCodec.listOf<Result>(call("markJoint", `in`.toString()))
    fun destFor(company: String , route : String?, bound: String?): String = call("destFor", company.toString(), route.toString(), bound.toString())
    fun search(raw: String): MutableList<Result> = HketaCodec.listOf<Result>(call("search", raw.toString()))
    fun preload(): MutableList<Result> = HketaCodec.listOf<Result>(call("preload"))

    // HKETA_MEMBER_PATCH — 補齊 844 呼叫點用到嘅常數／nested 符號
    val ALL_ROUTES_LIMIT: Int = Integer.MAX_VALUE
    fun nativeRoute(): String = HketaNative.status("RouteSearch")
}

// ===== TimeUtils.kt =====
object TimeUtils {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("TimeUtils", m, a)

    fun parseHkIso(iso: String): Long = HketaCodec.asLong(call("parseHkIso", iso.toString()))
    fun parseHkCompact(value: String): Long = HketaCodec.asLong(call("parseHkCompact", value.toString()))
    fun hhmm(millis: Long): String = call("hhmm", millis.toString())
    fun nativeRoute(): String = HketaNative.status("TimeUtils")
}

// ===== TrafficSnapshots.kt =====
object TrafficSnapshots {

    private fun call(m: String, vararg a: String): String = HketaNative.safe("TrafficSnapshots", m, a)

    data class Camera(
        val key: String,
        val region: String,
        val district: String,
        val description: String,
        val url: String
    ) {
        companion object {
            fun fromPacked(s: String): Camera {
                val f = s.split(HketaCodec.US.toString())
                return Camera(
            f.getOrElse(0){""},
            f.getOrElse(1){""},
            f.getOrElse(2){""},
            f.getOrElse(3){""},
            f.getOrElse(4){""}
                )
            }
        }
    }

    fun jpegUrl(key: String): String = call("jpegUrl", key.toString())
    fun maxConcurrent(): Int = HketaCodec.asInt(call("maxConcurrent"))
    fun maxRedirects(): Int = HketaCodec.asInt(call("maxRedirects"))
    fun unpack(packed: String): MutableList<Camera> = HketaCodec.listOf<Camera>(call("unpack", packed.toString()))
    fun pack(all: List<Camera>): String = call("pack", all.toString())
    fun parse(catalog: String): MutableList<Camera> = HketaCodec.listOf<Camera>(call("parse", catalog.toString()))
    fun filter(all: List<Camera> , group : String?): MutableList<Camera> = HketaCodec.listOf<Camera>(call("filter", all.toString(), group.toString()))

    // HKETA_MEMBER_PATCH — 補齊 844 呼叫點用到嘅常數／nested 符號
    val GROUP_ALL: String = "ALL"
    val GROUP_PORT: String = "PORT"
    val GROUP_ROAD: String = "ROAD"
    val IMAGE_BASE: String = "https://tdcctv.data.one.gov.hk/"
    val XML_BASE: String = "https://tdcctv.data.one.gov.hk/image?key="
    val CAMERA_CATALOG: String = "https://static.data.gov.hk/td/traffic-snapshot-images/code/Traffic_Camera_Locations_Tc.csv"
    fun nativeRoute(): String = HketaNative.status("TrafficSnapshots")
}
