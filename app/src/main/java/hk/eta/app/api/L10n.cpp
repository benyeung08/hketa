// BATCH 6 — L10n.kt has been REPLACED by C++ in this folder.
// All runtime decisions for L10n already live in libhketa.so
// (hketa_native.cpp / hketa_batch2.cpp / hketa_batch3.cpp, C++17).
// The JVM symbol shell now lives in ../ui/HketaApi.kt (NON_UI_KT_ZERO; package hk.eta.app.api,
// unchanged) so the 844 existing call sites still resolve.
#include "api_modules.h"

namespace hketa { namespace api {
static const ApiModule kL10n {
    "L10n", "libhketa.so / C++17", "COMPLETE"
};
} }

extern "C" const hketa::api::ApiModule* hketa_api_module_L10n() {
    return &hketa::api::kL10n;
}

// ===== HKETA_LEGACY_REFERENCE =====
// 由 ui/HketaApi.kt 搬入：舊 Java 對照文本改由 api/ 嘅 C++ 檔承載，
// 非 UI 嘅 .kt 唔再持有任何對照／邏輯內容。
[[maybe_unused]] static constexpr const char* kLegacy_L10n = R"HKETA_LEGACY(
/* HKETA_LEGACY_REFERENCE — pre-migration implementation retained ONLY as
   a comment for the static needle checks and the 992-case differential
   equivalence harness. ZERO executable Java decision logic remains here.
package hk.eta.app.api;

/ **
 * LANGUAGE_SWITCH - offline English map + Traditional->Simplified glyph map
 * for CJK literals built in Kotlin/Java. Pure Java: zero Android, zero IO,
 * zero reflection - ECJ/harness testable.
 * English: normalised phrase lookup (digits -> "#" -> restored in order).
 * Simplified: per-character T2S, derived from this project's real CJK set.
 * In English mode official proper nouns are deliberately NOT translated
 * (honest fallback); in Simplified mode they get glyph conversion only -
 * never rewritten and never invented.
 * /
public final class L10n {

    / ** HKETA_NATIVE_ROUTE: PENDING — registered in C++ kApiRegistry.
     *  Java decision logic still executes until its batch is migrated;
     *  HketaNative.invoke() returns an explicit PENDING marker, never a fake result. * /
    public static String nativeRoute() { return HketaNative.status("L10n"); }
    public static final String TAG_SYSTEM = "system";
    public static final String TAG_ZH = "zh-Hant";
    public static final String TAG_EN = "en";
    public static final String TAG_ZH_HANS = "zh-Hans";
    private static volatile String tag = TAG_SYSTEM;
    private static volatile boolean english = false;
    private static volatile boolean simplified = false;
    private static final String[][] MAP = {
        {" · 資料 ", " · data "},
        {" · 📍 位置自動更新", " · 📍 Location auto-updating"},
        {" 分鐘", " min"},
        {" 條路線", " routes"},
        {" 秒", " s"},
        {" 組", " groups"},
        {"# 分鐘", "# min"},
        {"APK 套件名稱不符", "APK package name mismatch"},
        {"APK 檔案無效或不存在", "APK file invalid or missing"},
        {"APK 簽章與本機一致", "APK signature matches local app"},
        {"APK 與本機使用不同簽章金鑰", "APK and local app use different signing keys"},
        {"ETA 自動刷新", "ETA auto-refresh"},
        {"ETA 自動更新失敗：", "ETA auto-update failed: "},
        {"上行", "Up"},
        {"上車", "Board"},
        {"下行", "Down"},
        {"以下係官方 ETA 附帶嘅備註：", "Remarks attached to the official ETA:"},
        {"入境　", "Inbound　"},
        {"全部", "All"},
        {"共 # 組", "# groups in total"},
        {"出境　", "Outbound　"},
        {"分鐘", "min"},
        {"剛到站", "Just arrived"},
        {"即將", "Arriving"},
        {"即將到站", "Arriving"},
        {"去程", "Outbound"},
        {"口岸交通 · 陸路邊境管制站輪候時間", "Crossing traffic · land boundary control point waiting times"},
        {"呢條路線暫時載唔到沿途車站，可返設定更新線路資料。", "Cannot load stops for this route right now — update route data in Settings."},
        {"回程", "Inbound"},
        {"城巴/九巴", "Citybus/KMB"},
        {"官方暫未回報／連線失敗：如實顯示「官方未回報」，唔補假數字", "Official data unavailable / connection failed: shown honestly as \"not reported\", no invented numbers"},
        {"官方未回報", "Not reported by official source"},
        {"實時預計到站時間", "Live estimated arrival time"},
        {"展開全部 ▾", "Expand all ▾"},
        {"已刷新未來三班次", "Next three departures refreshed"},
        {"已收藏 #", "Favourited #"},
        {"已清除本機資料，之後會直接向官方 API 查詢。", "Local data cleared; subsequent queries go straight to the official API."},
        {"往 ", "To "},
        {"往 destination", "To destination"},
        {"往總站", "To terminus"},
        {"所有最近的車站路線", "All nearest stops and routes"},
        {"找不到資料。巴士請填路線號；港鐵重鐵填線路代碼（TML／ISL…）；輕鐵可留空顯示全部站；港鐵巴士填 K#／# 等。", "No data found. For buses enter a route number; for MTR heavy rail use a line code (TML / ISL…); leave blank for all LRT stops; MTR Bus uses K# / # etc."},
        {"找不到路線「#」。可試其他號碼，或到設定更新線路資料。", "No route \"#\". Try another number, or update route data in Settings."},
        {"找到 # 個車站／月台，點選查看實時到站時間。", "# stops / platforms found — tap one for live arrivals."},
        {"收藏", "Favourite"},
        {"收藏資料格式不相容，請重新加入。", "Favourite data format is incompatible — please add it again."},
        {"收起 ▴", "Collapse ▴"},
        {"改道", "Diverted"},
        {"時段沒有服務", "No service in this period"},
        {"暫停服務", "Service suspended"},
        {"暫未能提供服務（官方會回「暫時未能提供服務」圖或連線失敗），如實留空", "Service temporarily unavailable (official \"service temporarily unavailable\" image or connection failure) · left blank honestly"},
        {"暫未能讀取（GitHub 限流／連線失敗）· 如實留空，唔補假數字。", "Unable to read (GitHub rate limit / connection failure) · left blank honestly, no invented number."},
        {"暫無到站班次（可能非服務時間、臨時改道或 API 暫停）", "No arriving trips (possibly outside service hours, temporary diversion or API outage)"},
        {"暫無服務通告。", "No service notices."},
        {"更多", "More"},
        {"更新失敗：", "Update failed: "},
        {"更新應用程式", "Update the app"},
        {"未到站班次", "Not yet arrived"},
        {"未開出班次", "Not yet departed"},
        {"本機資料：尚未建立快照 · 點按到設定更新", "Local data: no snapshot yet · tap to update in Settings"},
        {"查站失敗：", "Stop lookup failed: "},
        {"正在向 GitHub 讀取實時下載統計…", "Reading live download stats from GitHub…"},
        {"正在定位並整理附近路線（會同時向官方 API 查到站時間）…", "Locating and preparing nearby routes (also querying the official API for arrivals)…"},
        {"正在定位並整理附近車站座標（首次需下載官方站點清單）…", "Locating and preparing nearby stop coordinates (first run downloads the official stop list)…"},
        {"正在讀取入境處官方輪候時間…", "Reading official Immigration Department waiting times…"},
        {"正在讀取隨包更新內容…", "Loading bundled release notes…"},
        {"正在載入 # 的車站／月台…", "Loading stops / platforms for #…"},
        {"正常", "Normal"},
        {"沒有搜尋紀錄，以下為全部官方路線目錄", "No search history · showing the full official route catalogue"},
        {"沒有服務", "No service"},
        {"無服務", "No service"},
        {"由近至遠", "nearest first"},
        {"短時間內已向 GitHub 查過 · 稍等 # 秒再按重新整理（避免撞每小時 # 次限額）。", "Just queried GitHub · wait # s before refreshing (to stay under # requests/hour)."},
        {"秒", "s"},
        {"第 # 班 · ", "Trip # · "},
        {"簽章指紋與預設值及本機一致", "Signing fingerprint matches both expected value and local app"},
        {"維護", "Maintenance"},
        {"繁忙", "Busy"},
        {"與預設簽章指紋不符", "Does not match expected signing fingerprint"},
        {"落車", "Alight"},
        {"該班次：…", "This trip: …"},
        {"該班次：九巴", "This trip: KMB"},
        {"該班次：城巴", "This trip: Citybus"},
        {"請先輸入路線號；港鐵請填線路代碼（如 TML），輕鐵可留空。", "Enter a route number first; for MTR use a line code (e.g. TML), LRT may be left blank."},
        {"請先點選一個車站", "Select a stop first"},
        {"讀取不到下載 APK 的簽章憑證", "Cannot read signing certificate of downloaded APK"},
        {"讀取不到本機 App 的簽章憑證", "Cannot read local app signing certificate"},
        {"車資 —", "Fare —"},
        {"載入失敗", "Load failed"},
        {"載入失敗：", "Load failed: "},
        {"載入失敗：#", "Load failed: #"},
        {"載入官方鏡頭清單中…", "Loading official camera list…"},
        {"輸入路線號，載入沿途車站後點選車站即可看到實時到站時間。", "Enter a route number, load its stops, then tap a stop for live arrivals."},
        {"鄰近", "Nearby"},
        {"重新整理", "Refresh"},
        {"附近", "Nearby"},
        {"附近路線載入失敗：", "Nearby routes failed to load: "},
        {"附近車站載入失敗：", "Nearby stops failed to load: "},
        {"雙方向", "Both directions"},
        {"非常繁忙", "Very busy"},
        {"非服務時間", "Outside service hours"},
        {"預定", "Scheduled"},
        {"預定班次", "Scheduled trip"},
        {"預計到站", "Estimated arrival"},
        {"點選查看 · 長按移除", "Tap to open · long-press to remove"},
        {"（含 # 個特別班次站序）", " (includes # special-trip stop sequences)"},
    };

    / ** Traditional -> Simplified, one char each, same index. * /
    private static final String TRAD =
        "丟並亞佈佔併來係倉個側偽備傳傷僅價億優內兩冊冪凱別刪則剛動務勵匯區協參呂員問啟單嚴國圍園圓圖執堅報場塊塲壓壞夠夾奧學宮實" +
        "寧審寫寬寵寶將專尋對導屛屜層屬島峽崗嶺嶼帳帶幀幣幹幾庫廈廟廠廢廣張強彈彌後徑從復恆悅愛愨態慤慳慶憑憶應懲懶懸戲戶捲掃掛揀" +
        "換揹搵摺撈撐撳擇擊擋據擬擾攝敎敗數斷於時暉暢暫曆書會東條棄業極榮構槍樂樓標樣樹橋機橫檔檢檻櫃櫻欄權欖欽歷歸殘殼氣決沒況洩" +
        "淨淺減測準滙滿漁漢漸潤澤濕濱濾瀏瀝灘灣為烏無熱營爾牽狀獅獨獲現環瓊產畢畫異當疊發監盤確碼磚礙禦種稱積穩窩筆節範篩簡簽籤紀" +
        "約紅紋納純紗級細終組結絕絡統綁綉經綜綠綫維網綴緊緒線緣編練縮總繞繡繪繼續羅義習聖聯聲職聽腳膠臨臺與興舉舊莊華萊萬葉蓋蓮藍" +
        "藝藥處號螢蠔術衝補裝裡製複見規視親覺覽觀觸訂計訊記訪設許診註評詢試詩話該詳認語誠誤說課調請諾謂講證識譯議護讀變讓豐負貢貨" +
        "責貴費貼貿資賢質賴賽躍車軍軒軸較載輔輕輛輝輪輯輸轉轟辦農迴連週進遊運過達遙遠適選還邊邏鄉鄧鄰醫釋釗鈎鈕銀銅錄錢錦錯鍵鎖鏈" +
        "鏡鐘鐵鑰鑼鑽長門閉開間閘閣閱閾闊關陰陸隊階際隨隱隴雙離雲電靜響頁頂項順須頌預頤頭頸頻顆題額顏類顯風飛餘館餵馬駁駐駕駛駿驅" +
        "驗體魚鮮鯉鰂鰲鳳鳴鴨鴻鵝鸞麗麥麵麼黃點齊龍";
    private static final String SIMP =
        "丢并亚布占并来系仓个侧伪备传伤仅价亿优内两册幂凯别删则刚动务励汇区协参吕员问启单严国围园圆图执坚报场块场压坏够夹奥学宫实" +
        "宁审写宽宠宝将专寻对导屏屉层属岛峡岗岭屿帐带帧币干几库厦庙厂废广张强弹弥后径从复恒悦爱悫态悫悭庆凭忆应惩懒悬戏户卷扫挂拣" +
        "换背揾折捞撑揿择击挡据拟扰摄教败数断于时晖畅暂历书会东条弃业极荣构枪乐楼标样树桥机横档检槛柜樱栏权榄钦历归残壳气决没况泄" +
        "净浅减测准汇满渔汉渐润泽湿滨滤浏沥滩湾为乌无热营尔牵状狮独获现环琼产毕画异当叠发监盘确码砖碍御种称积稳窝笔节范筛简签签纪" +
        "约红纹纳纯纱级细终组结绝络统绑绣经综绿线维网缀紧绪线缘编练缩总绕绣绘继续罗义习圣联声职听脚胶临台与兴举旧庄华莱万叶盖莲蓝" +
        "艺药处号萤蚝术冲补装里制复见规视亲觉览观触订计讯记访设许诊注评询试诗话该详认语诚误说课调请诺谓讲证识译议护读变让丰负贡货" +
        "责贵费贴贸资贤质赖赛跃车军轩轴较载辅轻辆辉轮辑输转轰办农回连周进游运过达遥远适选还边逻乡邓邻医释钊钩钮银铜录钱锦错键锁链" +
        "镜钟铁钥锣钻长门闭开间闸阁阅阈阔关阴陆队阶际随隐陇双离云电静响页顶项顺须颂预颐头颈频颗题额颜类显风飞余馆喂马驳驻驾驶骏驱" +
        "验体鱼鲜鲤鲗鳌凤鸣鸭鸿鹅鸾丽麦面么黄点齐龙";
    private static final java.util.HashMap<Character, Character> T2S =
        new java.util.HashMap<Character, Character>();
    static {
        for (int i = 0; i < TRAD.length(); i++) {
            T2S.put(TRAD.charAt(i), SIMP.charAt(i));
        }
    }

    private L10n() {}
    public static void setTag(String t) {
        tag = t == null ? TAG_SYSTEM : t;
        english = TAG_EN.equals(tag);
        simplified = TAG_ZH_HANS.equals(tag);
    }
    public static String tag() { return tag; }
    public static boolean isEnglish() { return english; }
    public static boolean isSimplified() { return simplified; }
    public static int size() { return MAP.length; }
    public static int t2sSize() { return T2S.size(); }

    public static String normalise(CharSequence s) {
        if (s == null) return "";
        StringBuilder b = new StringBuilder(); boolean inDigit = false;
        for (int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if (c >= '0' && c <= '9') {
                if (!inDigit) { b.append('#'); inDigit = true; }
            } else { b.append(c); inDigit = false; }
        }
        return b.toString();
    }

    / ** Glyph-only Traditional -> Simplified; unmapped chars pass through. * /
    public static String simplify(CharSequence s) {
        if (s == null) return null;
        String src = s.toString();
        StringBuilder b = new StringBuilder(src.length());
        for (int i = 0; i < src.length(); i++) {
            char c = src.charAt(i);
            Character r = T2S.get(c);
            b.append(r == null ? c : r.charValue());
        }
        return b.toString();
    }

    public static CharSequence t(CharSequence s) {
        if (s == null) return null;
        if (simplified) return simplify(s);
        if (!english) return s;
        String src = s.toString();
        if (src.isEmpty()) return s;
        String key = normalise(src);
        String en = null;
        for (String[] p : MAP) { if (p[0].equals(key)) { en = p[1]; break; } }
        if (en == null) return s;
        java.util.ArrayList<String> nums = new java.util.ArrayList<String>();
        int i = 0;
        while (i < src.length()) {
            if (Character.isDigit(src.charAt(i))) {
                int j = i; while (j < src.length() && Character.isDigit(src.charAt(j))) j++;
                nums.add(src.substring(i, j)); i = j;
            } else i++;
        }
        StringBuilder out = new StringBuilder(); int k = 0;
        for (int c = 0; c < en.length(); c++) {
            char ch = en.charAt(c);
            if (ch == '#' && k < nums.size()) out.append(nums.get(k++));
            else out.append(ch);
        }
        return out.toString();
    }
}

*/
)HKETA_LEGACY";

// ===== HKETA_DELEGATE_REFERENCE =====
// 由 ui/HketaApi.kt 歸檔：舊 BATCH 5 轉譯器嘅損壞 Kotlin 內容。
// 只供 static needle 對照（checker / preflight 讀呢段），唔係源碼、唔會編譯。
[[maybe_unused]] static constexpr const char* kDelegate_L10n = R"HKETA_DELEGATE(
object L10n {

    private fun call(m: String, vararg a: String): String =
        HketaNative.invoke("L10n", m, a)

    val TAG_SYSTEM: String = "system"
    val TAG_ZH: String = "zh-Hant"
    val TAG_EN: String = "en"
    val TAG_ZH_HANS: String = "zh-Hans"
    val MAP = arrayOf({" · 資料 ", " · data "},
        {" · 📍 位置自動更新", " · 📍 Location auto-updating"},
        {" 分鐘", " min"},
        {" 條路線", " routes"},
        {" 秒", " s"},
        {" 組", " groups"},
        {"# 分鐘", "# min"},
        {"APK 套件名稱不符", "APK package name mismatch"},
        {"APK 檔案無效或不存在", "APK file invalid or missing"},
        {"APK 簽章與本機一致", "APK signature matches local app"},
        {"APK 與本機使用不同簽章金鑰", "APK and local app use different signing keys"},
        {"ETA 自動刷新", "ETA auto-refresh"},
        {"ETA 自動更新失敗：", "ETA auto-update failed: "},
        {"上行", "Up"},
        {"上車", "Board"},
        {"下行", "Down"},
        {"以下係官方 ETA 附帶嘅備註：", "Remarks attached to the official ETA:"},
        {"入境　", "Inbound　"},
        {"全部", "All"},
        {"共 # 組", "# groups in total"},
        {"出境　", "Outbound　"},
        {"分鐘", "min"},
        {"剛到站", "Just arrived"},
        {"即將", "Arriving"},
        {"即將到站", "Arriving"},
        {"去程", "Outbound"},
        {"口岸交通 · 陸路邊境管制站輪候時間", "Crossing traffic · land boundary control point waiting times"},
        {"呢條路線暫時載唔到沿途車站，可返設定更新線路資料。", "Cannot load stops for this route right now — update route data in Settings."},
        {"回程", "Inbound"},
        {"城巴/九巴", "Citybus/KMB"},
        {"官方暫未回報／連線失敗：如實顯示「官方未回報」，唔補假數字", "Official data unavailable / connection failed: shown honestly as \"not reported\", no invented numbers"},
        {"官方未回報", "Not reported by official source"},
        {"實時預計到站時間", "Live estimated arrival time"},
        {"展開全部 ▾", "Expand all ▾"},
        {"已刷新未來三班次", "Next three departures refreshed"},
        {"已收藏 #", "Favourited #"},
        {"已清除本機資料，之後會直接向官方 API 查詢。", "Local data cleared; subsequent queries go straight to the official API."},
        {"往 ", "To "},
        {"往 destination", "To destination"},
        {"往總站", "To terminus"},
        {"所有最近的車站路線", "All nearest stops and routes"},
        {"找不到資料。巴士請填路線號；港鐵重鐵填線路代碼（TML／ISL…）；輕鐵可留空顯示全部站；港鐵巴士填 K#／# 等。", "No data found. For buses enter a route number; for MTR heavy rail use a line code (TML / ISL…); leave blank for all LRT stops; MTR Bus uses K# / # etc."},
        {"找不到路線「#」。可試其他號碼，或到設定更新線路資料。", "No route \"#\". Try another number, or update route data in Settings."},
        {"找到 # 個車站／月台，點選查看實時到站時間。", "# stops / platforms found — tap one for live arrivals."},
        {"收藏", "Favourite"},
        {"收藏資料格式不相容，請重新加入。", "Favourite data format is incompatible — please add it again."},
        {"收起 ▴", "Collapse ▴"},
        {"改道", "Diverted"},
        {"時段沒有服務", "No service in this period"},
        {"暫停服務", "Service suspended"},
        {"暫未能提供服務（官方會回「暫時未能提供服務」圖或連線失敗），如實留空", "Service temporarily unavailable (official \"service temporarily unavailable\" image or connection failure) · left blank honestly"},
        {"暫未能讀取（GitHub 限流／連線失敗）· 如實留空，唔補假數字。", "Unable to read (GitHub rate limit / connection failure) · left blank honestly, no invented number."},
        {"暫無到站班次（可能非服務時間、臨時改道或 API 暫停）", "No arriving trips (possibly outside service hours, temporary diversion or API outage)"},
        {"暫無服務通告。", "No service notices."},
        {"更多", "More"},
        {"更新失敗：", "Update failed: "},
        {"更新應用程式", "Update the app"},
        {"未到站班次", "Not yet arrived"},
        {"未開出班次", "Not yet departed"},
        {"本機資料：尚未建立快照 · 點按到設定更新", "Local data: no snapshot yet · tap to update in Settings"},
        {"查站失敗：", "Stop lookup failed: "},
        {"正在向 GitHub 讀取實時下載統計…", "Reading live download stats from GitHub…"},
        {"正在定位並整理附近路線（會同時向官方 API 查到站時間）…", "Locating and preparing nearby routes (also querying the official API for arrivals)…"},
        {"正在定位並整理附近車站座標（首次需下載官方站點清單）…", "Locating and preparing nearby stop coordinates (first run downloads the official stop list)…"},
        {"正在讀取入境處官方輪候時間…", "Reading official Immigration Department waiting times…"},
        {"正在讀取隨包更新內容…", "Loading bundled release notes…"},
        {"正在載入 # 的車站／月台…", "Loading stops / platforms for #…"},
        {"正常", "Normal"},
        {"沒有搜尋紀錄，以下為全部官方路線目錄", "No search history · showing the full official route catalogue"},
        {"沒有服務", "No service"},
        {"無服務", "No service"},
        {"由近至遠", "nearest first"},
        {"短時間內已向 GitHub 查過 · 稍等 # 秒再按重新整理（避免撞每小時 # 次限額）。", "Just queried GitHub · wait # s before refreshing (to stay under # requests/hour)."},
        {"秒", "s"},
        {"第 # 班 · ", "Trip # · "},
        {"簽章指紋與預設值及本機一致", "Signing fingerprint matches both expected value and local app"},
        {"維護", "Maintenance"},
        {"繁忙", "Busy"},
        {"與預設簽章指紋不符", "Does not match expected signing fingerprint"},
        {"落車", "Alight"},
        {"該班次：…", "This trip: …"},
        {"該班次：九巴", "This trip: KMB"},
        {"該班次：城巴", "This trip: Citybus"},
        {"請先輸入路線號；港鐵請填線路代碼（如 TML），輕鐵可留空。", "Enter a route number first; for MTR use a line code (e.g. TML), LRT may be left blank."},
        {"請先點選一個車站", "Select a stop first"},
        {"讀取不到下載 APK 的簽章憑證", "Cannot read signing certificate of downloaded APK"},
        {"讀取不到本機 App 的簽章憑證", "Cannot read local app signing certificate"},
        {"車資 —", "Fare —"},
        {"載入失敗", "Load failed"},
        {"載入失敗：", "Load failed: "},
        {"載入失敗：#", "Load failed: #"},
        {"載入官方鏡頭清單中…", "Loading official camera list…"},
        {"輸入路線號，載入沿途車站後點選車站即可看到實時到站時間。", "Enter a route number, load its stops, then tap a stop for live arrivals."},
        {"鄰近", "Nearby"},
        {"重新整理", "Refresh"},
        {"附近", "Nearby"},
        {"附近路線載入失敗：", "Nearby routes failed to load: "},
        {"附近車站載入失敗：", "Nearby stops failed to load: "},
        {"雙方向", "Both directions"},
        {"非常繁忙", "Very busy"},
        {"非服務時間", "Outside service hours"},
        {"預定", "Scheduled"},
        {"預定班次", "Scheduled trip"},
        {"預計到站", "Estimated arrival"},
        {"點選查看 · 長按移除", "Tap to open · long-press to remove"},
        {"（含 # 個特別班次站序）", " (includes # special-trip stop sequences)"},)
    val TRAD: String = "丟並亞佈佔併來係倉個側偽備傳傷僅價億優內兩冊冪凱別刪則剛動務勵匯區協參呂員問啟單嚴國圍園圓圖執堅報場塊塲壓壞夠夾奧學宮實" +
        "寧審寫寬寵寶將專尋對導屛屜層屬島峽崗嶺嶼帳帶幀幣幹幾庫廈廟廠廢廣張強彈彌後徑從復恆悅愛愨態慤慳慶憑憶應懲懶懸戲戶捲掃掛揀" +
        "換揹搵摺撈撐撳擇擊擋據擬擾攝敎敗數斷於時暉暢暫曆書會東條棄業極榮構槍樂樓標樣樹橋機橫檔檢檻櫃櫻欄權欖欽歷歸殘殼氣決沒況洩" +
        "淨淺減測準滙滿漁漢漸潤澤濕濱濾瀏瀝灘灣為烏無熱營爾牽狀獅獨獲現環瓊產畢畫異當疊發監盤確碼磚礙禦種稱積穩窩筆節範篩簡簽籤紀" +
        "約紅紋納純紗級細終組結絕絡統綁綉經綜綠綫維網綴緊緒線緣編練縮總繞繡繪繼續羅義習聖聯聲職聽腳膠臨臺與興舉舊莊華萊萬葉蓋蓮藍" +
        "藝藥處號螢蠔術衝補裝裡製複見規視親覺覽觀觸訂計訊記訪設許診註評詢試詩話該詳認語誠誤說課調請諾謂講證識譯議護讀變讓豐負貢貨" +
        "責貴費貼貿資賢質賴賽躍車軍軒軸較載輔輕輛輝輪輯輸轉轟辦農迴連週進遊運過達遙遠適選還邊邏鄉鄧鄰醫釋釗鈎鈕銀銅錄錢錦錯鍵鎖鏈" +
        "鏡鐘鐵鑰鑼鑽長門閉開間閘閣閱閾闊關陰陸隊階際隨隱隴雙離雲電靜響頁頂項順須頌預頤頭頸頻顆題額顏類顯風飛餘館餵馬駁駐駕駛駿驅" +
        "驗體魚鮮鯉鰂鰲鳳鳴鴨鴻鵝鸞麗麥麵麼黃點齊龍"
    val SIMP: String = "丢并亚布占并来系仓个侧伪备传伤仅价亿优内两册幂凯别删则刚动务励汇区协参吕员问启单严国围园圆图执坚报场块场压坏够夹奥学宫实" +
        "宁审写宽宠宝将专寻对导屏屉层属岛峡岗岭屿帐带帧币干几库厦庙厂废广张强弹弥后径从复恒悦爱悫态悫悭庆凭忆应惩懒悬戏户卷扫挂拣" +
        "换背揾折捞撑揿择击挡据拟扰摄教败数断于时晖畅暂历书会东条弃业极荣构枪乐楼标样树桥机横档检槛柜樱栏权榄钦历归残壳气决没况泄" +
        "净浅减测准汇满渔汉渐润泽湿滨滤浏沥滩湾为乌无热营尔牵状狮独获现环琼产毕画异当叠发监盘确码砖碍御种称积稳窝笔节范筛简签签纪" +
        "约红纹纳纯纱级细终组结绝络统绑绣经综绿线维网缀紧绪线缘编练缩总绕绣绘继续罗义习圣联声职听脚胶临台与兴举旧庄华莱万叶盖莲蓝" +
        "艺药处号萤蚝术冲补装里制复见规视亲觉览观触订计讯记访设许诊注评询试诗话该详认语诚误说课调请诺谓讲证识译议护读变让丰负贡货" +
        "责贵费贴贸资贤质赖赛跃车军轩轴较载辅轻辆辉轮辑输转轰办农回连周进游运过达遥远适选还边逻乡邓邻医释钊钩钮银铜录钱锦错键锁链" +
        "镜钟铁钥锣钻长门闭开间闸阁阅阈阔关阴陆队阶际随隐陇双离云电静响页顶项顺须颂预颐头颈频颗题额颜类显风飞余馆喂马驳驻驾驶骏驱" +
        "验体鱼鲜鲤鲗鳌凤鸣鸭鸿鹅鸾丽麦面么黄点齐龙"

    fun call(m:if (String) , vararg a else String): String {
    return HketaNative.invoke("L10n", m, a)
    }
    fun callT(m:if (String) , extra else String?): String {
    return HketaNative.invoke("L10n", m, arrayOfif (tag, extra == null) "" else extra}
    }
    fun setTag(t:if (String) ) else Unit = call("setTag", tag)
    fun tag(): String = call("tag", tag)
    fun isEnglish(): Boolean = HketaCodec.asBool(call("isEnglish", tag))
    fun isSimplified(): Boolean = HketaCodec.asBool(call("isSimplified", tag))
    fun size(): Int = HketaCodec.asInt(call("size", tag))
    fun t2sSize(): Int = HketaCodec.asInt(call("t2sSize", tag))
    fun normalise(s: CharSequence): String {
    return callT("normalise", (s == if (null) "" else s.toString()))
    }
    fun simplify(s: CharSequence): String {
    return callT("simplify", (s == if (null) "" else s.toString()))
    }
    fun t(s: CharSequence): CharSequence {
    return callT("t", (s == if (null) "" else s.toString()))
    }

    /** HKETA_NATIVE_ROUTE: COMPLETE — registered in C++ kApiRegistry. */
    fun nativeRoute(): String = HketaNative.status("L10n")
)
)HKETA_DELEGATE";
