#include "VieNeu.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unistd.h>
#include <sys/resource.h>
// vào: thư mục mẫu, tệp giọng (spk + codes dạng chữ), tệp việc. Mỗi dòng việc: "ids|c|say<TAB>chữ<TAB>tệp ra<TAB>tốc độ"
static int cur() { std::ifstream f("/proc/self/statm"); long a, b; f >> a >> b; return (int)(b * sysconf(_SC_PAGESIZE) / 1048576); }
int main(int c, char **v) {
    char e[400] = "";
    if (c == 7) { // mau: thu muc, tep f32, sr, trim, loc, tep ra
        std::ifstream f(v[2], std::ios::binary); std::vector<char> b((std::istreambuf_iterator<char>(f)), {}); std::vector<float> s(192); std::vector<int32_t> k(200 * 16); auto t = std::chrono::steady_clock::now(); int n = vn_clone(v[1], (float *)b.data(), b.size() / 4, atoi(v[3]), atoi(v[4]), atoi(v[5]), s.data(), k.data(), 200, e, 400); { std::ifstream q("/proc/self/status"); std::string l; while (std::getline(q, l)) if (l.rfind("VmHWM", 0) == 0) printf("DINH %s\n", l.c_str()); } struct rusage u; getrusage(RUSAGE_SELF, &u); printf("LAY GIONG %d khung %.2f giay RSS %ld %s\n", n, std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(), u.ru_maxrss / 1024, e); if (n < 0) return 1;
        std::ofstream o(v[6]); o.precision(9); for (float x : s) o << x << " "; o << "\n" << n << "\n"; for (int i = 0; i < n * 16; i++) o << k[i] << " "; return 0; } auto t0 = std::chrono::steady_clock::now(); auto el = [&] { double d = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); t0 = std::chrono::steady_clock::now(); return d; };
    void *h = vn_open(v[1], 2, e, 400); if (!h) { printf("LOI mo: %s\n", e); return 1; } printf("MO %.2f hien %d MB\n", el(), cur());
    std::ifstream f(v[2]); std::vector<float> s(192); for (auto &x : s) f >> x; int n; f >> n; std::vector<int32_t> k(n * 16); for (auto &x : k) f >> x;
    std::ifstream g(v[3]); std::string l; while (std::getline(g, l)) { std::stringstream q(l); std::string op, t, o, sp; getline(q, op, '\t'); getline(q, t, '\t'); getline(q, o, '\t'); getline(q, sp, '\t'); std::vector<int32_t> r(8000); el();
        if (op == "ids" || op == "c") { int m = op == "ids" ? vn_ids(h, t.c_str(), r.data(), 8000) : vn_codes(h, t.c_str(), s.data(), k.data(), n, r.data(), 8000); std::ofstream w(o); for (int i = 0; i < m; i++) w << r[i] << " "; printf("%s %d %.2f\n", op.c_str(), m, el()); }
        else { float *p; long m = (long)vn_say(h, t.c_str(), s.data(), k.data(), n, sp.empty() ? 1 : atof(sp.c_str()), 0.8f, 7, &p, e, 400); double d = el(); if (m < 0) { printf("LOI %s\n", e); continue; } std::ofstream(o, std::ios::binary).write((char *)p, m * 4); free(p); printf("say giay %.2f mat %.2f RTF %.2f hien %d MB\n", m / 48000., d, d / (m / 48000.), cur()); } }
    struct rusage u; getrusage(RUSAGE_SELF, &u); printf("RSS %ld MB\n", u.ru_maxrss / 1024); vn_close(h); return 0;
}
