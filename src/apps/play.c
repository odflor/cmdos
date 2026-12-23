#include <string.h>
#include "../locale/locale.h"
#include "music.h"
#include "dos-path.h"
#include "sidplayer.h"

int main(void)
{
    char *args, *mode_name;
    Path path;
    unsigned char device, mode = 0, result;

    mus_call(KRNL_ARGS);
    device = KRNL_REQUEST.y;
    args = (char*)KRNL_REQUEST.data;
    if (!dos_path(dos_next_word(&args), device, 0, &path) ||
        !mus_name(path.name, 1)) goto usage;
    device = path.device;
    mode_name = dos_next_word(&args);
    if (*dos_next_word(&args)) goto usage;
    if (*mode_name) {
        mode = mus_sound_mode(mode_name);
        if (mode == 255) goto usage;
    }
    result = sidplayer_load(path.name, device);
    if (result) {
        mus_print(result == MUS_INVALID ? TXT_MUS_INVALID "\r\n" : TXT_MUS_READ_FAILED "\r\n");
        return 1;
    }
    mus_print(path.name);
    mus_print("\r\n");
    sidplayer_play(mode);
    return 0;

usage:
    mus_print(TXT_MUS_USAGE "\r\n");
    mus_print(TXT_PLAY_HELP "\r\n");
    return 1;
}
