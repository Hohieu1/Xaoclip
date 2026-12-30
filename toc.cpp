#include "VieNeu.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <thread>
#include <vector>
#ifndef CU
extern "C" void vn_tg();
#endif
// mau giong cau so_luong_ORT so_cau_song_song
int main(int c, char **v) { (void)c; char e[400]; void *h = vn_open(v[1], atoi(v[4]), e, 400); if (!h) { puts(e); return 1; } std::ifstream f(v[2]); std::vector<float> s(192); for (auto &x : s) f >> x; int n; f >> n; std::vector<int32_t> k(n * 16); for (auto &x : k) f >> x; std::vector<std::string> L; std::ifstream g(v[3]); std::string l; while (std::getline(g, l)) L.push_back(l);
    float *q; char e0[400]; if (vn_say(h, "Chào cả nhà.", s.data(), k.data(), n, 1, .8f, 1, &q, e0, 400) > 0) free(q);
#ifndef CU
    vn_tg();
#endif
    auto t0 = std::chrono::steady_clock::now(); std::atomic<int> i{0}; std::atomic<long> tong{0}; std::vector<std::thread> T; for (int w = 0; w < atoi(v[5]); w++) T.emplace_back([&] { int j; while ((j = i++) < (int)L.size()) { float *p; char er[400]; long m = (long)vn_say(h, L[j].c_str(), s.data(), k.data(), n, 1, .8f, 7 + j, &p, er, 400); if (m > 0) { tong += m; free(p); } else printf("LOI %s\n", er); } }); for (auto &t : T) t.join();
    double d = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), a = tong / 48000.; std::string hw; std::ifstream st("/proc/self/status"); while (std::getline(st, l)) if (l.rfind("VmHWM", 0) == 0) hw = l; printf("TOC luong %s song song %s mau %d tieng %.1f mat %.1f RTF %.3f %s\n", v[4], v[5], n, a, d, d / a, hw.c_str());
#ifndef CU
    vn_tg();
#endif
    vn_close(h); }
