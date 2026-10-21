#include <nds/ndstypes.h>
#include "fwparams.h"
#include "part345_comp.h"
#include "encryption.h"

fwunpackParams params;

unsigned UnpackFirmware(void *firmware, void *output, unsigned part)
{
    const fwHeader *header = firmware;
    unsigned offset = part == 3 ? header->part3_romaddr : part == 4 ? header->part4_romaddr : header->part5_romaddr;
    return part345_decompress(output, (u8 *)firmware + offset * 8);
}

unsigned DecryptBoot(void *firmware, void *bios, void *output)
{
    const fwHeader *header = firmware;
    unsigned offset = header->part1_romaddr * (4 << (header->shift_amounts & 7));
    params.key1data = (u8 *)bios + 0x30;
    init_keycode(*(u32 *)header->fw_identifier, 2, 0x0C);
    unsigned length = 0x40000 - offset;
    for (unsigned index = 0; index < length; index += 8) {
        for (unsigned byte = 0; byte < 8; byte++) ((u8 *)output)[index + byte] = ((u8 *)firmware)[offset + index + byte];
        crypt_64bit_down((u8 *)output + index);
    }
    return length;
}
