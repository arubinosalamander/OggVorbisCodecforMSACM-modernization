/* Regression for info.c invalid time-type on the error path.
 *
 * Builds with AddressSanitizer against the in-tree libogg/libvorbis.
 * On the fixed info.c this returns 0 (prints "ok"). On the pre-fix
 * info.c (e.g. 1556867) it SEGV/global-buffer-overflows inside
 * vorbis_info_clear.
 *
 * Also rejects zero-dimensional codebooks for maptype 0 and maptype 1.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ogg/ogg.h>
#include "vorbis/codec.h"

static int fail(const char *msg, int ret) {
  fprintf(stderr, "FAIL: %s (ret=%d)\n", msg, ret);
  return 1;
}

static int feed(vorbis_info *vi, vorbis_comment *vc, oggpack_buffer *opb, int type, int bos) {
  ogg_packet op;
  unsigned char *buf;
  long bytes;

  bytes = oggpack_bytes(opb);
  buf = (unsigned char *)malloc((size_t)bytes);
  if (!buf) return -1;
  memcpy(buf, opb->buffer, (size_t)bytes);

  memset(&op, 0, sizeof(op));
  op.packet = buf;
  op.bytes = bytes;
  op.b_o_s = bos;
  op.e_o_s = 0;
  op.granulepos = 0;
  op.packetno = 0;

  int ret = vorbis_synthesis_headerin(vi, vc, &op);
  free(buf);
  return ret;
}


static int check_zero_dim_codebook(int maptype) {
  vorbis_info vi;
  vorbis_comment vc;
  oggpack_buffer opb;
  int ret;

  vorbis_info_init(&vi);
  vorbis_comment_init(&vc);

  oggpack_writeinit(&opb);
  oggpack_write(&opb, 5, 8);
  oggpack_write(&opb, 'v', 8);
  oggpack_write(&opb, 'o', 8);
  oggpack_write(&opb, 'r', 8);
  oggpack_write(&opb, 'b', 8);
  oggpack_write(&opb, 'i', 8);
  oggpack_write(&opb, 's', 8);
  oggpack_write(&opb, 0, 8);                 /* one codebook */
  oggpack_write(&opb, 0x564342, 24);         /* codebook sync */
  oggpack_write(&opb, 0, 16);                /* invalid dimension */
  oggpack_write(&opb, 1, 24);                /* one entry */
  oggpack_write(&opb, 0, 1);                 /* unordered */
  oggpack_write(&opb, 0, 1);                 /* no sparse entries */
  oggpack_write(&opb, 0, 5);                 /* codeword length - 1 */
  oggpack_write(&opb, maptype, 4);
  if (maptype == 1) {
    oggpack_write(&opb, 0, 32);              /* q_min */
    oggpack_write(&opb, 0, 32);              /* q_delta */
    oggpack_write(&opb, 0, 4);               /* q_quant - 1 */
    oggpack_write(&opb, 0, 1);               /* q_sequencep */
  }

  ret = feed(&vi, &vc, &opb, 5, 0);
  oggpack_writeclear(&opb);
  vorbis_comment_clear(&vc);
  vorbis_info_clear(&vi);
  if (ret != OV_EBADHEADER) {
    fprintf(stderr, "FAIL: dim=0 maptype=%d should be rejected (ret=%d)\\n", maptype, ret);
    return 1;
  }
  return 0;
}

int main(void) {
  vorbis_info vi;
  vorbis_comment vc;
  oggpack_buffer opb;
  int ret;

  vorbis_info_init(&vi);
  vorbis_comment_init(&vc);

  /* 1. Identification header (type 1, b_o_s=1) */
  oggpack_writeinit(&opb);
  oggpack_write(&opb, 1, 8);                 /* packet type */
  oggpack_write(&opb, 'v', 8);
  oggpack_write(&opb, 'o', 8);
  oggpack_write(&opb, 'r', 8);
  oggpack_write(&opb, 'b', 8);
  oggpack_write(&opb, 'i', 8);
  oggpack_write(&opb, 's', 8);
  oggpack_write(&opb, 0, 32);                /* version */
  oggpack_write(&opb, 1, 8);                 /* channels */
  oggpack_write(&opb, 44100, 32);            /* rate */
  oggpack_write(&opb, 0, 32);                /* bitrate_upper */
  oggpack_write(&opb, 0, 32);                /* bitrate_nominal */
  oggpack_write(&opb, 0, 32);                /* bitrate_lower */
  oggpack_write(&opb, 8, 4);                 /* blocksize0 */
  oggpack_write(&opb, 11, 4);                /* blocksize1 */
  oggpack_write(&opb, 1, 1);                 /* framing */
  ret = feed(&vi, &vc, &opb, 1, 1);
  oggpack_writeclear(&opb);
  if (ret != 0) return fail("identification header", ret);

  /* 2. Comment header (type 3) */
  oggpack_writeinit(&opb);
  oggpack_write(&opb, 3, 8);
  oggpack_write(&opb, 'v', 8);
  oggpack_write(&opb, 'o', 8);
  oggpack_write(&opb, 'r', 8);
  oggpack_write(&opb, 'b', 8);
  oggpack_write(&opb, 'i', 8);
  oggpack_write(&opb, 's', 8);
  oggpack_write(&opb, 0, 32);                /* vendor length */
  oggpack_write(&opb, 0, 32);                /* comment count */
  oggpack_write(&opb, 1, 1);                 /* framing */
  ret = feed(&vi, &vc, &opb, 3, 0);
  oggpack_writeclear(&opb);
  if (ret != 0) return fail("comment header", ret);

  /* Reject dim=0 before maptype-specific code can loop or divide by zero. */
  if (check_zero_dim_codebook(0)) return 1;
  if (check_zero_dim_codebook(1)) return 1;

  /* 3. Setup header (type 5) with invalid time type */
  oggpack_writeinit(&opb);
  oggpack_write(&opb, 5, 8);
  oggpack_write(&opb, 'v', 8);
  oggpack_write(&opb, 'o', 8);
  oggpack_write(&opb, 'r', 8);
  oggpack_write(&opb, 'b', 8);
  oggpack_write(&opb, 'i', 8);
  oggpack_write(&opb, 's', 8);
  oggpack_write(&opb, 0, 8);                 /* codebook count - 1 */
  /* minimal codebook */
  oggpack_write(&opb, 0x564342, 24);         /* sync */
  oggpack_write(&opb, 1, 16);                /* dimensions */
  oggpack_write(&opb, 1, 24);                /* entries */
  oggpack_write(&opb, 0, 1);                 /* ordered */
  oggpack_write(&opb, 0, 1);                 /* sparse */
  oggpack_write(&opb, 0, 5);                 /* length - 1 */
  oggpack_write(&opb, 0, 4);                 /* maptype */
  oggpack_write(&opb, 0, 6);                 /* time count - 1 */
  oggpack_write(&opb, 0xFFFF, 16);           /* invalid time type */
  ret = feed(&vi, &vc, &opb, 5, 0);
  oggpack_writeclear(&opb);
  if (ret != OV_EBADHEADER) return fail("expected OV_EBADHEADER for bad time type", ret);

  vorbis_comment_clear(&vc);
  vorbis_info_clear(&vi);
  printf("ok\n");
  return 0;
}
