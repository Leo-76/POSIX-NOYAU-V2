/* <endian.h>; every function is prefixed with px_. */
#ifndef PX_ENDIAN_H
#define PX_ENDIAN_H

#include <stdint.h>

uint16_t px_htobe16(uint16_t v);
uint16_t px_be16toh(uint16_t v);
uint16_t px_htole16(uint16_t v);
uint16_t px_le16toh(uint16_t v);
uint32_t px_htobe32(uint32_t v);
uint32_t px_be32toh(uint32_t v);
uint32_t px_htole32(uint32_t v);
uint32_t px_le32toh(uint32_t v);
uint64_t px_htobe64(uint64_t v);
uint64_t px_be64toh(uint64_t v);
uint64_t px_htole64(uint64_t v);
uint64_t px_le64toh(uint64_t v);

#endif
