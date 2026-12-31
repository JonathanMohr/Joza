#include <fat/fat.h>

#include <base.h>

void FAT_LFN_ExtractChars(const void* lfn, uint16_t out[13])
{
    memcpy(out, (const uint8_t*)lfn + LOADER_FAT_LFNENT_NA1, 10);
    memcpy(out + 5, (const uint8_t*)lfn + LOADER_FAT_LFNENT_NA2, 12);
    memcpy(out + 11, (const uint8_t*)lfn + LOADER_FAT_LFNENT_NA3, 4);
}

uint8_t FAT_LFN_Checksum(const uint8_t shortName[11])
{
    uint8_t sum = 0;
    for (int i = 0; i < 11; i++)
        sum = (uint8_t)(((sum & 1) ? 0x80 : 0) + (sum >> 1) + shortName[i]);
    return sum;
}


void FAT_BuildShortName(const uint8_t rawName[11], char out[13])
{
    uint8_t base[8];
    memcpy(base, rawName, 8);
    if (base[0] == LOADER_FAT_ENTRY_KANJI_ESCAPE)
        base[0] = 0xE5;

    const uint8_t* ext = rawName + 8;

    int len = 8;
    while (len > 0 && base[len - 1] == ' ')
        len--;

    for (int i = 0; i < len; i++)
        out[i] = (char)base[i];

    if (ext[0] != ' ')
    {
        out[len++] = '.';
        for (int i = 0; i < 3 && ext[i] != ' '; i++)
            out[len++] = (char)ext[i]; // TODO: Maybe allow spaces in ext
    }

    out[len] = '\0';
}
