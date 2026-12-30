/* Byte order conversions, independent of the host order. */
#include <string.h>
#include "px_endian.h"

uint16_t px_htobe16(uint16_t v)
{
    unsigned char b[2];
    uint16_t r;

    for (int i = 0; i < 2; i++)
        b[i] = (unsigned char)(v >> (8 * (1 - i)));
    memcpy(&r, b, sizeof r);
    return r;
}

uint16_t px_be16toh(uint16_t v)
{
    unsigned char b[2];
    uint16_t r = 0;

    memcpy(b, &v, sizeof v);
    for (int i = 0; i < 2; i++)
        r |= (uint16_t)((uint16_t)b[i] << (8 * (1 - i)));
    return r;
}

uint16_t px_htole16(uint16_t v)
{
    unsigned char b[2];
    uint16_t r;

    for (int i = 0; i < 2; i++)
        b[i] = (unsigned char)(v >> (8 * i));
    memcpy(&r, b, sizeof r);
    return r;
}

uint16_t px_le16toh(uint16_t v)
{
    unsigned char b[2];
    uint16_t r = 0;

    memcpy(b, &v, sizeof v);
    for (int i = 0; i < 2; i++)
        r |= (uint16_t)((uint16_t)b[i] << (8 * i));
    return r;
}

uint32_t px_htobe32(uint32_t v)
{
    unsigned char b[4];
    uint32_t r;

    for (int i = 0; i < 4; i++)
        b[i] = (unsigned char)(v >> (8 * (3 - i)));
    memcpy(&r, b, sizeof r);
    return r;
}

uint32_t px_be32toh(uint32_t v)
{
    unsigned char b[4];
    uint32_t r = 0;

    memcpy(b, &v, sizeof v);
    for (int i = 0; i < 4; i++)
        r |= (uint32_t)((uint32_t)b[i] << (8 * (3 - i)));
    return r;
}

uint32_t px_htole32(uint32_t v)
{
    unsigned char b[4];
    uint32_t r;

    for (int i = 0; i < 4; i++)
        b[i] = (unsigned char)(v >> (8 * i));
    memcpy(&r, b, sizeof r);
    return r;
}

uint32_t px_le32toh(uint32_t v)
{
    unsigned char b[4];
    uint32_t r = 0;

    memcpy(b, &v, sizeof v);
    for (int i = 0; i < 4; i++)
        r |= (uint32_t)((uint32_t)b[i] << (8 * i));
    return r;
}

uint64_t px_htobe64(uint64_t v)
{
    unsigned char b[8];
    uint64_t r;

    for (int i = 0; i < 8; i++)
        b[i] = (unsigned char)(v >> (8 * (7 - i)));
    memcpy(&r, b, sizeof r);
    return r;
}

uint64_t px_be64toh(uint64_t v)
{
    unsigned char b[8];
    uint64_t r = 0;

    memcpy(b, &v, sizeof v);
    for (int i = 0; i < 8; i++)
        r |= (uint64_t)((uint64_t)b[i] << (8 * (7 - i)));
    return r;
}

uint64_t px_htole64(uint64_t v)
{
    unsigned char b[8];
    uint64_t r;

    for (int i = 0; i < 8; i++)
        b[i] = (unsigned char)(v >> (8 * i));
    memcpy(&r, b, sizeof r);
    return r;
}

uint64_t px_le64toh(uint64_t v)
{
    unsigned char b[8];
    uint64_t r = 0;

    memcpy(b, &v, sizeof v);
    for (int i = 0; i < 8; i++)
        r |= (uint64_t)((uint64_t)b[i] << (8 * i));
    return r;
}
