// Radio station, detector half: drone Remote ID (ASTM F3411), Bluetooth LE and Wi-Fi access points. Receive only, no connections.
// The other half is ESP-SDR in app partition 1. "M" boots it once; any reset after that returns here (bootloader rollback).
// Output lines:  B mac rssi addrType phy advHex | W mac rssi channel src counter packHex | A bssid rssi channel secured ssidHex | S seconds channel ble wifi dropped | # info
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_bt_main.h>
#include <esp_gap_ble_api.h>
#include <esp_ota_ops.h>

struct Item { char kind; uint8_t mac[6]; int8_t rssi; uint8_t a, b, cnt; uint16_t len; uint8_t data[256]; };
static QueueHandle_t q;
static bool recent(const uint8_t *mac, uint32_t gap, int table);
static volatile uint32_t nBle, nWifi, nDrop;
static uint8_t channel = 6;

static void push(const Item &it) { if (xQueueSend(q, &it, 0) != pdTRUE) nDrop++; }

static void emitPack(const uint8_t *mac, int rssi, uint8_t ch, char src, uint8_t cnt, const uint8_t *p, int len) {
  if (len < 25) return;
  static Item it;  // only the Wi-Fi task and the serial test use this, one at a time
  it.kind = 'W'; memcpy(it.mac, mac, 6); it.rssi = rssi; it.a = ch; it.b = src; it.cnt = cnt;
  it.len = min(len, 228); memcpy(it.data, p, it.len); push(it);
}

// 802.11 management frame: Remote ID travels in a vendor element of beacons, or in a NAN action frame.
static void parseWifi(const uint8_t *f, int len, int rssi, uint8_t ch, bool test) {
  if (len < 24) return;
  const uint8_t *mac = f + 10;
  if (f[0] == 0x80 || f[0] == 0x50) {
    static Item ap; ap.kind = 0; ap.len = 0; ap.a = ch; ap.b = len > 35 && (f[34] & 0x10);
    for (int i = 36; i + 2 <= len;) {
      int id = f[i], l = f[i + 1];
      if (i + 2 + l > len) break;
      const uint8_t *e = f + i + 2;
      if (id == 0xDD && l >= 5 && e[0] == 0xFA && e[1] == 0x0B && e[2] == 0xBC && e[3] == 0x0D)
        emitPack(mac, rssi, ch, test ? 'T' : 'B', e[4], e + 5, l - 5);
      if (id == 0 && l <= 32) { ap.kind = 'A'; ap.len = l; memcpy(ap.data, e, l); }
      if (id == 3 && l == 1) ap.a = e[0];  // the channel it really uses, not the one it leaked into
      i += 2 + l;
    }
    if (ap.kind && !test && !recent(mac, 2000, 1)) { memcpy(ap.mac, mac, 6); ap.rssi = rssi; push(ap); }
  } else if (f[0] == 0xD0) {
    static const uint8_t sid[6] = {0x88, 0x69, 0x19, 0x9D, 0x92, 0x09};
    for (int i = 24; i + 11 <= len; i++)
      if (!memcmp(f + i, sid, 6)) {
        int l = f[i + 9];
        if (l >= 26 && i + 10 + l <= len) emitPack(mac, rssi, ch, test ? 'U' : 'N', f[i + 10], f + i + 11, l - 1);
        break;
      }
  }
}
static void onWifi(void *buf, wifi_promiscuous_pkt_type_t type) {
  if (type != WIFI_PKT_MGMT) return;
  auto *p = (wifi_promiscuous_pkt_t *)buf;
  nWifi++;
  parseWifi(p->payload, (int)p->rx_ctrl.sig_len - 4, p->rx_ctrl.rssi, p->rx_ctrl.channel, false);
}

static bool isRid(const uint8_t *d, int n) {
  for (int i = 0; i + 1 < n && d[i]; i += d[i] + 1)
    if (d[i] >= 5 && i + 4 < n && d[i + 1] == 0x16 && d[i + 2] == 0xFA && d[i + 3] == 0xFF && d[i + 4] == 0x0D) return true;
  return false;
}
// Ordinary devices are reported at most every 700 ms each; Remote ID always.
static bool recent(const uint8_t *mac, uint32_t gap, int table) {
  static struct { uint8_t m[6]; uint32_t t; } tabs[2][192];  // one table per task
  auto &tab = tabs[table];
  uint32_t now = millis(); int old = 0;
  for (int i = 0; i < 192; i++) {
    if (!memcmp(tab[i].m, mac, 6)) { if (now - tab[i].t < gap) return true; tab[i].t = now; return false; }
    if (now - tab[i].t > now - tab[old].t) old = i;
  }
  memcpy(tab[old].m, mac, 6); tab[old].t = now; return false;
}
static void onGap(esp_gap_ble_cb_event_t ev, esp_ble_gap_cb_param_t *p) {
  static Item part; static bool open = false;
  if (ev == ESP_GAP_BLE_SET_EXT_SCAN_PARAMS_COMPLETE_EVT) { esp_ble_gap_start_ext_scan(0, 0); return; }
  if (ev != ESP_GAP_BLE_EXT_ADV_REPORT_EVT) return;
  auto &r = p->ext_adv_report.params;
  nBle++;
  if (!open || memcmp(part.mac, r.addr, 6)) { part.len = 0; part.kind = 'B'; memcpy(part.mac, r.addr, 6); }
  int n = min((int)r.adv_data_len, 255 - (int)part.len);
  memcpy(part.data + part.len, r.adv_data, n); part.len += n;
  part.rssi = r.rssi; part.a = r.addr_type; part.b = r.primary_phy;
  open = r.data_status == ESP_BLE_GAP_EXT_ADV_DATA_INCOMPLETE;
  if (open) return;
  if (isRid(part.data, part.len) || !recent(part.mac, 700, 0)) push(part);
}

static void hex(char *&o, const uint8_t *d, int n) { static const char *H = "0123456789abcdef"; while (n--) { *o++ = H[*d >> 4]; *o++ = H[*d++ & 15]; } }
static void print(const Item &it) {
  static char s[640]; char *o = s;
  *o++ = it.kind; *o++ = ' '; hex(o, it.mac, 6);
  if (it.kind == 'B' || it.kind == 'A') o += sprintf(o, " %d %d %d ", it.rssi, it.a, it.b);
  else o += sprintf(o, " %d %d %c %d ", it.rssi, it.a, it.b, it.cnt);
  hex(o, it.data, it.len); *o++ = '\n'; Serial.write((uint8_t *)s, o - s);
}

void setup() {
  Serial.setTxBufferSize(8192); Serial.begin(115200); Serial.setTxTimeoutMs(20);
  q = xQueueCreate(64, sizeof(Item));
  WiFi.mode(WIFI_STA);
  wifi_country_t c = {"01", 1, 13, 20, WIFI_COUNTRY_POLICY_MANUAL}; esp_wifi_set_country(&c);
  wifi_promiscuous_filter_t flt = {WIFI_PROMIS_FILTER_MASK_MGMT}; esp_wifi_set_promiscuous_filter(&flt);
  esp_wifi_set_promiscuous_rx_cb(onWifi);
  esp_err_t w = esp_wifi_set_promiscuous(true); esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
  esp_err_t b = btStart() ? ESP_OK : ESP_FAIL;
  if (!b) b = esp_bluedroid_init();
  if (!b) b = esp_bluedroid_enable();
  if (!b) b = esp_ble_gap_register_callback(onGap);
  esp_ble_ext_scan_params_t s = {};
  s.own_addr_type = BLE_ADDR_TYPE_PUBLIC; s.filter_policy = BLE_SCAN_FILTER_ALLOW_ALL; s.scan_duplicate = BLE_SCAN_DUPLICATE_DISABLE;
  s.cfg_mask = ESP_BLE_GAP_EXT_SCAN_CFG_UNCODE_MASK | ESP_BLE_GAP_EXT_SCAN_CFG_CODE_MASK;
  s.uncoded_cfg = {BLE_SCAN_TYPE_PASSIVE, 160, 48}; s.coded_cfg = {BLE_SCAN_TYPE_PASSIVE, 160, 48};
  if (!b) b = esp_ble_gap_set_ext_scan_params(&s);
  Serial.printf("# drone-detector 2 station wifi=%d ble=%d\n", w, b);
}

void loop() {
  static Item it; static uint32_t tHop, tStat; static uint8_t step;
  if (xQueueReceive(q, &it, pdMS_TO_TICKS(20)) == pdTRUE) print(it);
  uint32_t now = millis();
  if (now - tHop > 250) {  // every second slot on channel 6, where most drones send
    tHop = now; step = (step + 1) % 24;
    channel = step % 2 ? 6 : (step / 2 < 5 ? step / 2 + 1 : step / 2 + 2);
    esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
  }
  if (now - tStat > 1000) { tStat = now; Serial.printf("S %lu %u %lu %lu %lu\n", now / 1000, channel, nBle, nWifi, nDrop); }
  // "X<hex of an 802.11 frame>" runs it through the parser, "?" repeats the version. Nothing is transmitted.
  static char in[1100]; static int n = 0;
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch != '\n') { if (n < 1099) in[n++] = ch; continue; }
    in[n] = 0;
    if (in[0] == 'M') {
      const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, NULL);
      esp_err_t e = p ? esp_ota_set_boot_partition(p) : ESP_FAIL;
      Serial.printf("# sdr %d\n", e); Serial.flush(); delay(900);  // let the PC close the port before USB disappears
      if (!e) ESP.restart();
    } else if (in[0] == '?') Serial.println("# drone-detector 2 station");
    else if (in[0] == 'X') {
      static uint8_t f[550]; int m = 0;
      for (int i = 1; i + 1 < n; i += 2) { char t[3] = {in[i], in[i + 1], 0}; f[m++] = strtol(t, 0, 16); }
      parseWifi(f, m, 0, 0, true);
    }
    n = 0;
  }
}
