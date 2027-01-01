// Lõi tính riêng cho giọng VieNeu-TTS v3 Turbo: đọc thẳng trọng số trong tệp ONNX của tác giả (Apache 2.0) rồi tự nhân ma trận,
// không qua ONNX Runtime. Nhanh hơn nhờ ba việc: nhân số 8 bit bằng lệnh có sẵn của chip, nhiều câu đi chung một lượt qua trọng số,
// và không cấp phát hay chép lại bộ nhớ đệm ở mỗi bước. Trọng số và cách tính giữ nguyên như mẫu gốc.
#ifndef VNLOI_H
#define VNLOI_H
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <pthread.h>
#include <sys/sysctl.h>
// phép nhân ma trận số thực của Accelerate (khai báo tay để khỏi kéo theo các tên trùng của hệ thống)
extern "C" void cblas_sgemm(int order, int ta, int tb, int m, int n, int k, float al, const float *a, int la, const float *b, int lb, float be, float *c, int lc);
#elif defined(__linux__) && defined(__aarch64__)
#include <sys/auxv.h>
#endif
#if defined(__aarch64__)
#include <arm_neon.h>
#elif defined(__x86_64__)
#include <immintrin.h>
#endif

namespace vnl {
using std::string; using std::vector;
typedef std::runtime_error Hong;
enum { H = 768, NQ = 16, VA = 1024, VT = 419, LL = 12, FF = 3072, AF = 2048, HD = 64, AH = 96, AS = 17 };

// ---- số học 4 số một lượt, viết bằng kiểu véc tơ của trình biên dịch nên chạy được cả trên máy thử
typedef float v4 __attribute__((vector_size(16)));
typedef int32_t i4 __attribute__((vector_size(16)));
inline v4 ld(const float *p) { v4 v; memcpy(&v, p, 16); return v; }
inline void st(float *p, v4 v) { memcpy(p, &v, 16); }
inline v4 deu(float x) { v4 v = { x, x, x, x }; return v; }
inline float cong(v4 a) {
#if defined(__aarch64__)
    return vaddvq_f32((float32x4_t)a);
#else
    return a[0] + a[1] + a[2] + a[3];
#endif
}
inline v4 kep(v4 x, float a, float b) {
#if defined(__aarch64__)
    return (v4)vminq_f32(vmaxq_f32((float32x4_t)x, vdupq_n_f32(a)), vdupq_n_f32(b));
#else
    for (int i = 0; i < 4; i++) x[i] = x[i] < a ? a : x[i] > b ? b : x[i]; return x;
#endif
}
#if defined(__aarch64__)
inline v4 nho(v4 a, v4 b) { return (v4)vminq_f32((float32x4_t)a, (float32x4_t)b); }
inline v4 lon(v4 a, v4 b) { return (v4)vmaxq_f32((float32x4_t)a, (float32x4_t)b); }
#else
inline v4 nho(v4 a, v4 b) { for (int i = 0; i < 4; i++) a[i] = std::min(a[i], b[i]); return a; }
inline v4 lon(v4 a, v4 b) { for (int i = 0; i < 4; i++) a[i] = std::max(a[i], b[i]); return a; }
#endif
inline v4 mu(v4 x) { // e mũ x
    x = kep(x, -87.f, 88.f); v4 t = x * 1.44269504088896341f + 12582912.f; i4 n = (i4)t - 0x4B400000; t = t - 12582912.f; v4 r = x - t * 0.693359375f; r = r + t * 2.12194440e-4f;
    v4 p = r * 1.9875691500e-4f + 1.3981999507e-3f; p = p * r + 8.3334519073e-3f; p = p * r + 4.1665795894e-2f; p = p * r + 1.6666665459e-1f; p = p * r + 5.0000001201e-1f; v4 r2 = r * r; v4 y = p * r2 + r; y = y + 1.f; i4 e = (n + 127) << 23; v4 z; memcpy(&z, &e, 16); return y * z;
}
inline float tich(const float *a, const float *b, int n) { // nhân cộng dồn hai dãy
    v4 p = deu(0), q = p, r = p, t = p; int i = 0; if (n >= 128) { v4 e = p, f = p, g = p, h = p; for (; i + 32 <= n; i += 32) { p = p + ld(a + i) * ld(b + i); q = q + ld(a + i + 4) * ld(b + i + 4); r = r + ld(a + i + 8) * ld(b + i + 8); t = t + ld(a + i + 12) * ld(b + i + 12); e = e + ld(a + i + 16) * ld(b + i + 16); f = f + ld(a + i + 20) * ld(b + i + 20); g = g + ld(a + i + 24) * ld(b + i + 24); h = h + ld(a + i + 28) * ld(b + i + 28); } p = p + e; q = q + f; r = r + g; t = t + h; }
    for (; i + 16 <= n; i += 16) { p = p + ld(a + i) * ld(b + i); q = q + ld(a + i + 4) * ld(b + i + 4); r = r + ld(a + i + 8) * ld(b + i + 8); t = t + ld(a + i + 12) * ld(b + i + 12); } float s = cong((p + q) + (r + t)); for (; i < n; i++) s += a[i] * b[i]; return s;
}
inline void chuan(const float *x, const float *w, float *y, int n) { float k = 1.f / sqrtf(tich(x, x, n) / n + 1e-6f); for (int i = 0; i < n; i += 4) st(y + i, ld(x + i) * k * ld(w + i)); } // RMSNorm, n chia hết cho 4
inline void mem(float *p, int n) { // softmax tại chỗ
    float m = -1e30f; for (int i = 0; i < n; i++) m = std::max(m, p[i]); v4 s = deu(0); int i = 0; for (; i + 4 <= n; i += 4) { v4 e = mu(ld(p + i) - m); st(p + i, e); s = s + e; } float z = cong(s); for (; i < n; i++) z += p[i] = expf(p[i] - m); z = 1 / z; for (i = 0; i + 4 <= n; i += 4) st(p + i, ld(p + i) * z); for (; i < n; i++) p[i] *= z;
}

// ---- nhân ma trận 8 bit. Khối 16 đầu ra, xếp theo cụm 8 đầu vào: [cụm][8 cặp đầu ra][2 đầu ra x 8 đầu vào]
inline int doichip() { // 0 thường, 1 có lệnh dot, 2 có thêm lệnh nhân ma trận i8mm
#if defined(__aarch64__) && defined(__APPLE__)
    auto co = [](const char *k) { int v = 0; size_t n = sizeof v; return sysctlbyname(k, &v, &n, nullptr, 0) == 0 && v; }; return co("hw.optional.arm.FEAT_I8MM") && co("hw.optional.arm.FEAT_DotProd") ? 2 : co("hw.optional.arm.FEAT_DotProd") ? 1 : 0;
#elif defined(__aarch64__) && defined(__linux__)
    return getauxval(AT_HWCAP) & (1ul << 20) ? getauxval(AT_HWCAP2) & (1ul << 13) ? 2 : 1 : 0;
#elif defined(__x86_64__)
    return __builtin_cpu_supports("avx2") ? 1 : 0; // chỉ dùng cho iPhone giả lập trên máy Intel
#else
    return 0;
#endif
}
inline std::atomic<int> &chip() { static std::atomic<int> c{ doichip() }; return c; }
#if defined(__aarch64__)
#if defined(__clang__)
#define VN_DOT __attribute__((target("dotprod")))
#define VN_MM __attribute__((target("i8mm,dotprod")))
#else
#define VN_DOT __attribute__((target("+dotprod")))
#define VN_MM __attribute__((target("+i8mm+dotprod")))
#endif
#define VN_X8(F) F(0) F(1) F(2) F(3) F(4) F(5) F(6) F(7)
VN_DOT inline void k1(const int8_t *w, const int8_t *x, int ni, int32_t *o) { // 1 hàng
#define F(p) int32x4_t a##p = vdupq_n_s32(0);
    VN_X8(F)
#undef F
    for (int g = 0; g < ni; g += 8, w += 128) { int8x16_t v = vreinterpretq_s8_s64(vld1q_dup_s64((const int64_t *)(x + g)));
#define F(p) a##p = vdotq_s32(a##p, vld1q_s8(w + 16 * p), v);
        VN_X8(F)
#undef F
    }
    vst1q_s32(o, vpaddq_s32(a0, a1)); vst1q_s32(o + 4, vpaddq_s32(a2, a3)); vst1q_s32(o + 8, vpaddq_s32(a4, a5)); vst1q_s32(o + 12, vpaddq_s32(a6, a7));
}
VN_DOT inline void k4(const int8_t *w0, const int8_t *x, int ni, int32_t *o) { // 4 hàng, mỗi lượt nửa khối
    for (int h = 0; h < 2; h++) { const int8_t *w = w0 + 64 * h;
#define F(r) int32x4_t a##r = vdupq_n_s32(0), b##r = a##r, c##r = a##r, d##r = a##r; const int8_t *x##r = x + (size_t)r * ni;
        F(0) F(1) F(2) F(3)
#undef F
        for (int g = 0; g < ni; g += 8, w += 128) { int8x16_t p = vld1q_s8(w), q = vld1q_s8(w + 16), s = vld1q_s8(w + 32), t = vld1q_s8(w + 48);
#define F(r) { int8x16_t v = vreinterpretq_s8_s64(vld1q_dup_s64((const int64_t *)(x##r + g))); a##r = vdotq_s32(a##r, p, v); b##r = vdotq_s32(b##r, q, v); c##r = vdotq_s32(c##r, s, v); d##r = vdotq_s32(d##r, t, v); }
            F(0) F(1) F(2) F(3)
#undef F
        }
#define F(r) vst1q_s32(o + 16 * r + 8 * h, vpaddq_s32(a##r, b##r)); vst1q_s32(o + 16 * r + 8 * h + 4, vpaddq_s32(c##r, d##r));
        F(0) F(1) F(2) F(3)
#undef F
    }
}
VN_MM inline void k4m(const int8_t *w, const int8_t *x, int ni, int32_t *o) { // 4 hàng đã đan cặp: [cụm][hàng 0, 1][hàng 2, 3]
#define F(p) int32x4_t a##p = vdupq_n_s32(0), b##p = a##p;
    VN_X8(F)
#undef F
    for (int g = 0; g < ni; g += 8, w += 128, x += 32) { int8x16_t u = vld1q_s8(x), v = vld1q_s8(x + 16);
#define F(p) { int8x16_t z = vld1q_s8(w + 16 * p); a##p = vmmlaq_s32(a##p, u, z); b##p = vmmlaq_s32(b##p, v, z); }
        VN_X8(F)
#undef F
    }
#define F(k, p, q) vst1q_s32(o + 4 * k, vcombine_s32(vget_low_s32(a##p), vget_low_s32(a##q))); vst1q_s32(o + 16 + 4 * k, vcombine_s32(vget_high_s32(a##p), vget_high_s32(a##q))); vst1q_s32(o + 32 + 4 * k, vcombine_s32(vget_low_s32(b##p), vget_low_s32(b##q))); vst1q_s32(o + 48 + 4 * k, vcombine_s32(vget_high_s32(b##p), vget_high_s32(b##q)));
    F(0, 0, 1) F(1, 2, 3) F(2, 4, 5) F(3, 6, 7)
#undef F
}
inline void k1n(const int8_t *w, const int8_t *x, int ni, int32_t *o) { // chip đời cũ không có lệnh dot
    int32x4_t a[16]; for (auto &v : a) v = vdupq_n_s32(0); for (int g = 0; g < ni; g += 8) { int8x8_t v = vld1_s8(x + g); for (int p = 0; p < 16; p++, w += 8) a[p] = vpadalq_s16(a[p], vmull_s8(vld1_s8(w), v)); } for (int p = 0; p < 16; p++) o[p] = vaddvq_s32(a[p]);
}
#else
#if defined(__x86_64__)
__attribute__((target("avx2"))) inline void k1x(const int8_t *w, const int8_t *x, int ni, int32_t *o) {
    __m256i a[4], m1 = _mm256_set1_epi16(1); for (auto &v : a) v = _mm256_setzero_si256(); for (int g = 0; g < ni; g += 8, w += 128) { int64_t t; memcpy(&t, x + g, 8); __m256i v = _mm256_set1_epi64x(t), u = _mm256_abs_epi8(v); for (int p = 0; p < 4; p++) a[p] = _mm256_add_epi32(a[p], _mm256_madd_epi16(_mm256_maddubs_epi16(u, _mm256_sign_epi8(_mm256_loadu_si256((const __m256i *)(w + 32 * p)), v)), m1)); }
    for (int p = 0; p < 4; p++) { alignas(32) int32_t t[8]; _mm256_store_si256((__m256i *)t, a[p]); for (int i = 0; i < 4; i++) o[p * 4 + i] = t[2 * i] + t[2 * i + 1]; }
}
#endif
inline void k1n(const int8_t *w, const int8_t *x, int ni, int32_t *o) { for (int p = 0; p < 16; p++) o[p] = 0; for (int g = 0; g < ni; g += 8) for (int p = 0; p < 16; p++, w += 8) for (int i = 0; i < 8; i++) o[p] += (int)w[i] * x[g + i]; }
#endif
struct Qm { // ma trận 8 bit: ni đầu vào, no đầu ra, mỗi đầu ra một thang
    int ni = 0, no = 0; vector<int8_t> w; vector<float> s;
    template <class F> void xep(int i, int o, F lay) { // lay(đầu vào, đầu ra)
        if (i % 8 || o % 8) throw Hong("co ma tran la"); ni = i; no = o; int b = (no + 15) / 16; w.assign((size_t)b * 16 * ni, 0); s.assign((size_t)b * 16, 0.f);
        for (int k = 0; k < b; k++) { int8_t *p = w.data() + (size_t)k * 16 * ni; for (int g = 0; g < ni; g += 8) for (int o1 = 0; o1 < 16; o1++, p += 8) if (k * 16 + o1 < no) for (int q = 0; q < 8; q++) p[q] = lay(g + q, k * 16 + o1); }
    }
};
struct Vao { // các hàng đầu vào đã đổi sang 8 bit, mỗi hàng một thang
    int n = 0, ni = 0; vector<int8_t> q, x; vector<float> s;
    void nap(const float *X, int n_, int ni_, int buoc = 0) {
        n = n_; ni = ni_; if (!buoc) buoc = ni; if (q.size() < (size_t)n * ni) q.resize((size_t)n * ni); if ((int)s.size() < n) s.resize(n); const int c = chip();
        for (int r = 0; r < n; r++) { const float *a = X + (size_t)r * buoc; int8_t *o = q.data() + (size_t)r * ni; float m = 0;
#if defined(__aarch64__)
            float32x4_t v = vdupq_n_f32(0), u = v; for (int i = 0; i < ni; i += 8) { v = vmaxq_f32(v, vabsq_f32(vld1q_f32(a + i))); u = vmaxq_f32(u, vabsq_f32(vld1q_f32(a + i + 4))); } m = vmaxvq_f32(vmaxq_f32(v, u)); if (!(m > 1e-20f) || !(m < 1e30f)) { if (m != m || m >= 1e30f) throw Hong("so bi tran"); memset(o, 0, ni); s[r] = 0; continue; } s[r] = m / 127; float32x4_t k = vdupq_n_f32(127 / m);
            for (int i = 0; i < ni; i += 8) { int16x8_t z = vcombine_s16(vmovn_s32(vcvtnq_s32_f32(vmulq_f32(vld1q_f32(a + i), k))), vmovn_s32(vcvtnq_s32_f32(vmulq_f32(vld1q_f32(a + i + 4), k)))); vst1_s8(o + i, vqmovn_s16(z)); }
#else
            for (int i = 0; i < ni; i++) m = std::max(m, fabsf(a[i])); if (!(m > 1e-20f)) { memset(o, 0, ni); s[r] = 0; continue; } s[r] = m / 127; for (int i = 0; i < ni; i++) o[i] = (int8_t)lrintf(a[i] * (127 / m));
#endif
        }
        if (c == 2 && n > 1) { int b = (n + 2) / 4; if (x.size() < (size_t)b * 4 * ni) x.resize((size_t)b * 4 * ni); for (int k = 0; k < b; k++) { int8_t *p = x.data() + (size_t)k * 4 * ni; for (int g = 0; g < ni; g += 8) for (int r = 0; r < 4; r++, p += 8) { int i = k * 4 + r; if (i < n) memcpy(p, q.data() + (size_t)i * ni + g, 8); else memset(p, 0, 8); } } }
    }
};
inline void nhan(const Qm &m, const Vao &v, float *Y, int ldy = 0) { // Y [n][no] = v * m
    if (v.ni != m.ni) throw Hong("lech co ma tran"); const int n = v.n, ni = m.ni, no = m.no, c = chip(); if (!ldy) ldy = no; alignas(16) int32_t o[64];
    for (int b = 0; b < no; b += 16) { const int8_t *w = m.w.data() + (size_t)b * ni; const float *s = m.s.data() + b; const int k = std::min(16, no - b); auto ra = [&](int r, const int32_t *p) { float *y = Y + (size_t)r * ldy + b; const float z = v.s[r]; for (int i = 0; i < k; i += 4) { i4 q; memcpy(&q, p + i, 16); st(y + i, __builtin_convertvector(q, v4) * (ld(s + i) * z)); } }; int r = 0;
#if defined(__aarch64__)
        if (c == 2) for (; r + 1 < n; r += 4) { k4m(w, v.x.data() + (size_t)r * ni, ni, o); for (int i = 0; i < 4 && r + i < n; i++) ra(r + i, o + 16 * i); }
        else if (c == 1) for (; r + 4 <= n; r += 4) { k4(w, v.q.data() + (size_t)r * ni, ni, o); for (int i = 0; i < 4; i++) ra(r + i, o + 16 * i); }
        if (c) { for (; r < n; r++) { k1(w, v.q.data() + (size_t)r * ni, ni, o); ra(r, o); } continue; }
#elif defined(__x86_64__)
        if (c) { for (; r < n; r++) { k1x(w, v.q.data() + (size_t)r * ni, ni, o); ra(r, o); } continue; }
#endif
        for (; r < n; r++) { k1n(w, v.q.data() + (size_t)r * ni, ni, o); ra(r, o); } }
}
inline bool thuchip() { // thử lệnh nhanh với cách tính thường: lệch thì lùi về cách chậm hơn
    std::mt19937 g(7); const int ni = 64, no = 48, n = 7; vector<int8_t> W((size_t)ni * no); for (auto &x : W) x = (int8_t)((int)(g() % 255) - 127); vector<float> X((size_t)n * ni); for (auto &x : X) x = (float)((int)(g() % 2001) - 1000) / 300; Qm m; m.xep(ni, no, [&](int i, int o) { return W[(size_t)i * no + o]; }); for (auto &x : m.s) x = 0.01f;
    for (;;) { Vao v; v.nap(X.data(), n, ni); vector<float> Y((size_t)n * no); nhan(m, v, Y.data()); bool ok = true; for (int r = 0; r < n; r++) for (int o = 0; o < no; o++) { int s = 0; for (int i = 0; i < ni; i++) s += (int)v.q[(size_t)r * ni + i] * W[(size_t)i * no + o]; float d = s * (0.01f * v.s[r]); ok = ok && fabsf(d - Y[(size_t)r * no + o]) <= 1e-4f * std::max(1.f, fabsf(d)); } if (ok) return true; if (chip() == 0) return false; chip()--; }
}

// ---- nhân ma trận số thực: trên máy Apple dùng Accelerate
inline void gemm(bool tb, int m, int n, int k, float al, const float *A, int la, const float *B, int lb, float *C, int lc) { // C [m][n] = al * A [m][k] * B
#if defined(__APPLE__)
    cblas_sgemm(101, 111, tb ? 112 : 111, m, n, k, al, A, la, B, lb, 0, C, lc);
#else
    for (int i = 0; i < m; i++) { const float *a = A + (size_t)i * la; float *c = C + (size_t)i * lc; if (tb) { for (int j = 0; j < n; j++) c[j] = al * tich(a, B + (size_t)j * lb, k); continue; } memset(c, 0, (size_t)n * 4);
        for (int p = 0; p < k; p++) { const float *b = B + (size_t)p * lb; v4 z = deu(al * a[p]); int j = 0; for (; j + 4 <= n; j += 4) st(c + j, ld(c + j) + z * ld(b + j)); for (; j < n; j++) c[j] += al * a[p] * b[j]; } }
#endif
}

// ---- đọc tệp ONNX (protobuf) vừa đủ dùng
struct Anh { // tệp soi thẳng từ đĩa, không chiếm bộ nhớ riêng
    const uint8_t *p = nullptr; size_t n = 0; explicit Anh(const string &f) { int d = ::open(f.c_str(), O_RDONLY); if (d < 0) throw Hong("thieu tep " + f.substr(f.rfind('/') + 1)); struct stat s; if (fstat(d, &s) || s.st_size < 1) { ::close(d); throw Hong("tep hong"); } n = (size_t)s.st_size; void *q = mmap(nullptr, n, PROT_READ, MAP_PRIVATE, d, 0); ::close(d); if (q == MAP_FAILED) throw Hong("khong mo duoc tep"); p = (const uint8_t *)q; }
    ~Anh() { if (p) munmap((void *)p, n); } Anh(const Anh &) = delete; Anh &operator=(const Anh &) = delete;
};
struct Pb {
    const uint8_t *p, *e; int f = 0, w = 0; uint64_t v = 0; const uint8_t *b = nullptr; size_t n = 0; Pb(const uint8_t *a, size_t k) : p(a), e(a + k) {}
    static uint64_t so(const uint8_t *&p, const uint8_t *e) { uint64_t v = 0; for (int s = 0; s < 64; s += 7) { if (p >= e) throw Hong("tep mau hong"); uint8_t c = *p++; v |= (uint64_t)(c & 127) << s; if (c < 128) return v; } throw Hong("tep mau hong"); }
    bool next() { if (p >= e) return false; uint64_t t = so(p, e); f = (int)(t >> 3); w = (int)(t & 7); if (w == 0) v = so(p, e); else { n = w == 1 ? 8 : w == 5 ? 4 : w == 2 ? (size_t)so(p, e) : (size_t)-1; if (n > (size_t)(e - p)) throw Hong("tep mau hong"); b = p; p += n; } return true; }
    string str() const { return string((const char *)b, n); }
};
struct Ten { vector<int64_t> d; int ty = 0; const uint8_t *raw = nullptr; size_t rn = 0; vector<float> f; vector<int32_t> i; string tep; size_t tu = 0, dai = 0; size_t so() const { size_t k = 1; for (auto x : d) k *= (size_t)x; return k; } };
struct Nut { string op; vector<string> in, out; };
struct Onnx {
    std::mutex mk; Anh a; string dir; std::map<string, Ten> T; vector<Nut> N; std::map<string, std::shared_ptr<Anh>> &kho;
    Onnx(const string &d, const string &f, std::map<string, std::shared_ptr<Anh>> &k) : a(d + "/" + f), dir(d), kho(k) {
        Pb m(a.p, a.n); while (m.next()) if (m.f == 7 && m.w == 2) { Pb g(m.b, m.n); while (g.next()) { if (g.w != 2) continue; if (g.f == 5) { string nm; Ten t = ten(g.b, g.n, nm); T[nm] = std::move(t); } else if (g.f == 1) { Nut x; Pb q(g.b, g.n); const uint8_t *tb = nullptr; size_t tn = 0; while (q.next()) { if (q.w != 2) continue; if (q.f == 1) x.in.push_back(q.str()); else if (q.f == 2) x.out.push_back(q.str()); else if (q.f == 4) x.op = q.str(); else if (q.f == 5) { Pb z(q.b, q.n); while (z.next()) if (z.f == 5 && z.w == 2) { tb = z.b; tn = z.n; } } } if (x.op == "Constant" && tb && !x.out.empty()) { string nm; T[x.out[0]] = ten(tb, tn, nm); } N.push_back(std::move(x)); } } }
    }
    static Ten ten(const uint8_t *b, size_t n, string &nm) { Ten t; Pb p(b, n); while (p.next()) { if (p.f == 1) { if (p.w == 0) t.d.push_back((int64_t)p.v); else { const uint8_t *q = p.b, *e = q + p.n; while (q < e) t.d.push_back((int64_t)Pb::so(q, e)); } } else if (p.f == 2 && p.w == 0) t.ty = (int)p.v; else if (p.f == 4) { size_t k = p.n / 4, c = t.f.size(); t.f.resize(c + k); memcpy(t.f.data() + c, p.b, k * 4); } else if (p.f == 5) { if (p.w == 0) t.i.push_back((int32_t)p.v); else { const uint8_t *q = p.b, *e = q + p.n; while (q < e) t.i.push_back((int32_t)Pb::so(q, e)); } } else if (p.f == 8 && p.w == 2) nm = p.str(); else if (p.f == 9 && p.w == 2) { t.raw = p.b; t.rn = p.n; } else if (p.f == 13 && p.w == 2) { Pb q(p.b, p.n); string k, v; while (q.next()) if (q.w == 2) (q.f == 1 ? k : v) = q.str(); if (k == "location") t.tep = v; else if (k == "offset") t.tu = (size_t)strtoull(v.c_str(), nullptr, 10); else if (k == "length") t.dai = (size_t)strtoull(v.c_str(), nullptr, 10); } } return t; }
    const Ten &get(const string &k, vector<int64_t> d, int ty) const { auto i = T.find(k); if (i == T.end()) throw Hong("mau thieu " + k); if (i->second.d != d || i->second.ty != ty) throw Hong("mau khac co " + k); return i->second; }
    const uint8_t *byte(const Ten &t, size_t n) { if (t.tep.empty()) { if (!t.raw || t.rn != n) throw Hong("mau thieu so"); return t.raw; } if (t.tep.find('/') != string::npos) throw Hong("mau la"); std::shared_ptr<Anh> m; { std::lock_guard<std::mutex> k(mk); auto &z = kho[t.tep]; if (!z) z = std::make_shared<Anh>(dir + "/" + t.tep); m = z; } if (t.dai != n || t.tu > m->n || n > m->n - t.tu) throw Hong("tep du lieu thieu"); return m->p + t.tu; }
    vector<float> f32(const string &k, vector<int64_t> d) { const Ten &t = get(k, d, 1); size_t n = t.so(); if (t.f.size() == n && n) return t.f; vector<float> v(n); memcpy(v.data(), byte(t, n * 4), n * 4); return v; }
    const float *soi(const string &k, vector<int64_t> d, vector<vector<float>> &giu) { const Ten &t = get(k, d, 1); size_t n = t.so(); const uint8_t *p = t.f.size() == n ? (const uint8_t *)t.f.data() : byte(t, n * 4); if ((uintptr_t)p % 4 || t.tep.empty()) { giu.emplace_back(n); memcpy(giu.back().data(), p, n * 4); return giu.back().data(); } return (const float *)p; }
    void q8(const Nut &x, int ni, int no, Qm &m) { // trọng số, thang và điểm 0 của một phép MatMulInteger
        if (x.in.size() < 4) throw Hong("phep nhan la"); const string &w = x.in[1]; size_t z = w.rfind("_quantized"); if (z == string::npos) throw Hong("phep nhan la"); const Ten &t = get(w, { ni, no }, 3); const int8_t *p = (const int8_t *)byte(t, (size_t)ni * no); vector<float> s = f32(w.substr(0, z) + "_scale", { no });
        const Ten &o = get(x.in[3], { no }, 3); if (o.i.size() == (size_t)no) { for (int v : o.i) if (v) throw Hong("diem 0 la"); } else { const uint8_t *b = byte(o, (size_t)no); for (int i = 0; i < no; i++) if (b[i]) throw Hong("diem 0 la"); }
        m.xep(ni, no, [&](int i, int o) { return p[(size_t)i * no + o]; }); memcpy(m.s.data(), s.data(), (size_t)no * 4);
    }
};

struct Hist { std::unordered_map<int, int> c; std::deque<int> q; void add(int x) { c[x]++; q.push_back(x); if (q.size() > 64) { int o = q.front(); q.pop_front(); if (--c[o] <= 0) c.erase(o); } } };
struct Cau { // một câu đang đọc
    vector<float> x; int T = 0, mx = 0, cap = 0, t = 0; const float *an = nullptr; float temp = 0.8f; std::mt19937 rng; // vào: T hàng số, dấu giọng, số khung tối đa
    vector<float> kv, ak, av, h; vector<int32_t> ma; Hist hi[NQ]; int eos = 0; // đang chạy
    vector<float> w; string loi; bool xong = false, song = true; // ra: mã tiếng, sóng âm
    float *K(int l, int g) { return kv.data() + ((size_t)l * 8 + g) * cap * HD; } float *V(int l, int g) { return K(l, 4 + g); }
    void noi(int c2) { vector<float> m((size_t)LL * 8 * c2 * HD); for (int k = 0; k < LL * 8; k++) memcpy(m.data() + (size_t)k * c2 * HD, kv.data() + (size_t)k * cap * HD, (size_t)std::min(cap, c2) * HD * 4); kv.swap(m); cap = c2; }
};
struct Nhap { Vao v; vector<float> a, b, c, d, g, u, x; }; // giấy nháp, mỗi luồng một bộ
inline float *lay(vector<float> &v, size_t n) { if (v.size() < n) v.resize(n); return v.data(); }
enum { DO_MO, DO_THAN, DO_AM, DO_SONG, DO_N };

struct Bo {
    struct Lop { Qm q, k, v, o, ga, up, dn; const float *n1, *n2, *qn, *kn; };
    struct Khoi { const float *in, *out, *f1, *f2, *n1w, *n1b, *n2w, *n2b, *s1, *s2; };
    struct Tang { int dv, h, W, dr; const float *vao, *ra; vector<Khoi> L; }; // một tầng của bộ tạo sóng
    std::map<string, std::shared_ptr<Anh>> kho; vector<vector<float>> giu; vector<std::unique_ptr<Onnx>> tep; Lop L[LL]; const float *nf; Qm aq, ao, ag, au, ad; const float *an1, *an2, *anf, *aqn, *akn, *apos; Qm ae8[NQ]; const float *te, *ae; vector<float> cs, sn;
    const float *cb[NQ], *cw[NQ], *cbi[NQ], *ow, *obi; vector<Tang> tg;
    std::atomic<long long> gio[DO_N]; std::atomic<long long> khung{ 0 };
    struct Do { std::atomic<long long> &g; std::chrono::steady_clock::time_point a = std::chrono::steady_clock::now(); ~Do() { g += std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - a).count(); } };

    Bo(const string &d, const float *te_, const float *ae_) : te(te_), ae(ae_) {
        for (auto &x : gio) x = 0; if (!thuchip()) throw Hong("chip tinh sai"); giu.reserve(512); auto mo = [&](const char *f) { tep.emplace_back(new Onnx(d, f, kho)); return tep.back().get(); };
        vector<std::function<void()>> viec;
        { Onnx &o = *mo("vieneu_decode_step.onnx"); int co[LL] = { 0 }; static const struct { const char *n; int i, o, b; } B[7] = { { "q_proj", H, H, 0 }, { "k_proj", H, 256, 1 }, { "v_proj", H, 256, 2 }, { "o_proj", H, H, 3 }, { "gate_proj", H, FF, 4 }, { "up_proj", H, FF, 5 }, { "down_proj", FF, H, 6 } };
            for (auto &x : o.N) if (x.op == "MatMulInteger") { const string &s = x.out.at(0); bool thay = false; for (auto &b : B) { size_t p = s.find(b.n); if (p == string::npos) continue; p += strlen(b.n); int l = s[p] == '_' ? atoi(s.c_str() + p + 1) : 0; if (l < 0 || l >= LL || (co[l] >> b.b & 1)) throw Hong("lop la " + s); co[l] |= 1 << b.b; Lop &z = L[l]; Qm *m[7] = { &z.q, &z.k, &z.v, &z.o, &z.ga, &z.up, &z.dn }; const Nut *nx = &x; Qm *mm = m[b.b]; int bi = b.i, bo = b.o; Onnx *op = &o; viec.push_back([op, nx, bi, bo, mm] { op->q8(*nx, bi, bo, *mm); }); thay = true; break; } if (!thay) throw Hong("phep la " + s); }
            for (int l = 0; l < LL; l++) { if (co[l] != 127) throw Hong("thieu lop"); string p = "c.layers." + std::to_string(l) + "."; L[l].n1 = o.soi(p + "input_layernorm.weight", { H }, giu); L[l].n2 = o.soi(p + "post_attention_layernorm.weight", { H }, giu); L[l].qn = o.soi(p + "self_attn.q_norm.weight", { HD }, giu); L[l].kn = o.soi(p + "self_attn.k_norm.weight", { HD }, giu); } nf = o.soi("c.norm.weight", { H }, giu); }
        { Onnx &o = *mo("vieneu_acoustic_cached.onnx"); int co = 0; static const struct { const char *n; int i, o; } B[5] = { { "/qkv/", H, 3 * H }, { "/o_proj/", H, H }, { "/ff_gate/", H, AF }, { "/ff_up/", H, AF }, { "/ff_down/", AF, H } }; Qm *m[5] = { &aq, &ao, &ag, &au, &ad };
            for (auto &x : o.N) if (x.op == "MatMulInteger") for (int k = 0; k < 5; k++) if (x.out.at(0).find(B[k].n) != string::npos) { if (co >> k & 1) throw Hong("lop am la"); co |= 1 << k; const Nut *nx = &x; Qm *mm = m[k]; int bi = B[k].i, bo = B[k].o; Onnx *op = &o; viec.push_back([op, nx, bi, bo, mm] { op->q8(*nx, bi, bo, *mm); }); } if (co != 31) throw Hong("thieu lop am");
            an1 = o.soi("c.layers.0.norm1.weight", { H }, giu); an2 = o.soi("c.layers.0.norm2.weight", { H }, giu); aqn = o.soi("c.layers.0.attn.q_norm.weight", { AH }, giu); akn = o.soi("c.layers.0.attn.k_norm.weight", { AH }, giu); anf = o.soi("c.final_norm.weight", { H }, giu); apos = nullptr; for (auto &x : o.N) if (x.op == "Gather" && !x.in.empty()) { auto i = o.T.find(x.in[0]); if (i != o.T.end() && i->second.d == vector<int64_t>({ AS, H }) && i->second.ty == 1) apos = o.soi(x.in[0], { AS, H }, giu); } if (!apos) throw Hong("thieu vi tri"); }
        for (int q = 0; q < NQ; q++) viec.push_back([this, q] { const float *E = ae + (size_t)q * VA * H; vector<float> s(VA); for (int c = 0; c < VA; c++) { float m = 0; for (int i = 0; i < H; i++) m = std::max(m, fabsf(E[(size_t)c * H + i])); s[c] = m / 127; } ae8[q].xep(H, VA, [&](int i, int c) { return s[c] > 0 ? (int8_t)lrintf(E[(size_t)c * H + i] / s[c]) : (int8_t)0; }); memcpy(ae8[q].s.data(), s.data(), VA * 4); });
        { std::atomic<size_t> i{ 0 }; string er; std::mutex mx; auto lam = [&] { size_t k; while ((k = i++) < viec.size()) try { viec[k](); } catch (const std::exception &e) { std::lock_guard<std::mutex> z(mx); er = e.what(); } }; vector<std::thread> t; for (int k = 0; k < 3; k++) t.emplace_back(lam); lam(); for (auto &x : t) x.join(); if (!er.empty()) throw Hong(er); }
        { Onnx &o = *mo("moss_audio_tokenizer_decode_step.onnx"); for (auto &x : cb) x = nullptr; ow = nullptr; for (auto &x : o.N) if (x.op == "Conv" && x.in.size() == 3) { size_t p = x.in[2].find("quantizers."); if (p != string::npos) { int q = atoi(x.in[2].c_str() + p + 11); if (q < 0 || q >= NQ) throw Hong("bo ma la"); cw[q] = o.soi(x.in[1], { 512, 8, 1 }, giu); cbi[q] = o.soi(x.in[2], { 512 }, giu); cb[q] = o.soi("model.quantizer.quantizers." + std::to_string(q) + ".codebook.weight", { 1024, 8 }, giu); } else { ow = o.soi(x.in[1], { 768, 512, 1 }, giu); obi = o.soi(x.in[2], { 768 }, giu); } } for (auto x : cb) if (!x) throw Hong("thieu bo ma"); if (!ow) throw Hong("thieu bo ma");
            vector<string> M; for (auto &x : o.N) if (x.op == "MatMul" && x.in.size() == 2 && o.T.count(x.in[1])) M.push_back(x.in[1]); size_t k = 0; auto lay1 = [&](int a, int b) { if (k >= M.size()) throw Hong("thieu tang song"); return o.soi(M[k++], { a, b }, giu); };
            static const int C[4][6] = { { 192, 4, 500, 768, 4, 1 }, { 384, 2, 800, 768, 2, 3 }, { 384, 2, 1200, 768, 2, 5 }, { 384, 2, 1600, 240, 4, 7 } }; for (auto &c : C) { Tang t; t.dv = c[0]; t.h = c[1]; t.W = c[2]; t.dr = c[3]; t.vao = lay1(c[0], 256); for (int l = 0; l < c[4]; l++) { Khoi z; z.in = lay1(256, 768); z.out = lay1(256, 256); z.f1 = lay1(256, 1024); z.f2 = lay1(1024, 256); string p = "model.decoder." + std::to_string(c[5]) + ".transformer.layers." + std::to_string(l) + "."; z.n1w = o.soi(p + "norm1.weight", { 256 }, giu); z.n1b = o.soi(p + "norm1.bias", { 256 }, giu); z.n2w = o.soi(p + "norm2.weight", { 256 }, giu); z.n2b = o.soi(p + "norm2.bias", { 256 }, giu); z.s1 = o.soi(p + "layer_scale_1.scale", { 256 }, giu); z.s2 = o.soi(p + "layer_scale_2.scale", { 256 }, giu); t.L.push_back(z); } t.ra = lay1(256, c[3]); tg.push_back(std::move(t)); } if (k != M.size()) throw Hong("tang song la");
            // khung nhìn của từng tầng phải đúng như trong tệp
            vector<int64_t> W; for (auto &x : o.N) if (x.op == "Less" && x.in.size() == 2) { auto i = o.T.find(x.in[1]); if (i == o.T.end()) continue; const Ten &t = i->second; int64_t v = 0; if (t.ty == 7 && t.raw && t.rn >= 8) memcpy(&v, t.raw, 8); else if (t.ty == 6 && t.raw && t.rn >= 4) { int32_t u; memcpy(&u, t.raw, 4); v = u; } if (v > 0) W.push_back(v); } if (W != vector<int64_t>({ 500, 500, 500, 500, 800, 800, 1200, 1200, 1600, 1600, 1600, 1600 })) throw Hong("khung nhin la"); }
        tep.clear(); cs.resize(1100 * 32); sn.resize(1100 * 32); for (int p = 0; p < 1100; p++) for (int i = 0; i < 32; i++) { double f = p * pow(10000.0, -i / 32.0); cs[p * 32 + i] = (float)cos(f); sn[p * 32 + i] = (float)sin(f); }
    }

    void quay(float *q, int p) const { const float *c = cs.data() + p * 32, *s = sn.data() + p * 32; for (int i = 0; i < 32; i += 4) { v4 a = ld(q + i), b = ld(q + 32 + i), x = ld(c + i), y = ld(s + i); st(q + i, a * x - b * y); st(q + 32 + i, b * x + a * y); } }
    template <int D> static void chuy(const float *q, const float *K, const float *V, int P, float k, float *p, float *o) { // một đầu chú ý nhìn P vị trí đầu
        for (int t = 0; t < P; t++) p[t] = tich(q, K + (size_t)t * D, D) * k; mem(p, P); enum { m = D / 4 }; v4 a[m]; for (int i = 0; i < m; i++) a[i] = deu(0); for (int t = 0; t < P; t++) { const float *v = V + (size_t)t * D; v4 z = deu(p[t]); for (int i = 0; i < m; i++) a[i] = a[i] + z * ld(v + 4 * i); } for (int i = 0; i < m; i++) st(o + 4 * i, a[i]);
    }
    static void silu(float *g, const float *u, size_t n) { for (size_t i = 0; i < n; i += 4) { v4 x = ld(g + i); st(g + i, x / (mu(deu(0) - x) + 1.f) * ld(u + i)); } }
    // một lượt qua 12 lớp: n hàng, hàng i thuộc câu c[i] ở vị trí p[i]. Kết quả nằm lại trong X
    void than(const vector<Cau *> &c, const vector<int> &p, float *X, Nhap &S, bool chicuoi = false) {
        int n = (int)c.size(); size_t N = (size_t)n, dau = 0; float *a = lay(S.a, N * H), *b = lay(S.b, N * H), *k = lay(S.c, N * 256), *v = lay(S.d, N * 256), *g = lay(S.g, N * FF), *u = lay(S.u, N * FF), pr[1100];
        for (int l = 0; l < LL; l++) { Lop &z = L[l]; for (size_t i = 0; i < N; i++) chuan(X + i * H, z.n1, a + i * H, H); S.v.nap(a, n, H); nhan(z.q, S.v, b); nhan(z.k, S.v, k); nhan(z.v, S.v, v);
            for (size_t i = 0; i < N; i++) for (int q = 0; q < 4; q++) { float *K = c[i]->K(l, q) + (size_t)p[i] * HD; chuan(k + i * 256 + q * HD, z.kn, K, HD); quay(K, p[i]); memcpy(c[i]->V(l, q) + (size_t)p[i] * HD, v + i * 256 + q * HD, HD * 4); }
            if (chicuoi && l == LL - 1) { dau = N - 1; memmove(X, X + dau * H, H * 4); memmove(b, b + dau * H, H * 4); n = 1; N = 1; }
            for (size_t i = 0; i < N; i++) for (int q = 0; q < 12; q++) { float w[HD]; const size_t j = dau + i; chuan(b + i * H + q * HD, z.qn, w, HD); quay(w, p[j]); chuy<HD>(w, c[j]->K(l, q / 3), c[j]->V(l, q / 3), p[j] + 1, 0.125f, pr, a + i * H + q * HD); }
            S.v.nap(a, n, H); nhan(z.o, S.v, b); for (size_t i = 0; i < N * H; i += 4) st(X + i, ld(X + i) + ld(b + i)); for (size_t i = 0; i < N; i++) chuan(X + i * H, z.n2, a + i * H, H); S.v.nap(a, n, H); nhan(z.ga, S.v, g); nhan(z.up, S.v, u); silu(g, u, N * FF); S.v.nap(g, n, FF); nhan(z.dn, S.v, b); for (size_t i = 0; i < N * H; i += 4) st(X + i, ld(X + i) + ld(b + i)); }
    }
    // lớp âm: mỗi câu thêm m hàng ở vị trí o..o+m-1. X ra đã chuẩn hoá
    void lopam(const vector<Cau *> &A, int o, int m, float *X, Nhap &S) {
        const int n = (int)A.size() * m; const size_t N = (size_t)n; float *a = lay(S.a, N * H), *b = lay(S.b, N * H * 3), *g = lay(S.g, N * AF), *u = lay(S.u, N * AF), pr[AS]; for (size_t i = 0; i < N; i++) { const float *ps = apos + (size_t)(o + i % m) * H; float *x = X + i * H; for (int k = 0; k < H; k += 4) st(x + k, ld(x + k) + ld(ps + k)); chuan(x, an1, a + i * H, H); }
        S.v.nap(a, n, H); nhan(aq, S.v, b); const float sc = 1.f / sqrtf((float)AH);
        for (size_t i = 0; i < N; i++) { Cau &c = *A[i / m]; int P = o + (int)(i % m); const float *q = b + i * 3 * H; for (int h = 0; h < 8; h++) { float w[AH]; chuan(q + H + h * AH, akn, c.ak.data() + ((size_t)h * AS + P) * AH, AH); memcpy(c.av.data() + ((size_t)h * AS + P) * AH, q + 2 * H + h * AH, AH * 4); chuan(q + h * AH, aqn, w, AH); chuy<AH>(w, c.ak.data() + (size_t)h * AS * AH, c.av.data() + (size_t)h * AS * AH, P + 1, sc, pr, a + i * H + h * AH); } }
        S.v.nap(a, n, H); nhan(ao, S.v, b); for (size_t i = 0; i < N * H; i += 4) st(X + i, ld(X + i) + ld(b + i)); for (size_t i = 0; i < N; i++) chuan(X + i * H, an2, a + i * H, H); S.v.nap(a, n, H); nhan(ag, S.v, g); nhan(au, S.v, u); silu(g, u, N * AF); S.v.nap(g, n, AF); nhan(ad, S.v, b); for (size_t i = 0; i < N * H; i += 4) st(X + i, ld(X + i) + ld(b + i)); for (size_t i = 0; i < N; i++) chuan(X + i * H, anf, X + i * H, H);
    }
    // l: điểm gần đúng của 1024 mã. Tính lại đúng cho những mã đứng đầu rồi bốc thăm như bản gốc
    int chon(const float *h, int q, float *l, Cau &c) {
        auto &ph = c.hi[q].c; auto phat = [](float x) { return x < 0 ? x * 1.2f : x / 1.2f; }; for (auto &p : ph) l[p.first] = phat(l[p.first]); enum { M = 56, MM = 160 }; // giữ từ 56 mã đứng đầu theo điểm gần đúng
        v4 mi = ld(l), ma = mi; for (int i = 4; i < VA; i += 4) { v4 x = ld(l + i); mi = nho(mi, x); ma = lon(ma, x); } float lo = std::min(std::min(mi[0], mi[1]), std::min(mi[2], mi[3])), hi = std::max(std::max(ma[0], ma[1]), std::max(ma[2], ma[3])), k = hi > lo ? 255.99f / (hi - lo) : 0; int id[VA], n = 0; uint8_t o[VA]; uint16_t d[256] = { 0 }; for (int i = 0; i < VA; i++) d[o[i] = (uint8_t)std::min(255.f, std::max(0.f, (l[i] - lo) * k))]++; int t = 255, tong = d[255]; while (t > 0 && tong < M) tong += d[--t]; for (int i = 0; i < VA; i++) { id[n] = i; n += o[i] >= t; }
        if (n > MM) { std::nth_element(id, id + M, id + n, [&](int a, int b) { return l[a] > l[b]; }); n = M; } const float *E = ae + (size_t)q * VA * H; float y[VA]; for (int i = 0; i < n; i++) { float x = tich(E + (size_t)id[i] * H, h, H); y[id[i]] = ph.count(id[i]) ? phat(x) : x; } std::partial_sort(id, id + 25, id + n, [&](int a, int b) { return y[a] > y[b] || (y[a] == y[b] && a < b); });
        int r = id[0]; if (c.temp > 0) { double p[25], s = 0, cum = 0, z = 0; for (int i = 0; i < 25; i++) s += p[i] = exp((y[id[i]] - y[id[0]]) / c.temp); for (int i = 0; i < 25; i++) { p[i] /= s; if (cum >= 0.95) { cum += p[i]; p[i] = 0; } else cum += p[i]; z += p[i]; } double u = std::uniform_real_distribution<double>(0, z)(c.rng); int k = 0; for (; k < 24 && u >= p[k]; k++) u -= p[k]; while (k > 0 && p[k] <= 0) k--; r = id[k]; } c.hi[q].add(r); return r;
    }
    void batdau(Cau &c, Nhap &S) { Do z{ gio[DO_MO] }; if (c.T + c.mx > 1098) throw Hong("doan chu qua dai"); c.cap = c.T + std::min(c.mx, 64) + 1; c.kv.resize((size_t)LL * 8 * c.cap * HD); c.ak.assign(8 * AS * AH, 0.f); c.av.assign(8 * AS * AH, 0.f); c.h.resize(H); vector<Cau *> A(c.T, &c); vector<int> p(c.T); for (int i = 0; i < c.T; i++) p[i] = i; than(A, p, c.x.data(), S, true); chuan(c.x.data(), nf, c.h.data(), H); vector<float>().swap(c.x); }
    // một khung (80 phần nghìn giây) cho mọi câu đang đọc
    void khungam(const vector<Cau *> &A, Nhap &S) {
        Do z{ gio[DO_AM] }; const size_t n = A.size(); float *X = lay(S.x, n * 2 * H), *l = nullptr; vector<float> s0(n * H); vector<int32_t> m(n * NQ); for (size_t i = 0; i < n; i++) { memcpy(X + 2 * i * H, A[i]->h.data(), H * 4); memcpy(X + (2 * i + 1) * H, te + (size_t)5 * H, H * 4); } lopam(A, 0, 2, X, S); for (size_t i = 0; i < n; i++) { memcpy(s0.data() + i * H, X + 2 * i * H, H * 4); memmove(X + i * H, X + (2 * i + 1) * H, H * 4); }
        for (int q = 0;; q++) { S.v.nap(X, (int)n, H); l = lay(S.g, n * VA); nhan(ae8[q], S.v, l); for (size_t i = 0; i < n; i++) m[i * NQ + q] = chon(X + i * H, q, l + i * VA, *A[i]); if (q == NQ - 1) break; for (size_t i = 0; i < n; i++) memcpy(X + i * H, ae + ((size_t)q * VA + m[i * NQ + q]) * H, H * 4); lopam(A, q + 2, 1, X, S); }
        for (size_t i = 0; i < n; i++) { Cau &c = *A[i]; c.ma.insert(c.ma.end(), m.begin() + i * NQ, m.begin() + (i + 1) * NQ); int be = 0; float bs = -1e30f; for (int k = 0; k < VT; k++) { float s = tich(te + (size_t)k * H, s0.data() + i * H, H); if (s > bs) { bs = s; be = k; } } c.eos = be == 6 || ++c.t >= c.mx; } khung += (long long)n;
    }
    void buoc(const vector<Cau *> &A, Nhap &S) { // đưa khung vừa có vào thân để ra khung kế
        Do z{ gio[DO_THAN] }; const size_t n = A.size(); float *X = lay(S.x, n * H); vector<int> p(n); for (size_t i = 0; i < n; i++) { Cau &c = *A[i]; float *x = X + i * H; const float *t = te + (size_t)5 * H; for (int k = 0; k < H; k += 4) st(x + k, ld(t + k) + ld(c.an + k)); const int32_t *m = c.ma.data() + c.ma.size() - NQ; for (int q = 0; q < NQ; q++) { const float *e = ae + ((size_t)q * VA + m[q]) * H; for (int k = 0; k < H; k += 4) st(x + k, ld(x + k) + ld(e + k)); } p[i] = c.T + c.t - 1; if (p[i] >= c.cap) c.noi(c.cap + 64); } than(A, p, X, S); for (size_t i = 0; i < n; i++) chuan(X + i * H, nf, A[i]->h.data(), H);
    }

    // ---- mã tiếng -> sóng âm 48 kHz: 4 tầng, mỗi tầng chẻ nhỏ thời gian thêm
    static void ln(const float *X, int n, const float *w, const float *b, float *Y) { for (int i = 0; i < n; i++, X += 256, Y += 256) { v4 s = deu(0); for (int k = 0; k < 256; k += 4) s = s + ld(X + k); float m = cong(s) / 256; v4 q = deu(0); for (int k = 0; k < 256; k += 4) { v4 d = ld(X + k) - m; q = q + d * d; } float z = 1.f / sqrtf(cong(q) / 256 + 1e-5f); for (int k = 0; k < 256; k += 4) st(Y + k, (ld(X + k) - m) * z * ld(w + k) + ld(b + k)); } }
    static void gelu(float *x, size_t n) { for (size_t i = 0; i < n; i += 4) { v4 a = ld(x + i), y = a * 0.70710678118654752f;
#if defined(__aarch64__)
            v4 t = (v4)vabsq_f32((float32x4_t)y);
#else
            v4 t = y; for (int k = 0; k < 4; k++) t[k] = fabsf(t[k]);
#endif
            v4 k = deu(1.f) / (t * 0.3275911f + 1.f), p = k * 1.061405429f - 1.453152027f; p = p * k + 1.421413741f; p = p * k - 0.284496736f; p = p * k + 0.254829592f; v4 e = deu(1.f) - p * k * mu(deu(0) - t * t); // |erf|
#if defined(__aarch64__)
            e = (v4)vbslq_f32(vdupq_n_u32(0x80000000u), (float32x4_t)y, (float32x4_t)e);
#else
            for (int q = 0; q < 4; q++) e[q] = copysignf(e[q], y[q]);
#endif
            st(x + i, a * (e + 1.f) * 0.5f); } }
    vector<float> song(const int32_t *ma, int n) {
        Do z{ gio[DO_SONG] }; vector<float> A((size_t)n * 768), B, X, N, Q, O, P, F, E; { vector<float> s((size_t)n * 512); for (int t = 0; t < n; t++) for (int q = 0; q < NQ; q++) { int c = ma[t * NQ + q]; if (c < 0 || c >= VA) throw Hong("ma tieng la"); const float *e = cb[q] + (size_t)c * 8; float *o = s.data() + (size_t)t * 512; for (int i = 0; i < 512; i++) { const float *w = cw[q] + (size_t)i * 8; float v = cbi[q][i]; for (int k = 0; k < 8; k++) v += w[k] * e[k]; o[i] += v; } } gemm(true, n, 768, 512, 1, s.data(), 512, ow, 512, A.data(), 768); for (int t = 0; t < n; t++) for (int i = 0; i < 768; i++) A[(size_t)t * 768 + i] += obi[i]; }
        int L = n, dt = 768; for (auto &g : tg) { const int h = g.h, L2 = L * h; B.resize((size_t)L2 * g.dv); if (dt != g.dv * h) throw Hong("tang song la"); for (int t = 0; t < L; t++) for (int j = 0; j < h; j++) { float *o = B.data() + ((size_t)t * h + j) * g.dv; const float *a = A.data() + (size_t)t * dt + j; for (int c = 0; c < g.dv; c++) o[c] = a[(size_t)c * h]; } L = L2; X.resize((size_t)L * 256); N.resize((size_t)L * 256); O.resize((size_t)L * 256); Q.resize((size_t)L * 768); gemm(false, L, 256, g.dv, 1, B.data(), g.dv, g.vao, 256, X.data(), 256);
            vector<float> c((size_t)L * 32), s((size_t)L * 32); for (int i = 0; i < 32; i++) { float f = expf(i * (-18.42068099975586f / 64)); for (int t = 0; t < L; t++) { float v = f * t; c[(size_t)t * 32 + i] = cosf(v); s[(size_t)t * 32 + i] = sinf(v); } } const int BK = 128, CH = 256; F.resize((size_t)CH * 1024); E.resize((size_t)CH * 256);
            for (auto &k : g.L) { ln(X.data(), L, k.n1w, k.n1b, N.data()); gemm(false, L, 768, 256, 1, N.data(), 256, k.in, 768, Q.data(), 768);
                for (int t = 0; t < L; t++) { float *q = Q.data() + (size_t)t * 768; const float *cc = c.data() + (size_t)t * 32, *ss = s.data() + (size_t)t * 32; for (int d = 0; d < 512; d += 64) for (int i = 0; i < 32; i++) { float a = q[d + 2 * i], b = q[d + 2 * i + 1]; q[d + 2 * i] = a * cc[i] - b * ss[i]; q[d + 2 * i + 1] = a * ss[i] + b * cc[i]; } }
                for (int i0 = 0; i0 < L; i0 += BK) { int i1 = std::min(L, i0 + BK), t0 = std::max(0, i0 - g.W + 1), w = i1 - t0; P.resize((size_t)BK * (g.W + BK)); for (int d = 0; d < 4; d++) { const float *q = Q.data() + d * 64; gemm(true, i1 - i0, w, 64, 0.125f, q + (size_t)i0 * 768, 768, q + 256 + (size_t)t0 * 768, 768, P.data(), w); for (int i = i0; i < i1; i++) { float *p = P.data() + (size_t)(i - i0) * w; int a = std::max(0, i - g.W + 1) - t0, b = i + 1 - t0; for (int t = 0; t < a; t++) p[t] = 0; mem(p + a, b - a); for (int t = b; t < w; t++) p[t] = 0; } gemm(false, i1 - i0, 64, w, 1, P.data(), w, q + 512 + (size_t)t0 * 768, 768, O.data() + (size_t)i0 * 256 + d * 64, 256); } }
                gemm(false, L, 256, 256, 1, O.data(), 256, k.out, 256, N.data(), 256); auto them = [](float *x, const float *y, const float *s, int n) { for (int t = 0; t < n; t++, x += 256, y += 256) for (int i = 0; i < 256; i += 4) st(x + i, ld(x + i) + ld(y + i) * ld(s + i)); }; them(X.data(), N.data(), k.s1, L);
                for (int t = 0; t < L; t += CH) { int m = std::min(CH, L - t); float *x = X.data() + (size_t)t * 256; ln(x, m, k.n2w, k.n2b, E.data()); gemm(false, m, 1024, 256, 1, E.data(), 256, k.f1, 1024, F.data(), 1024); gelu(F.data(), (size_t)m * 1024); gemm(false, m, 256, 1024, 1, F.data(), 1024, k.f2, 256, E.data(), 256); them(x, E.data(), k.s2, m); } }
            dt = g.dr; A.resize((size_t)L * dt); gemm(false, L, dt, 256, 1, X.data(), 256, g.ra, dt, A.data(), dt); }
        vector<float> o((size_t)n * 3840); for (size_t i = 0; i < o.size(); i++) o[i] = (A[2 * i] + A[2 * i + 1]) * 0.5f; return o;
    }
};

// ---- điều phối: các câu xếp hàng, mỗi luồng gom vài câu đi chung một lượt
struct Ban {
    Bo &b; const int W, B; std::mutex m; std::condition_variable co, ve; std::deque<Cau *> q; bool nghi = false; vector<std::thread> t; std::atomic<int> ban{ 0 };
    Ban(Bo &x, int luong, int gom) : b(x), W(luong), B(gom) { for (int i = 0; i < W; i++) t.emplace_back([this] { lam(); }); }
    ~Ban() { { std::lock_guard<std::mutex> k(m); nghi = true; } co.notify_all(); for (auto &x : t) x.join(); }
    void doc(const vector<Cau *> &L) { // gửi rồi đợi xong hết
        std::unique_lock<std::mutex> k(m); for (auto *c : L) { c->xong = false; q.push_back(c); } co.notify_all(); ve.wait(k, [&] { for (auto *c : L) if (!c->xong) return false; return true; });
    }
    void tra(Cau *c) { vector<float>().swap(c->kv); vector<float>().swap(c->ak); vector<float>().swap(c->av); { std::lock_guard<std::mutex> k(m); c->xong = true; } ve.notify_all(); }
    void lam() {
#if defined(__APPLE__)
        pthread_set_qos_class_self_np(QOS_CLASS_USER_INITIATED, 0); pthread_setname_np("xc.vieneu.loi");
#endif
        Nhap S; vector<Cau *> A; for (;;) { vector<Cau *> moi; { std::unique_lock<std::mutex> k(m); if (A.empty()) co.wait(k, [&] { return nghi || !q.empty(); }); if (nghi) { for (auto *c : A) { c->loi = "dung giua chung"; c->xong = true; } for (auto *c : q) { c->loi = "dung giua chung"; c->xong = true; } q.clear(); ve.notify_all(); return; } int cho = std::min(B - (int)A.size(), std::max(1, ((int)q.size() + W - 1) / W)); while (cho-- > 0 && !q.empty()) { moi.push_back(q.front()); q.pop_front(); } }
            for (auto *c : moi) try { b.batdau(*c, S); A.push_back(c); } catch (const std::exception &e) { c->loi = e.what(); tra(c); } catch (...) { c->loi = "het bo nho"; tra(c); } if (A.empty()) continue;
            try { b.khungam(A, S); vector<Cau *> con; for (auto *c : A) { if (!c->eos) { con.push_back(c); continue; } try { vector<float>().swap(c->kv); if (c->song) c->w = b.song(c->ma.data(), (int)c->ma.size() / NQ); } catch (const std::exception &e) { c->loi = e.what(); } catch (...) { c->loi = "het bo nho"; } tra(c); } A.swap(con); if (!A.empty()) b.buoc(A, S); }
            catch (const std::exception &e) { for (auto *c : A) if (!c->xong) { c->loi = e.what(); tra(c); } A.clear(); } catch (...) { for (auto *c : A) if (!c->xong) { c->loi = "het bo nho"; tra(c); } A.clear(); } }
    }
};
}
#endif
