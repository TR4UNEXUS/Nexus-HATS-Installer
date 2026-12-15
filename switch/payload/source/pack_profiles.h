// Keep the user's boot menu order and standalone entries. Each matching CFW
// profile takes its launch commands from the same pack as the new package3.
#pragma once
#include "../../shared/hekate_icons.h"

static int append_section(char *out, size_t *used, const char *data, size_t n) {
    if (*used && out[*used - 1] != '\n') {
        if (*used == NEXUS_INI_LIMIT) return 0;
        out[(*used)++] = '\n';
    }
    if (n > NEXUS_INI_LIMIT - *used) return 0;
    memcpy(out + *used, data, n);
    *used += n;
    return 1;
}

static size_t find_profile(const char *menu, size_t size, nexus_ini_span header) {
    for (size_t i = 0; i < size;) {
        size_t pos = i;
        nexus_ini_span label = nexus_trim(nexus_line(menu, size, &pos));
        if (label.n == header.n && !memcmp(label.p, header.p, label.n)) return i;
        i = nexus_section_end(menu, size, i);
    }
    return size;
}

static int merge_pack_profiles(const char *old, size_t old_size, const char *pack,
                               size_t pack_size, char *out, size_t *output_size) {
    size_t used = 0;
    for (size_t start = 0; start < old_size;) {
        size_t end = nexus_section_end(old, old_size, start), body = start;
        nexus_ini_span header = nexus_trim(nexus_line(old, end, &body));
        size_t match = find_profile(pack, pack_size, header);
        // A renamed emuMMC/sysMMC entry can still be the user's autoboot target.
        if (match == pack_size) {
            int kind = nexus_section_kind(old, start, end, 0);
            if (kind) for (size_t i = 0; i < pack_size;) {
                size_t next = nexus_section_end(pack, pack_size, i);
                if (nexus_section_kind(pack, i, next, 0) == kind) { match = i; break; }
                i = next;
            }
        }
        if (match == pack_size || !header.n || header.p[0] != '[' || nexus_equal(header, "[config]")) {
            if (!append_section(out, &used, old + start, end - start)) return 0;
        } else {
            size_t next = nexus_section_end(pack, pack_size, match), commands = match;
            nexus_line(pack, next, &commands);
            if (!append_section(out, &used, old + start, body - start) ||
                !append_section(out, &used, pack + commands, next - commands)) return 0;
            // A per-profile emuMMC selection belongs to the card.
            int has_path = 0;
            for (size_t pos = commands; pos < next;) {
                nexus_ini_span key, value;
                if (nexus_pair(nexus_line(pack, next, &pos), &key, &value) && nexus_equal(key, "emupath")) has_path = 1;
            }
            for (size_t pos = body; !has_path && pos < end;) {
                nexus_ini_span line = nexus_line(old, end, &pos), key, value;
                if (nexus_pair(line, &key, &value) && nexus_equal(key, "emupath") &&
                    !append_section(out, &used, line.p, line.n)) return 0;
            }
        }
        start = end;
    }
    for (size_t i = 0; i < pack_size;) {
        size_t end = nexus_section_end(pack, pack_size, i), pos = i;
        nexus_ini_span header = nexus_trim(nexus_line(pack, end, &pos));
        if (header.n && header.p[0] == '[' && find_profile(old, old_size, header) == old_size &&
            !append_section(out, &used, pack + i, end - i)) return 0;
        i = end;
    }
    *output_size = used;
    return used != 0;
}
