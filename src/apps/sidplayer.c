#include <cbm.h>
#include <string.h>
#include "sidplayer.h"
#include "file-progress.h"

#define SID_HALT 0x4F
#define SID_MISSING 5

/* Raw files remain data. Neither the PRG load word nor voice bytes are executed. */
#ifdef MUS_PLAYER
#define SID_FILE_SPACE ((30u * 1024u + 768u))
#else
#define SID_FILE_SPACE (12u * 1024u)
#endif
static unsigned char files[SID_FILE_SPACE];
#define sid_read_byte(offset) files[(offset)]
static unsigned int starts[6], ends[6], words_start, words_end, word_pos;

struct voice {
    unsigned int pos, left, repeat, caller, phrases[16], width, pitch, release_at;
    unsigned char repeat_count, tempo, utility, attack_decay, sustain_release;
    unsigned char wave, control, legato, point, note, gate;
    signed char transpose, pulse_slide;
    int detune;
};

static struct voice voices[6];
static unsigned char filter_route[2];
static unsigned char lyric_flag;
static char lyric[MUS_CUE_WIDTH + 1];

static unsigned int word(unsigned int offset)
{
    return sid_read_byte(offset) | ((unsigned int)sid_read_byte(offset + 1) << 8);
}

static void companion(char* destination, const char* name, const char* suffix)
{
    strcpy(destination, name);
    strcpy(strrchr(destination, '.'), suffix);
}

static unsigned char read_file(const char* name, unsigned char device,
                               unsigned int start, unsigned int* end)
{
    unsigned int offset = start;
    unsigned char handle, count, result = MUS_OK;

    handle = mus_open(name, device, CBM_T_PRG, KRNL_DISK_READ_OPEN);
    if (!handle) {
        handle = mus_open(name, device, CBM_T_SEQ, KRNL_DISK_READ_OPEN);
        if (!handle) return KRNL_REQUEST.result == KRNL_DISK_NOT_FOUND ? SID_MISSING : MUS_ERROR;
    }
    for (;;) {
        KRNL_REQUEST.x = handle;
        KRNL_REQUEST.count = KRNL_BUFFER_SIZE;
        mus_call(KRNL_DISK_READ);
        count = KRNL_REQUEST.result;
        if (count == KRNL_DISK_ERROR || count > SID_FILE_SPACE - offset) {
            result = MUS_ERROR;
            break;
        }
        if (!count) break;
        memcpy(files + offset, KRNL_REQUEST.data, count);
#ifndef MUS_PLAYER
        file_progress_tick();
#endif
        offset += count;
    }
    if (mus_close(handle, 0)) return MUS_ERROR;
    *end = offset;
    return result;
}

static unsigned char voice_ranges(unsigned int base, unsigned int end, unsigned char first)
{
    unsigned int next, size;
    unsigned char i;

    if (end - base < 14) return 0;
    next = base + 8;
    for (i = 0; i < 3; ++i) {
        size = word(base + 2 + i * 2);
        if (size < 2 || (size & 1) || size > end - next) return 0;
        starts[first + i] = next;
        next += size;
        ends[first + i] = next;
        if (sid_read_byte(next - 2) != 1 || sid_read_byte(next - 1) != SID_HALT) return 0;
    }
    return 1;
}

static unsigned char read_companion(const char* name, unsigned char device,
                                    unsigned char stereo, unsigned int start,
                                    unsigned int* next)
{
    char path[17];
    unsigned char result;
    companion(path, name, stereo ? ".str" : ".wds");
    result = read_file(path, device, start, next);
    if (result != SID_MISSING) return result;
    companion(path, name, stereo ? ".STR" : ".WDS");
    return read_file(path, device, start, next);
}

unsigned char sidplayer_load(const char* name, unsigned char device)
{
    unsigned int end, next;
    unsigned char result;

    memset(ends, 0, sizeof(ends));
    words_start = words_end = 0;
    result = read_file(name, device, 0, &end);
    if (result) return MUS_ERROR;
    if (!voice_ranges(0, end, 0)) return MUS_INVALID;
#ifndef MUS_PLAYER
    if (compose_tracks > 3)
#endif
    {
        result = read_companion(name, device, 1, end, &next);
        if (!result) {
            if (!voice_ranges(end, next, 3)) return MUS_INVALID;
            end = next;
        } else if (result != SID_MISSING) return result;
    }
    result = read_companion(name, device, 0, end, &next);
    if (!result && next - end >= 3) {
        words_end = next;
        /* The title ends at RETURN in both raw text and PRGs with a load word.
           Start there even when the raw title starts with an empty line. */
        if (sid_read_byte(end) != 13 && sid_read_byte(end + 1) == 0) end += 2;
        while (end < next && sid_read_byte(end) != 13) ++end;
        if (end < next) ++end;
        words_start = end;
    } else if (result && result != SID_MISSING) return result;
    return MUS_OK;
}

static void advance_words(void)
{
    unsigned char size = 0, ch;

    if (word_pos >= words_end) return;
    while (word_pos < words_end && (ch = sid_read_byte(word_pos)) != 0) {
        ++word_pos;
        if (ch == 13) break;
        if (ch >= 0xC1 && ch <= 0xDA) ch &= 0x7F;
        if (ch == 0xA0) ch = ' ';
        if (size < MUS_CUE_WIDTH && ch >= 32 && ch < 127 &&
            (size || ch != ' ')) lyric[size++] = ch;
    }
    lyric[size] = 0;
    lyric_flag = 1;
}

static void init_voices(void)
{
    unsigned char i;

    memset(voices, 0, sizeof(voices));
    for (i = 0; i < 6; ++i) {
        voices[i].pos = starts[i];
        voices[i].repeat = starts[i];
        voices[i].tempo = 144;
        voices[i].utility = 4;
        voices[i].wave = 0x10;
        voices[i].width = 2048;
        voices[i].attack_decay = 0x20;
        voices[i].sustain_release = 0xF5;
        voices[i].point = 4;
    }
    word_pos = words_start;
    lyric_flag = 0;
}

static void chip_command(unsigned char chip, unsigned char b, unsigned char mask)
{
    volatile unsigned char* sid = mus_sid(chip);
    static unsigned char filter[2], volume[2];

    if (!mask) { filter[chip] = 0; volume[chip] = MUS_START_VOLUME; }
    else if ((b & 15) == 14) volume[chip] = b >> 4;
    else if ((b & 31) == 23) filter[chip] = (filter[chip] & 128) | ((b & 224) >> 1);
    else if ((b & 0xF0) == 0x50) filter[chip] = (filter[chip] & 112) | (b & 8 ? 128 : 0);
    sid[24] = filter[chip] | volume[chip];
}

static void command(struct voice* v, unsigned char i, unsigned char a, unsigned char b,
                    unsigned char audio)
{
    static const unsigned char waveform[8] = {128, 16, 32, 48, 64, 80, 96, 112};
    unsigned char j, low = b & 15, hi = b >> 4;
    volatile unsigned char* sid = audio ? mus_sid(i / 3) : 0;

    if (a == 1) {
        if (low == 0) v->attack_decay = (v->attack_decay & 240) | hi;
        else if ((b & 7) == 4) {
            if (b & 128) v->sustain_release = (v->sustain_release & 15) | ((b & 120) << 1);
            else v->attack_decay = (v->attack_decay & 15) | ((b & 120) << 1);
        } else if (low == 8) v->sustain_release = (v->sustain_release & 240) | hi;
        else if ((b & 31) == 7) v->wave = waveform[b >> 5];
        else if (low == 6) v->phrases[hi] = v->pos;
        else if (low == 2 && v->phrases[hi] && !v->caller) {
            v->caller = v->pos; v->pos = v->phrases[hi];
        } else if (b == 0x2F && v->caller) {
            v->pos = v->caller; v->caller = 0;
        } else if (b == 0x0F && v->repeat_count != 1) {
            if (v->repeat_count) --v->repeat_count;
            v->pos = v->repeat;
        } else if (b == 0x23 || b == 0x2B) v->control = (v->control & 2) | (b & 8 ? 4 : 0);
        else if (b == 0x33 || b == 0x3B) v->control = (v->control & 4) | (b & 8 ? 2 : 0);
        else if (sid) {
            if (low == 10) filter_route[i / 3] = (filter_route[i / 3] & 15) | (b & 240);
            else if (b == 0x13 || b == 0x1B) {
                j = 1 << (i % 3);
                filter_route[i / 3] = (filter_route[i / 3] & ~j) | (b & 8 ? j : 0);
            } else chip_command(i / 3, b, 1);
            sid[23] = filter_route[i / 3];
        }
    } else if (a == 0x06 || a == 0x16) {
        for (j = i - i % 3; j < i - i % 3 + 3; ++j) {
            if (a == 6) voices[j].tempo = b;
            else voices[j].utility = b;
        }
    } else if (a == 0x26) v->point = b;
    else if (a == 0x36) { v->repeat = v->pos; v->repeat_count = b; }
    else if (a == 0x46 && b == 1 && i < 3) advance_words();
    else if (a == 0x56) v->pulse_slide = (signed char)b;
    else if (a == 0xA6) {
        v->transpose = (b & 1) ? -((b >> 1 & 7) * 12 + 11 - hi) : (7 - (b >> 1 & 7)) * 12 + hi;
    } else if ((a & 15) == 2) v->width = ((unsigned int)(a & 240) << 4) | b;
    else if ((a & 15) == 10) {
        v->detune = ((unsigned int)(a & 224) << 3) | b;
        if (a & 16) v->detune -= 2048;
    } else if (sid && a == 0x0E) { sid[21] = 0; sid[22] = b; }
}

/* Read until the next timed event. Bounds and a command budget keep damaged
   streams and command-only loops from trapping the interpreter. */
static unsigned char timed_event(unsigned char i, unsigned char audio)
{
    static const unsigned char semitones[] = {0, 0, 2, 4, 5, 7, 9, 11};
    struct voice* v = &voices[i];
    unsigned char a, b, duration, budget = 0;
    unsigned int tempo;
    int note;

    while (v->pos < ends[i] && ++budget) {
        a = sid_read_byte(v->pos++);
        b = sid_read_byte(v->pos++);
        if (a == 1 && b == SID_HALT) break;
        if (a & 3) { command(v, i, a, b, audio); continue; }
        duration = (a >> 2) & 7;
        if (!duration) continue;
        tempo = v->tempo ? v->tempo : 256;
        v->left = duration == 1 ? (v->utility ? v->utility : 256) : (tempo >> (duration - 2));
        if (a & 32) v->left += v->left >> 1;
        if (!v->left) v->left = 1;
        v->release_at = (a & 64) ? 0 : v->point;
        v->note = 0;
        if (b & 7) {
            note = (7 - (b >> 3 & 7)) * 12 + semitones[b & 7] + v->transpose;
            if ((b >> 6) == 1) ++note;
            else if ((b >> 6) == 3) --note;
            if (note >= 0 && note < 96) v->note = note + 1;
        }
        a = v->legato;
        v->legato = (v->release_at == 0);
        return a && v->note ? 2 : 1;
    }
    v->pos = ends[i];
    v->left = v->note = 0;
    return 0;
}

void sidplayer_play(unsigned char mode)
{
    unsigned char tracks, fps, fraction = 0, i, event, live, ticks;
    volatile unsigned char* reg;
    struct voice* v;
    unsigned int pitch;

#ifdef MUS_PLAYER
    tracks = ends[3] ? 6 : 3;
    if (tracks == 3) mode = 0;
#else
    tracks = mode && ends[3] ? 6 : 3;
#endif
    fps = mus_audio_start(mode, tracks);
    init_voices();
#ifdef MUS_PLAYER
    if (words_start < words_end) {
        /* Preview the first visible line while waiting for the first cue.
           Leave the read position at the start for synchronized playback. */
        do {
            advance_words();
            if (!lyric_flag || word_pos == words_end || sid_read_byte(word_pos) == 0) break;
        } while (!lyric[0]);
        if (lyric_flag && lyric[0]) mus_lyric(lyric);
        word_pos = words_start;
        lyric_flag = 0;
    }
#endif
    filter_route[0] = filter_route[1] = 0;
    chip_command(0, 0, 0);
    if (mode || tracks == 6) chip_command(1, 0, 0);
    do {
        ticks = 1;
        if (fps == 50) {
            ++fraction;
            if (fraction >= 5) { fraction -= 5; ++ticks; }
        }
        do {
            live = 0;
            for (i = 0; i < tracks; ++i) {
            v = &voices[i];
            reg = mus_sid(i / 3) + (i % 3) * 7;
            if (!v->left && v->pos < ends[i]) {
                event = timed_event(i, 1);
                if (!v->note || event != 2) { MUS_CONTROL(reg, i, v->wave | v->control); v->gate = 0; }
                if (v->note) {
                    mus_attack(i);
                    pitch = mus_frequency(v->note - 1, fps) + v->detune;
                    reg[0] = (unsigned char)pitch; reg[1] = pitch >> 8;
                    reg[5] = v->attack_decay; reg[6] = v->sustain_release;
                    v->gate = 1; MUS_CONTROL(reg, i, v->wave | v->control | 1);
                }
            }
            if (v->left) {
                live = 1;
                if (v->gate && v->release_at && v->left <= v->release_at) {
                    v->gate = 0; MUS_CONTROL(reg, i, v->wave | v->control);
                }
                v->width = (v->width + v->pulse_slide) & 4095;
                reg[2] = (unsigned char)v->width; reg[3] = v->width >> 8;
                --v->left;
            }
                mus_level(i, v->gate ? (v->sustain_release >> 4) + 1 : 0);
            }
        } while (--ticks && live);
        if (lyric_flag) {
            mus_lyric(lyric);
            lyric_flag = 0;
        }
    } while (live && !mus_audio_frame());
    mus_audio_stop();
}

#ifndef MUS_PLAYER
static unsigned char import_rows(struct mus_song* song)
{
    unsigned int tick = 0, row, total = 0, tempo;
    unsigned char i, event, live, row_ticks = 9, cues = 0;
    unsigned char previous[6] = {0, 0, 0, 0, 0, 0};
    struct voice* v;

    init_voices();
    do {
        if (!(tick & 255)) file_progress_tick();
        live = 0;
        row = (tick + row_ticks / 2) / row_ticks;
        for (i = 0; i < compose_tracks; ++i) {
            v = &voices[i];
            if (!v->left && v->pos < ends[i]) {
                event = timed_event(i, 0);
                if (!tick && i == 0) {
                    tempo = v->tempo ? v->tempo : 256;
                    row_ticks = (tempo + 8) / 16;
                    if (row_ticks < 4) row_ticks = 4;
                    song->tempo = 900 / row_ticks;
                }
                if (row < MUS_ROWS * MUS_ORDERS && (v->note || previous[i])) {
                    if (event != 2 || v->note != previous[i]) {
                        song->notes[row / MUS_ROWS][row % MUS_ROWS][i] = v->note ? v->note : MUS_CUT;
                    }
                }
                previous[i] = v->note;
                if (!tick) {
                    song->wave[i] = v->wave == 16 ? 0 : v->wave == 32 ? 1 : v->wave == 128 ? 3 : 2;
                }
            }
            if (v->left) { --v->left; live = 1; }
        }
        if (row >= MUS_ROWS * MUS_ORDERS && live) {
            song->orders = MUS_ORDERS;
            return 1;
        }
        if (lyric_flag && row < MUS_ROWS * MUS_ORDERS && cues < MUS_CUES) {
            if (!cues || song->cues[cues - 1].order != row / MUS_ROWS ||
                song->cues[cues - 1].row != row % MUS_ROWS) ++cues;
            song->cues[cues - 1].order = row / MUS_ROWS;
            song->cues[cues - 1].row = row % MUS_ROWS;
            strcpy(song->cues[cues - 1].text, lyric);
        }
        lyric_flag = 0;
        if (live && row < MUS_ROWS * MUS_ORDERS) total = row;
        ++tick;
    } while (live);
    song->orders = total / MUS_ROWS + 1;
    return 0;
}

unsigned char sidplayer_import(struct mus_song* song)
{
    unsigned char n, p, partial, patterns = 0;

    mus_new(song);
    partial = import_rows(song);
    for (n = 0; n < song->orders; ++n) {
        for (p = 0; p < patterns; ++p) {
            if (memcmp(song->notes[p], song->notes[n], sizeof(song->notes[n])) == 0) break;
        }
        if (p == patterns) {
            if (p != n) memcpy(song->notes[p], song->notes[n], sizeof(song->notes[n]));
            ++patterns;
        }
        song->order[n] = p;
    }
    while (patterns < MUS_PATTERNS) {
        memset(song->notes[patterns++], 0, sizeof(song->notes[0]));
    }
    return partial;
}

static unsigned int output;

static void pair(unsigned char a, unsigned char b)
{
    files[output++] = a;
    files[output++] = b;
}

static const struct mus_cue* cue_at(const struct mus_song* song, unsigned char order,
                                     unsigned char row)
{
    unsigned char i;

    for (i = 0; i < MUS_CUES; ++i) {
        if (song->cues[i].order == order && song->cues[i].row == row) return &song->cues[i];
    }
    return 0;
}

static unsigned char encode_note(unsigned char note)
{
    static const unsigned char pitch[] = {0x81,0x41,0x82,0x42,0x83,0x84,0x44,0x85,0x45,0x86,0x46,0x87};

    if (!note) return 0;
    --note;
    return pitch[note % 12] | ((7 - note / 12) << 3);
}

static void encode_voice(const struct mus_song* song, unsigned char track, unsigned char jiffies)
{
    static const unsigned char waves[] = {0x27, 0x47, 0x87, 0x07};
    unsigned char order, row, value, next, note = 0;
    unsigned int position, rows = (unsigned int)song->orders * MUS_ROWS;

    pair(6, jiffies * 16);
    pair(0x16, jiffies);
    pair(0x26, 1);
    pair(1, waves[song->wave[track]]);
    pair(1, 0x60); /* decay */
    pair(1, 0xD4); /* sustain 10 */
    for (position = 0; position < rows; ++position) {
        order = position / MUS_ROWS;
        row = position % MUS_ROWS;
        value = song->notes[song->order[order]][row][track];
        if (value) note = value == MUS_CUT ? 0 : value;
        if (track == 0 && cue_at(song, order, row)) pair(0x46, 1);
        next = 1;
        if (position + 1 < rows) {
            next = song->notes[song->order[(position + 1) / MUS_ROWS]][(position + 1) % MUS_ROWS][track];
        }
        pair(note && !next ? 0x44 : 4, encode_note(note));
    }
    pair(1, SID_HALT);
}

static void encode(const struct mus_song* song, unsigned char part, const char* name)
{
    unsigned char i, order, row, jiffies = (900u + song->tempo / 2) / song->tempo;
    unsigned int start, length;
    const struct mus_cue* cue;

    output = 0;
    if (part < 2) {
        pair(0, 9);
        output = 8;
        if (jiffies > 16) jiffies = 16;
        for (i = 0; i < 3; ++i) {
            start = output;
            encode_voice(song, part * 3 + i, jiffies);
            file_progress_tick();
            length = output - start;
            files[2 + i * 2] = (unsigned char)length;
            files[3 + i * 2] = length >> 8;
        }
        strcpy((char*)files + output, name);
        output += strlen(name);
        for (i = 0; i < 5; ++i) files[output++] = 13;
    } else {
        pair(0x40, 0x7C);
        files[output++] = '"';
        strcpy((char*)files + output, name);
        output += strlen(name);
        pair('"', 13);
        for (order = 0; order < song->orders; ++order) {
            for (row = 0; row < MUS_ROWS; ++row) {
                cue = cue_at(song, order, row);
                if (!cue) continue;
                strcpy((char*)files + output, cue->text);
                output += strlen(cue->text);
                files[output++] = 13;
            }
        }
    }
    files[output++] = 0;
}

static unsigned char write_file(const char* name, unsigned char device)
{
    unsigned int offset = 0;
    unsigned char handle, count, failed = 0;

    handle = mus_open(name, device, CBM_T_PRG, KRNL_DISK_WRITE_OPEN);
    if (!handle) return 0;
    while (offset < output) {
        count = output - offset > KRNL_BUFFER_SIZE ? KRNL_BUFFER_SIZE : output - offset;
        memcpy(KRNL_REQUEST.data, files + offset, count);
        KRNL_REQUEST.x = handle;
        KRNL_REQUEST.count = count;
        mus_call(KRNL_DISK_WRITE);
        if (KRNL_REQUEST.result) { failed = 1; break; }
        offset += count;
        file_progress_tick();
    }
    if (mus_close(handle, failed) || failed) {
        mus_disk_command("s0:", name, 0, device);
        return 0;
    }
    return 1;
}

unsigned char sidplayer_save(const struct mus_song* song, const char* name,
                             unsigned char device, unsigned char replace)
{
    static const char* const temp[] = {"cmus-tmp.mus", "cmus-tmp.wds", "cmus-tmp.str"};
    static const char* const backup[] = {"cmus-bak.mus", "cmus-bak.wds", "cmus-bak.str"};
    char targets[3][17];
    unsigned char i, staged = 0, published = 0, backups = 0, status, failed = 0;

    /* Stage MUS and WDS for every song, then STR for stereo only. */
    unsigned char parts = compose_tracks == 3 ? 2 : 3;
    unsigned int end;

    if (parts == 2 && read_companion(name, device, 1, SID_FILE_SPACE, &end) != SID_MISSING)
        return MUS_STEREO_EXISTS;
    strcpy(targets[0], name);
    companion(targets[1], name, ".wds");
    companion(targets[2], name, ".str");
    for (i = 0; i < parts; ++i) {
        if (!stricmp(targets[i], temp[i]) || !stricmp(targets[i], backup[i])) return MUS_ERROR;
        encode(song, i ? 3 - i : 0, name);
        if (!write_file(temp[i], device)) goto rollback;
        ++staged;
    }
    for (i = 0; i < parts; ++i) {
        if (replace) {
            status = mus_disk_command("r0:", backup[i], targets[i], device);
            if (!status) backups |= 1 << i;
            else if (status != KRNL_DISK_NOT_FOUND) goto rollback;
        }
    }
    /* Install companions first. The primary name becomes visible last. */
    for (i = parts; i != 0;) {
        --i;
        if (mus_disk_command("r0:", targets[i], temp[i], device)) goto rollback;
        published |= 1 << i;
    }
    for (i = 0; i < parts; ++i) {
        if ((backups & (1 << i)) && mus_disk_command("s0:", backup[i], 0, device) > 1) failed = 1;
    }
    return failed ? MUS_BACKUP : MUS_OK;

rollback:
    for (i = 0; i < staged; ++i) {
        if (published & (1 << i)) mus_disk_command("s0:", targets[i], 0, device);
        else mus_disk_command("s0:", temp[i], 0, device);
        if ((backups & (1 << i)) && mus_disk_command("r0:", targets[i], backup[i], device)) failed = 1;
    }
    return failed ? MUS_RECOVER : MUS_ERROR;
}
#endif
