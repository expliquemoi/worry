#pragma once

#include <stdint.h>

/* Temporary Opus stand-in while the Android port has no libopus build yet:
 * the stream's sound and the menu music stay silent, and the app starts. */

#ifdef __cplusplus
extern "C" {
#endif

typedef int32_t opus_int32;
typedef int16_t opus_int16;
typedef int opus_error;

typedef struct OpusDecoder OpusDecoder;
typedef struct OpusEncoder OpusEncoder;

#define OPUS_OK 0
#define OPUS_APPLICATION_VOIP 2048
#define OPUS_SIGNAL_VOICE 3001
#define OPUS_SET_BITRATE(x) 4002
#define OPUS_SET_COMPLEXITY(x) 4010
#define OPUS_SET_SIGNAL(x) 4024
#define OPUS_RESET_STATE 4028

OpusDecoder *opus_decoder_create(opus_int32 sample_rate, int channels, int *error);
int opus_decoder_destroy(OpusDecoder *decoder);
int opus_decode(OpusDecoder *decoder, const unsigned char *data, opus_int32 length, opus_int16 *pcm,
                int frame_size, int decode_fec);
int opus_decoder_ctl(OpusDecoder *decoder, int request, ...);

OpusEncoder *opus_encoder_create(opus_int32 sample_rate, int channels, int application, int *error);
int opus_encoder_destroy(OpusEncoder *encoder);
opus_int32 opus_encode(OpusEncoder *encoder, const opus_int16 *pcm, int frame_size, unsigned char *data,
                       opus_int32 max_data_bytes);
int opus_encoder_ctl(OpusEncoder *encoder, int request, ...);

#ifdef __cplusplus
}
#endif
