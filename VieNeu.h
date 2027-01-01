#ifndef VIENEU_H
#define VIENEU_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/// Bộ chạy VieNeu-TTS v3 Turbo trên máy (viết lại từ bản Python Apache 2.0 của Phạm Nguyễn Ngọc Bảo).
/// dir chứa các tệp mẫu (giữ đúng tên gốc) và sea_g2p.bin. Trả về NULL nếu lỗi.
void * _Nullable vn_open(const char * _Nonnull dir, int threads, char * _Nonnull err, int errlen);
void vn_close(void * _Nullable h);
/// đọc chữ ra tiếng 48 kHz, 1 kênh. spk: 192 số, codes: frames x 16. temp 0 = không ngẫu nhiên.
/// trả về số mẫu, -1 nếu lỗi. *out giải phóng bằng free()
int64_t vn_say(void * _Nonnull h, const char * _Nonnull text, const float * _Nonnull spk, const int32_t * _Nonnull codes, int frames,
               float speed, float temp, uint32_t seed, float * _Nullable * _Nonnull out, char * _Nonnull err, int errlen);
/// lấy giọng từ đoạn thu 1 kênh: trả về số khung mã tiếng (mỗi khung 16 số), -1 nếu lỗi. spk nhận 192 số, codes cần chỗ cho max x 16 số
int vn_clone(const char * _Nonnull dir, const float * _Nonnull wav, int64_t n, int sr, int trim, int denoise, float * _Nonnull spk, int32_t * _Nonnull codes, int max, char * _Nonnull err, int errlen);
/// số đo: [0] 1 nếu chạy bằng lõi riêng, [1] loại lệnh của chip, [2] số khung đã tạo, [3..6] phần triệu giây cho mở đầu, thân, âm, sóng
int vn_stat(void * _Nonnull h, int64_t * _Nonnull out, int n);
/// vì sao không dùng được lõi riêng (rỗng nếu đang dùng)
const char * _Nonnull vn_vibo(void * _Nonnull h);
/// dùng để kiểm tra: chữ -> mã chữ; phiên âm -> mã tiếng (không ngẫu nhiên)
int vn_ids(void * _Nonnull h, const char * _Nonnull phones, int32_t * _Nonnull out, int max);
int vn_codes(void * _Nonnull h, const char * _Nonnull phones, const float * _Nonnull spk, const int32_t * _Nonnull codes, int frames, int32_t * _Nonnull out, int max);
#ifdef __cplusplus
}
#endif
#endif
