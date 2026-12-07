# Real TD Special Traffic News XML samples (2026-12-06)

Six verbatim official responses, saved ONLY for offline C++ harness tests
(not bundled into the APK, so stale news can never be shown as live):

| file | source | real probe |
| --- | --- | --- |
| `v2_tc.xml` / `v2_sc.xml` / `v2_en.xml` | `https://www.td.gov.hk/{tc,sc,en}/special_news/trafficnews.xml` | 200 / 1,471 B / application/xml / 1 message |
| `v1_tc.xml` / `v1_sc.xml` / `v1_en.xml` | `https://resource.data.one.gov.hk/td/{tc,sc,en}/specialtrafficnews.xml` | 200 / 13,296 B / text/xml / 8 messages |

Reproduce (from repo root):

```bash
UA='hketa-android/1.0 (DATA.GOV.HK open data)'
for l in tc sc en; do
  curl -sS -A "$UA" "https://www.td.gov.hk/$l/special_news/trafficnews.xml" -o "tools/traffic_news_samples/v2_$l.xml"
  curl -sS -A "$UA" "https://resource.data.one.gov.hk/td/$l/specialtrafficnews.xml" -o "tools/traffic_news_samples/v1_$l.xml"
done
CPP=app/src/main/cpp
g++ -std=c++17 -Wall -Wextra -Werror -O2 -I "$CPP" -o /tmp/tnews \
  "$CPP/hketa_traffic_news_test.cpp" "$CPP/hketa_traffic_news.cpp"
/tmp/tnews tools/traffic_news_samples
```

`CurrentStatus` in the 1st edition has no published semantics and was observed
to drift with identical text; the harness asserts it is never exposed as an
event status.
