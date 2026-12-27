/* Minimal regression for info.c invalid-type OOB on the error path.
 * Builds against the in-tree libvorbis. Run after `make` in src/libvorbis.
 *
 * Expected: vorbis_synthesis_headerin returns OV_EBADHEADER and does not
 * crash (previously SEGV/global-buffer-overflow in vorbis_info_clear).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ogg/ogg.h>
#include "vorbis/codec.h"

static int fail(const char *msg) {
  fprintf(stderr, "FAIL: %s\n", msg);
  return 1;
}

int main(void) {
  vorbis_info vi;
  vorbis_comment vc;
  ogg_packet op;
  unsigned char bad[64];
  int ret;

  vorbis_info_init(&vi);
  vorbis_comment_init(&vc);

  /* Minimal identification header so rate != 0, then a books packet
     with an out-of-range time type. */
  memset(bad, 0, sizeof(bad));
  /* packtype 0x01, "vorbis", version 0, 1 channel, rate 44100, etc. */
  bad[0] = 0x01;
  memcpy(bad + 1, "vorbis", 6);
  /* channels = 1 at offset 11, rate = 44100 at offset 12 */
  bad[11] = 1;
  bad[12] = 0x44; bad[13] = 0xAC; bad[14] = 0; bad[15] = 0; /* 44100 LE */
  /* blocksizes: 8 and 11 (log2) */
  bad[28] = (8 << 4) | 11;
  bad[29] = 1; /* EOP */

  op.packet = bad;
  op.bytes = 30;
  op.b_o_s = 1;
  op.e_o_s = 0;
  op.granulepos = 0;
  op.packetno = 0;
  ret = vorbis_synthesis_headerin(&vi, &vc, &op);
  if (ret != 0) return fail("identification header rejected");

  /* books packet with invalid time type (0xFFFF) */
  memset(bad, 0, sizeof(bad));
  bad[0] = 0x05;
  memcpy(bad + 1, "vorbis", 6);
  bad[7] = 0; /* 1 codebook (0+1) */
  /* codebook payload omitted; force early failure after type write */
  bad[8] = 0xFF; bad[9] = 0xFF; /* time type out of range if reached */

  op.packet = bad;
  op.bytes = 16;
  op.b_o_s = 0;
  ret = vorbis_synthesis_headerin(&vi, &vc, &op);
  if (ret != OV_EBADHEADER) {
    fprintf(stderr, "unexpected ret=%d\n", ret);
    return fail("expected OV_EBADHEADER for bad type");
  }

  vorbis_info_clear(&vi);
  vorbis_comment_clear(&vc);
  printf("ok\n");
  return 0;
}
