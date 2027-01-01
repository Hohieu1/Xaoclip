#include "VieNeu.cpp"
#include <numeric>
extern "C" {
int t_ph(void *h, const char *t, char *o, int n) { Eng *E = (Eng *)h; string s = Eng::own(sea_g2p_phonemize(E->g, t, 1)); snprintf(o, n, "%s", s.c_str()); return (int)s.size(); }
int t_emb(void *h, const char *ph, const float *spk, const int32_t *ref, int nr, float *x) { Eng *E = (Eng *)h; auto an = E->anchor(spk); vector<int> id = E->tk->enc(ph); id.insert(id.begin(), { STYLE, T_START }); id.push_back(T_END); for (size_t k = 0; k < id.size(); k++) E->emb(x + k * H, id[k], nullptr, an); for (int k = 0; k < nr; k++) E->emb(x + (id.size() + k) * H, REF, ref + k * NQ, an); return (int)id.size() + nr; }
int t_than(void *h, const float *x, int T, float *o) { char e[400]; return (int)safe(e, 400, [&] { Eng *E = (Eng *)h; vnl::Cau c; c.T = T; c.cap = T + 1; c.kv.assign((size_t)LL * 8 * c.cap * 64, 0.f); vector<vnl::Cau *> A(T, &c); vector<int> p(T); std::iota(p.begin(), p.end(), 0); vector<float> X(x, x + (size_t)T * H); vnl::Nhap S; E->bo->than(A, p, X.data(), S); for (int i = 0; i < T; i++) vnl::chuan(X.data() + (size_t)i * H, E->bo->nf, o + (size_t)i * H, H); return (int64_t)T; }); }
int t_am(void *h, const float *hd, const int32_t *cd, float *o) { char e[400]; return (int)safe(e, 400, [&] { Eng *E = (Eng *)h; vnl::Bo &b = *E->bo; vnl::Cau c; c.ak.assign(8 * 17 * 96, 0.f); c.av = c.ak; vector<vnl::Cau *> A(1, &c); vnl::Nhap S; vector<float> X(2 * H); memcpy(X.data(), hd, H * 4); memcpy(X.data() + H, E->te + (size_t)5 * H, H * 4); b.lopam(A, 0, 2, X.data(), S); memcpy(o, X.data(), 2 * H * 4); for (int q = 1; q < 16; q++) { memcpy(X.data(), E->ae + ((size_t)(q - 1) * VA + cd[q - 1]) * H, H * 4); b.lopam(A, q + 1, 1, X.data(), S); memcpy(o + (size_t)(q + 1) * H, X.data(), H * 4); } return (int64_t)17; }); }
int64_t t_song(void *h, const int32_t *c, int n, float *o) { char e[400]; int64_t r = safe(e, 400, [&] { auto w = ((Eng *)h)->bo->song(c, n); memcpy(o, w.data(), w.size() * 4); return (int64_t)w.size(); }); if (r < 0) puts(e); return r; }
int64_t t_songcu(void *h, const int32_t *c, int n, float *o) { char e[400]; int64_t r = safe(e, 400, [&] { auto w = ((Eng *)h)->wav(vector<int32_t>(c, c + n * 16)); memcpy(o, w.data(), w.size() * 4); return (int64_t)w.size(); }); if (r < 0) puts(e); return r; }
const char *t_vi(void *h) { return ((Eng *)h)->vibo.c_str(); }
void t_chip(int c) { vnl::chip() = c; }
}
