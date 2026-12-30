#include "device.h"
#include "scene.h"
#include "config.h"
#include "settings.h"
#include "store.h"
#include "i18n.h"

static const char *TZ_DEFAULT = "EET-2EEST,M3.5.0/3,M10.5.0/4";  // Europe/Kyiv
static const uint32_t PAIR_MS = 300000;
static Settings cur;
static bool saved = false;
static PairWindow pair;

#if defined(ESP32)
#include "sdc2_platform.h"
static uint32_t hwRandom() { return sdc2::random32() ^ (micros() * 2654435761u); }  // hardware RNG (+ timing jitter)
#else
static uint32_t hwRandom() { return ESP.random() ^ (micros() * 2654435761u); }  // hardware RNG (+ timing jitter)
#endif

static void applyLang() {
    Lang l = Lang::En;
    parseLang(cur.lang, l);
    setLang(l);
}

void deviceBegin() {
    storeLoadSettings(cur);
    applyLang();
#ifdef CLOCK_TOKEN
    cur.token = CLOCK_TOKEN;  // developer build with secrets.h: keep the token the computer already has
    saved = true;
#else
    if (cur.token.empty()) {
        cur.token = makeToken(hwRandom);
        saved = storeSaveSettings(cur);
    } else saved = true;
#endif
}

const char *deviceToken() { return cur.token.c_str(); }
const char *deviceTz() { return cur.tz.empty() ? TZ_DEFAULT : cur.tz.c_str(); }

void deviceBirthday(int &month, int &day) {
    if (cur.birthMonth) { month = cur.birthMonth; day = cur.birthDay; }
    else { month = BIRTH_MONTH; day = BIRTH_DAY; }
}

bool deviceSetTz(const String &tz) {
    if (!validTz(tz.c_str())) return false;
    cur.tz = tz.c_str();
    saved = storeSaveSettings(cur);
    return true;
}

bool deviceSetBirthday(const String &mmdd) {
    int m, d;
    if (!parseBirthday(mmdd.c_str(), m, d)) return false;
    cur.birthMonth = m;
    cur.birthDay = d;
    saved = storeSaveSettings(cur);
    return true;
}

bool deviceSettingsSaved() { return saved; }

static bool setField(std::string &f, const String &v, bool (*valid)(const std::string &)) {
    std::string x = v.c_str();
    if (!x.empty() && !valid(x)) return false;
    f = x;
    saved = storeSaveSettings(cur);
    return true;
}
bool deviceSetOwm(const String &k) { return setField(cur.owm, k, validOwmKey); }
bool deviceSetLoc(const String &l) { return setField(cur.loc, l, validLoc); }
bool deviceSetRegion(const String &r) { return setField(cur.region, r, validRegion); }
static bool okNight(const std::string &v) { int a, b; return parseNight(v, a, b); }
static bool okBright(const std::string &v) { int a, b; return parseBright(v, a, b); }
static bool okPin(const std::string &v) {  // an existing idle scene (not a work screen) or "" (none)
    std::string n;
    uint32_t u;
    if (!parsePin(v, n, u)) return false;
    if (n.empty()) return true;
    int i = sceneIndexByName(n.c_str());
    return i >= 0 && sceneAt(i).kind != SceneKind::Work;
}
bool deviceSetNight(const String &v) { return setField(cur.night, v, okNight); }
bool deviceSetBright(const String &v) { return setField(cur.bright, v, okBright); }
bool deviceSetFace(const String &v) { return setField(cur.face, v, validFace); }
bool deviceSetPin(const String &v) { return setField(cur.pin, v, okPin); }
bool deviceSetAnim(const String &v) { return setField(cur.anim, v, validAnim); }
bool deviceSetAlertsToken(const String &v) { return setField(cur.atok, v, validAlertsToken); }
const char *deviceAnim() { return cur.anim.c_str(); }
const char *deviceAlertsToken() { return cur.atok.c_str(); }
void deviceNight(int &from, int &to) { if (!parseNight(cur.night, from, to)) parseNight("", from, to); }
void deviceBright(int &day, int &night) { if (!parseBright(cur.bright, day, night)) parseBright("", day, night); }
int deviceFace() { return cur.face.empty() ? 0 : cur.face[0] - '0'; }
const char *devicePin() { return cur.pin.c_str(); }
const char *deviceWeek() { return cur.week.c_str(); }
void deviceSaveWeek(const String &v) {
    if (cur.week == v.c_str() || !validWeek(v.c_str())) return;
    cur.week = v.c_str();
    saved = storeSaveSettings(cur);
}
const char *deviceOwm() { return cur.owm.c_str(); }
const char *deviceLoc() { return cur.loc.c_str(); }
const char *deviceRegion() { return cur.region.c_str(); }
const char *deviceToday() { return cur.today.c_str(); }
void deviceSaveToday(const String &v) {
    if (cur.today == v.c_str()) return;
    cur.today = v.c_str();
    saved = storeSaveSettings(cur);
}

bool deviceSetLang(const String &code) {
    Lang l;
    if (!parseLang(code.c_str(), l)) return false;
    cur.lang = code.c_str();
    applyLang();
    saved = storeSaveSettings(cur);
    return true;
}

const char *deviceLang() { return langCode(lang()); }

bool devicePairStart(uint32_t now) {
    if (pair.locked()) return false;
    pair.open(makePairCode(hwRandom), now, PAIR_MS);
    return true;
}

bool devicePairShowing(uint32_t now) { return pair.isOpen(now); }
const char *devicePairCode() { return pair.code().c_str(); }

int devicePairCheck(const String &code, uint32_t now) {
    switch (pair.check(code.c_str(), now)) {
        case PairResult::Ok: return 0;
        case PairResult::Wrong: return 1;
        case PairResult::Closed: return 2;
        default: return 3;
    }
}
