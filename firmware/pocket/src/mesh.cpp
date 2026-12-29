// PrepperCache Pocket
// Copyright (c) 2026 Aaron Morris / A2ThreeD (Pocket adaptations).
// Based on Crisis Codex / ESP32 CYD Survival Wiki, Copyright (c) 2026 Everyday3D / BoxerDawg 3D.
// SPDX-License-Identifier: MIT
// See ../../../LICENSE and ../../../THIRD_PARTY_NOTICES.md.
#include "mesh.h"
#include "mesh_packet_key.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#define MESH_MAGIC 0x53      // 'S'
#define MESH_VER   1
#define MESH_VER_ACK 2       // "got it" replies; older firmware drops anything that isn't version 1
#define MESH_TTL   4         // hops a message may travel

#pragma pack(push, 1)
struct Pkt {
  uint8_t magic, ver, ttl, rsv;
  uint32_t id;
  char from[MESH_NAME_LEN];
  char text[MESH_TEXT_LEN];
};
#pragma pack(pop)

static const uint8_t BCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static bool active = false;
static bool radioFault = false;
static uint8_t radioChannel = 0;
static uint8_t localMac[6] = {};
static char myName[MESH_NAME_LEN] = "";
static MeshMsg logv[MESH_LOG];
static int logN = 0;
static int unread = 0;
static bool gotNew = false;
static uint32_t lastSendMs = 0;
static uint32_t nextHello = 0;
#define HELLO_MS 30000UL      // each board announces itself this often, so "heard" shows who is nearby
#define HEARD_MS 120000UL     // a board counts as nearby if we heard it within this long

// Signal strength of recent ESP-NOW frames, by sender MAC. The normal receive callback does not
// report RSSI, so a passive packet sniffer (management frames only) reads it from the radio header.
struct RssiEntry { uint8_t mac[6]; int8_t rssi; uint32_t ms; };
static RssiEntry rssiTab[8];

static void onSniff(void *buf, wifi_promiscuous_pkt_type_t type) {
  if (type != WIFI_PKT_MGMT) return;
  const wifi_promiscuous_pkt_t *pkt = (const wifi_promiscuous_pkt_t *)buf;
  const uint8_t *p = pkt->payload;
  if (pkt->rx_ctrl.sig_len < 28) return;
  if (p[0] != 0xD0) return;                                              // action frame
  if (p[24] != 0x7F || p[25] != 0x18 || p[26] != 0xFE || p[27] != 0x34) return;   // vendor action, Espressif OUI = ESP-NOW
  const uint8_t *src = p + 10;
  int slot = 0;
  for (int i = 0; i < 8; i++) {
    if (memcmp(rssiTab[i].mac, src, 6) == 0) { slot = i; break; }
    if (rssiTab[i].ms < rssiTab[slot].ms) slot = i;
  }
  memcpy(rssiTab[slot].mac, src, 6);
  rssiTab[slot].rssi = pkt->rx_ctrl.rssi;
  rssiTab[slot].ms = millis();
}

static int8_t rssiFor(const uint8_t *mac) {
  for (int i = 0; i < 8; i++)
    if (memcmp(rssiTab[i].mac, mac, 6) == 0 && millis() - rssiTab[i].ms < 500) return rssiTab[i].rssi;
  return 0;                                                              // unknown
}

// Receive queue (filled from the Wi-Fi task, drained in meshLoop)
#define RXQ 8
struct Rx { Pkt p; int8_t rssi; };
static Rx rxq[RXQ];
static volatile int rxHead = 0, rxTail = 0;
static portMUX_TYPE rxMux = portMUX_INITIALIZER_UNLOCKED;
// Callback counters copied under the same short spinlock used by the RX queue.
static MeshRadioStats radioStats = {};
MeshRadioStats meshRadioStats() {
  portENTER_CRITICAL(&rxMux);
  MeshRadioStats snap = radioStats;
  portEXIT_CRITICAL(&rxMux);
  return snap;
}

// Duplicate filter
#define SEEN_N 64
static uint32_t seen[SEEN_N];
static int seenPos = 0;

// Re-broadcasts waiting for their random delay
struct Pending { Pkt p; uint32_t due; bool used; };
static Pending pend[12];

// Boards heard recently
struct Peer { char name[MESH_NAME_LEN]; uint32_t ms; int8_t rssi; bool hasPos; double lat, lon; uint32_t posMs; };   // rssi 0 = never measured
static bool myPosValid = false;
static double myLat = 0, myLon = 0;
#define POS_MS 15000UL        // hello interval while we share a position
#define POS_STALE_MS 90000UL  // a shared position older than this is not shown
static Peer peers[8];

static uint32_t keyOf(const Pkt &p) {
  return meshPacketKey(p.id, p.ver, p.from, sizeof(p.from));
}

static bool seenBefore(uint32_t k) {
  for (int i = 0; i < SEEN_N; i++) if (seen[i] == k) return true;
  return false;
}
static void markSeen(uint32_t k) { seen[seenPos] = k; seenPos = (seenPos + 1) % SEEN_N; }

// The message log and peer table are read by the web server task (phone chat page), so they are
// guarded by a spinlock. Keep the locked sections short.
static portMUX_TYPE dataMux = portMUX_INITIALIZER_UNLOCKED;
static uint32_t seqCounter = 0;
static uint32_t changeCounter = 0;     // seqCounter plus every "got it" reply

static void addLog(const char *from, const char *text, bool mine, uint32_t id = 0) {
  portENTER_CRITICAL(&dataMux);
  if (logN == MESH_LOG) { memmove(&logv[0], &logv[1], sizeof(MeshMsg) * (MESH_LOG - 1)); logN--; }
  MeshMsg &m = logv[logN++];
  memset(&m, 0, sizeof(m));
  strlcpy(m.from, from, sizeof(m.from));
  strlcpy(m.text, text, sizeof(m.text));
  m.mine = mine;
  m.ms = millis();
  m.seq = ++seqCounter;
  m.id = id;
  changeCounter++;
  portEXIT_CRITICAL(&dataMux);
}

// Another board says it got message `id`. Count it once per board, on the message we sent.
static void noteAck(uint32_t id, const char *who) {
  portENTER_CRITICAL(&dataMux);
  for (int i = 0; i < logN; i++) {
    MeshMsg &m = logv[i];
    if (!m.mine || m.id != id) continue;
    bool known = false;
    for (int k = 0; k < 6 && k < m.ackN; k++) if (strcmp(m.ack[k], who) == 0) known = true;
    if (!known && m.ackN < 250) {
      if (m.ackN < 6) strlcpy(m.ack[m.ackN], who, MESH_NAME_LEN);
      m.ackN++;
      changeCounter++;
    }
    break;
  }
  portEXIT_CRITICAL(&dataMux);
}

int meshSnapshot(MeshMsg *out, int max, uint32_t *latestSeq) {
  portENTER_CRITICAL(&dataMux);
  int n = min(logN, max);
  for (int i = 0; i < n; i++) out[i] = logv[logN - n + i];
  if (latestSeq) *latestSeq = seqCounter;
  portEXIT_CRITICAL(&dataMux);
  return n;
}

// rssi is only passed for frames that came straight from the author (not a relay), 0 otherwise.
static void notePeer(const char *name, int rssi, bool hasPos = false, double lat = 0, double lon = 0) {
  portENTER_CRITICAL(&dataMux);
  int free_i = -1, oldest = 0, hit = -1;
  for (int i = 0; i < 8; i++) {
    if (peers[i].name[0] && strcmp(peers[i].name, name) == 0) { hit = i; break; }
    if (!peers[i].name[0] && free_i < 0) free_i = i;
    if (peers[i].ms < peers[oldest].ms) oldest = i;
  }
  if (hit >= 0) {
    peers[hit].ms = millis();
    if (hasPos) { peers[hit].hasPos = true; peers[hit].lat = lat; peers[hit].lon = lon; peers[hit].posMs = millis(); }
    if (rssi) peers[hit].rssi = peers[hit].rssi ? (int8_t)((peers[hit].rssi * 3 + rssi) / 4) : (int8_t)rssi;   // smooth the jitter
  } else {
    int i = free_i >= 0 ? free_i : oldest;
    strlcpy(peers[i].name, name, sizeof(peers[i].name));
    peers[i].ms = millis();
    peers[i].rssi = (int8_t)rssi;
    peers[i].hasPos = hasPos; peers[i].lat = lat; peers[i].lon = lon; peers[i].posMs = hasPos ? millis() : 0;
  }
  portEXIT_CRITICAL(&dataMux);
}

static void onRecv(const uint8_t *mac, const uint8_t *data, int len) {
  if (!mac || memcmp(mac, localMac, 6) == 0) return;
  int8_t rssi = rssiFor(mac);
  portENTER_CRITICAL(&rxMux);
  radioStats.rxFrames++;
  if (!data || len != (int)sizeof(Pkt)) {
    radioStats.rxInvalid++;
  } else {
    int next = (rxHead + 1) % RXQ;
    if (next != rxTail) {
      memcpy(&rxq[rxHead].p, data, sizeof(Pkt));
      rxq[rxHead].rssi = rssi;
      rxHead = next;
    } else radioStats.rxDropped++;
  }
  portEXIT_CRITICAL(&rxMux);
}

static void onSent(const uint8_t *mac, esp_now_send_status_t st) {
  portENTER_CRITICAL(&rxMux);
  if (st == ESP_NOW_SEND_SUCCESS) radioStats.txOk++;
  else radioStats.txFailed++;
  portEXIT_CRITICAL(&rxMux);
}

static void sanitize(char *s, size_t n) {
  s[n - 1] = 0;
  for (size_t i = 0; i < n && s[i]; i++) if ((uint8_t)s[i] < 32 || (uint8_t)s[i] > 126) s[i] = '?';
}

static void defaultName() {
  if (myName[0]) return;
  uint64_t mac = ESP.getEfuseMac();
  snprintf(myName, sizeof(myName), "N%02X%02X", (uint8_t)(mac >> 32), (uint8_t)(mac >> 40));
}

bool meshActive() { return active && !radioFault; }
uint8_t meshChannel() { return radioChannel; }
const char *meshName() { defaultName(); return myName; }
void meshSetName(const char *name) {
  String t = String(name);
  t.trim();
  if (!t.length()) { myName[0] = 0; defaultName(); return; }
  strlcpy(myName, t.c_str(), sizeof(myName));
  sanitize(myName, sizeof(myName));
}

static bool meshCheck(esp_err_t err, const char *operation) {
  if (err == ESP_OK) return true;
  Serial.printf("[mesh] %s failed: %s\n", operation, esp_err_to_name(err));
  return false;
}

bool meshBegin(uint8_t channel, bool apActive) {
  meshEnd();
  defaultName();
  radioChannel = 0;
  radioFault = false;
  portENTER_CRITICAL(&rxMux);
  radioStats = {};
  portEXIT_CRITICAL(&rxMux);
  if (!apActive) {                       // hotspot off: use the standalone radio
    WiFi.persistent(false);
    if (!WiFi.mode(WIFI_STA)) {
      Serial.println("[mesh] unable to start Wi-Fi STA");
      return false;
    }
    WiFi.disconnect();
    // Preserve the original promiscuous-mode channel setup, but check every
    // operation so a transient failure is retried instead of hidden.
    if (!meshCheck(esp_wifi_set_promiscuous(true), "enable channel setup")) return false;
    esp_err_t setChannel = esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
    esp_err_t stopPromisc = esp_wifi_set_promiscuous(false);
    if (!meshCheck(setChannel, "set radio channel") ||
        !meshCheck(stopPromisc, "finish channel setup")) return false;
  }
  wifi_second_chan_t secondary;
  if (!meshCheck(esp_wifi_get_channel(&radioChannel, &secondary), "get radio channel")) return false;
  wifi_interface_t iface = apActive ? WIFI_IF_AP : WIFI_IF_STA;
  if (!meshCheck(esp_wifi_get_mac(iface, localMac), "get radio MAC")) return false;
  if (radioChannel != channel)
    Serial.printf("[mesh] WARNING: configured channel %u, actual channel %u\n", channel, radioChannel);

  if (!meshCheck(esp_now_init(), "esp_now_init")) return false;
  if (!meshCheck(esp_now_register_recv_cb(onRecv), "register receive") ||
      !meshCheck(esp_now_register_send_cb(onSent), "register send")) {
    esp_now_deinit();
    return false;
  }
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BCAST, 6);
  peer.channel = 0;                      // current channel
  peer.encrypt = false;
  peer.ifidx = iface;
  if (!meshCheck(esp_now_add_peer(&peer), "add broadcast peer")) {
    esp_now_deinit();
    return false;
  }
  // The signal listener (promiscuous mode) stops phones from joining the hotspot, so it only runs when the
  // hotspot is off. With the hotspot on, boards still talk, but there is no signal-based distance.
  if (!apActive) {
    wifi_promiscuous_filter_t filt;
    filt.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT;     // management frames only: ESP-NOW rides in these
    esp_wifi_set_promiscuous_filter(&filt);
    esp_wifi_set_promiscuous_rx_cb(onSniff);
    esp_wifi_set_promiscuous(true);
  }
  active = true;
  nextHello = millis() + 1500 + (esp_random() % 2000);
  Serial.printf("[mesh] on, name %s, actual channel %u (configured %u), %s, MAC %02X:%02X:%02X:%02X:%02X:%02X\n",
                myName, radioChannel, channel, apActive ? "with hotspot" : "radio only",
                localMac[0], localMac[1], localMac[2], localMac[3], localMac[4], localMac[5]);
  return true;
}

void meshEnd() {
  if (!active) return;
  esp_wifi_set_promiscuous(false);
  esp_now_deinit();
  active = false;
  radioChannel = 0;
  portENTER_CRITICAL(&rxMux);
  rxHead = rxTail = 0;
  portEXIT_CRITICAL(&rxMux);
  portENTER_CRITICAL(&dataMux);
  memset(peers, 0, sizeof(peers));
  portEXIT_CRITICAL(&dataMux);
  for (auto &p : pend) p.used = false;
}

static bool txPkt(const Pkt &p) {
  if (!meshActive()) return false;
  esp_err_t err = esp_now_send(BCAST, (const uint8_t *)&p, sizeof(Pkt));
  portENTER_CRITICAL(&rxMux);
  if (err == ESP_OK) radioStats.txQueued++;
  else radioStats.txRejected++;
  portEXIT_CRITICAL(&rxMux);
  if (err == ESP_ERR_ESPNOW_NOT_INIT || err == ESP_ERR_ESPNOW_IF ||
      err == ESP_ERR_ESPNOW_NOT_FOUND || err == ESP_ERR_ESPNOW_INTERNAL) radioFault = true;
  return meshCheck(err, "transmit");
}

static bool sendAs(const char *from, const char *text) {
  if (!meshActive()) return false;
  uint32_t now = millis();
  if (now - lastSendMs < 700) return false;      // simple rate limit
  lastSendMs = now;
  Pkt p;
  memset(&p, 0, sizeof(p));
  p.magic = MESH_MAGIC; p.ver = MESH_VER; p.ttl = MESH_TTL;
  p.id = esp_random();
  strlcpy(p.from, from, sizeof(p.from));
  strlcpy(p.text, text, sizeof(p.text));
  sanitize(p.from, sizeof(p.from));
  sanitize(p.text, sizeof(p.text));
  if (!txPkt(p)) return false;
  markSeen(keyOf(p));
  addLog(p.from, p.text, true, p.id);
  Serial.printf("[mesh] sent message %08x from %s\n", (unsigned)p.id, p.from);
  return true;
}

bool meshSend(const char *text) { return sendAs(myName, text); }

// Messages typed on a phone wait here until meshLoop (the main task) can send them.
struct OutReq { char from[MESH_NAME_LEN]; char text[MESH_TEXT_LEN]; };
#define OUTQ 4
static OutReq outq[OUTQ];
static volatile int outHead = 0, outTail = 0;
static portMUX_TYPE outMux = portMUX_INITIALIZER_UNLOCKED;

bool meshQueueSend(const char *from, const char *text) {
  if (!meshActive() || !text || !text[0]) return false;
  bool ok = false;
  portENTER_CRITICAL(&outMux);
  int next = (outHead + 1) % OUTQ;
  if (next != outTail) {
    strlcpy(outq[outHead].from, (from && from[0]) ? from : "Phone", sizeof(outq[0].from));
    strlcpy(outq[outHead].text, text, sizeof(outq[0].text));
    outHead = next;
    ok = true;
  }
  portEXIT_CRITICAL(&outMux);
  return ok;
}

// Pass a packet on with one hop fewer, after a short random delay so boards don't all talk at once.
static void relay(const Pkt &p, uint32_t now) {
  if (p.ttl <= 1) return;
  for (auto &q : pend) {
    if (q.used) continue;
    q.p = p; q.p.ttl--;
    q.due = now + 30 + (esp_random() % 120);
    q.used = true;
    return;
  }
}

// "Got it" reply for message `id`: a tiny packet at the newer protocol version, which boards on older
// firmware ignore instead of showing as a blank message.
static void queueAck(uint32_t id, uint32_t now) {
  for (auto &q : pend) {
    if (q.used) continue;
    memset(&q.p, 0, sizeof(Pkt));
    q.p.magic = MESH_MAGIC; q.p.ver = MESH_VER_ACK; q.p.rsv = 2; q.p.ttl = MESH_TTL;
    q.p.id = id;
    strlcpy(q.p.from, myName, sizeof(q.p.from));
    markSeen(keyOf(q.p));                          // so we ignore our own reply when it comes back around
    Serial.printf("[mesh] will tell the sender we got message %08x\n", (unsigned)id);
    q.due = now + 60 + (esp_random() % 200);
    q.used = true;
    return;
  }
}

void meshLoop() {
  if (!meshActive()) return;
  uint32_t now = millis();
  // send one waiting phone message (the rate limit decides when the next one may go)
  if (outTail != outHead && now - lastSendMs >= 700) {
    OutReq r;
    portENTER_CRITICAL(&outMux);
    memcpy(&r, &outq[outTail], sizeof(OutReq));
    outTail = (outTail + 1) % OUTQ;
    portEXIT_CRITICAL(&outMux);
    sendAs(r.from, r.text);
  }
  // drain received packets
  while (true) {
    Pkt p;
    int8_t rssi = 0;
    portENTER_CRITICAL(&rxMux);
    bool have = rxTail != rxHead;
    if (have) { memcpy(&p, &rxq[rxTail].p, sizeof(Pkt)); rssi = rxq[rxTail].rssi; rxTail = (rxTail + 1) % RXQ; }
    portEXIT_CRITICAL(&rxMux);
    if (!have) break;
    if (p.magic != MESH_MAGIC || (p.ver != MESH_VER && p.ver != MESH_VER_ACK)) {
      portENTER_CRITICAL(&rxMux);
      radioStats.rxInvalid++;
      portEXIT_CRITICAL(&rxMux);
      continue;
    }
    portENTER_CRITICAL(&rxMux);
    radioStats.rxAccepted++;
    portEXIT_CRITICAL(&rxMux);
    sanitize(p.from, sizeof(p.from));
    sanitize(p.text, sizeof(p.text));
    if (p.ver == MESH_VER_ACK) {                   // "got it" reply: p.id is the message, p.from is who got it
      if (p.rsv != 2) continue;
      uint32_t ak = keyOf(p);
      if (seenBefore(ak)) continue;
      markSeen(ak);
      Serial.printf("[mesh] %s says it got message %08x\n", p.from, (unsigned)p.id);
      noteAck(p.id, p.from);
      relay(p, now);                               // acks hop too, so far-away boards can confirm
      continue;
    }
    if (p.rsv == 1) {                              // hello ping: note the board, nothing else
      // Direct hellos are never relayed; source MAC is filtered in onRecv.
      double la = 0, lo = 0; bool pos = false;
      if (p.text[0] == 'P' && sscanf(p.text + 1, "%lf,%lf", &la, &lo) == 2 && fabs(la) <= 90 && fabs(lo) <= 180) pos = true;
      notePeer(p.from, rssi, pos, la, lo);
      continue;
    }
    uint32_t k = keyOf(p);
    if (seenBefore(k)) continue;
    markSeen(k);
    // Own echoes are already filtered by packet identity, not display name.
    addLog(p.from, p.text, false, p.id);
    Serial.printf("[mesh] from %s: %s (ttl %d, rssi %d)\n", p.from, p.text, p.ttl, rssi);
    unread++;
    gotNew = true;
    queueAck(p.id, now);                           // tell the sender we got it
    relay(p, now);                                 // and pass it on after a short random delay
  }
  for (auto &q : pend) {
    if (q.used && (int32_t)(now - q.due) >= 0) { txPkt(q.p); q.used = false; }
  }
  static uint32_t lastRadioReport = 0;
  if (now - lastRadioReport >= 10000) {
    lastRadioReport = now;
    MeshRadioStats d = meshRadioStats();
    Serial.printf("[mesh] C%u TXQueued=%lu TXOK=%lu TXFailed=%lu TXRejected=%lu RXFrames=%lu RXAccepted=%lu RXInvalid=%lu RXDropped=%lu\n",
                  radioChannel, (unsigned long)d.txQueued, (unsigned long)d.txOk,
                  (unsigned long)d.txFailed, (unsigned long)d.txRejected,
                  (unsigned long)d.rxFrames, (unsigned long)d.rxAccepted,
                  (unsigned long)d.rxInvalid, (unsigned long)d.rxDropped);
  }
  if ((int32_t)(now - nextHello) >= 0) {           // hello ping: direct neighbours only, not passed on
    nextHello = now + (myPosValid ? POS_MS : HELLO_MS);
    Pkt h;
    memset(&h, 0, sizeof(h));
    h.magic = MESH_MAGIC; h.ver = MESH_VER; h.ttl = 1; h.rsv = 1;
    h.id = esp_random();
    strlcpy(h.from, myName, sizeof(h.from));
    if (myPosValid) snprintf(h.text, sizeof(h.text), "P%.5f,%.5f", myLat, myLon);   // older boards ignore a hello's text
    txPkt(h);
  }
}

#ifdef SHOT_SERIAL
// Screenshot builds only: fill the inbox with a believable conversation.
void meshDemo() {
  logN = 0;
  addLog("Jim", "Made it to the ridge. Water at the creek.", false);
  logv[logN - 1].ms = millis() - 14 * 60000UL;
  addLog("Sam", "Copy. Heading your way.", false);
  logv[logN - 1].ms = millis() - 9 * 60000UL;
  addLog("me", "Need help", true);
  strlcpy(logv[logN - 1].from, myName, sizeof(logv[0].from));
  logv[logN - 1].ackN = 2;
  strlcpy(logv[logN - 1].ack[0], "Jim", MESH_NAME_LEN);
  strlcpy(logv[logN - 1].ack[1], "Sam", MESH_NAME_LEN);
  logv[logN - 1].ms = millis() - 3 * 60000UL;
  addLog("Sam", "On my way, 10 minutes out.", false);
  logv[logN - 1].ms = millis() - 20000UL;
  for (auto &p : peers) p.name[0] = 0;
  notePeer("Jim", -52);
  notePeer("Sam", -71);
  notePeer("Alex", -84);
}
#endif

void meshSetMyPos(bool valid, double lat, double lon) { myPosValid = valid; myLat = lat; myLon = lon; }

uint32_t meshLastSeq() { return seqCounter; }
uint32_t meshChangeCount() { return changeCounter; }
int meshCount() { return logN; }
const MeshMsg &meshAt(int i) { return logv[i]; }
bool meshTakeNew() { bool g = gotNew; gotNew = false; return g; }
int meshUnread() { return unread; }
void meshMarkRead() { unread = 0; }

int meshPeersHeard() {
  int n = 0;
  uint32_t now = millis();
  for (auto &p : peers) if (p.name[0] && now - p.ms < HEARD_MS) n++;
  return n;
}

// Nearby boards, strongest signal first. Boards we have only heard via a relay have rssi 0 and go last.
int meshPeerList(MeshPeer *out, int max) {
  int n = 0;
  uint32_t now = millis();
  portENTER_CRITICAL(&dataMux);
  for (auto &p : peers) {
    if (!p.name[0] || now - p.ms >= HEARD_MS || n >= max) continue;
    int i = n++;
    while (i > 0 && ((p.rssi ? p.rssi : -200) > (out[i - 1].rssi ? out[i - 1].rssi : -200))) { out[i] = out[i - 1]; i--; }
    strlcpy(out[i].name, p.name, sizeof(out[i].name));
    out[i].rssi = p.rssi;
    out[i].ageS = (now - p.ms) / 1000;
    out[i].hasPos = p.hasPos && now - p.posMs < POS_STALE_MS;
    out[i].lat = p.lat; out[i].lon = p.lon;
    out[i].posAgeS = (now - p.posMs) / 1000;
  }
  portEXIT_CRITICAL(&dataMux);
  return n;
}

// Log-distance path loss: rssi = A - 10 * n * log10(d). A is the signal at 1 m, n depends on the surroundings.
float meshDistanceM(int rssi) {
  if (!rssi) return -1;
  return powf(10.0f, ((float)MESH_RSSI_1M - rssi) / (10.0f * MESH_PATH_N));
}

int meshBars(int rssi) {
  if (!rssi) return 0;
  if (rssi >= -55) return 4;
  if (rssi >= -65) return 3;
  if (rssi >= -75) return 2;
  if (rssi >= -85) return 1;
  return 0;
}
