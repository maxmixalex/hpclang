#include <hpclang/sound.h>
#include <stddef.h>

int main(void)
{
    return hpclang_sound_play(880, 100, NULL, NULL) == 0 ? 0 : 1;
}
