// Pure logic (no Arduino deps) so it can be unit-tested on the host.
#pragma once
#include <string>
#include <cstdint>

namespace ess {
constexpr size_t kMaxNameLen = 100;   // bytes, conservative vs FAT LFN 255
constexpr size_t kMaxPathLen = 240;
constexpr int kMaxDepth = 8;
constexpr const char* kTmpDir = "/.ess-tmp";

// Single file/folder name: rejects "", ".", "..", leading dot, leading/trailing
// space or trailing dot, control chars, / \ : * ? " < > |, Windows reserved names.
bool isValidName(const std::string& name);
// Absolute path "/a/b". "/" is valid (root). Every segment must pass isValidName.
bool isValidPath(const std::string& path);
// Joins a valid dir and a valid name. Returns "" if result is invalid.
std::string joinPath(const std::string& dir, const std::string& name);
std::string parentOf(const std::string& path);
std::string jsonEscape(const std::string& s);
// Content-Disposition value with ASCII fallback + RFC 5987 UTF-8 name.
std::string contentDisposition(const std::string& name);
// True if password is acceptable for the AP.
bool isStrongPassword(const std::string& pw);
// True if writing `incoming` bytes still leaves `margin` free.
bool fitsInFree(uint64_t freeBytes, uint64_t incoming, uint64_t margin);
// Hex string from bytes (for random temp names).
std::string tmpName(uint32_t a, uint32_t b);
}
