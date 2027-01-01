// A file inside a zip, in place when it is stored rather than compressed, as a .usdz's are.

// The bytes of `name` inside the zip archive `zip`, already read, from its central directory: a view of a stored entry, a deflated one
// inflated into `arena`; empty when there is no such entry. An empty `name` takes the first entry, as a .usdz's root layer is.
function String Prog__ZipView(Arena *arena, String zip, String name)
{
    const u8 *z = (const u8 *)zip.value;
    // The end of central directory record is in the last 22 bytes, after a comment of up to 64 kB.
    u64 end = UINT64_MAX;
    for (u64 i = zip.length >= 22 ? zip.length - 22 + 1 : 0; i-- > 0 && i + 65557 >= zip.length && end == UINT64_MAX;) if (Prog__Read32(z + i) == 0x06054B50) end = i;
    if (end == UINT64_MAX) return (String){0};
    u32 entries = (u32)z[end + 10] | (u32)z[end + 11] << 8;
    u64 directoryAt = Prog__Read32(z + end + 16);
    for (u64 at = directoryAt, i = 0; i < entries && at + 46 <= zip.length; ++i) {
        if (Prog__Read32(z + at) != 0x02014B50) break;
        u32 method = (u32)z[at + 10] | (u32)z[at + 11] << 8, nameLength = (u32)z[at + 28] | (u32)z[at + 29] << 8;
        u32 extra = (u32)z[at + 30] | (u32)z[at + 31] << 8, comment = (u32)z[at + 32] | (u32)z[at + 33] << 8;
        u64 packed = Prog__Read32(z + at + 20), unpacked = Prog__Read32(z + at + 24), local = Prog__Read32(z + at + 42);
        String entry = StrMake((const char *)z + at + 46, Min((u64)nameLength, zip.length - at - 46));
        at += 46 + nameLength + extra + comment;
        if ((name.length && !StrIsEqual(entry, name)) || unpacked > Prog_ModelMaxBytes || (method != 0 && method != 8)) continue;
        // The local header's name and extra field may differ in length from the central directory's.
        if (local + 30 > zip.length) break;
        u64 dataAt = local + 30 + ((u64)z[local + 26] | (u64)z[local + 27] << 8) + ((u64)z[local + 28] | (u64)z[local + 29] << 8);
        if (dataAt + packed > zip.length) break;
        if (method == 0) return StrMake((const char *)z + dataAt, packed);
        char *out = ArenaPushArrayNoZero(arena, Max(unpacked, (u64)1), char);
        i32 made = packed <= INT32_MAX && unpacked <= INT32_MAX ? stbi_zlib_decode_noheader_buffer(out, (i32)unpacked, (const char *)z + dataAt, (i32)packed) : -1;
        return made >= 0 ? StrMake(out, (u64)made) : (String){0};
    }
    return (String){0};
}
