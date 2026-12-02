package hk.eta.app.api;

import java.util.List;

import hk.eta.app.api.EtaModels.StopOption;

/**
 * LOOP_TERMINI — 所有巴士／小巴循環線嘅「第一個站」同「最尾一個站」
 * 分開顯示，並各自標明班次狀態。
 *
 * Official context: a circular route has ONE terminus and returns to it, so
 * the route-stop sequence legitimately contains the SAME stop id at BOTH
 * ends. Previously the detail timeline keyed selection / predictions ONLY by
 * stopId, which made those two rows look like one duplicated entry.
 *
 * Pure Java, offline-testable, no Android / no network / no invented times:
 *   - [isBusOrMinibus] covers ALL franchised buses + GMB minibuses + MTRB,
 *     not just KMB / CTB (CircularRoutes.supports() stays untouched).
 *   - [isLoop] reuses the OFFICIAL signals already used by the data layer:
 *     circular destination text, first==last stop id, or a circular note.
 *   - [phaseTag] is a LABEL only. It never replaces / fabricates an ETA
 *     minute or clock: the three official arrivals stay exactly as returned.
 */
public final class LoopTermini {

    /** 第一個站（總站）：班次仍未由總站開出。 */
    public static final String NOT_DEPARTED = "未開出班次";
    /** 最尾一個站（返到總站）：班次仍未到站。 */
    public static final String NOT_ARRIVED = "未到站班次";

    private LoopTermini() {
    }

    /** 所有巴士 + 專線小巴；鐵路（MTR / LRT）唔係「巴士、小巴」。 */
    public static boolean isBusOrMinibus(String company) {
        if (company == null) {
            return false;
        }
        return EtaRepository.KMB.equals(company)
                || EtaRepository.CTB.equals(company)
                || EtaRepository.NLB.equals(company)
                || EtaRepository.GMB.equals(company)
                || EtaRepository.MTRB.equals(company)
                || JointRoutes.isJointCompany(company);
    }

    /** 循環判定用官方資料，唔用路線號白名單、唔估。 */
    public static boolean isLoop(List<StopOption> stops, String dest, String company) {
        if (!isBusOrMinibus(company)) {
            return false;
        }
        return CircularRoutes.isCircularDest(dest)
                || CircularRoutes.isCircularSequence(stops)
                || CircularRoutes.anyCircularNote(stops);
    }

    /**
     * LOOP_TERMINI_SPLIT: 用 position 判定，首尾即使同一個 stopId 都係兩列。
     * 只有 >= 2 個站先分得開；官方得 1 個站就如實唔標、唔捏造第二個站。
     */
    public static String phaseTag(int position, int size, boolean loop) {
        if (!loop || size < 2 || position < 0 || position >= size) {
            return "";
        }
        if (position == 0) {
            return NOT_DEPARTED;
        }
        if (position == size - 1) {
            return NOT_ARRIVED;
        }
        return "";
    }

    public static boolean isFirstTerminus(int position, int size, boolean loop) {
        return loop && size >= 2 && position == 0;
    }

    public static boolean isLastTerminus(int position, int size, boolean loop) {
        return loop && size >= 2 && position == size - 1;
    }

    /**
     * 穩定列身份：seq 唔同 == 唔同站序位置。循環線首尾同一 stopId 但
     * seq 一定唔同，所以呢個 key 天然將佢哋分開，唔會被 DiffUtil 合併。
     */
    public static String rowKey(String stopId, int seq, int serviceType) {
        return seq + "|" + serviceType + "|" + (stopId == null ? "" : stopId);
    }
}
