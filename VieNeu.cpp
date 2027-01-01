// VieNeu-TTS v3 Turbo chạy hẳn trên máy: chữ -> phiên âm (sea-g2p) -> mã tiếng -> sóng âm 48 kHz.
// Viết lại bằng C++ theo bản Python của tác giả: https://github.com/pnnbao97/VieNeu-TTS (Apache 2.0).
#include "VieNeu.h"
#include "sea_g2p.h"
#include "VNLoi.h"
#if __has_include(<onnxruntime/onnxruntime_c_api.h>)
#include <onnxruntime/onnxruntime_c_api.h>
#else
#include <onnxruntime_c_api.h>
#endif
#include <algorithm>
#include <mutex>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
using std::string; using std::vector;
typedef std::runtime_error Loi;

namespace {
const int H = 768, NQ = 16, VA = 1024, VT = 419, LL = 12, SPK = 192, PAD = 1024;
const int T_START = 3, T_END = 4, S_START = 5, S_END = 6, REF = 7, STYLE = 16, UNK = 43;
const int SR = 48000;

const OrtApi *A() { static const OrtApi *a = OrtGetApiBase() ? OrtGetApiBase()->GetApi(17) : nullptr; if (!a) throw Loi("khong co ONNX Runtime"); return a; }
void ck(OrtStatus *s) { if (s) { string m = A()->GetErrorMessage(s); A()->ReleaseStatus(s); throw Loi(m); } }

struct Val { // 1 mảng số của ONNX Runtime
    OrtValue *v = nullptr;
    Val() {} explicit Val(OrtValue *x) : v(x) {}
    Val(const Val &) = delete; Val &operator=(const Val &) = delete;
    Val(Val &&o) noexcept : v(o.v) { o.v = nullptr; }
    Val &operator=(Val &&o) noexcept { if (this != &o) { if (v) A()->ReleaseValue(v); v = o.v; o.v = nullptr; } return *this; }
    ~Val() { if (v) A()->ReleaseValue(v); }
    template <class T> T *data() const { T *p = nullptr; ck(A()->GetTensorMutableData(v, (void **)&p)); return p; }
    vector<int64_t> shape() const {
        OrtTensorTypeAndShapeInfo *t = nullptr; ck(A()->GetTensorTypeAndShape(v, &t)); size_t n = 0; OrtStatus *s = A()->GetDimensionsCount(t, &n); vector<int64_t> d(n);
        if (!s) s = A()->GetDimensions(t, d.data(), n); A()->ReleaseTensorTypeAndShapeInfo(t); ck(s); return d;
    }
};
Val tao(const vector<int64_t> &sh, ONNXTensorElementDataType ty) { OrtAllocator *al = nullptr; ck(A()->GetAllocatorWithDefaultOptions(&al)); OrtValue *v = nullptr; ck(A()->CreateTensorAsOrtValue(al, sh.data(), sh.size(), ty, &v)); return Val(v); }
Val so32(const vector<int64_t> &sh) { return tao(sh, ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT); }

struct Net {
    OrtSession *s = nullptr; vector<string> in, out; std::map<string, vector<int64_t>> ish; std::map<string, ONNXTensorElementDataType> ity;
    Net(OrtEnv *env, const OrtSessionOptions *o, const string &path) {
        ck(A()->CreateSession(env, path.c_str(), o, &s)); OrtAllocator *al = nullptr; ck(A()->GetAllocatorWithDefaultOptions(&al)); size_t n = 0;
        ck(A()->SessionGetInputCount(s, &n));
        for (size_t i = 0; i < n; i++) {
            char *c = nullptr; ck(A()->SessionGetInputName(s, i, al, &c)); string nm = c; (void)A()->AllocatorFree(al, c); in.push_back(nm);
            OrtTypeInfo *ti = nullptr; ck(A()->SessionGetInputTypeInfo(s, i, &ti)); const OrtTensorTypeAndShapeInfo *t = nullptr; OrtStatus *e = A()->CastTypeInfoToTensorInfo(ti, &t); size_t k = 0;
            if (!e) e = A()->GetDimensionsCount(t, &k); vector<int64_t> d(k); if (!e) e = A()->GetDimensions(t, d.data(), k); ONNXTensorElementDataType ty = ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT; if (!e) e = A()->GetTensorElementType(t, &ty);
            A()->ReleaseTypeInfo(ti); ck(e); ish[nm] = d; ity[nm] = ty;
        }
        ck(A()->SessionGetOutputCount(s, &n));
        for (size_t i = 0; i < n; i++) { char *c = nullptr; ck(A()->SessionGetOutputName(s, i, al, &c)); out.push_back(c); (void)A()->AllocatorFree(al, c); }
    }
    ~Net() { if (s) A()->ReleaseSession(s); }
    vector<Val> run(const vector<std::pair<string, const Val *>> &f) {
        vector<const char *> a, b; vector<const OrtValue *> x; for (auto &p : f) { a.push_back(p.first.c_str()); x.push_back(p.second->v); } for (auto &o : out) b.push_back(o.c_str());
        vector<OrtValue *> y(out.size(), nullptr); OrtStatus *e = A()->Run(s, nullptr, a.data(), x.data(), x.size(), b.data(), b.size(), y.data()); vector<Val> r; for (auto *v : y) r.emplace_back(v); ck(e); return r;
    }
};

inline float cham(const float *a, const float *b, int n) { return vnl::tich(a, b, n); }
// ---- đọc tệp .npz không nén
struct Npz {
    vnl::Anh f; std::map<string, std::pair<const float *, size_t>> a;
    explicit Npz(const string &p) : f(p) {
        const uint8_t *d = f.p; const size_t N = f.n; auto u16 = [&](size_t i) { return (size_t)d[i] | (size_t)d[i + 1] << 8; }; auto u32 = [&](size_t i) { return u16(i) | u16(i + 2) << 16; }; auto str = [&](size_t i, size_t n) { return string((const char *)d + i, n); };
        if (N < 100) throw Loi("tep giong bi hong");
        size_t e = N - 22; while (e > 0 && N - e < 70000 && memcmp(d + e, "PK\5\6", 4)) e--; if (memcmp(d + e, "PK\5\6", 4)) throw Loi("tep giong bi hong"); size_t n = u16(e + 10), c = u32(e + 16);
        for (size_t i = 0; i < n; i++) { // thư mục cuối tệp zip
            if (c + 46 > N || memcmp(d + c, "PK\1\2", 4)) throw Loi("tep giong bi hong"); size_t me = u16(c + 10), sz = u32(c + 24), nl = u16(c + 28), xl = u16(c + 30), cl = u16(c + 32), lo = u32(c + 42); if (c + 46 + nl > N) throw Loi("tep giong bi hong"); string nm = str(c + 46, nl); c += 46 + nl + xl + cl;
            if (me) throw Loi("tep giong bi nen"); if (lo + 30 > N) throw Loi("tep giong bi hong"); size_t b = lo + 30 + u16(lo + 26) + u16(lo + 28); if (b > N || sz > N - b || sz < 12) throw Loi("tep giong bi hong");
            size_t hl = d[b + 6] == 1 ? u16(b + 8) : u32(b + 8), hs = d[b + 6] == 1 ? 10 : 12; if (hs + hl > sz) throw Loi("tep giong bi hong"); string h = str(b + hs, hl);
            if (h.find("<f4") == string::npos || h.find("'fortran_order': True") != string::npos) continue; size_t cnt = (sz - hs - hl) / 4; a[nm.substr(0, nm.rfind(".npy"))] = { (const float *)(d + b + hs + hl), cnt };
        }
    }
    const float *soi(const char *k, size_t n) { auto i = a.find(k); if (i == a.end() || i->second.second != n) throw Loi(string("tep giong thieu ") + k); return i->second.first; }
    vector<float> get(const char *k, size_t n) { vector<float> v(n); memcpy(v.data(), soi(k, n), n * 4); return v; }
};

// ---- chữ UTF-8
vector<uint32_t> cps(const string &s) {
    vector<uint32_t> r; for (size_t i = 0; i < s.size();) { uint8_t c = s[i]; int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; uint32_t v = n == 1 ? c : c & (0xFF >> (n + 1)); for (int k = 1; k < n && i + k < s.size(); k++) v = v << 6 | ((uint8_t)s[i + k] & 0x3F); r.push_back(v); i += n; } return r;
}
void u8(string &o, uint32_t c) { if (c < 0x80) o += (char)c; else if (c < 0x800) { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 63)); } else if (c < 0x10000) { o += (char)(0xE0 | c >> 12); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); } else { o += (char)(0xF0 | c >> 18); o += (char)(0x80 | (c >> 12 & 63)); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); } }
string u8s(const vector<uint32_t> &v, size_t a, size_t b) { string o; for (size_t i = a; i < b; i++) u8(o, v[i]); return o; }
bool sp(uint32_t c) { return c == 32 || (c >= 9 && c <= 13) || c == 0x85 || c == 0xA0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000; }
bool dg(uint32_t c) { return (c >= '0' && c <= '9') || c == 0xB2 || c == 0xB3 || c == 0xB9 || (c >= 0xBC && c <= 0xBE) || (c >= 0x2070 && c <= 0x2079 && c != 0x2071) || (c >= 0x2080 && c <= 0x2089); }
bool lt(uint32_t c) {
    if (c < 0x80) return (c | 32) >= 'a' && (c | 32) <= 'z'; if (c < 0xC0) return c == 0xAA || c == 0xB5 || c == 0xBA; if (c < 0x2C2) return c != 0xD7 && c != 0xF7;
    if (c < 0x300) return (c >= 0x2C6 && c <= 0x2D1) || (c >= 0x2E0 && c <= 0x2E4) || c == 0x2EC || c == 0x2EE; if (c < 0x370) return false; if (c < 0x400) return c != 0x375 && c != 0x37E && c != 0x384 && c != 0x385 && c != 0x387 && c != 0x3F6;
    if (c < 0x530) return !(c >= 0x482 && c <= 0x489); return (c >= 0x1D00 && c <= 0x1DBF) || (c >= 0x1E00 && c <= 0x1EFF) || c == 0x2071 || c == 0x207F || (c >= 0x2090 && c <= 0x209C) || (c >= 0x2C60 && c <= 0x2C7F) || (c >= 0x4E00 && c <= 0x9FFF);
}

// ---- bộ tách mã chữ (BPE theo byte, đọc từ tokenizer.json)
struct Tok {
    std::unordered_map<string, int> voc; std::map<std::pair<string, string>, int> rank; string by[256];
    // đọc JSON tối giản: chỉ lấy model.vocab và model.merges
    const string *j = nullptr; size_t p = 0;
    void ws() { while (p < j->size() && isspace((uint8_t)(*j)[p])) p++; }
    char pk() { ws(); if (p >= j->size()) throw Loi("tokenizer hong"); return (*j)[p]; }
    string str() {
        if (pk() != '"') throw Loi("tokenizer hong"); p++; string o; while (p < j->size() && (*j)[p] != '"') { char c = (*j)[p++]; if (c != '\\') { o += c; continue; } c = (*j)[p++]; if (c == 'u') { uint32_t v = (uint32_t)strtoul(j->substr(p, 4).c_str(), nullptr, 16); p += 4; if (v >= 0xD800 && v < 0xDC00 && j->compare(p, 2, "\\u") == 0) { uint32_t w = (uint32_t)strtoul(j->substr(p + 2, 4).c_str(), nullptr, 16); p += 6; v = 0x10000 + ((v - 0xD800) << 10) + (w - 0xDC00); } u8(o, v); } else o += c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c == 'b' ? '\b' : c == 'f' ? '\f' : c; } p++; return o;
    }
    void skip() { char c = pk(); if (c == '"') { str(); return; } if (c == '{' || c == '[') { char e = c == '{' ? '}' : ']'; p++; if (pk() == e) { p++; return; } for (;;) { if (c == '{') { str(); if (pk() != ':') throw Loi("tokenizer hong"); p++; } skip(); char d = pk(); p++; if (d == e) return; if (d != ',') throw Loi("tokenizer hong"); } } while (p < j->size() && !strchr(",]} \n\r\t", (*j)[p])) p++; }
    template <class F> void obj(F f) { if (pk() != '{') throw Loi("tokenizer hong"); p++; if (pk() == '}') { p++; return; } for (;;) { string k = str(); if (pk() != ':') throw Loi("tokenizer hong"); p++; f(k); char d = pk(); p++; if (d == '}') return; } }
    explicit Tok(const string &path) {
        int n = 0; for (int b = 0; b < 256; b++) { bool ok = (b >= 33 && b <= 126) || (b >= 161 && b <= 172) || b >= 174; u8(by[b], ok ? b : 256 + n++); }
        std::ifstream f(path, std::ios::binary); if (!f) throw Loi("thieu tokenizer"); string s((std::istreambuf_iterator<char>(f)), {}); j = &s;
        obj([&](const string &k) {
            if (k != "model") { skip(); return; }
            obj([&](const string &m) {
                if (m == "vocab") obj([&](const string &w) { ws(); voc[w] = atoi(s.c_str() + p); skip(); });
                else if (m == "merges") { if (pk() != '[') throw Loi("tokenizer hong"); p++; int r = 0; if (pk() == ']') { p++; return; } for (;;) { string a, b; if (pk() == '[') { p++; a = str(); if (pk() != ',') throw Loi("tokenizer hong"); p++; b = str(); if (pk() != ']') throw Loi("tokenizer hong"); p++; } else { string x = str(); size_t i = x.find(' '); a = x.substr(0, i); b = x.substr(i + 1); } rank[{ a, b }] = r++; char d = pk(); p++; if (d == ']') return; } }
                else skip();
            });
        }); j = nullptr; if (voc.size() < 100) throw Loi("tokenizer hong");
    }
    void bpe(const string &w, vector<int> &o) const {
        vector<string> t; for (uint8_t c : w) t.push_back(by[c]);
        for (;;) { int best = 1 << 30; size_t at = 0; for (size_t i = 0; i + 1 < t.size(); i++) { auto r = rank.find({ t[i], t[i + 1] }); if (r != rank.end() && r->second < best) { best = r->second; at = i; } } if (best == 1 << 30) break; string a = t[at], b = t[at + 1]; vector<string> n; for (size_t i = 0; i < t.size(); i++) { if (i + 1 < t.size() && t[i] == a && t[i + 1] == b) { n.push_back(a + b); i++; } else n.push_back(t[i]); } t.swap(n); }
        for (auto &x : t) { auto i = voc.find(x); o.push_back(i == voc.end() ? UNK : i->second); }
    }
    vector<int> enc(const string &s) const {
        vector<int> o; vector<uint32_t> c = cps(s); size_t n = c.size(), i = 0; auto nl = [](uint32_t x) { return x == 10 || x == 13; };
        while (i < n) {
            if (c[i] == '<' && i + 1 < n && c[i + 1] == '|') { size_t e = i + 2; while (e + 1 < n && !(c[e] == '|' && c[e + 1] == '>')) e++; if (e + 1 < n) { auto k = voc.find(u8s(c, i, e + 2)); if (k != voc.end()) { o.push_back(k->second); i = e + 2; continue; } } }
            size_t e = i;
            if (c[i] == '\'' && i + 1 < n) { uint32_t a = c[i + 1] | 32, b = i + 2 < n ? c[i + 2] | 32 : 0; if ((a == 'r' && b == 'e') || (a == 'v' && b == 'e') || (a == 'l' && b == 'l')) e = i + 3; else if (a == 's' || a == 't' || a == 'm' || a == 'd') e = i + 2; }
            if (e == i) { size_t k = i; if (!nl(c[k]) && !lt(c[k]) && !dg(c[k])) k++; size_t q = k; while (q < n && lt(c[q])) q++; if (q > k) e = q; }
            if (e == i && dg(c[i])) e = i + 1;
            if (e == i) { size_t k = i + (c[i] == ' ' ? 1 : 0), q = k; while (q < n && !sp(c[q]) && !lt(c[q]) && !dg(c[q]) && !(c[q] == '<' && q > k && q + 1 < n && c[q + 1] == '|')) q++; if (q > k) { while (q < n && nl(c[q])) q++; e = q; } }
            if (e == i) { size_t q = i; while (q < n && sp(c[q])) q++; size_t l = q; while (l > i && !nl(c[l - 1])) l--; if (l > i) e = l; else if (q < n && q - i > 1) e = q - 1; else e = std::max(q, i + 1); }
            bpe(u8s(c, i, e), o); i = e;
        }
        return o;
    }
};

// ---- quy tắc số khung và phát hiện đọc thừa, giống bản gốc
bool vow(uint32_t c) { static const std::set<uint32_t> s = [] { auto v = cps("aeiouyæɐɑɒɔəɘɛɜɤɯɵøœʉʊʌɪɨɚɝᵻᵿ"); return std::set<uint32_t>(v.begin(), v.end()); }(); return s.count(c) > 0; }
string bare(const string &p) { string o; for (size_t i = 0; i < p.size();) { if (p.compare(i, 4, "<en>") == 0) { i += 4; continue; } if (p.compare(i, 5, "</en>") == 0) { i += 5; continue; } if (p.compare(i, 10, "<|emotion_") == 0) { size_t e = p.find("|>", i); if (e != string::npos) { i = e + 2; continue; } } o += p[i++]; } return o; }
int syl(const vector<uint32_t> &c) {
    int tot = 0; for (size_t i = 0; i < c.size();) { while (i < c.size() && sp(c[i])) i++; if (i >= c.size()) break; int g = 0; bool in = false, co = true, al = false;
        for (; i < c.size() && !sp(c[i]); i++) { uint32_t x = c[i]; if (lt(x)) al = true; if (vow(x)) { if (!in && co) g++; in = true; co = false; } else if (x == 0x2D0 || x == 0x2C8 || x == 0x2CC || dg(x)) { if ((x == 0x2C8 || x == 0x2CC) && g > 0) { in = false; co = true; } else in = false; } else { in = false; co = true; } }
        if (al) tot += std::max(1, g); } return tot;
}
int cap(const string &ph) { auto c = cps(bare(ph)); int n = (int)c.size(), k = 24 + 2 * n; if (ph.find("<|emotion_") == string::npos) { int s = std::max(1, syl(c)); if (s <= 4 && n <= 24 * s) k = std::min(k, 13 + 5 * (s - 1)); } return std::min(300, k); }
int bursts(const vector<float> &w) {
    int h = SR / 100, n = (int)w.size() / h; if (!n) return 0; vector<float> e(n); float pk = 0; for (int i = 0; i < n; i++) { double s = 0; for (int k = 0; k < h; k++) { float x = w[i * h + k]; s += x * x; } e[i] = (float)sqrt(s / h); pk = std::max(pk, e[i]); } if (pk <= 1e-6f) return 0;
    float th = pk * powf(10, -18.f / 20); int st = -1, la = -1, r = 0; for (int i = 0; i < n; i++) if (e[i] > th) { if (st < 0) st = i; else if (i - la > 6) { if (la - st + 1 >= 3) r++; st = i; } la = i; } if (st >= 0 && la - st + 1 >= 3) r++; return r;
}
void edge(const vector<float> &w, int &lead, int &tail) { int win = SR / 100, n = (int)w.size() / win, a = -1, b = -1; const float th = powf(10, -45.f / 20); for (int i = 0; i < n; i++) { double s = 0; for (int k = 0; k < win; k++) s += fabsf(w[i * win + k]); if (s / win > th) { if (a < 0) a = i; b = i; } } if (a < 0) { lead = (int)w.size(); tail = 0; } else { lead = a * win; tail = (int)w.size() - (b + 1) * win; } }

// đổi tốc độ mà giữ nguyên cao độ (WSOLA)
vector<float> tempo(const vector<float> &x, float k) {
    if (fabsf(k - 1) < 0.015f || x.size() < 4800) return x; const int W = SR * 30 / 1000, S = W / 2, R = SR * 8 / 1000; size_t n = (size_t)(x.size() / k); vector<float> y(n + W, 0.f); vector<float> w(W); for (int i = 0; i < W; i++) w[i] = 0.5f - 0.5f * cosf(2 * (float)M_PI * i / W);
    long pr = 0; for (int i = 0; i < W; i++) y[i] += i < S ? x[i] : x[i] * w[i];
    for (size_t o = S; o < n; o += S) { long t = (long)(o * k), best = t; if (pr + S + S >= (long)x.size()) break; double bs = -1e30; for (long d = -R; d <= R; d += 2) { long q = t + d; if (q < 0 || q + W >= (long)x.size()) continue; double c = 0, e = 1e-9; for (int i = 0; i < S; i += 4) { float a = x[pr + S + i], b = x[q + i]; c += a * b; e += b * b; } c /= sqrt(e); if (c > bs) { bs = c; best = q; } } if (bs < -1e29) break; for (int i = 0; i < W && o + i < y.size(); i++) y[o + i] += x[best + i] * w[i]; pr = best; }
    y.resize(n); return y;
}

using vnl::Hist;

struct Cong { std::mutex m; std::condition_variable c; int n = 2; struct Vao { Cong &g; explicit Vao(Cong &x) : g(x) { std::unique_lock<std::mutex> k(g.m); g.c.wait(k, [&] { return g.n > 0; }); g.n--; } ~Vao() { { std::lock_guard<std::mutex> k(g.m); g.n++; } g.c.notify_one(); } }; }; // cách đọc cũ tốn bộ nhớ nên mỗi lúc chỉ cho hai câu

struct Eng {
    Cong cong;
    OrtEnv *env = nullptr; OrtSessionOptions *so = nullptr; std::unique_ptr<Net> pre, dec, ac, cod, lien; std::unique_ptr<Tok> tk; sea_g2p *g = nullptr; std::unique_ptr<Npz> nz; const float *te = nullptr, *ae = nullptr; vector<float> xw, xb, lw, lb; float eps = 1e-5f; std::mutex mg;
    std::unique_ptr<vnl::Bo> bo; std::unique_ptr<vnl::Ban> ban; string vibo; // lõi tính riêng; vibo: lý do không dùng được
    Eng(const string &d, int th) {
        try {
            { nz.reset(new Npz(d + "/vieneu_v3_heads.npz")); Npz &z = *nz; te = z.soi("text_emb", (size_t)VT * H); ae = z.soi("audio_emb", (size_t)NQ * VA * H); xw = z.get("xvec_w", (size_t)H * SPK); xb = z.get("xvec_b", H); lw = z.get("xvec_ln_w", H); lb = z.get("xvec_ln_b", H); auto e = z.a.find("xvec_ln_eps"); if (e != z.a.end() && e->second.second >= 1) memcpy(&eps, e->second.first, 4); }
            tk.reset(new Tok(d + "/tokenizer.json")); g = sea_g2p_open((d + "/sea_g2p.bin").c_str()); if (!g) { const char *m = sea_g2p_last_error(); throw Loi(m ? m : "khong mo duoc tu dien"); }
            if (th > 0) try {
#ifdef VN_THU
                if (getenv("VN_HONG")) throw Loi("thu duong cu");
#endif
                bo.reset(new vnl::Bo(d, te, ae)); ban.reset(new vnl::Ban(*bo, th % 100, th >= 100 ? th / 100 : 6)); return; } catch (const std::exception &e) { vibo = e.what(); ban.reset(); bo.reset(); th = 2; } // mẫu khác lạ thì chạy bằng ONNX Runtime như trước
            if (th < 1) th = 1;
            ck(A()->CreateEnv(ORT_LOGGING_LEVEL_ERROR, "vieneu", &env)); ck(A()->CreateSessionOptions(&so)); ck(A()->SetIntraOpNumThreads(so, th)); ck(A()->SetInterOpNumThreads(so, 1)); ck(A()->SetSessionGraphOptimizationLevel(so, ORT_ENABLE_ALL)); ck(A()->AddSessionConfigEntry(so, "session.intra_op.allow_spinning", "0"));
            ck(A()->DisableCpuMemArena(so)); ck(A()->DisableMemPattern(so)); // dùng xong trả bộ nhớ ngay, tốc độ như nhau
            pre.reset(new Net(env, so, d + "/vieneu_prefill.onnx")); dec.reset(new Net(env, so, d + "/vieneu_decode_step.onnx")); ac.reset(new Net(env, so, d + "/vieneu_acoustic_cached.onnx")); cod.reset(new Net(env, so, d + "/moss_audio_tokenizer_decode_step.onnx"));
            { string f = d + "/moss_audio_tokenizer_decode_full.onnx"; if (std::ifstream(f).good()) try { lien.reset(new Net(env, so, f)); } catch (...) {} } // tệp phụ: câu ngắn tạo sóng một lượt, nhanh hơn
        } catch (...) { end(); throw; }
    }
    void end() { ban.reset(); bo.reset(); pre.reset(); dec.reset(); ac.reset(); cod.reset(); lien.reset(); if (g) sea_g2p_close(g); g = nullptr; if (so) A()->ReleaseSessionOptions(so); so = nullptr; if (env) A()->ReleaseEnv(env); env = nullptr; }
    ~Eng() { end(); }
    static string own(char *s) { if (!s) { const char *m = sea_g2p_last_error(); throw Loi(m ? m : "khong phien am duoc"); } string r = s; sea_g2p_string_free(s); return r; }

    vector<float> anchor(const float *v) {
        vector<float> r(H); double m = 0; for (int i = 0; i < H; i++) { double s = xb[i]; for (int k = 0; k < SPK; k++) s += (double)xw[(size_t)i * SPK + k] * v[k]; r[i] = (float)s; m += s; } m /= H; double q = 0; for (float x : r) q += (x - m) * (x - m); q = sqrt(q / H + eps); for (int i = 0; i < H; i++) r[i] = (float)((r[i] - m) / q) * lw[i] + lb[i]; return r;
    }
    const float *aem(int ch, int c) const { return ae + ((size_t)ch * VA + c) * H; }
    void emb(float *o, int t, const int32_t *cd, const vector<float> &an) { const float *a = te + (size_t)t * H; for (int i = 0; i < H; i++) o[i] = a[i] + an[i]; if (cd) for (int q = 0; q < NQ; q++) if (cd[q] != PAD) { const float *b = aem(q, cd[q]); for (int i = 0; i < H; i++) o[i] += b[i]; } }

    int pick(const float *h, int ch, float temp, Hist &hi, std::mt19937 &rng) {
        vector<float> l(VA); const float *e = aem(ch, 0); for (int c = 0; c < VA; c++, e += H) l[c] = cham(e, h, H); for (auto &p : hi.c) l[p.first] = l[p.first] < 0 ? l[p.first] * 1.2f : l[p.first] / 1.2f;
        int r; if (temp <= 0) r = (int)(std::max_element(l.begin(), l.end()) - l.begin()); else {
            vector<int> id(VA); for (int i = 0; i < VA; i++) id[i] = i; std::partial_sort(id.begin(), id.begin() + 25, id.end(), [&](int a, int b) { return l[a] > l[b]; }); double p[25], s = 0, cum = 0, z = 0; for (int i = 0; i < 25; i++) s += p[i] = exp((l[id[i]] - l[id[0]]) / temp);
            for (int i = 0; i < 25; i++) { p[i] /= s; if (cum >= 0.95) { cum += p[i]; p[i] = 0; } else cum += p[i]; z += p[i]; } double u = std::uniform_real_distribution<double>(0, z)(rng); int k = 0; for (; k < 24 && u >= p[k]; k++) u -= p[k]; while (k > 0 && p[k] <= 0) k--; r = id[k]; }
        hi.add(r); return r;
    }
    // sinh mã tiếng cho 1 đoạn phiên âm
    vector<int32_t> gen(const string &ph, const vector<float> &an, const int32_t *ref, int nr, float temp, int mx, std::mt19937 &rng) {
        vector<int> id = tk->enc(ph); id.insert(id.begin(), { STYLE, T_START }); id.push_back(T_END); int T = (int)id.size() + nr; if (T + mx > 1024) mx = 1024 - T; if (mx < 1) throw Loi("doan chu qua dai");
        Val x = so32({ 1, T, H }); float *d = x.data<float>(); for (size_t i = 0; i < id.size(); i++) emb(d + i * H, id[i], nullptr, an); for (int i = 0; i < nr; i++) emb(d + (id.size() + i) * H, REF, ref + i * NQ, an);
        vector<Val> kv = pre->run({ { "inputs_embeds", &x } }); vector<float> h(H); { auto s = kv[0].shape(); memcpy(h.data(), kv[0].data<float>() + (s[1] - 1) * H, H * 4); }
        vector<Hist> hi(NQ); vector<int32_t> out; Val one = so32({ 1, 1, H }), pos = tao({ 1, 1 }, ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64), p2 = tao({ 1, 2 }, ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64), two = so32({ 1, 2, H }), nil = so32({ 1, 8, 0, 96 }); p2.data<int64_t>()[0] = 0; p2.data<int64_t>()[1] = 1;
        vector<string> nk, nv; for (int i = 0; i < LL; i++) { nk.push_back("past_k_" + std::to_string(i)); nv.push_back("past_v_" + std::to_string(i)); }
        for (int t = 0; t < mx; t++) {
            int32_t c[NQ]; memcpy(two.data<float>(), h.data(), H * 4); memcpy(two.data<float>() + H, te + (size_t)S_START * H, H * 4);
            vector<Val> a = ac->run({ { "token_emb", &two }, { "position_ids", &p2 }, { "past_k_0", &nil }, { "past_v_0", &nil } }); vector<float> s0(a[0].data<float>(), a[0].data<float>() + H); c[0] = pick(a[0].data<float>() + H, 0, temp, hi[0], rng);
            for (int q = 1; q < NQ; q++) { memcpy(one.data<float>(), aem(q - 1, c[q - 1]), H * 4); pos.data<int64_t>()[0] = q + 1; a = ac->run({ { "token_emb", &one }, { "position_ids", &pos }, { "past_k_0", &a[1] }, { "past_v_0", &a[2] } }); c[q] = pick(a[0].data<float>(), q, temp, hi[q], rng); }
            out.insert(out.end(), c, c + NQ); int be = 0; float bs = -1e30f; for (int k = 0; k < VT; k++) { float s = cham(te + (size_t)k * H, s0.data(), H); if (s > bs) { bs = s; be = k; } } if (be == S_END || t + 1 == mx) break;
            emb(one.data<float>(), S_START, c, an); pos.data<int64_t>()[0] = T + t; vector<std::pair<string, const Val *>> f = { { "inputs_embeds", &one }, { "position_ids", &pos } }; for (int i = 0; i < LL; i++) { f.push_back({ nk[i], &kv[1 + i] }); f.push_back({ nv[i], &kv[1 + LL + i] }); }
            vector<Val> r = dec->run(f); kv.swap(r); memcpy(h.data(), kv[0].data<float>(), H * 4);
        }
        return out;
    }
    // mã tiếng -> sóng âm, từng cụm 8 khung để không ngốn bộ nhớ
    vector<float> wav(const vector<int32_t> &c) {
        if (lien && !c.empty() && c.size() <= 40 * NQ) { // cùng một kết quả với cách từng cụm
            int n = (int)c.size() / NQ; Val a = tao({ 1, n, NQ }, ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32), l = tao({ 1 }, ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32); memcpy(a.data<int32_t>(), c.data(), c.size() * 4); *l.data<int32_t>() = n; auto r = lien->run({ { "audio_codes", &a }, { "audio_code_lengths", &l } });
            for (size_t k = 0; k < r.size(); k++) if (lien->out[k] == "audio") { auto s = r[k].shape(); const float *w = r[k].data<float>(); int64_t ch = s[1], len = s[2], use = std::min<int64_t>(len, (int64_t)n * 3840); vector<float> o((size_t)use); for (int64_t i = 0; i < use; i++) { float v = 0; for (int64_t q = 0; q < ch; q++) v += w[q * len + i]; o[(size_t)i] = v / ch; } return o; }
        }
        std::map<string, Val> st; for (auto &n : cod->in) { if (n.rfind("audio_code", 0) == 0) continue; Val v = tao(cod->ish[n], cod->ity[n]); size_t k = 1; for (auto x : cod->ish[n]) k *= (size_t)x; if (n.find("positions") != string::npos) std::fill_n(v.data<int32_t>(), k, -1); else memset(v.data<char>(), 0, k * 4); st[n] = std::move(v); }
        const int CW = 8; vector<float> o; int T = (int)c.size() / NQ; for (int i = 0; i < T; i += CW) { int n = std::min(CW, T - i); Val a = tao({ 1, n, NQ }, ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32), l = tao({ 1 }, ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32); memcpy(a.data<int32_t>(), c.data() + i * NQ, (size_t)n * NQ * 4); *l.data<int32_t>() = n;
            vector<std::pair<string, const Val *>> f = { { "audio_codes", &a }, { "audio_code_lengths", &l } }; for (auto &p : st) f.push_back({ p.first, &p.second }); vector<Val> r = cod->run(f); const float *w = nullptr; int64_t ch = 1, len = 0, use = 0;
            for (size_t k = 0; k < r.size(); k++) { const string &nm = cod->out[k]; if (nm == "audio") { auto s = r[k].shape(); ch = s[1]; len = s[2]; w = r[k].data<float>(); } else if (nm == "audio_lengths") use = *r[k].data<int32_t>(); }
            if (!w) throw Loi("bo tao tieng loi"); use = std::min(use, len); for (int64_t k = 0; k < use; k++) { float s = 0; for (int64_t q = 0; q < ch; q++) s += w[q * len + k]; o.push_back(s / ch); }
            for (size_t k = 0; k < r.size(); k++) { string nm = cod->out[k]; size_t e = nm.rfind("_out_"); if (e == string::npos) continue; nm.erase(e, 4); auto z = st.find(nm); if (z == st.end()) throw Loi("bo tao tieng khac ban"); z->second = std::move(r[k]); } }
        return o;
    }
    vector<float> part(const string &tx, const vector<float> &an, const int32_t *ref, int nr, float temp, std::mt19937 &rng) {
        string ph; { std::lock_guard<std::mutex> k(mg); ph = own(sea_g2p_phonemize(g, tx.c_str(), 1)); } auto cp = cps(bare(ph)); bool al = false; for (auto c : cp) al = al || lt(c) || dg(c); if (!al) return {}; int mx = cap(ph), s = syl(cp); vector<int32_t> c = gen(ph, an, ref, nr, temp, mx, rng); vector<float> w = wav(c);
        auto bad = [&](const vector<float> &x, int n, int &b) { if (s < 1 || s > 3) { b = 0; return false; } b = bursts(x); return b > s || (s <= 2 && n >= mx - 1); }; int b = 0, n = (int)c.size() / NQ; bool xau = bad(w, n, b);
        for (int k = 0; k < 2 && xau && temp > 0; k++) { auto c2 = gen(ph, an, ref, nr, temp, mx, rng); auto w2 = wav(c2); int b2 = 0, n2 = (int)c2.size() / NQ; bool x2 = bad(w2, n2, b2); if (x2 != xau ? !x2 : (b2 < b || (b2 == b && n2 < n))) { w = w2; b = b2; n = n2; xau = x2; } } return w;
    }
    // chia bài dài thành đoạn vừa sức theo câu, dấu phẩy rồi tới khoảng trắng
    static void split(const string &tx, vector<std::pair<string, float>> &o) { // chữ, nghỉ sau đó
        const size_t MX = 230; auto c = cps(tx); size_t a = 0, n = c.size(); vector<std::pair<vector<uint32_t>, float>> q; auto put = [&](size_t e, float g) { size_t s = a; a = e; while (s < e && sp(c[s])) s++; while (e > s && sp(c[e - 1])) e--; if (e > s) q.push_back({ vector<uint32_t>(c.begin() + s, c.begin() + e), g }); else if (!q.empty()) q.back().second = std::max(q.back().second, g); };
        for (size_t i = 0; i < n; i++) { if (c[i] == '\n' || c[i] == '\r') put(i + 1, 0.7f); else if ((c[i] == '.' || c[i] == '!' || c[i] == '?' || c[i] == 0x2026) && (i + 1 == n || sp(c[i + 1]))) put(i + 1, 0.5f); else if (i + 1 - a > MX) { size_t e = 0, w = 0; for (size_t k = a + 1; k <= i; k++) if (sp(c[k])) { w = k; uint32_t p = c[k - 1]; if (k - a > 40 && (p == ',' || p == ';' || p == ':')) e = k; } put(e ? e : w > a ? w : i, 0.3f); } } put(n, 0.5f);
        for (auto &x : q) { string s = u8s(x.first, 0, x.first.size()); if (!o.empty() && o.back().second < 0.6f && cps(o.back().first).size() + x.first.size() + 1 <= MX) { o.back().first += " " + s; o.back().second = x.second; } else o.push_back({ s, x.second }); }
    }
    struct Phan { string ph; int mx = 0, s = 0, b = 0, n = 0; float nghi = 0; bool xau = false; vector<float> w; vector<int32_t> ma; };
    static bool kem(const vector<float> &x, int s, int mx, int n, int &b) { if (s < 1 || s > 3) { b = 0; return false; } b = bursts(x); return b > s || (s <= 2 && n >= mx - 1); } // câu cực ngắn hay bị nói thừa
    void dua(const vector<Phan *> &L, const vector<float> &an, const int32_t *ref, int nr, float temp, uint32_t seed, bool song) { // đọc mọi phần cùng lúc
        vector<std::unique_ptr<vnl::Cau>> C; vector<vnl::Cau *> Q; for (size_t i = 0; i < L.size(); i++) { vector<int> id = tk->enc(L[i]->ph); id.insert(id.begin(), { STYLE, T_START }); id.push_back(T_END); int T = (int)id.size() + nr, mx = L[i]->mx; if (T + mx > 1024) mx = 1024 - T; if (mx < 1) throw Loi("doan chu qua dai"); C.emplace_back(new vnl::Cau); vnl::Cau &c = *C.back(); c.T = T; c.mx = mx; c.an = an.data(); c.temp = temp; c.song = song; c.rng.seed(seed + (uint32_t)i * 7919u); c.x.resize((size_t)T * H); for (size_t k = 0; k < id.size(); k++) emb(c.x.data() + k * H, id[k], nullptr, an); for (int k = 0; k < nr; k++) emb(c.x.data() + (id.size() + k) * H, REF, ref + k * NQ, an); Q.push_back(&c); }
        ban->doc(Q); for (auto *c : Q) if (!c->loi.empty()) throw Loi(c->loi); for (size_t i = 0; i < L.size(); i++) { L[i]->w.swap(C[i]->w); L[i]->ma.swap(C[i]->ma); L[i]->n = (int)L[i]->ma.size() / NQ; }
    }
    vector<float> say(const string &tx, const float *spk, const int32_t *ref, int nr, float speed, float temp, uint32_t seed) {
        std::mt19937 rng(seed); auto an = anchor(spk); vector<std::pair<string, float>> p; split(tx, p); vector<std::pair<vector<float>, float>> W;
        if (bo) { vector<std::unique_ptr<Phan>> L; vector<Phan *> Q; for (auto &x : p) { std::unique_ptr<Phan> f(new Phan); { std::lock_guard<std::mutex> k(mg); f->ph = own(sea_g2p_phonemize(g, x.first.c_str(), 1)); } auto cp = cps(bare(f->ph)); bool al = false; for (auto c : cp) al = al || lt(c) || dg(c); if (!al) continue; f->mx = cap(f->ph); f->s = syl(cp); f->nghi = x.second; Q.push_back(f.get()); L.push_back(std::move(f)); } if (!Q.empty()) dua(Q, an, ref, nr, temp, seed, true);
            for (auto *f : Q) f->xau = kem(f->w, f->s, f->mx, f->n, f->b); for (int k = 0; k < 2 && temp > 0; k++) { vector<std::unique_ptr<Phan>> M; vector<Phan *> R, O; for (auto *f : Q) if (f->xau) { M.emplace_back(new Phan); M.back()->ph = f->ph; M.back()->mx = f->mx; M.back()->s = f->s; R.push_back(M.back().get()); O.push_back(f); } if (R.empty()) break; dua(R, an, ref, nr, temp, seed + 104729u * (k + 1), true); for (size_t i = 0; i < R.size(); i++) { Phan &a = *O[i], &b = *R[i]; b.xau = kem(b.w, b.s, b.mx, b.n, b.b); if (b.xau != a.xau ? !b.xau : (b.b < a.b || (b.b == a.b && b.n < a.n))) { a.w.swap(b.w); a.b = b.b; a.n = b.n; a.xau = b.xau; } } }
            for (auto *f : Q) W.push_back({ std::move(f->w), f->nghi }); }
        else { Cong::Vao v(cong); for (auto &x : p) { auto w = part(x.first, an, ref, nr, temp, rng); if (!w.empty()) W.push_back({ std::move(w), x.second }); } }
        vector<float> o; for (size_t i = 0; i < W.size(); i++) { auto &w = W[i].first; if (i) { int l0, t0, l1, t1; edge(W[i - 1].first, l0, t0); edge(w, l1, t1); int z = (int)(W[i - 1].second * SR) - t0 - l1; if (z > 0) o.insert(o.end(), (size_t)z, 0.f); } o.insert(o.end(), w.begin(), w.end()); }
        if (o.empty()) throw Loi("khong co chu de doc"); for (auto &x : o) x = std::max(-1.f, std::min(1.f, x)); return tempo(o, speed);
    }
};
// ---- lấy giọng từ một đoạn thu: lọc ồn -> dấu giọng 192 số -> mã tiếng mẫu
typedef std::complex<double> Cx;
void fft(const Cx *x, Cx *y, int n, int st, const vector<Cx> &w, int N) { // n chỉ gồm thừa số 2, 3, 5, 7
    if (n == 1) { y[0] = x[0]; return; } int p = n % 2 == 0 ? 2 : n % 3 == 0 ? 3 : n % 5 == 0 ? 5 : 7, m = n / p; for (int k = 0; k < p; k++) fft(x + k * st, y + k * m, m, st * p, w, N);
    Cx t[7]; int u = N / n; for (int k = 0; k < m; k++) { for (int q = 0; q < p; q++) t[q] = y[k + q * m] * w[(size_t)(q * k * u) % N]; for (int r = 0; r < p; r++) { Cx s = 0; for (int q = 0; q < p; q++) s += t[q] * w[(size_t)(q * r) % p * (N / p)]; y[k + r * m] = s; } }
}
struct Fft { int n; vector<Cx> w; explicit Fft(int k) : n(k), w(k) { for (int i = 0; i < k; i++) w[i] = std::polar(1.0, -2 * M_PI * i / k); } vector<Cx> go(const vector<Cx> &x) const { vector<Cx> y(n); fft(x.data(), y.data(), n, 1, w, n); return y; } };
double i0(double x) { double s = 1, t = 1; for (int k = 1; k < 40; k++) { t *= x * x / 4 / k / k; s += t; } return s; }
vector<float> doisr(const vector<float> &x, int a, int b) { // đổi tần số lấy mẫu bằng sinc cửa sổ Kaiser
    if (a == b) return x; const double r = (double)a / b, fc = 0.95 * std::min(1.0, (double)b / a), hw = 48 / std::min(1.0, (double)b / a), B = 10, z = i0(B); size_t n = (size_t)llround(x.size() / r); vector<float> y(n);
    int gd = a, c = b; while (c) { int t = gd % c; gd = c; c = t; } const size_t P = (size_t)(b / gd), Q = (size_t)(a / gd); const int L = (int)hw * 2 + 2; vector<vector<float>> tb(P); // P pha lặp lại
    for (size_t k = 0; k < P; k++) { double f = (double)(k * Q % P) / P; tb[k].resize(L); for (int i = 0; i < L; i++) { double d = i - L / 2 + 1 - f, u = d / hw; if (fabs(u) >= 1) continue; double v = M_PI * d * fc; tb[k][i] = (float)((fabs(v) < 1e-9 ? 1 : sin(v) / v) * fc * i0(B * sqrt(1 - u * u)) / z); } }
    for (size_t k = 0; k < n; k++) { long o = (long)(k * Q / P) - L / 2 + 1; const auto &h = tb[k % P]; double s = 0; for (int i = 0; i < L; i++) { long j = o + i; if (j >= 0 && j < (long)x.size()) s += h[i] * x[j]; } y[k] = (float)s; } return y;
}
vector<float> locon(Net &d, const vector<float> &w0) { // 44,1 kHz
    const int N = 1680, HP = 420, F = N / 2 + 1; static const Fft ft(N); vector<double> win(N); for (int i = 0; i < N; i++) win[i] = 0.5 - 0.5 * cos(2 * M_PI * i / N);
    float am = 1e-7f; for (float v : w0) am = std::max(am, fabsf(v)); vector<double> x(w0.size() + 441, 0.0); double m2 = 0; for (size_t i = 0; i < w0.size(); i++) { x[i] = w0[i] / am; m2 = std::max(m2, fabs(x[i])); } for (auto &v : x) v /= m2 + 1e-7;
    long n = (long)x.size(); vector<double> xp(n + N); for (long i = 0; i < n + N; i++) { long j = i - N / 2; if (j < 0) j = -j; if (j >= n) j = 2 * (n - 1) - j; xp[i] = x[j]; } int T = 1 + (int)(n / HP), M = T - 1; if (M < 1) throw Loi("doan thu qua ngan");
    Val a = so32({ 1, F, M }), b = so32({ 1, F, M }), c = so32({ 1, F, M }); float *pa = a.data<float>(), *pb = b.data<float>(), *pc = c.data<float>(); vector<Cx> q(N);
    for (int t = 0; t < M; t++) { for (int i = 0; i < N; i++) q[i] = xp[(size_t)t * HP + i] * win[i]; auto y = ft.go(q); for (int f = 0; f < F; f++) { double g = std::abs(y[f]); size_t k = (size_t)f * M + t; pa[k] = (float)g; pb[k] = g > 0 ? (float)(y[f].real() / g) : 1; pc[k] = g > 0 ? (float)(y[f].imag() / g) : 0; } }
    auto r = d.run({ { "mag", &a }, { "cos", &b }, { "sin", &c } }); if (r.size() < 3 || r[0].shape() != vector<int64_t>({ 1, F, M })) throw Loi("bo loc on khac ban"); const float *ra = r[0].data<float>(), *rb = r[1].data<float>(), *rc = r[2].data<float>(); vector<double> o((size_t)N + (size_t)HP * (T - 1), 0.0), ws(o.size(), 0.0);
    for (int t = 0; t < T; t++) { int u = std::min(t, M - 1); for (int f = 0; f < F; f++) { size_t k = (size_t)f * M + u; Cx v(ra[k] * rb[k], ra[k] * rc[k]); if (f == 0 || f == N / 2) v = v.real(); q[f] = std::conj(v); if (f > 0 && f < N / 2) q[N - f] = v; } auto y = ft.go(q); for (int i = 0; i < N; i++) { o[(size_t)t * HP + i] += y[i].real() / N * win[i]; ws[(size_t)t * HP + i] += win[i] * win[i]; } }
    vector<float> z(w0.size()); for (size_t i = 0; i < z.size(); i++) { size_t k = i + N / 2; z[i] = k < o.size() - N / 2 ? (float)(o[k] / std::max(ws[k], 1e-11) * am) : 0; } return z;
}
vector<float> fbank(const vector<float> &w, int &T) { // 16 kHz, 80 dải, theo Kaldi
    const int W = 400, S = 160, N = 512, M = 80; static const Fft ft(N); if ((int)w.size() < W) throw Loi("doan thu qua ngan"); T = 1 + ((int)w.size() - W) / S; auto mel = [](double f) { return 1127 * log(1 + f / 700); }; double lo = mel(20), dl = (mel(8000) - lo) / (M + 1);
    vector<vector<double>> b(M, vector<double>(N / 2, 0.0)); for (int m = 0; m < M; m++) { double l = lo + m * dl, c = l + dl, r = c + dl; for (int i = 0; i < N / 2; i++) { double x = mel(16000.0 / N * i); if (x > l && x < r) b[m][i] = x <= c ? (x - l) / (c - l) : (r - x) / (r - c); } }
    vector<float> o((size_t)T * M); vector<Cx> q(N); for (int t = 0; t < T; t++) { double x[W], s = 0; for (int i = 0; i < W; i++) s += x[i] = w[(size_t)t * S + i]; for (double &v : x) v -= s / W; for (int i = W - 1; i > 0; i--) x[i] -= 0.97 * x[i - 1]; x[0] -= 0.97 * x[0]; for (int i = 0; i < N; i++) q[i] = i < W ? x[i] * pow(0.5 - 0.5 * cos(2 * M_PI * i / (W - 1)), 0.85) : 0; auto y = ft.go(q); for (int m = 0; m < M; m++) { double e = 0; for (int i = 0; i < N / 2; i++) if (b[m][i] > 0) e += b[m][i] * std::norm(y[i]); o[(size_t)t * M + m] = (float)log(std::max(e, 1.1920928955078125e-07)); } }
    for (int m = 0; m < M; m++) { double s = 0; for (int t = 0; t < T; t++) s += o[(size_t)t * M + m]; s /= T; for (int t = 0; t < T; t++) o[(size_t)t * M + m] -= (float)s; } return o;
}
// bỏ khoảng lặng hai đầu, lấy tối đa 8 giây, cắt ở chỗ ngắt hơi để không cụt chữ
vector<float> catmau(const vector<float> &x, int sr) {
    const int h = sr / 50; int n = (int)x.size() / h; vector<double> e(std::max(n, 1), 0.0); double pk = 0; for (int i = 0; i < n; i++) { double s = 0; for (int k = 0; k < h; k++) s += (double)x[(size_t)i * h + k] * x[(size_t)i * h + k]; e[i] = sqrt(s / h); pk = std::max(pk, e[i]); } if (pk < 1e-4) throw Loi("doan thu khong co tieng"); int a = 0, b = n; while (a < n && e[a] < pk * 0.0316) a++; while (b > a && e[b - 1] < pk * 0.0316) b--; a = std::max(0, a - 1); b = std::min(n, b + 1);
    if (b - a > 400) { int best = a + 400; double v = 1e30; for (int i = a + 250; i + 8 <= a + 400; i++) { double s = 0; for (int k = 0; k < 8; k++) s += e[i + k]; if (s <= v) { v = s; best = i + 4; } } b = best; } return vector<float>(x.begin() + (size_t)a * h, x.begin() + (size_t)b * h);
}
int laygiong(const string &d, const vector<float> &w0, int sr, bool loc, float *spk, int32_t *co, int mx) {
    struct Mt { OrtEnv *e = nullptr; OrtSessionOptions *o = nullptr; ~Mt() { if (o) A()->ReleaseSessionOptions(o); if (e) A()->ReleaseEnv(e); } } m; ck(A()->CreateEnv(ORT_LOGGING_LEVEL_ERROR, "vieneu-mau", &m.e)); ck(A()->CreateSessionOptions(&m.o)); ck(A()->SetIntraOpNumThreads(m.o, 2)); ck(A()->SetInterOpNumThreads(m.o, 1)); ck(A()->DisableCpuMemArena(m.o)); ck(A()->DisableMemPattern(m.o));
    vector<float> w = w0; if (loc) { w = doisr(w, sr, 44100); sr = 44100; Net n(m.e, m.o, d + "/denoiser.onnx"); w = locon(n, w); }
    { int T = 0; auto f = fbank(doisr(w, sr, 16000), T); Net n(m.e, m.o, d + "/speaker_encoder.onnx"); Val x = so32({ 1, T, 80 }); memcpy(x.data<float>(), f.data(), f.size() * 4); auto r = n.run({ { n.in[0], &x } }); auto s = r[0].shape(); if (s.back() != SPK) throw Loi("bo nhan giong khac ban"); memcpy(spk, r[0].data<float>(), SPK * 4); for (int i = 0; i < SPK; i++) if (!std::isfinite(spk[i])) throw Loi("doan thu khong dung duoc"); }
    w = doisr(w, sr, SR); int T = ((int)w.size() + 3839) / 3840; if (T > mx) throw Loi("doan thu qua dai"); w.resize((size_t)T * 3840, 0.f); Net n(m.e, m.o, d + "/moss_audio_tokenizer_encode.onnx"); Val x = so32({ 1, 2, (int64_t)w.size() }), l = tao({ 1 }, ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32); memcpy(x.data<float>(), w.data(), w.size() * 4); memcpy(x.data<float>() + w.size(), w.data(), w.size() * 4); *l.data<int32_t>() = (int32_t)w.size();
    auto r = n.run({ { "waveform", &x }, { "input_lengths", &l } }); auto s = r[0].shape(); if (s.size() != 3 || s[1] < T || s[2] != NQ) throw Loi("bo ma tieng khac ban"); OrtTensorTypeAndShapeInfo *ti = nullptr; ck(A()->GetTensorTypeAndShape(r[0].v, &ti)); ONNXTensorElementDataType ty = ONNX_TENSOR_ELEMENT_DATA_TYPE_UNDEFINED; OrtStatus *e = A()->GetTensorElementType(ti, &ty); A()->ReleaseTensorTypeAndShapeInfo(ti); ck(e);
    for (int i = 0; i < T * NQ; i++) { int64_t c = ty == ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64 ? r[0].data<int64_t>()[i] : r[0].data<int32_t>()[i]; if (c < 0 || c >= VA) throw Loi("bo ma tieng khac ban"); co[i] = (int32_t)c; } return T;
}
template <class F> int64_t safe(char *err, int n, F f) { try { return f(); } catch (const std::exception &e) { snprintf(err, (size_t)n, "%s", e.what()); } catch (...) { snprintf(err, (size_t)n, "loi la"); } return -1; }
}

extern "C" {
void *vn_open(const char *dir, int th, char *err, int n) { Eng *e = nullptr; safe(err, n, [&] { e = new Eng(dir, th); return (int64_t)0; }); return e; }
void vn_close(void *h) { delete (Eng *)h; }
int64_t vn_say(void *h, const char *t, const float *spk, const int32_t *c, int nr, float speed, float temp, uint32_t seed, float **out, char *err, int n) {
    *out = nullptr; return safe(err, n, [&] { auto w = ((Eng *)h)->say(t, spk, c, nr, speed, temp, seed); *out = (float *)malloc(w.size() * 4 + 4); if (!*out) throw Loi("het bo nho"); memcpy(*out, w.data(), w.size() * 4); return (int64_t)w.size(); });
}
int vn_clone(const char *d, const float *w, int64_t n, int sr, int trim, int loc, float *spk, int32_t *co, int mx, char *err, int el) { return (int)safe(err, el, [&] { vector<float> x(w, w + n); if (trim) x = catmau(x, sr); return (int64_t)laygiong(d, x, sr, loc != 0, spk, co, mx); }); }
int vn_stat(void *h, int64_t *o, int n) { Eng *E = (Eng *)h; int64_t v[8] = { E->bo ? 1 : 0, vnl::chip(), 0, 0, 0, 0, 0, 0 }; if (E->bo) { v[2] = E->bo->khung; for (int i = 0; i < vnl::DO_N; i++) v[3 + i] = E->bo->gio[i]; } for (int i = 0; i < n && i < 8; i++) o[i] = v[i]; return 0; }
const char *vn_vibo(void *h) { return ((Eng *)h)->vibo.c_str(); }
int vn_ids(void *h, const char *p, int32_t *o, int mx) { auto v = ((Eng *)h)->tk->enc(p); int n = std::min(mx, (int)v.size()); for (int i = 0; i < n; i++) o[i] = v[i]; return n; }
int vn_codes(void *h, const char *p, const float *spk, const int32_t *c, int nr, int32_t *o, int mx) { char e[400]; return (int)safe(e, 400, [&] { Eng *E = (Eng *)h; std::mt19937 rng(1); vector<int32_t> v; if (E->bo) { Eng::Phan f; f.ph = p; f.mx = cap(p); E->dua({ &f }, E->anchor(spk), c, nr, 0, 1, false); v.swap(f.ma); } else v = E->gen(p, E->anchor(spk), c, nr, 0, cap(p), rng); int n = std::min(mx, (int)v.size()); memcpy(o, v.data(), (size_t)n * 4); return (int64_t)n; }); }
}
