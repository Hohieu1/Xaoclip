#include "VieNeu.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <thread>
#include <vector>
#include <sys/resource.h>
// mau giong cau loi(0 cu, 2 moi) so_cau_song_song lap
static double nay() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static double cpu() { rusage u; getrusage(RUSAGE_SELF, &u); return u.ru_utime.tv_sec + u.ru_utime.tv_usec / 1e6 + u.ru_stime.tv_sec + u.ru_stime.tv_usec / 1e6; }
int main(int c, char **v) { (void)c; char e[400]; double t0 = nay(); void *h = vn_open(v[1], atoi(v[4]), e, 400); if (!h) { puts(e); return 1; } double mo = nay() - t0; std::ifstream f(v[2]); std::vector<float> s(192); for (auto &x : s) f >> x; int n; f >> n; std::vector<int32_t> k(n * 16); for (auto &x : k) f >> x; std::vector<std::string> L; std::ifstream g(v[3]); std::string l; while (std::getline(g, l)) if (!l.empty()) L.push_back(l); int lap = c > 6 ? atoi(v[6]) : 1; size_t m0 = L.size(); for (int i = 1; i < lap; i++) for (size_t j = 0; j < m0; j++) L.push_back(L[j]);
    float *q; if (vn_say(h, "Chào cả nhà.", s.data(), k.data(), n, 1, .8f, 1, &q, e, 400) > 0) free(q); int64_t a0[8], a1[8]; vn_stat(h, a0, 8);
    double c0 = cpu(); t0 = nay(); std::atomic<int> i{0}; std::atomic<long> tong{0}; std::vector<std::thread> T; double dau = 0; for (int w = 0; w < atoi(v[5]); w++) T.emplace_back([&] { int j; while ((j = i++) < (int)L.size()) { float *p; char er[400]; long m = (long)vn_say(h, L[j].c_str(), s.data(), k.data(), n, 1, .8f, 7 + j, &p, er, 400); if (j == 0) dau = nay() - t0; if (m > 0) { tong += m; free(p); } else printf("LOI %s\n", er); } }); for (auto &t : T) t.join();
    double d = nay() - t0, a = tong / 48000.; vn_stat(h, a1, 8); for (int i = 2; i < 8; i++) a1[i] -= a0[i]; rusage u; getrusage(RUSAGE_SELF, &u); printf("TOC loi %s song song %s cau %zu tieng %.1f mat %.2f RTF %.4f | cpu/tieng %.3f | cau dau %.2f mo %.2f | chip %d khung %lld moi khung us: mo dau %.0f than %.0f am %.0f song %.0f | bo nho dinh %ld %s\n", v[4], v[5], L.size(), a, d, d / a, (cpu() - c0) / a, dau, mo, (int)a1[1], (long long)a1[2], a1[2] ? (double)a1[3] / a1[2] : 0, a1[2] ? (double)a1[4] / a1[2] : 0, a1[2] ? (double)a1[5] / a1[2] : 0, a1[2] ? (double)a1[6] / a1[2] : 0, u.ru_maxrss / 1024, vn_vibo(h)); vn_close(h); }
