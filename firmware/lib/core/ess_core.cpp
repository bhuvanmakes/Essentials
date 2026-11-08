#include "ess_core.h"
#include <cctype>
#include <cstdio>

namespace ess {

static std::string upper(const std::string& s) {
  std::string r(s);
  for (auto& c : r) c = (char)toupper((unsigned char)c);
  return r;
}

bool isValidName(const std::string& n) {
  if (n.empty() || n.size() > kMaxNameLen) return false;
  if (n[0] == '.' || n[0] == ' ') return false;  // also blocks "." ".." and hidden/tmp
  char last = n.back();
  if (last == ' ' || last == '.') return false;
  for (unsigned char c : n) {
    if (c < 0x20 || c == 0x7f) return false;
    switch (c) {
      case '/': case '\\': case ':': case '*': case '?':
      case '"': case '<': case '>': case '|': return false;
    }
  }
  std::string base = upper(n.substr(0, n.find('.')));
  static const char* reserved[] = {"CON", "PRN", "AUX", "NUL"};
  for (auto r : reserved) if (base == r) return false;
  if (base.size() == 4 && (base.compare(0, 3, "COM") == 0 || base.compare(0, 3, "LPT") == 0) &&
      base[3] >= '0' && base[3] <= '9') return false;
  return true;
}

bool isValidPath(const std::string& p) {
  if (p.empty() || p[0] != '/' || p.size() > kMaxPathLen) return false;
  if (p == "/") return true;
  if (p.back() == '/') return false;
  int depth = 0;
  size_t start = 1;
  while (start <= p.size()) {
    size_t end = p.find('/', start);
    if (end == std::string::npos) end = p.size();
    if (!isValidName(p.substr(start, end - start))) return false;
    if (++depth > kMaxDepth) return false;
    start = end + 1;
  }
  return true;
}

std::string joinPath(const std::string& dir, const std::string& name) {
  if (!isValidPath(dir) || !isValidName(name)) return "";
  std::string r = (dir == "/") ? "/" + name : dir + "/" + name;
  return isValidPath(r) ? r : "";
}

std::string parentOf(const std::string& p) {
  size_t i = p.rfind('/');
  if (i == std::string::npos || i == 0) return "/";
  return p.substr(0, i);
}

std::string jsonEscape(const std::string& s) {
  std::string o;
  o.reserve(s.size() + 8);
  for (unsigned char c : s) {
    switch (c) {
      case '"': o += "\\\""; break;
      case '\\': o += "\\\\"; break;
      case '<': o += "\\u003c"; break;  // safe even if embedded in HTML
      case '>': o += "\\u003e"; break;
      case '&': o += "\\u0026"; break;
      default:
        if (c < 0x20 || c == 0x7f) {
          char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b;
        } else o += (char)c;
    }
  }
  return o;
}

std::string contentDisposition(const std::string& name) {
  std::string ascii, enc;
  static const char* hex = "0123456789ABCDEF";
  for (unsigned char c : name) {
    ascii += (c >= 0x20 && c < 0x7f && c != '"' && c != '\\' && c != ';' && c != '%') ? (char)c : '_';
    if (isalnum(c) || c == '.' || c == '-' || c == '_' || c == '~') enc += (char)c;
    else { enc += '%'; enc += hex[c >> 4]; enc += hex[c & 15]; }
  }
  return "attachment; filename=\"" + ascii + "\"; filename*=UTF-8''" + enc;
}

bool isStrongPassword(const std::string& pw) {
  if (pw.size() < 12 || pw.size() > 63) return false;  // WPA2 limit 63
  if (upper(pw).find("CHANGE_ME") != std::string::npos) return false;
  if (upper(pw).find("PASSWORD") != std::string::npos) return false;
  bool allSame = true;
  for (char c : pw) if (c != pw[0]) allSame = false;
  return !allSame;
}

bool fitsInFree(uint64_t freeBytes, uint64_t incoming, uint64_t margin) {
  return freeBytes >= margin && incoming <= freeBytes - margin;
}

std::string tmpName(uint32_t a, uint32_t b) {
  char buf[32];
  snprintf(buf, sizeof buf, "%08lx%08lx.part", (unsigned long)a, (unsigned long)b);
  return buf;
}
}  // namespace ess
