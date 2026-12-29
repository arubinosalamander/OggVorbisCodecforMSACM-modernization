#include <vorbis/vorbisenc.h>
#include <ogg/ogg.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>

namespace {
bool drain(vorbis_dsp_state& dsp, vorbis_block& block,
           ogg_stream_state& stream, unsigned long& pages) {
  ogg_packet packet{};
  ogg_page page{};
  while (vorbis_analysis_blockout(&dsp, &block) == 1) {
    if (vorbis_analysis(&block, nullptr) != 0) return false;
    if (vorbis_bitrate_addblock(&block) != 0) return false;
    while (vorbis_bitrate_flushpacket(&dsp, &packet)) {
      if (ogg_stream_packetin(&stream, &packet) != 0) return false;
      while (ogg_stream_pageout(&stream, &page)) ++pages;
    }
  }
  return true;
}

bool encode_at_rate(long rate) {
  vorbis_info info{};
  vorbis_comment comment{};
  vorbis_dsp_state dsp{};
  vorbis_block block{};
  ogg_stream_state stream{};
  bool info_ready = false, comment_ready = false, dsp_ready = false;
  bool block_ready = false, stream_ready = false;
  bool ok = false;
  unsigned long pages = 0;

  vorbis_info_init(&info);
  info_ready = true;
  if (vorbis_encode_init_vbr(&info, 2, rate, 0.4f) != 0) {
    std::fprintf(stderr, "vorbis_encode_init_vbr rejected %ld Hz\n", rate);
    goto cleanup;
  }

  vorbis_comment_init(&comment);
  comment_ready = true;
  if (vorbis_analysis_init(&dsp, &info) != 0) goto cleanup;
  dsp_ready = true;
  if (vorbis_block_init(&dsp, &block) != 0) goto cleanup;
  block_ready = true;
  if (ogg_stream_init(&stream, 0x564F5200 + static_cast<int>(rate / 1000)) != 0)
    goto cleanup;
  stream_ready = true;

  {
    ogg_packet header{}, header_comment{}, header_codebook{};
    ogg_page page{};
    if (vorbis_analysis_headerout(&dsp, &comment, &header,
                                  &header_comment, &header_codebook) != 0)
      goto cleanup;
    if (ogg_stream_packetin(&stream, &header) != 0 ||
        ogg_stream_packetin(&stream, &header_comment) != 0 ||
        ogg_stream_packetin(&stream, &header_codebook) != 0)
      goto cleanup;
    while (ogg_stream_flush(&stream, &page)) ++pages;
  }

  {
    uint32_t random_state = 0x9e3779b9u ^ static_cast<uint32_t>(rate);
    const long total_frames = rate / 4;
    for (long offset = 0; offset < total_frames;) {
      const int count = static_cast<int>(
          std::min<long>(1024, total_frames - offset));
      float** audio = vorbis_analysis_buffer(&dsp, count);
      if (!audio) goto cleanup;
      for (int i = 0; i < count; ++i) {
        for (int channel = 0; channel < 2; ++channel) {
          random_state ^= random_state << 13;
          random_state ^= random_state >> 17;
          random_state ^= random_state << 5;
          const int sample = static_cast<int>((random_state >> 16) & 0xffffu) - 32768;
          audio[channel][i] = static_cast<float>(sample) / 32768.0f;
        }
      }
      vorbis_analysis_wrote(&dsp, count);
      if (!drain(dsp, block, stream, pages)) goto cleanup;
      offset += count;
    }
    vorbis_analysis_wrote(&dsp, 0);
    if (!drain(dsp, block, stream, pages)) goto cleanup;
  }

  {
    ogg_page page{};
    while (ogg_stream_flush(&stream, &page)) ++pages;
  }
  ok = pages >= 2;

cleanup:
  if (stream_ready) ogg_stream_clear(&stream);
  if (block_ready) vorbis_block_clear(&block);
  if (dsp_ready) vorbis_dsp_clear(&dsp);
  if (comment_ready) vorbis_comment_clear(&comment);
  if (info_ready) vorbis_info_clear(&info);
  if (!ok) std::fprintf(stderr, "Vorbis high-rate encode failed at %ld Hz\n", rate);
  else std::printf("Vorbis high-rate encode passed at %ld Hz (%lu Ogg pages)\n",
                   rate, pages);
  return ok;
}
}  // namespace

int main() {
  return encode_at_rate(96000) && encode_at_rate(192000) ? 0 : 1;
}
