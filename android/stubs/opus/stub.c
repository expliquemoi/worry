#include <opus/opus.h>

#include <stdlib.h>

/* Temporary Opus stand-in: see opus/opus.h. */

struct OpusDecoder {
    int channels;
};

struct OpusEncoder {
    int channels;
};

OpusDecoder *opus_decoder_create(opus_int32 sample_rate, int channels, int *error)
{
    (void)sample_rate;
    OpusDecoder *decoder = calloc(1, sizeof(*decoder));
    if (!decoder) {
        if (error) *error = -1;
        return NULL;
    }
    decoder->channels = channels;
    if (error) *error = OPUS_OK;
    return decoder;
}

int opus_decoder_destroy(OpusDecoder *decoder)
{
    free(decoder);
    return OPUS_OK;
}

int opus_decode(OpusDecoder *decoder, const unsigned char *data, opus_int32 length, opus_int16 *pcm,
                int frame_size, int decode_fec)
{
    (void)decoder;
    (void)data;
    (void)length;
    (void)frame_size;
    (void)decode_fec;
    if (pcm) pcm[0] = 0;
    return -1;
}

int opus_decoder_ctl(OpusDecoder *decoder, int request, ...)
{
    (void)decoder;
    (void)request;
    return OPUS_OK;
}

OpusEncoder *opus_encoder_create(opus_int32 sample_rate, int channels, int application, int *error)
{
    (void)sample_rate;
    (void)application;
    OpusEncoder *encoder = calloc(1, sizeof(*encoder));
    if (!encoder) {
        if (error) *error = -1;
        return NULL;
    }
    encoder->channels = channels;
    if (error) *error = OPUS_OK;
    return encoder;
}

int opus_encoder_destroy(OpusEncoder *encoder)
{
    free(encoder);
    return OPUS_OK;
}

opus_int32 opus_encode(OpusEncoder *encoder, const opus_int16 *pcm, int frame_size, unsigned char *data,
                       opus_int32 max_data_bytes)
{
    (void)encoder;
    (void)pcm;
    (void)frame_size;
    (void)data;
    (void)max_data_bytes;
    return -1;
}

int opus_encoder_ctl(OpusEncoder *encoder, int request, ...)
{
    (void)encoder;
    (void)request;
    return OPUS_OK;
}
