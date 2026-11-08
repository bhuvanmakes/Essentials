// Essentials Pilot 1: Wi-Fi AP + browser file manager on SPI microSD (FAT32).
// PROVISIONAL: compiled only, not yet tested on real hardware.
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <SPI.h>
#include <SD.h>
#include <esp_random.h>
#include "ess_core.h"
#include "ui.h"

#if __has_include("config.h")
#include "config.h"
#else
#error "Missing include/config.h. Run: cp include/config.example.h include/config.h and edit it."
#endif

static WebServer server(80);
static bool sdOk = false;

// Upload state. WebServer is synchronous (one request at a time), so writes are
// naturally serialized; this struct also guards against a stale aborted upload.
struct Upload {
  bool active = false;
  bool failed = false;
  int code = 200;
  String err;
  String tmpPath, finalPath;
  File file;
  uint64_t written = 0, limit = 0;
};
static Upload up;

static void sendJson(int code, const String& body) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", body);
}
static void sendErr(int code, const char* e) {
  sendJson(code, String("{\"ok\":false,\"error\":\"") + ess::jsonEscape(e).c_str() + "\"}");
}
static bool mountSd() {
  SPI.begin(ESS_SD_SCK, ESS_SD_MISO, ESS_SD_MOSI, ESS_SD_CS);
  sdOk = SD.begin(ESS_SD_CS, SPI, ESS_SD_FREQ);
  if (sdOk && SD.cardType() == CARD_NONE) sdOk = false;
  Serial.printf("[sd] mount %s\n", sdOk ? "ok" : "FAILED");
  return sdOk;
}
static bool requireSd() {
  if (!sdOk && !mountSd()) { sendErr(503, "SD card not available"); return false; }
  return true;
}
static uint64_t freeBytes() { return SD.totalBytes() - SD.usedBytes(); }

// Remove leftover temp files from interrupted uploads (boot-time recovery).
static void cleanTmp() {
  if (!SD.exists(ess::kTmpDir)) { SD.mkdir(ess::kTmpDir); return; }
  File d = SD.open(ess::kTmpDir);
  std::vector<String> names;
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    if (!f.isDirectory()) names.push_back(String(ess::kTmpDir) + "/" + f.name());
    f.close();
  }
  d.close();
  for (auto& n : names) { SD.remove(n); Serial.printf("[sd] removed stale %s\n", n.c_str()); }
}

static void abortUpload(const char* why) {
  if (up.file) up.file.close();
  if (up.tmpPath.length()) SD.remove(up.tmpPath);
  if (why) Serial.printf("[up] aborted: %s\n", why);
  up.active = false;
  up.tmpPath = "";
}
static void failUpload(int code, const char* e) {
  if (!up.failed) { up.failed = true; up.code = code; up.err = e; }
  abortUpload(e);
}

static void handleStatus() {
  if (!sdOk) mountSd();
  String b = "{\"ok\":true,\"sd_ok\":";
  b += sdOk ? "true" : "false";
  if (sdOk) {
    uint64_t t = SD.totalBytes(), u = SD.usedBytes();
    b += ",\"total\":" + String((unsigned long long)t) + ",\"used\":" + String((unsigned long long)u) +
         ",\"free\":" + String((unsigned long long)(t - u));
  }
  b += ",\"busy\":"; b += up.active ? "true" : "false";
  b += ",\"heap_free\":" + String(ESP.getFreeHeap()) + "}";
  sendJson(200, b);
}

static void handleList() {
  if (!requireSd()) return;
  std::string p = server.arg("path").c_str();
  if (!ess::isValidPath(p)) return sendErr(400, "invalid path");
  File d = SD.open(p.c_str());
  if (!d || !d.isDirectory()) { if (d) d.close(); return sendErr(404, "not a folder"); }
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  server.sendContent("{\"ok\":true,\"entries\":[");
  bool first = true;
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    std::string n = f.name();
    size_t s = n.rfind('/'); if (s != std::string::npos) n = n.substr(s + 1);
    if (!n.empty() && n[0] != '.') {  // hide dotfiles and temp dir
      String e = first ? "" : ",";
      e += "{\"name\":\""; e += ess::jsonEscape(n).c_str();
      e += "\",\"dir\":"; e += f.isDirectory() ? "true" : "false";
      e += ",\"size\":" + String((unsigned long long)(f.isDirectory() ? 0 : f.size())) + "}";
      server.sendContent(e);
      first = false;
    }
    f.close();
  }
  d.close();
  server.sendContent("]}");
  server.sendContent("");
}

static void handleDownload() {
  if (!requireSd()) return;
  std::string p = server.arg("path").c_str();
  if (!ess::isValidPath(p) || p == "/") return sendErr(400, "invalid path");
  File f = SD.open(p.c_str(), FILE_READ);
  if (!f || f.isDirectory()) { if (f) f.close(); return sendErr(404, "file not found"); }
  std::string name = p.substr(p.rfind('/') + 1);
  server.sendHeader("Content-Disposition", ess::contentDisposition(name).c_str());
  server.sendHeader("X-Content-Type-Options", "nosniff");
  size_t sent = server.streamFile(f, "application/octet-stream");  // streamed in chunks
  if (sent != f.size()) Serial.printf("[dl] short send %u/%u %s\n", (unsigned)sent, (unsigned)f.size(), p.c_str());
  f.close();
}

static void handleMkdir() {
  if (!requireSd()) return;
  std::string p = server.arg("path").c_str();
  if (!ess::isValidPath(p) || p == "/") return sendErr(400, "invalid folder name");
  if (SD.exists(p.c_str())) return sendErr(409, "already exists");
  File parent = SD.open(ess::parentOf(p).c_str());
  bool ok = parent && parent.isDirectory(); if (parent) parent.close();
  if (!ok) return sendErr(404, "parent folder missing");
  if (!SD.mkdir(p.c_str())) return sendErr(500, "mkdir failed");
  sendJson(200, "{\"ok\":true}");
}

static void handleDelete() {
  if (!requireSd()) return;
  if (server.arg("confirm") != "yes") return sendErr(400, "confirmation required");
  std::string p = server.arg("path").c_str();
  if (!ess::isValidPath(p) || p == "/") return sendErr(400, "invalid path");
  File f = SD.open(p.c_str());
  if (!f) return sendErr(404, "not found");
  bool ok;
  if (f.isDirectory()) {
    File c = f.openNextFile();
    bool empty = !c; if (c) c.close();
    f.close();
    if (!empty) return sendErr(409, "folder not empty");
    ok = SD.rmdir(p.c_str());
  } else {
    f.close();
    ok = SD.remove(p.c_str());
  }
  if (!ok) return sendErr(500, "delete failed");
  sendJson(200, "{\"ok\":true}");
}

// Called repeatedly while multipart body streams in (~1.4 KB chunks).
static void handleUploadData() {
  HTTPUpload& u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    if (up.active) abortUpload("stale upload");  // previous one never finished
    up = Upload();
    if (!sdOk && !mountSd()) return failUpload(503, "SD card not available");
    std::string dir = server.arg("dir").c_str();
    std::string fin = ess::joinPath(dir, u.filename.c_str());
    if (fin.empty()) return failUpload(400, "invalid folder or file name");
    File d = SD.open(dir.c_str());
    bool dirOk = d && d.isDirectory(); if (d) d.close();
    if (!dirOk) return failUpload(404, "folder not found");
    if (SD.exists(fin.c_str())) return failUpload(409, "file exists (delete it first)");
    uint64_t fr = freeBytes();
    uint64_t hint = strtoull(server.arg("size").c_str(), nullptr, 10);
    if (!ess::fitsInFree(fr, hint, ESS_FREE_MARGIN)) return failUpload(507, "not enough free space");
    up.limit = fr > ESS_FREE_MARGIN ? fr - ESS_FREE_MARGIN : 0;
    if (!SD.exists(ess::kTmpDir)) SD.mkdir(ess::kTmpDir);
    for (int i = 0; i < 4 && up.tmpPath.isEmpty(); i++) {
      String t = String(ess::kTmpDir) + "/" + ess::tmpName(esp_random(), esp_random()).c_str();
      if (!SD.exists(t)) up.tmpPath = t;
    }
    if (up.tmpPath.isEmpty()) return failUpload(500, "temp name failed");
    up.file = SD.open(up.tmpPath, FILE_WRITE);
    if (!up.file) { up.tmpPath = ""; return failUpload(500, "cannot create temp file"); }
    up.finalPath = fin.c_str();
    up.active = true;
    Serial.printf("[up] start %s\n", up.finalPath.c_str());
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (!up.active) return;
    if (up.written + u.currentSize > up.limit) return failUpload(507, "not enough free space");
    if (up.file.write(u.buf, u.currentSize) != u.currentSize) return failUpload(500, "SD write failed");
    up.written += u.currentSize;
  } else if (u.status == UPLOAD_FILE_END) {
    if (!up.active) return;
    up.file.flush();
    size_t sz = up.file.size();
    up.file.close();
    if (sz != up.written) return failUpload(500, "size mismatch after write");
    if (SD.exists(up.finalPath)) return failUpload(409, "file appeared during upload");
    if (!SD.rename(up.tmpPath, up.finalPath)) return failUpload(500, "finalize (rename) failed");
    Serial.printf("[up] done %s %llu bytes\n", up.finalPath.c_str(), (unsigned long long)up.written);
    up.tmpPath = "";
    up.active = false;
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    failUpload(400, "upload interrupted");
  }
}

static void handleUploadDone() {
  if (up.active) failUpload(400, "upload incomplete");  // no END seen
  if (up.failed) { int c = up.code; String e = up.err; up = Upload(); return sendErr(c, e.c_str()); }
  if (up.finalPath.isEmpty()) return sendErr(400, "no file in request");
  String b = "{\"ok\":true,\"path\":\"" + String(ess::jsonEscape(up.finalPath.c_str()).c_str()) +
             "\",\"size\":" + String((unsigned long long)up.written) + "}";
  up = Upload();
  sendJson(200, b);
}

void setup() {
  Serial.begin(115200);
  delay(1500);  // give USB CDC time to enumerate
  Serial.println("\n[ess] Essentials Pilot 1 (provisional firmware)");
  if (mountSd()) cleanTmp();

  if (!ess::isStrongPassword(ESS_AP_PASSWORD)) {
    while (true) {  // refuse to run an open/weak AP
      Serial.println("[ess] REFUSING to start: ESS_AP_PASSWORD in config.h is weak or a placeholder (need 12-63 chars).");
      delay(5000);
    }
  }
  WiFi.mode(WIFI_AP);
  bool ok = WiFi.softAP(ESS_AP_SSID, ESS_AP_PASSWORD, ESS_AP_CHANNEL);
  Serial.printf("[wifi] AP %s %s, open http://%s/\n", ESS_AP_SSID, ok ? "up" : "FAILED",
                WiFi.softAPIP().toString().c_str());

  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", UI_HTML); });
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/list", HTTP_GET, handleList);
  server.on("/api/download", HTTP_GET, handleDownload);
  server.on("/api/mkdir", HTTP_POST, handleMkdir);
  server.on("/api/delete", HTTP_POST, handleDelete);
  server.on("/api/upload", HTTP_POST, handleUploadDone, handleUploadData);
  server.onNotFound([] { sendErr(404, "not found"); });
  server.begin();
}

void loop() {
  server.handleClient();
  delay(1);
}
