// STL: binary, an 80-byte header, the triangle count and 50 bytes for each triangle, or text with "vertex x y z" lines, three to a facet.
// Its files have Z up, as the CAD programs and printers they come from do.

function b32 Prog__ReadStl(Arena *arena, String data, const P_CancelToken *cancel, Prog_Mesh *mesh)
{
    mesh->zUp = true;
    const u8 *bytes = (const u8 *)data.value;
    u32 count = 0;
    if (data.length >= 84) MemCopy(&count, bytes + 80, 4);
    // A binary file's size follows from its count; some still begin with "solid", as the text form does.
    if (data.length >= 84 && data.length == 84 + (u64)count * 50) {
        f32 *v = ArrayAdd(arena, mesh->positions, (u64)count * 9);
        u32 *t = ArrayAdd(arena, mesh->indices, (u64)count * 3);
        for (u64 i = 0; i < count; ++i) {
            MemCopy(v + i * 9, bytes + 84 + i * 50 + 12, 36);
            t[i * 3] = (u32)(i * 3);
            t[i * 3 + 1] = (u32)(i * 3 + 1);
            t[i * 3 + 2] = (u32)(i * 3 + 2);
        }
        // A facet's last two bytes may hold its color in five bits for each of blue, green and red, valid when the top bit is set, as
        // VisCAM and SolidView write them; Magics, whose header says "COLOR=" and the default color, puts red first and clears the bit
        // for a color of the facet's own.
        Index magics = StrIndexStr(StrMake(data.value, 80), S("COLOR="), SSF_None);
        u32 fallback = Prog_ModelUnset;
        if (magics.exists && magics.value + 10 <= 80) fallback = 0xFF000000u | bytes[magics.value + 6] | (u32)bytes[magics.value + 7] << 8 | (u32)bytes[magics.value + 8] << 16;
        b32 colored = magics.exists;
        for (u64 i = 0; i < count && !colored; ++i) colored = (bytes[84 + i * 50 + 49] & 0x80) != 0;
        if (colored) {
            u32 *colors = Prog__MeshColors(arena, mesh);
            for (u64 i = 0; i < count; ++i) {
                u16 packed = (u16)(bytes[84 + i * 50 + 48] | bytes[84 + i * 50 + 49] << 8);
                u32 low = (u32)(packed & 31) * 255 / 31, middle = (u32)((packed >> 5) & 31) * 255 / 31, high = (u32)((packed >> 10) & 31) * 255 / 31;
                b32 own = magics.exists ? !(packed & 0x8000) : (packed & 0x8000) != 0;
                u32 color = !own ? fallback : magics.exists ? 0xFF000000u | low | middle << 8 | high << 16 : 0xFF000000u | high | middle << 8 | low << 16;
                colors[i * 3] = colors[i * 3 + 1] = colors[i * 3 + 2] = color;
            }
        }
        return count != 0;
    }
    const char *p = data.value, *end = data.value + data.length;
    u32 corner = 0;
    for (u64 line = 1; p < end; ++line) {
        if ((line & 0xFFFF) == 0 && P_IsCancelled(cancel)) return false;
        while (p < end && Prog__IsSpace(*p)) ++p;
        if (end - p > 6 && MemCompare(p, "vertex", 6) == 0) {
            p += 6;
            f64 xyz[3] = {0};
            for (u32 i = 0; i < 3; ++i) Prog__Number(&p, end, &xyz[i]);
            f32 *v = ArrayAdd(arena, mesh->positions, 3);
            v[0] = (f32)xyz[0];
            v[1] = (f32)xyz[1];
            v[2] = (f32)xyz[2];
            if (++corner == 3) {
                corner = 0;
                u32 last = (u32)(mesh->positions.header.count / 3);
                Prog__MeshTriangle(arena, mesh, last - 3, last - 2, last - 1);
            }
        } else if (end - p > 5 && MemCompare(p, "outer", 5) == 0) {
            corner = 0;
        }
        while (p < end && *p != '\n') ++p;
        if (p < end) ++p;
    }
    return mesh->indices.header.count != 0;
}
