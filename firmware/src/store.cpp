#include "store.h"
#include "rawstore.h"

#if defined(ESP32)
// SDC2 port: the same records (magic, seq, length, CRC; see rawstore.h and settings.h) kept as NVS blobs instead of
// raw flash sectors. NVS is wear-levelled and power-cut safe (a write completes or the old value stays), and it is
// its own partition, so the stock data partition (0x190000..) is never touched. Read-only mode never writes.
#include <Preferences.h>

static Preferences prefs;
static bool opened = false, readOnly = false;
static uint32_t wifiSeq = 0, confSeq = 0;
static const char *const NS = "clock", *const K_WIFI = "wifi", *const K_CONF = "conf";

static bool readKey(const char *key, std::vector<uint8_t> &buf) {
    size_t n = opened ? prefs.getBytesLength(key) : 0;
    if (n == 0 || n > SETTINGS_REC_MAX) return false;
    buf.resize(n);
    return prefs.getBytes(key, buf.data(), n) == n;
}

static bool writeKey(const char *key, const std::vector<uint8_t> &bytes) {  // write, then verify by read-back
    if (!opened || readOnly || bytes.empty() || bytes.size() > SETTINGS_REC_MAX) return false;
    if (prefs.putBytes(key, bytes.data(), bytes.size()) != bytes.size()) return false;
    std::vector<uint8_t> back;
    return readKey(key, back) && back == bytes;
}

bool storeBegin(bool ro) {
    readOnly = ro;
    opened = prefs.begin(NS, false);  // a read-only open fails while the namespace does not exist yet
    std::vector<uint8_t> b;
    StoreRec r;
    if (readKey(K_WIFI, b) && decodeRec(b.data(), b.size(), r)) wifiSeq = r.seq;
    Settings s;
    uint32_t seq;
    if (readKey(K_CONF, b) && decodeSettingsRec(b.data(), b.size(), seq, s)) confSeq = seq;
    return opened;
}

bool storeOk() { return opened; }
bool storeSettingsOk() { return opened; }

bool storeLoad(String &ssid, String &pass) {
    std::vector<uint8_t> b;
    StoreRec r;
    if (!readKey(K_WIFI, b) || !decodeRec(b.data(), b.size(), r)) return false;
    ssid = r.ssid.c_str();
    pass = r.pass.c_str();
    return true;
}

bool storeSave(const String &ssid, const String &pass) {
    if (!writeKey(K_WIFI, encodeRec(StoreRec{wifiSeq + 1, ssid.c_str(), pass.c_str()}))) return false;
    wifiSeq++;
    return true;
}

bool storeLoadSettings(Settings &s) {
    std::vector<uint8_t> b;
    uint32_t seq;
    return readKey(K_CONF, b) && decodeSettingsRec(b.data(), b.size(), seq, s);
}

bool storeSaveSettings(const Settings &s) {
    if (!writeKey(K_CONF, encodeSettingsRec(confSeq + 1, s))) return false;
    confSeq++;
    return true;
}

#else  // ESP8266: raw A/B records in flash sectors

// Sectors at the very end of the stock data area (0x200000..0x3FA000). The stock firmware keeps raw images at
// its start; 0x3F0000..0x3F9FFF were verified erased on the device. Bootloader, firmware, EEPROM (0x3FA000) and
// SDK sectors are never touched.
extern "C" uint32_t _FS_start, _FS_end;
static const uint32_t SEC_SIZE = 0x1000;

struct Pair {
    uint32_t a, b;
    const char *magic;
    size_t recMax;
    bool usable = false;
    int newest = -1;
    uint32_t seq = 0;
};
static Pair wifi{0x3F8000, 0x3F9000, WIFI_MAGIC, 128};
static Pair conf{0x3F6000, 0x3F7000, SETTINGS_MAGIC, SETTINGS_REC_MAX};
static bool readOnly = false;

static bool readBlob(const Pair &p, uint32_t addr, uint8_t *buf) {
    return ESP.flashRead(addr, reinterpret_cast<uint32_t *>(buf), p.recMax);
}

static bool sectorOk(uint32_t addr, const char *magic) {  // erased or ours; read in chunks to keep the stack small
    uint32_t buf[64];
    for (uint32_t off = 0; off < SEC_SIZE; off += sizeof buf) {
        if (!ESP.flashRead(addr + off, buf, sizeof buf)) return false;
        const uint8_t *b = reinterpret_cast<uint8_t *>(buf);
        if (off == 0) { if (sectorForeign(b, sizeof buf, magic)) return false; if (b[0] == 'C') return true; }
        else for (size_t i = 0; i < sizeof buf; i++) if (b[i] != 0xFF) return false;
    }
    return true;
}

static bool seqOf(const Pair &p, uint32_t addr, uint32_t &seq) {
    alignas(4) uint8_t buf[SETTINGS_REC_MAX];
    std::string payload;
    return readBlob(p, addr, buf) && decodeBlob(p.magic, buf, p.recMax, p.recMax - 14, seq, payload);
}

// Our sector, or one we may take over. The SmallTV-Ultra stock file system covers the whole data area, so its leftovers
// can sit here; that build (env:ultra) erases them once. Afterwards the regular firmware accepts the sectors as well.
static bool sectorReady(uint32_t addr, const char *magic) {
    if (sectorOk(addr, magic)) return true;
#ifdef CLAIM_STORAGE
    return !readOnly && ESP.flashEraseSector(addr / SEC_SIZE) && sectorOk(addr, magic);
#else
    return false;
#endif
}

static void beginPair(Pair &p, uint32_t fsStart, uint32_t fsEnd) {
    p.usable = p.a >= fsStart && p.b + SEC_SIZE <= fsEnd && sectorReady(p.a, p.magic) && sectorReady(p.b, p.magic);
    if (!p.usable) return;
    uint32_t sa = 0, sb = 0;
    bool va = seqOf(p, p.a, sa), vb = seqOf(p, p.b, sb);
    p.newest = pickNewest(va, sa, vb, sb);
    p.seq = p.newest == 0 ? sa : p.newest == 1 ? sb : 0;
}

// Writes bytes into the older sector, verifies by read-back, then makes it the newest.
static bool writePair(Pair &p, const std::vector<uint8_t> &bytes) {
    if (!p.usable || readOnly || bytes.empty() || bytes.size() > p.recMax) return false;
    int target = writeTarget(p.newest);
    uint32_t addr = target == 0 ? p.a : p.b;  // the other sector keeps the previous record
    if (!ESP.flashEraseSector(addr / SEC_SIZE)) return false;
    if (!ESP.flashWrite(addr, reinterpret_cast<const uint32_t *>(bytes.data()), bytes.size())) return false;
    uint32_t back[16];  // read-back in 64-byte chunks: no record-sized buffer on the stack
    for (size_t off = 0; off < bytes.size(); off += sizeof back) {
        size_t n = std::min(sizeof back, bytes.size() - off);
        if (!ESP.flashRead(addr + off, back, sizeof back) || memcmp(back, bytes.data() + off, n) != 0) return false;
    }
    p.newest = target;
    p.seq++;
    return true;
}

bool storeBegin(bool ro) {
    readOnly = ro;
    uint32_t fsStart = uint32_t(&_FS_start) - 0x40200000, fsEnd = uint32_t(&_FS_end) - 0x40200000;
    beginPair(wifi, fsStart, fsEnd);
    beginPair(conf, fsStart, fsEnd);
    return wifi.usable;
}

bool storeOk() { return wifi.usable; }
bool storeSettingsOk() { return conf.usable; }

bool storeLoad(String &ssid, String &pass) {
    if (!wifi.usable || wifi.newest < 0) return false;
    alignas(4) uint8_t buf[SETTINGS_REC_MAX];
    StoreRec r;
    if (!readBlob(wifi, wifi.newest == 0 ? wifi.a : wifi.b, buf) || !decodeRec(buf, wifi.recMax, r)) return false;
    ssid = r.ssid.c_str();
    pass = r.pass.c_str();
    return true;
}

bool storeSave(const String &ssid, const String &pass) {
    return writePair(wifi, encodeRec(StoreRec{wifi.seq + 1, ssid.c_str(), pass.c_str()}));
}

bool storeLoadSettings(Settings &s) {
    if (!conf.usable || conf.newest < 0) return false;
    alignas(4) uint8_t buf[SETTINGS_REC_MAX];
    uint32_t seq;
    return readBlob(conf, conf.newest == 0 ? conf.a : conf.b, buf) && decodeSettingsRec(buf, conf.recMax, seq, s);
}

bool storeSaveSettings(const Settings &s) { return writePair(conf, encodeSettingsRec(conf.seq + 1, s)); }

#endif  // ESP8266
