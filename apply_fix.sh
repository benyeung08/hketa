#!/usr/bin/env bash
# hketa 完整解決 — 一鍵修好 mergeReleaseResources 嘅 4 個 {str}
# 用法：放入 repo 根目錄，bash apply_fix.sh
set -euo pipefail
cd "$(dirname "$0")"
F=app/src/main/res/values-en/strings.xml
mkdir -p "$(dirname "$F")"
cat > "$F" <<'HKETA_VALUES_EN_EOF'
<?xml version="1.0" encoding="utf-8"?>
<!-- EN: English UI. Names mirror values/strings.xml 1:1. -->
<resources>
    <string name="app_name">HK ETA</string>
    <string name="app_title">HK ETA Live Arrivals</string>
    <string name="app_subtitle">KMB · Citybus · NLB · GMB · MTR · LRT · MTR Bus</string>
    <string name="hint_route">Route no. / line code / LRT route (optional)</string>
    <string name="hint_stop">Stop ID / station code (optional, enter if known)</string>
    <string name="load_stops">Load stops</string>
    <string name="query_eta">Check ETA</string>
    <string name="fav_list">★ My favourites</string>
    <string name="nearby">📍 Nearby stops</string>
    <string name="stops_header">Stops / platforms</string>
    <string name="eta_header">Estimated arrivals (auto-refresh every 30 s · pull to refresh)</string>
    <string name="welcome">Enter a route number, load the stops along the route, then tap a stop to see live arrival times.</string>
    <string name="settings">⚙ Settings</string>
    <string name="settings_title">Settings · route data</string>
    <string name="back">← Back</string>
    <string name="route_data_section">Route data update</string>
    <string name="last_update_never">Last update: never</string>
    <string name="last_update_at">Last update: %1$s</string>
    <string name="summary_never">Local data: no snapshot yet</string>
    <string name="summary_format">Local data: %1$d sources OK · %2$d items · %3$d records</string>
    <string name="update_now">Update route data now</string>
    <string name="updating">Downloading official route/stop data, government service schedules and official Transport Department fares…</string>
    <string name="update_hint">The update downloads official route lists, full stop lists, MTR CSV and the government open-data service schedules GTFS (service days / first &amp; last departures / headways) to local storage. The first run may take tens of seconds. Citybus has no full stop-list endpoint, so stop names are cached on demand via the single-stop API; if the KMB full stop list is blocked by 403 the single-stop API is used instead, without affecting stop names. Government schedules are a formal entry in "Data source status" — failures are listed honestly, never invented. Official Transport Department fares are a separate, fully automatic source: the same run downloads the official ROUTE XML (~2.5 MB) and rebuilds the fare catalogue; the official data is updated twice a month and a same-day success is not re-downloaded; on failure the last official cache or the bundled snapshot is kept honestly. Auto-download happens only once per app launch; the manual "Update route data now" button is unrestricted. The "Check frequency" setting is informational only and does not throttle the launch-time auto-update.</string>
    <string name="update_note_live_eta">Live ETA is still queried from the official API every time</string>
    <string name="auto_update">Auto update</string>
    <string name="interval_label">Check frequency (informational only; does not throttle launch-time auto-update)</string>
    <string name="auto_hint">The only auto-download trigger is each app launch (once per cold start): official route/stop catalogues and official fares update together. Returning from Home, rotating, switching tabs, changing radius or opening Settings never re-downloads. Any network is used (the Wi-Fi-only gate and "mobile data required" pre-check were removed); manual update is always available; live ETA is still queried every time; with no connectivity the request itself fails honestly — no pre-blocking and no invented departures; the official fare source follows the same run, no extra tap needed.</string>
    <string name="sources_title">Data source status</string>
    <string name="sources_placeholder">Not updated yet. Tap "Update route data now" to see each source result (including the separate official fare source).</string>
    <string name="sources_gov_files">%1$d GTFS files · updated every two weeks</string>
    <string name="sources_gov_skipped">Optional / skipped on demand: %1$s</string>
    <string name="sources_fare_ok">%1$d official adult full fares · %2$s</string>
    <string name="clear_local">Clear local route data (revert to live API)</string>
    <string name="clear_done">Local data cleared; subsequent queries go straight to the official API.</string>
    <string name="settings_footer">Sources: Transport Department DATA.GOV.HK (route/stop catalogues and "Public Transport Service Schedules" GTFS), KMB/LWB, Citybus, NLB and MTR Corporation. Citybus stop names are cached on demand via /stop/{stop_id}; the KMB full stop list falls back to the single-stop API on failure. Route/stop catalogues update daily or monthly; government schedules every two weeks with a data-correction cut-off date; live arrivals update every minute and are unaffected by this setting. Official adult full fares from the Transport Department "Public Transport Routes and Fares" dataset update twice monthly and are synced automatically in a separate local source (section fares are not yet wired per stop). Auto-download of official route/stop catalogues and fares runs once per app launch only (manual update excepted), never on tab switches, resume or radius changes. The local snapshot is stored in the app-private directory and is never uploaded.</string>
    <string name="default_github_repo">benyeung08/hketa</string>
    <string name="app_update_section">Update the app</string>
    <string name="app_version">Current version: %1$s (%2$d)</string>
    <string name="github_repo_hint">GitHub repo owner/repo</string>
    <string name="github_repo_label">Release source (GitHub repo)</string>
    <string name="check_app_update">Check for updates</string>
    <string name="auto_check_app_update">Auto-check for app updates</string>
    <string name="download_install">Download &amp; install APK</string>
    <string name="open_release_page">Open Release page in browser</string>
    <string name="app_update_hint">Reads the version and APK from the latest GitHub Release. The user must confirm in the system installer — no silent install. A new version also posts one system notification (once per version, can be disabled); Android 13+ requires the notification permission, and if not granted the hint still appears in Settings and on the home page — no permission dialog is forced and no silent install.</string>
    <string name="app_update_status_never">Not checked yet. Enter a GitHub repo and tap "Check for updates".</string>
    <string name="app_update_checking">Querying GitHub for the latest version…</string>
    <string name="app_update_up_to_date">Already up to date: %1$s</string>
    <string name="app_update_found">New version found: %1$s (%2$s)</string>
    <string name="app_update_no_apk">Version %1$s has no attached .apk; open the Release page to download manually.</string>
    <string name="app_update_no_repo">Enter a GitHub repo first, in owner/repo format.</string>
    <string name="app_update_failed">Check failed: %1$s</string>
    <string name="app_update_downloading">Downloading APK… %1$s</string>
    <string name="app_update_download_done">Download complete. Tap "Update" in the system installer.</string>
    <string name="app_update_download_failed">Download failed: %1$s</string>
    <string name="app_update_need_permission">Enable "Install unknown apps" first, then tap again to install.</string>
    <string name="app_update_rate_limit">Unauthenticated GitHub API allows 60 requests/hour; try later or sign in.</string>
    <string name="app_update_prerelease">(pre-release)</string>
    <string name="app_update_notify_switch">🔔 Notify me about new versions</string>
    <string name="app_update_notify_channel">App updates</string>
    <string name="app_update_notify_channel_desc">One notification when the latest GitHub Release has a new version</string>
    <string name="app_update_notify_title">HK ETA update available</string>
    <string name="app_update_notify_text">New version %1$s · tap to view and download</string>
    <string name="app_update_notify_big">New version %1$s (%2$s). Tap to open "About the app → Update the app" for release notes and the APK.</string>
    <string name="app_update_notify_on">Notifications on · once per version</string>
    <string name="app_update_notify_need_permission">Notification permission off · tap to allow (Android 13+)</string>
    <string name="app_update_notify_old_system">Notifications on · no extra permission needed on this Android version</string>
    <string name="app_update_notify_off">Notifications off · new versions still shown in Settings</string>
    <string name="app_update_notify_granted">Notification permission granted</string>
    <string name="app_update_notify_denied">Notification permission not granted · new versions still shown in Settings</string>
    <string name="app_update_new_badge">🔔 New version %1$s · update in ⚙ Settings</string>
    <string name="app_update_cached_found">Last check found version %1$s · tap "Check for updates" for details</string>
    <string name="pill_refresh_cd">Check for updates now</string>
    <string name="pill_history_cd">View update history and last check time</string>
    <string name="pill_copy_cd">Copy version info</string>
    <string name="pill_status_never">Not checked yet · tap ⟳ to check</string>
    <string name="pill_status_checked">Last check %1$s · %2$s</string>
    <string name="pill_status_latest">Already up to date</string>
    <string name="pill_status_new">New version %1$s</string>
    <string name="pill_status_failed">Check failed, tap ⟳ to retry</string>
    <string name="pill_status_checking">Checking for the latest version…</string>
    <string name="pill_advanced_open">⌄ Advanced (source / download / signing)</string>
    <string name="pill_advanced_close">⌃ Hide advanced settings</string>
    <string name="pill_history_title">Update history</string>
    <string name="pill_history_body">Current version: %1$s (%2$d)\nRelease source: %3$s\nAuto-check: %4$s\nLast check: %5$s\nCached version: %6$s\nStatus: %7$s</string>
    <string name="pill_history_never">Not checked yet</string>
    <string name="pill_history_no_tag">(none)</string>
    <string name="pill_on">On</string>
    <string name="pill_off">Off</string>
    <string name="pill_copied">Version info copied: %1$s</string>
    <string name="pill_ok">OK</string>
    <string name="pill_cancel">Cancel</string>
    <string name="nearby_radius_section">📍 Nearby-route radius</string>
    <string name="nearby_radius_title">Select nearby-route radius</string>
    <string name="nearby_radius_hint">Tap the number or ▼ to pick 50–2000 m; returning to Home reloads nearby routes at the new radius. Home no longer has a radius dropdown or a "↻ Refresh" button — pull the page to refresh.</string>
    <string name="nearby_radius_unit">m</string>
    <string name="nearby_radius_cd">Select nearby-route distance</string>
    <string name="nearby_radius_saved">Nearby radius set to %1$s · Home will refresh automatically</string>
    <string name="expected_signing_sha256"></string>
    <string name="signing_section">App signing consistency</string>
    <string name="signing_fingerprint">Local signing SHA-256:\n%1$s</string>
    <string name="signing_unavailable">Cannot read local signing certificate</string>
    <string name="signing_status_idle">Downloaded APK not verified yet; signature is checked automatically before install.</string>
    <string name="signing_status_ok">✓ %1$s — safe to install over the current app.</string>
    <string name="signing_status_fail">✗ Install refused: %1$s</string>
    <string name="signing_detail">Local: %1$s\nAPK: %2$s</string>
    <string name="app_update_signature_failed">Signature mismatch — install cancelled and APK deleted: %1$s</string>
    <string name="signing_hint">Before every install the downloaded APK is compared with the current app signing certificate (including signing-key rotation history) and package name; a mismatch is rejected outright to avoid a system "signature conflict". CI also prints the APK certificate fingerprint, which can be entered in expected_signing_sha256 as a second lock.</string>
    <string name="tab_home">⌂&#10;Home</string>
    <string name="tab_search">🔍&#10;Search</string>
    <string name="tab_more">⚙&#10;About the app</string>
    <string name="home_title">Nearby routes</string>
    <string name="home_empty">Grant location permission to load nearby routes automatically, or go to "Search" and enter a route number.</string>
    <string name="home_swipe_hint">↓ Pull to refresh</string>
    <string name="trips_hint">Next three departures · auto-locate after permission · pull to refresh</string>
    <string name="unit_minutes">min</string>
    <string name="location_permission_hint">⚠ Location permission needed for nearby routes · tap to grant</string>
    <string name="location_permission_denied">Location permission denied · nearby routes paused · tap to open system settings</string>
    <string name="location_waiting">Waiting for location permission… nearby routes load automatically once granted.</string>
    <string name="location_auto">Location permission granted · loading nearby routes</string>
    <string name="location_tracking_on"> · 📍 Location auto-updating</string>
    <string name="search_title">Route search</string>
    <string name="search_title_bar">Search</string>
    <string name="search_input_hint">Enter route number</string>
    <string name="search_empty">Full official route catalogue loaded · type a number to filter instantly</string>
    <string name="search_local_never">Local data: no snapshot yet · tap to update in Settings</string>
    <string name="search_local_ok">Local data: %1$d/%2$d sources OK · %3$d records · tap to update</string>
    <string name="search_local_source_local">Local data</string>
    <string name="search_local_source_live">Live API</string>
    <string name="search_local_source_prefix">Source: </string>
    <string name="search_preload_empty">Loading the full official route catalogue; if it stays empty, go to "About the app → Route data update" and tap update now.</string>
    <string name="search_no_result">No route "%1$s". Try another number, or update route data in Settings.</string>
    <string name="back_to_search">← Back to route search</string>
    <string name="direction_switch">⇄ Switch direction</string>
    <string name="filter_stop_hint">Filter stop name / ID</string>
    <string name="fav_title">Favourite stops</string>
    <string name="fav_empty">No favourite stops yet. Tap "Favourite" on a route detail page to add; long-press to remove.</string>
    <string name="fav_hint">Tap to open · long-press to remove</string>
    <string name="more_title">About the app</string>
    <string name="more_settings_hint">Nearby radius · route data · app updates · signing consistency · about this app</string>
    <string name="more_disclaimer_moved">⚙ Tap "Open About / Settings" above for full settings; the non-official disclaimer and "not included" list moved to the dark card at the bottom of Settings.</string>
    <string name="disclaimer_lead">This unofficial app uses public open data only and recreates the APP1933 layout and arrival format.</string>
    <string name="disclaimer_excluded">Not included (needs official private services or a member account): AI route advice, live occupancy, predicted alighting time, KMB monthly pass, club1933 membership, game room, bot1933 live chat, street view / walking navigation, pet bus and ads.</string>
    <string name="disclaimer_section">About this app</string>
    <string name="about_notes_title">🆕 What's new in v1.0.5</string>
    <string name="about_notes_loading">Loading bundled release notes…</string>
    <string name="about_notes_expand">Expand all ▾</string>
    <string name="about_notes_collapse">Collapse ▴</string>
    <string name="about_notes_hint">Offline bundled summary · full bilingual notes in RELEASE_NOTES_v1.0.5.md</string>
    <string name="about_download_title">📊 Live cumulative downloads (GitHub backend)</string>
    <string name="about_download_loading">—</string>
    <string name="about_download_loading_meta">Reading live download stats from GitHub…</string>
    <string name="about_download_refresh">Refresh</string>
    <string name="about_download_live">%1$s downloads · %2$s · read at %3$s</string>
    <string name="about_download_note">ℹ️ Sum of official Release APK download_count values; counts downloads, not devices — not de-duplicated and not the installed-device / active-device count. Unauthenticated GitHub API allows 60 requests/hour.</string>
    <string name="about_download_cached">Last successful read: %1$s downloads (%2$s) · GitHub unavailable this time, no invented number.</string>
    <string name="about_download_failed">Unable to read (GitHub rate limit / connection failure) · left blank honestly, no invented number.</string>
    <string name="about_download_rate_limit">GitHub API rate-limited (403) · fell back to last successful cache honestly.</string>
    <string name="about_download_throttled">Just queried GitHub · wait 10 s before refreshing (to stay under 60 requests/hour).</string>
    <string name="tab_crossing">🛂&#10;Crossings</string>
    <string name="tab_snapshot">📷&#10;Snapshots</string>
    <string name="crossing_title">Crossing traffic · land boundary control point waiting times</string>
    <string name="crossing_source">Source: Immigration Department (DATA.GOV.HK) · updated every 15 min · official general assessment, not exact minutes</string>
    <string name="crossing_visitor">Visitors</string>
    <string name="crossing_resident">HK residents</string>
    <string name="crossing_refresh">Refresh</string>
    <string name="crossing_loading">Reading official Immigration Department waiting times…</string>
    <string name="crossing_failed">Official data unavailable / connection failed: shown honestly as "not reported", no invented numbers</string>
    <string name="crossing_updated">Updated %1$s · %2$d busy / very busy · %3$d control points</string>
    <string name="crossing_arr">Inbound　</string>
    <string name="crossing_dep">Outbound　</string>
    <string name="snapshot_title">Traffic snapshots · Transport Department CCTV images</string>
    <string name="snapshot_source">Source: Transport Department (DATA.GOV.HK) · official JPEG 320×240 · camera positions every 2 min · official 301/302 redirects possible</string>
    <string name="snapshot_all">All</string>
    <string name="snapshot_port">Crossing approaches</string>
    <string name="snapshot_road">Major roads</string>
    <string name="snapshot_refresh">Reload</string>
    <string name="snapshot_loading">Loading official camera list…</string>
    <string name="snapshot_failed">Service temporarily unavailable (official "service temporarily unavailable" image or connection failure) · left blank honestly</string>
    <string name="snapshot_count">%1$d official cameras · each snapshot loads when scrolled into view</string>
    <string name="snapshot_tap_hint">Tap to reload this snapshot</string>
    <string name="nav_glass_section">◌ Navigation bar appearance (floating liquid glass)</string>
    <string name="nav_glass_follow">Follow system appearance</string>
    <string name="nav_glass_hint" formatted="false">The nav bar is a dark floating pill above the content: 56dp tall, fully rounded, horizontally centred; its position moved from an 8dp bottom spacer to a floating overlay about 12% (48–160dp) above the bottom, with content visible behind and below it. Side insets scale automatically — about 6% per side on phones and 18% on tablets / landscape (≥600dp), clamped to 16–256dp; the selected tab is an inset dark pill with blue text. By default it follows the system: darker glass in dark mode, solid + white rim for high-contrast text, and shadows / blur removed when animations are off. On China-edition Android 17 / domestic ROMs with cross-window blur disabled it automatically switches to a more opaque solid glass (same 56dp pill), never leaving a transparent bar; only public APIs and capability probes are used, no GMS or vendor-private settings. Every scrolling page has extra bottom padding so the last row stays reachable. The liquid layer (NAV_LIQUID) adds a refractive rim and a travelling sheen with a short bounce on the selected tab, plus light scattering on API 31+; all of it is controlled by "Follow system appearance" — high-contrast text, animations off or follow off stops it immediately while touch still passes through. CN_ADVANCED_MATERIAL: the compatibility layer read-only probes AOSP public capabilities (cross-window blur, Android 17 backdrop effect), power-save mode, animator scale and high contrast, then best-effort reads system settings via tolerant candidate keys; if found it respects them, otherwise it falls back to AOSP capabilities — no invented vendor-private keys and no writes to system settings. A three-state override is available above (follow / full liquid / simplified static); power-save, high-contrast and animations-off always force simplified mode, and the status line honestly shows the probe source.</string>
    <string name="nav_glass_status">Current: %1$s</string>
    <string name="nav_glass_state_backdrop">Android 17 backdrop rendering (frosted glass)</string>
    <string name="nav_glass_state_follow">Follow system (%1$s)</string>
    <string name="nav_glass_state_fixed">Fixed standard glass</string>
    <string name="nav_glass_state_night">Night dark glass</string>
    <string name="nav_glass_state_contrast">High-contrast solid</string>
    <string name="nav_glass_state_reduced">Reduced motion (no shadow / blur)</string>
    <string name="nav_glass_state_day">Day standard glass</string>
    <string name="nav_glass_state_no_blur">System blur disabled · solid glass</string>
    <string name="nav_glass_material_label">Advanced material (China-edition Android 17)</string>
    <string name="nav_glass_material_follow">Follow system</string>
    <string name="nav_glass_material_full">Full liquid</string>
    <string name="nav_glass_material_simple">Simplified static</string>
    <string name="nav_glass_material_status">Advanced material %1$s · probe source %2$s</string>
    <string name="detail_title">Route details</string>
    <string name="detail_no_map_label">Route schematic · no map loaded</string>
    <string name="circular_kmb_style">KMB circular route</string>
    <string name="circular_ctb_style">Citybus circular route</string>
    <string name="circular_name_check">Stop-name check</string>
    <string name="circular_name_hint">Circular-route stop names are checked against official data; they are never invented or swapped with another operator's names</string>
    <string name="joint_route_label">Citybus/KMB</string>
    <string name="joint_route_note">Jointly operated · Citybus/KMB</string>
    <string name="joint_trip_prefix">This trip: </string>
    <string name="joint_operator_ctb">Citybus</string>
    <string name="joint_operator_kmb">KMB</string>
    <string name="detail_footer_honest">Per-stop "estimated arrival" comes from the official live ETA, queried stop by stop, and restores the APP1933 layout: at the very left edge (x=0), in the same type size as the "6 min 11:27" reference image, stacked over two lines (top: blue 25sp minutes + black 14sp "min"; bottom: black 14sp clock). No grey chip, no "estimated arrival" label, and it is not the alighting feature. Stops before the boarding stop show nothing at all (not even "no prediction"). If the official API reports nothing the row is left honestly blank (NO_PREDICT_NA_REPEAT, no repeated long sentence). Fares now use the official Transport Department FULL_FARE (bundled 2026-11-18 snapshot + the official cache synced automatically by "Update route data", looked up by operator / route / direction; a real range is shown when directions or trips differ; official updates are picked up automatically and failures honestly keep the last official cache) — e.g. $5.6 is an official figure, not made up. The public ETA API still has no fare data; section fares per intermediate stop and "predicted alighting time" are not wired in / the official API still has none, so alighting keeps showing "—" and times like 15:31 are never invented. The three departures and stop names at the boarding stop all come from the official live API.</string>
    <string name="detail_fare_na">Fare —</string>
    <string name="detail_fare_value">Fare %1$s (full journey)</string>
    <string name="detail_alight">Alight</string>
    <string name="detail_na">—</string>
    <string name="detail_no_eta">No arriving trips (possibly outside service hours, temporary diversion or API outage)</string>
    <string name="detail_loop_not_departed">Not yet departed</string>
    <string name="detail_loop_not_arrived">Not yet arrived</string>
    <string name="detail_loop_split_hint">Circular first and last stops shown separately</string>
    <string name="detail_predict_label">Estimated arrival</string>
    <string name="detail_predict_na">—</string>
    <string name="detail_predict_unit">min</string>
    <string name="detail_chip_board">Board</string>
    <string name="detail_chip_nearby">Nearby</string>
    <string name="detail_chip_fav">Favourite</string>
    <string name="detail_chip_more">More</string>
    <string name="detail_action_trips_cd">Refresh next three departures</string>
    <string name="detail_action_fav_cd">Favourite current stop</string>
    <string name="detail_action_direction_cd">Switch route direction</string>
    <string name="detail_action_calendar_cd">Service hours &amp; frequency</string>
    <string name="detail_action_notice_cd">Service notices</string>
    <string name="detail_calendar_title">Service hours &amp; frequency</string>
    <string name="detail_calendar_gov_header">Government open data · service hours &amp; frequency</string>
    <string name="detail_calendar_gov_updated">Data correction cut-off date</string>
    <string name="detail_calendar_service_days">Service days: </string>
    <string name="detail_calendar_first_last">First / last departure: </string>
    <string name="detail_calendar_service_span">Service span: </string>
    <string name="detail_calendar_headway">Headway (official frequencies.txt): </string>
    <string name="detail_calendar_more">Plus </string>
    <string name="detail_calendar_no_headway">Government schedule data has no headway column (fixed departure times are provided instead).</string>
    <string name="detail_calendar_special">Special service days / excluded dates: </string>
    <string name="detail_calendar_no_gov">Government schedule data has no entry for this route: </string>
    <string name="detail_calendar_gov_note">Data updates every two weeks; temporary diversions follow the operator's announcements. Post-midnight times are marked (+1).</string>
    <string name="detail_calendar_next">Route departures recorded in local data (direction / service type): </string>
    <string name="detail_calendar_no_timetable">Service hours &amp; frequency follow government open data; the local official catalogue is only a fallback, no invented timetable.</string>
    <string name="detail_calendar_no_eta">No catalogue row for this route in local route data.</string>
    <string name="detail_calendar_refresh">Update local data</string>
    <string name="detail_calendar_local_header">Local route data (official catalogue cache)</string>
    <string name="detail_calendar_no_snapshot">No local route snapshot yet — go to "Settings → Route data update".</string>
    <string name="detail_calendar_csv_only">Local data for this mode is a route/station CSV; the official catalogue has no service-hours or frequency columns.</string>
    <string name="detail_calendar_eta_note">Live departures on nearby cards still come from the official ETA and are not cached.</string>
    <string name="detail_notice_title">Service notices</string>
    <string name="detail_notice_from_eta">Remarks attached to the official ETA:</string>
    <string name="detail_notice_empty">No service notices.</string>
    <string name="detail_notice_refresh">Refresh notices now</string>
    <string name="detail_dialog_ok">OK</string>
    <string name="detail_fav_ok">Favourited %1$s</string>
    <string name="detail_fav_need">Select a stop first</string>
    <string name="detail_trips_refreshed">Next three departures refreshed</string>
    <string name="detail_no_stops">Cannot load stops for this route right now — go to Settings and update route data.</string>
    <string name="eta_refresh_section">⟳ ETA auto-refresh</string>
    <string name="eta_refresh_switch">Auto-refresh arrival times</string>
    <string name="eta_refresh_unit">s</string>
    <string name="eta_refresh_cd">Select ETA auto-refresh interval</string>
    <string name="eta_refresh_hint">Arrival times on Home nearby cards, the selected stop, favourites and the route detail page are re-queried from the official API at this interval while in the foreground. No re-location and no silent background polling. When disabled, pull the page to refresh manually. Changes take effect as soon as you return to Home.</string>
    <string name="eta_refresh_interval_title">Select auto-refresh interval</string>
    <string name="eta_refresh_status_on">⟳ ETA auto-update · every %1$s · updated %2$s</string>
    <string name="eta_refresh_status_never">⟳ ETA auto-update · every %1$s · awaiting first update</string>
    <string name="eta_refresh_status_off">⟳ ETA auto-update off · pull to refresh manually</string>
    <string name="eta_refresh_settings_on">On · every %1$s</string>
    <string name="eta_refresh_settings_off">Off</string>
    <string name="eta_refresh_auto_tag">· auto-updated</string>
    <string name="eta_refresh_nearby_tag">· nearby routes auto-updated</string>
    <string name="nearby_group_summary_title">All nearest stops and routes</string>
    <string name="nearby_group_summary_meta">%1$d stops · %2$d routes · nearest first</string>
    <string name="nearby_group_station">%1$s · %2$d routes%3$s</string>
    <string name="nearby_more_routes_tag"> · all routes within radius · next three departures each</string>
    <string name="header_subtitle">KMB · LWB · Citybus · NLB · GMB · MTR · LRT | unofficial · open data</string>
    <string name="search_cat_mtr">MTR</string>
    <string name="search_cat_bus">Bus</string>
    <string name="search_cat_gmb">GMB</string>
    <string name="search_cat_ferry">Ferry</string>
    <string name="search_cat_tram">Tram</string>
    <string name="search_cat_taxi">Taxi</string>
    <string name="search_cat_nplb">Red minibus</string>
    <string name="search_cat_resident">Residents' bus</string>
    <string name="search_chip_all">All bus categories</string>
    <string name="search_chip_ctb">Citybus</string>
    <string name="search_chip_kmb">KMB</string>
    <string name="search_chip_lwb">LWB</string>
    <string name="search_chip_nlb">NLB</string>
    <string name="search_chip_db">Discovery Bay / Ma Wan buses</string>
    <string name="search_route_hint">Route number</string>
    <string name="search_history_title">Search history</string>
    <string name="search_history_empty">No search history · showing the full official route catalogue</string>
    <string name="search_preload_hint">Full official route catalogue · tap a row for route details</string>
    <string name="search_clear">Clear</string>
    <string name="search_back">← Back to route search</string>
    <string name="search_no_api">No equivalent public live ETA API for this category yet; not included (no invented departures)</string>
    <string name="search_rail_hint">MTR category: heavy rail / LRT / MTR Bus catalogue</string>
    <string name="search_gmb_hint">Minibus category: official green minibus catalogue</string>
    <string name="search_kmb_hint">KMB routes only · classified by government GTFS agency; LWB routes are excluded</string>
    <string name="search_lwb_hint">LWB routes only · classified by government GTFS agency; KMB routes are excluded</string>
    <string name="search_brand_unknown">Government GTFS schedule data not loaded; cannot distinguish KMB / LWB — update route data in Settings</string>
    <string name="search_dest_prefix">To </string>
    <string name="search_preloaded_tag">Official catalogue</string>
    <string name="flight_title">✈ Flight information</string>
    <string name="flight_back">← Back</string>
    <string name="flight_source">Source: Airport Authority Hong Kong (DATA.GOV.HK "Flight Information") · updated daily to the previous calendar day</string>
    <string name="flight_historical_note">⚠ This official open dataset is HISTORICAL (updated to the previous calendar day), not live flight status. For live information use "Open the official live flight page" below.</string>
    <string name="flight_date_label">Date</string>
    <string name="flight_prev">◀ Earlier</string>
    <string name="flight_next">Later ▶</string>
    <string name="flight_arrival">Arrivals</string>
    <string name="flight_departure">Departures</string>
    <string name="flight_passenger">Passenger</string>
    <string name="flight_cargo">Cargo</string>
    <string name="flight_query_hint">Search flight no. / city / airline</string>
    <string name="flight_query">Search</string>
    <string name="flight_refresh">Reload</string>
    <string name="flight_loading">Querying the official Airport Authority Hong Kong API…</string>
    <string name="flight_failed">Official data unavailable / connection failed — left blank honestly, no invented flights. See data.gov.hk/en-data/dataset/aahk-team1-flight-info</string>
    <string name="flight_empty">No official flight records for this date / category</string>
    <string name="flight_count">%1$s · %2$s · %3$d official flights</string>
    <string name="flight_live_web">🌐 Open the official live flight page</string>
    <string name="flight_open_failed">No browser available to open the official page</string>
    <string name="flight_no_filter">No official flight matches "%1$s"</string>
    <string name="tab_flight">✈&#10;Flights</string>
    <string name="language_section">🌐 Language / 語言</string>
    <string name="language_title">App language</string>
    <string name="language_system">Follow system (English for en*, Simplified Chinese for zh-Hans, Traditional Chinese otherwise)</string>
    <string name="language_zh">Traditional Chinese</string>
    <string name="language_zh_hans">Simplified Chinese</string>
    <string name="language_en">English</string>
    <string name="language_hint">Applies immediately after recreate. English keeps official stop names as-is; Simplified Chinese only converts glyphs (no invented names, no rewritten official content).</string>

    <!-- TRAFFIC_NEWS_TICKER — TD Special Traffic News, shown on EVERY page -->
    <string name="traffic_news_title">🚦 Traffic News · TD Special Traffic News</string>
    <string name="traffic_news_refresh">↻</string>
    <string name="traffic_news_loading">Loading official TD special traffic news…</string>
    <string name="traffic_news_empty">No current special traffic news</string>
    <string name="traffic_news_failed">Official feed unavailable; shown honestly as empty</string>
    <string name="traffic_news_unavailable">Connection failed · no cached copy · no fabricated news</string>
    <string name="traffic_news_cached">last successful read</string>
    <string name="traffic_news_meta">%1$d items · official real-time · %2$s · %3$s</string>
    <string name="traffic_news_v2">2nd edition</string>
    <string name="traffic_news_v1">1st edition fallback</string>
    <string name="traffic_news_expand">Tap to expand all messages</string>
    <string name="traffic_news_collapse">Tap to collapse</string>
    <string name="traffic_news_note">Source: Transport Department "Special Traffic News" real-time XML; the 2nd edition carries announcement date / incident details, the 1st edition is fallback only. The official CurrentStatus field has no published semantics and was observed to drift, so this build never treats it as an event status. Official wording is shown verbatim — no translation, no rewriting, no estimates.</string>
    <!-- ONLINE_CHAT: 玻璃懸浮導航欄第 7 粒「聊天」／線上聊天頁／服務設定 -->
    <string name="tab_chat">💬&#10;Chat</string>
    <string name="chat_title">💬 Online chat</string>
    <string name="chat_status_online">Online service set · HTTPS</string>
    <string name="chat_status_offline">No online service set · local only</string>
    <string name="chat_hint">Type a message…</string>
    <string name="chat_send">Send</string>
    <string name="chat_empty">No messages yet — say hello</string>
    <string name="chat_offline_notice">No online chat service is configured. Messages are stored on this device only and are not sent anywhere. Set an HTTPS endpoint in Settings to actually connect.</string>
    <string name="chat_error">Send failed: </string>
    <string name="chat_you">You</string>
    <string name="chat_peer">Peer</string>
    <string name="chat_clear">Clear</string>
    <string name="chat_clear_done">Conversation cleared</string>
    <string name="chat_reply_empty">Empty reply from service</string>
    <string name="chat_endpoint_title">Online chat service</string>
    <string name="chat_endpoint_hint">HTTPS endpoint (blank = local only)</string>
    <string name="chat_endpoint_save">Save</string>
    <string name="chat_endpoint_invalid">Only https:// URLs with a valid host are accepted</string>
    <string name="chat_endpoint_saved">Chat endpoint saved</string>
</resources>
HKETA_VALUES_EN_EOF

python3 - "$F" <<'PYCHECK'
import sys,re,xml.etree.ElementTree as E
s=open(sys.argv[1],encoding='utf-8').read(); E.fromstring(s)
assert s.count('<string name=')==366, 'names != 366'
assert '{str}' not in s and not re.search(r'\\u\{',s), '仍有 {str}'
print('OK: 366 names / no {str} / XML well-formed')
PYCHECK

# 刪走 Nov-29 殘留舊 script（我完整包根本冇佢哋）
rm -f fix_resource_fail.py find_missing.py RES_FILE_LIST.txt
# 清 AAPT2 實際讀嘅 Gradle 增量合併產物，避免 cache 復用舊 {str}
rm -rf app/build/intermediates/incremental/release/mergeReleaseResources \
       app/build/intermediates/merged_res \
       app/build/intermediates/incremental/release/packageReleaseResources 2>/dev/null || true
find app/build -type f -name 'values-en.xml' -path '*mergeReleaseResources*' -delete 2>/dev/null || true

echo ":: 檔案已修好。若係 git repo 就自動 commit + push 觸發新 run"
if command -v git >/dev/null 2>&1 && [ -d .git ]; then
  git add -A
  git commit -m "fix: restore values-en strings (remove {str} placeholders)" || echo "(無變更，略過 commit)"
  git push || echo "!! push 失敗：請手動 git push，或喺 GitHub 網頁 Commit"
else
  echo "!! 唔係 git repo：請喺 GitHub 網頁把上面個檔全選貼上，然後 Commit"
fi
