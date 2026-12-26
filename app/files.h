#pragma once
#include <windows.h>
#include <string>
#include <vector>
namespace files {
struct Picked { std::wstring path; bool cancelled = false, failed = false; };
inline Picked choose(HWND, bool) { Picked p; p.failed = true; return p; }
inline int count(const std::wstring&, bool) { return 0; }
inline bool open(const std::wstring&) { return false; }
class Pdf { public: bool open(const std::wstring&) { return false; } int pages() const { return 0; } bool picture(int, UINT, std::vector<BYTE>&, UINT&, UINT&) { return false; } };
}
