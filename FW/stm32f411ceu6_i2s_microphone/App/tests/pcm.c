#include "pcm.h"
#include <assert.h>
#include <string.h>
int main(void) {
    uint8_t data[6];
    assert(pack_sample(data, 0x8000, 0x00ff, 24, 65536) == 3);
    pack_sample(data+3, 0x7fff, 0xffff, 24, 65536);
    assert(!memcmp(data, (uint8_t[]){0,0,128,255,255,127}, 6));
    assert(pack_sample(data, 0x8000, 0, 16, 32768) == 2);
    pack_sample(data+2, 0xffff, 0xffff, 16, 0);
    assert(!memcmp(data, (uint8_t[]){0,192,0,0}, 4));
}
