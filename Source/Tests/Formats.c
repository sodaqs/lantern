// Formats/: the readers of files but for the 3D models, whose tests are in Models.c.

// Office text: a Word document's paragraphs, tabs, breaks, tables and entities, and a spreadsheet's cells as padded columns.
function void TestOffice(void)
{
    Arena arena = {0};
    String doc = Prog__DocxText(&arena, S("<w:document><w:body><w:p><w:r><w:t xml:space=\"preserve\">Sales &amp; </w:t></w:r><w:r><w:t>1&#8364;2&#x20AC;</w:t></w:r></w:p>"
                                          "<w:p><w:r><w:t>A</w:t></w:r><w:r><w:tab/></w:r><w:r><w:t>B</w:t></w:r><w:r><w:br/></w:r><w:r><w:t>C</w:t></w:r></w:p>"
                                          "<w:tbl><w:tr><w:tc><w:p><w:r><w:t>x</w:t></w:r></w:p></w:tc><w:tc><w:p/></w:tc><w:tc><w:p><w:r><w:t>y</w:t></w:r></w:p></w:tc></w:tr>"
                                          "<w:tr><w:tc><w:p/></w:tc><w:tc><w:p><w:r><w:t>z</w:t></w:r></w:p></w:tc></w:tr></w:tbl>"
                                          "<w:p/></w:body></w:document>"));
    Check(StrIsEqual(doc, S("Sales & 1\xE2\x82\xAC" "2\xE2\x82\xAC\nA\tB\nC\nx | y\nz\n\n")));
    ArrayStr shared = {0};
    ArrayPush(&arena, shared, S("Item"));
    ArrayPush(&arena, shared, S("Apple pie"));
    StrBuilder sheet = {0};
    Prog__SheetText(&arena, &sheet, S("<sheetData><row r=\"1\"><c r=\"A1\" t=\"s\"><v>0</v></c><c r=\"C1\"><v>4.5</v></c></row>"
                                      "<row r=\"3\"><c r=\"A3\" t=\"s\"><v>1</v></c><c r=\"B3\" t=\"b\"><v>1</v></c><c r=\"C3\" t=\"inlineStr\"><is><t>x&lt;y</t></is></c></row></sheetData>"),
                    &shared);
    Check(StrIsEqual(sheet.buffer, S("Item             4.5  \n\nApple pie  TRUE  x<y  \n")));
    Check(Prog__CellColumn(S("A1")) == 0 && Prog__CellColumn(S("AB12")) == 27 && Prog_IsOffice(S("C:/a/Report.DOCX")) && !Prog_IsOffice(S("/a/b.doc")));
    ArenaRelease(&arena);
}

// A BLP header for `w` by `h` with one mipmap of `size` bytes at `at` (`at` past the header and any palette).
function u8 *TestBlpHeader(Arena *arena, b32 two, u32 compression, u32 alphaDepth, u32 alphaType, u32 w, u32 h, u32 at, u32 size)
{
    u8 *d = ArenaPushArray(arena, at + size, u8);
    MemCopy(d, two ? "BLP2" : "BLP1", 4);
    u32 fields[5] = { two ? 1u : compression, two ? 0u : alphaDepth, w, h, 0 };
    MemCopy(d + 4, fields, sizeof(fields));
    if (two) d[8] = (u8)compression, d[9] = (u8)alphaDepth, d[10] = (u8)alphaType, d[11] = 0;
    u8 *offsets = d + (two ? 20 : 28);
    MemCopy(offsets, &at, 4);
    MemCopy(offsets + 64, &size, 4);
    return d;
}

function void TestBlp(void)
{
    Arena arena = {0};
    P_Image image = {0};
    i32 w = 0, h = 0;
    // Paletted with 8 bits of alpha after the indices: blue, red, green and white, as BGRA in the palette.
    u8 *paletted = TestBlpHeader(&arena, true, 1, 8, 8, 2, 2, 148 + 1024, 8);
    u32 palette[4] = { 0x000000FFu, 0x00FF0000u, 0x0000FF00u, 0x00FFFFFFu };
    MemCopy(paletted + 148, palette, sizeof(palette));
    u8 pixels[8] = { 0, 1, 2, 3, 255, 128, 0, 17 };
    MemCopy(paletted + 148 + 1024, pixels, 8);
    Check(Prog_DecodeBlp(&arena, StrMake((const char *)paletted, 148 + 1024 + 8), 0, &image, &w, &h) && image.width == 2 && w == 2 && h == 2);
    Check(image.pixels[0] == 0xFFFF0000u && image.pixels[1] == 0x800000FFu && image.pixels[2] == 0x0000FF00u && image.pixels[3] == 0x11FFFFFFu);
    // DXT1 without alpha: the first color red, the second blue, the pixels each of the four, the third two thirds red. A block's rows are 4
    // pixels, so the second row of 2 by 2 is its pixels 4 and 5.
    u8 *dxt1 = TestBlpHeader(&arena, true, 2, 0, 0, 2, 2, 148 + 1024, 8);
    u8 block1[8] = { 0x00, 0xF8, 0x1F, 0x00, 0x04, 0x0E, 0, 0 };
    MemCopy(dxt1 + 148 + 1024, block1, 8);
    Check(Prog_DecodeBlp(&arena, StrMake((const char *)dxt1, 148 + 1024 + 8), 0, &image, NULL, NULL));
    Check(image.pixels[0] == 0xFF0000FFu && image.pixels[1] == 0xFFFF0000u && image.pixels[2] == 0xFF5500AAu && image.pixels[3] == 0xFFAA0055u);
    // DXT5: alpha from 255 to 0 in eight steps, its pixels 0, 1 and 4 at the first, the second and the third, the colors all white.
    u8 *dxt5 = TestBlpHeader(&arena, true, 2, 8, 7, 2, 2, 148 + 1024, 16);
    u8 block5[16] = { 255, 0, 0x08, 0x20, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0 };
    MemCopy(dxt5 + 148 + 1024, block5, 16);
    Check(Prog_DecodeBlp(&arena, StrMake((const char *)dxt5, 148 + 1024 + 16), 0, &image, NULL, NULL));
    Check(image.pixels[0] == 0xFFFFFFFFu && image.pixels[1] == 0x00FFFFFFu && image.pixels[2] == 0xDBFFFFFFu);
    // Plain BGRA.
    u8 *plain = TestBlpHeader(&arena, true, 3, 8, 0, 2, 2, 148 + 1024, 16);
    u32 bgra[4] = { 0x80FF0000u, 0xFF00FF00u, 0xFF0000FFu, 0 };
    MemCopy(plain + 148 + 1024, bgra, sizeof(bgra));
    Check(Prog_DecodeBlp(&arena, StrMake((const char *)plain, 148 + 1024 + 16), 0, &image, NULL, NULL));
    Check(image.pixels[0] == 0x800000FFu && image.pixels[1] == 0xFF00FF00u && image.pixels[2] == 0xFFFF0000u && image.pixels[3] == 0);
    // BLP1 paletted without alpha is opaque.
    u8 *one = TestBlpHeader(&arena, false, 1, 0, 0, 2, 2, 156 + 1024, 4);
    MemCopy(one + 156, palette, sizeof(palette));
    MemCopy(one + 156 + 1024, pixels, 4);
    Check(Prog_DecodeBlp(&arena, StrMake((const char *)one, 156 + 1024 + 4), 0, &image, NULL, NULL));
    Check(image.pixels[0] == 0xFFFF0000u && image.pixels[3] == 0xFFFFFFFFu);
    // A file cut short, and one that is not a BLP, read as nothing.
    Check(!Prog_DecodeBlp(&arena, StrMake((const char *)dxt5, 148 + 1024 + 8), 0, &image, NULL, NULL) && !Prog_DecodeBlp(&arena, S("BLP3 not a texture"), 0, &image, NULL, NULL));
    Check(Prog_IsBlp(S("C:/Textures/Knob.BLP")) && !Prog_IsBlp(S("/a/b.png")));
    ArenaRelease(&arena);
}

// A Targa picture, which Windows reads through stb_image as it has no decoder of its own for it: 2 by 1, 32 bits, from the top left.
function void TestTarga(void)
{
    Arena arena = {0};
    u8 tga[18 + 8] = { 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 1, 0, 32, 0x28 };
    u8 pixels[8] = { 0xFF, 0, 0, 0xFF, 0, 0, 0xFF, 0x80 };
    MemCopy(tga + 18, pixels, sizeof(pixels));
    P_Image image = {0};
    Check(P_LoadImageBytes(&arena, StrMake((const char *)tga, sizeof(tga)), 64, &image) && image.width == 2 && image.height == 1);
    Check(image.pixels && image.pixels[0] == 0xFFFF0000u && image.pixels[1] == 0x800000FFu);
    ArenaRelease(&arena);
}

// ffprobe's compact lines read by field, and its numbers, ratios too; media files by their extensions.
function void TestMedia(void)
{
    Arena arena = {0};
    String line = S("codec_name=h264|codec_type=video|width=640|avg_frame_rate=30000/1001");
    Check(StrIsEqual(Prog__MediaField(line, S("codec_type")), S("video")) && !Prog__MediaField(line, S("codec")).length);
    f64 fps = Prog_MediaNumber(Prog__MediaField(line, S("avg_frame_rate")));
    Check(fps > 29.96 && fps < 29.98 && Prog_MediaNumber(S("5.250000")) == 5.25 && Prog_MediaNumber(S("0/0")) == 0);
    Check(Prog_IsAudio(S("a/Song.FLAC")) && Prog_IsVideo(S("clip.mkv")) && !Prog_IsAudio(S("clip.mkv")) && !Prog_IsVideo(S("notes")));
    Check(!Prog_IsVideo(S("src/index.ts")) && Prog_IsVideo(S("00001.MTS")) && !Prog_IsAudio(S("board.dts")));
    // ffmpeg's -progress lines, however they are cut, move a compression's milliseconds on after those of the videos before, and
    // a line of its own is its message.
    P_Progress progress = {0};
    atomic_store(&progress.totalBytes, 10000);
    Prog__Encoding encoding = { .progress = &progress, .base = 4000, .name = S("clip.mkv") };
    Prog__EncodingOutput(&encoding, S("frame=10\nout_time_us=15"));
    Prog__EncodingOutput(&encoding, S("00000\r\nspeed= 2.5x\nNo such filter\n"));
    Check(atomic_load(&progress.doneBytes) == 5500 && StrIsEqual(Prog_TransferName(&arena, &progress), S("clip.mkv \u00B7 2.5x")));
    Check(StrIsEqual(StrMake(encoding.message, encoding.messageLength), S("No such filter")));
    ArenaRelease(&arena);
}

// The highlighter, a line at a time.
function void TestSyntax(void)
{
    // A code file's lines are colored by what each byte is, and a comment left open goes on into the next line.
    u8 tokens[64];
    Check(Prog_SyntaxLine(Prog_Syntax_C, S("int x = 0x1F; // done"), 0, tokens) == 0);
    Check(tokens[0] == Prog_Token_Keyword && tokens[4] == Prog_Token_Plain && tokens[8] == Prog_Token_Number && tokens[14] == Prog_Token_Comment && tokens[20] == Prog_Token_Comment);
    Check(Prog_SyntaxLine(Prog_Syntax_C, S("a /* b"), 0, NULL) != 0);
    Check(Prog_SyntaxLine(Prog_Syntax_C, S("c */ \"s\" 'x'"), Prog_SyntaxLine(Prog_Syntax_C, S("a /* b"), 0, NULL), tokens) == 0);
    Check(tokens[0] == Prog_Token_Comment && tokens[3] == Prog_Token_Comment && tokens[4] == Prog_Token_Plain && tokens[5] == Prog_Token_String && tokens[9] == Prog_Token_String);
    Check(Prog_SyntaxLine(Prog_Syntax_Rust, S("fn f<'a>(x: &'a str)"), 0, tokens) == 0 && tokens[0] == Prog_Token_Keyword && tokens[6] == Prog_Token_Plain);
    Check(Prog_SyntaxLine(Prog_Syntax_Json, S("{ \"key\": \"value\", \"n\": 12 }"), 0, tokens) == 0 && tokens[2] == Prog_Token_Keyword && tokens[10] == Prog_Token_String);
    Check(Prog_SyntaxLine(Prog_Syntax_Python, S("x = '''doc"), 0, NULL) != 0 && Prog_SyntaxLine(Prog_Syntax_Markdown, S("# Title"), 0, tokens) == 0 && tokens[2] == Prog_Token_Heading);
    Check(Prog_SyntaxForPath(S("C:/x/Thing.CPP")) == Prog_Syntax_C && Prog_SyntaxForPath(S("/a/b.py")) == Prog_Syntax_Python && Prog_SyntaxForPath(S("/a/notes.txt")) == Prog_Syntax_None);
    // Markup: tags as headings, attributes as keywords, values as strings, entities as numbers, and comments and tags that go on over lines.
    u8 inside = Prog_SyntaxLine(Prog_Syntax_Markup, S("<a href=\"x\">&amp; <!-- c"), 0, tokens);
    Check(inside && tokens[0] == Prog_Token_Heading && tokens[1] == Prog_Token_Heading && tokens[3] == Prog_Token_Keyword && tokens[8] == Prog_Token_String && tokens[11] == Prog_Token_Heading);
    Check(tokens[12] == Prog_Token_Number && tokens[16] == Prog_Token_Number && tokens[17] == Prog_Token_Plain && tokens[18] == Prog_Token_Comment && tokens[23] == Prog_Token_Comment);
    u8 tag = Prog_SyntaxLine(Prog_Syntax_Markup, S("--> <b"), inside, tokens);
    Check(tag && tag != inside && tokens[0] == Prog_Token_Comment && tokens[3] == Prog_Token_Plain && tokens[4] == Prog_Token_Heading);
    Check(Prog_SyntaxLine(Prog_Syntax_Markup, S(" id=\"y\" />"), tag, tokens) == 0 && tokens[1] == Prog_Token_Keyword && tokens[4] == Prog_Token_String && tokens[9] == Prog_Token_Heading);
    // CMake's commands and arguments, its variables and comments; a Makefile's targets, variables and directives.
    Check(Prog_SyntaxLine(Prog_Syntax_CMake, S("target_link_libraries(app PUBLIC ${LIBS}) # c"), 0, tokens) == 0);
    Check(tokens[0] == Prog_Token_Keyword && tokens[20] == Prog_Token_Keyword && tokens[22] == Prog_Token_Plain && tokens[26] == Prog_Token_Keyword && tokens[33] == Prog_Token_Number && tokens[42] == Prog_Token_Comment);
    Check(Prog_SyntaxLine(Prog_Syntax_Make, S("all: main.o $(OBJ)"), 0, tokens) == 0 && tokens[0] == Prog_Token_Heading && tokens[2] == Prog_Token_Heading && tokens[5] == Prog_Token_Plain);
    Check(tokens[12] == Prog_Token_Number && tokens[17] == Prog_Token_Number);
    Check(Prog_SyntaxLine(Prog_Syntax_Make, S("CC := gcc"), 0, tokens) == 0 && tokens[0] == Prog_Token_Plain);
    Check(Prog_SyntaxLine(Prog_Syntax_Make, S("ifeq ($(A),1)"), 0, tokens) == 0 && tokens[0] == Prog_Token_Keyword && tokens[6] == Prog_Token_Number);
    Check(Prog_SyntaxForPath(S("/a/CMakeLists.txt")) == Prog_Syntax_CMake && Prog_SyntaxForPath(S("/a/Makefile")) == Prog_Syntax_Make && Prog_SyntaxForPath(S("C:/a/App.vcxproj")) == Prog_Syntax_Markup);
    // Batch files: keywords in any case, variables and arguments, quoted strings, and REM, :: and label lines.
    Check(Prog_SyntaxForPath(S("C:/x/Build.BAT")) == Prog_Syntax_Batch && Prog_SyntaxForPath(S("C:/x/run.cmd")) == Prog_Syntax_Batch && Prog_SyntaxForPath(S("/a/b.sh")) == Prog_Syntax_Shell);
    Check(Prog_SyntaxLine(Prog_Syntax_Batch, S("IF exist \"%ROOT%\" set X=%~dp0 & echo %%a 50%"), 0, tokens) == 0);
    Check(tokens[0] == Prog_Token_Keyword && tokens[3] == Prog_Token_Keyword && tokens[9] == Prog_Token_String && tokens[16] == Prog_Token_String && tokens[18] == Prog_Token_Keyword);
    Check(tokens[23] == Prog_Token_Plain && tokens[24] == Prog_Token_Number && tokens[28] == Prog_Token_Number && tokens[29] == Prog_Token_Plain && tokens[32] == Prog_Token_Keyword);
    Check(tokens[37] == Prog_Token_Number && tokens[39] == Prog_Token_Number && tokens[40] == Prog_Token_Plain && tokens[43] == Prog_Token_Plain);
    Check(Prog_SyntaxLine(Prog_Syntax_Batch, S("@rem off"), 0, tokens) == 0 && tokens[5] == Prog_Token_Comment);
    Check(Prog_SyntaxLine(Prog_Syntax_Batch, S(":: note"), 0, tokens) == 0 && tokens[3] == Prog_Token_Comment);
    Check(Prog_SyntaxLine(Prog_Syntax_Batch, S(":loop"), 0, tokens) == 0 && tokens[1] == Prog_Token_Heading);
    Check(Prog_SyntaxLine(Prog_Syntax_Batch, S("for %%A in (%*) do"), 0, tokens) == 0 && tokens[12] == Prog_Token_Number && tokens[13] == Prog_Token_Number && tokens[14] == Prog_Token_Plain);
    Check(Prog_SyntaxLine(Prog_Syntax_Batch, S("remove.exe"), 0, tokens) == 0 && tokens[0] == Prog_Token_Plain);
}

// An audio file's tags go in and read back, an emptied one goes, and a picture becomes its cover, which is drawn and saved beside it.
// Made with FFmpeg, without which there is nothing to test.
function void TestAudioTags(TestFileFixture *fixture)
{
    if (!P_ProgramFound(S("ffmpeg")) || !P_ProgramFound(S("ffprobe"))) return;
    Arena arena = {0};
    String song = Prog_JoinPath(&arena, fixture->path, S("song.mp3")), picture = Prog_JoinPath(&arena, fixture->path, S("front.png")), said = {0};
    String makeSong[] = { S("ffmpeg"), S("-v"), S("error"), S("-y"), S("-f"), S("lavfi"), S("-i"), S("sine=d=1"), song };
    String makePicture[] = { S("ffmpeg"), S("-v"), S("error"), S("-y"), S("-f"), S("lavfi"), S("-i"), S("color=red:s=32x32:d=1"), S("-frames:v"), S("1"), picture };
    Check(P_RunCommand(&arena, fixture->path, makeSong, CArrayCount(makeSong), 30000, &said, true));
    Check(P_RunCommand(&arena, fixture->path, makePicture, CArrayCount(makePicture), 30000, &said, true));
    String title = S("A \"quoted\" title | with = signs");
    Check(!Prog_WriteAudioTags(&arena, song, StrFormat(&arena, "title\t%S\nartist\tSomeone", title), (String){0}, NULL).code);
    Prog_AudioTags tags = {0};
    Check(Prog_ReadAudioTags(&arena, song, NULL, &tags) && StrIsEqual(tags.values[0], title) && StrIsEqual(tags.values[1], S("Someone")) && !tags.cover.length);
    Check(!Prog_WriteAudioTags(&arena, song, S("artist\t"), picture, NULL).code);
    Check(Prog_ReadAudioTags(&arena, song, NULL, &tags) && StrIsEqual(tags.values[0], title) && !tags.values[1].length && StrIsEqual(tags.cover, S("png")));
    P_Image cover = {0};
    i32 coverWidth = 0, coverHeight = 0;
    Check(Prog_AudioCover(&arena, song, NULL, 64, &cover, &coverWidth, &coverHeight) && coverWidth == 32 && coverHeight == 32);
    String saved = {0};
    Check(!Prog_ExtractCover(&arena, song, NULL, &saved).code && TestEndsWith(saved, S("/song cover.png")) && P_PathExists(saved));
    Check(!P_PathExists(Prog_JoinPath(&arena, fixture->path, S(".song.lantern-tags.mp3"))));
    // Two files share what they have alike, and differ in the rest; a tag written into both is shared then.
    String other = Prog_JoinPath(&arena, fixture->path, S("other.mp3")), both[2] = { song, other };
    Check(P_RunCommand(&arena, fixture->path, (String[]){ S("ffmpeg"), S("-v"), S("error"), S("-y"), S("-f"), S("lavfi"), S("-i"), S("sine=d=1"), S("-metadata"), S("title=Other"), other }, 11, 30000, &said, true));
    Prog_BulkTags bulk = {0};
    Prog_ReadBulkTags(&arena, both, 2, NULL, 64, &bulk);
    Check(bulk.count == 2 && (bulk.mixed & 1) && !bulk.values[0].length && !(bulk.mixed & 4) && bulk.covered == 1 && bulk.coverable == 2 && bulk.coverWidth == 32);
    Check(!Prog_WriteAudioTags(&arena, other, S("artist\tShared"), (String){0}, NULL).code && !Prog_WriteAudioTags(&arena, song, S("artist\tShared"), (String){0}, NULL).code);
    Prog_ReadBulkTags(&arena, both, 2, NULL, 64, &bulk);
    Check(!(bulk.mixed & 2) && StrIsEqual(bulk.values[1], S("Shared")));
    // Never into the format the files are all in already: MP3s go on past both MP3s to AAC, and FLAC round to MP3.
    Check(Prog_ConvertFormat(0, (String[]){ S("a.mp3"), S("b.MP3") }, 2) == 2 && Prog_ConvertFormat(0, (String[]){ S("a.mp3"), S("b.flac") }, 2) == 0);
    Check(Prog_ConvertFormat(4, (String[]){ S("a.flac") }, 1) == 0);
    // Converted into a folder beside it, made as it is missing, with its tags, and its cover where the format takes one.
    String converted = {0};
    Check(!Prog_ConvertAudio(&arena, song, 0, S("MP3"), 0, NULL, NULL, &converted).code && TestEndsWith(converted, S("/MP3/song.mp3")));
    Check(Prog_ReadAudioTags(&arena, converted, NULL, &tags) && StrIsEqual(tags.values[0], title) && StrIsEqual(tags.cover, S("png")));
    Check(!Prog_ConvertAudio(&arena, song, 3, S("Opus"), 0, NULL, NULL, &converted).code && TestEndsWith(converted, S("/Opus/song.opus")));
    Check(Prog_ReadAudioTags(&arena, converted, NULL, &tags) && StrIsEqual(tags.values[0], title) && !tags.cover.length);
    // Opus keeps its tags with its audio, where they are written and where a conversion from it takes them.
    Check(!Prog_WriteAudioTags(&arena, converted, S("album\tOn Opus"), (String){0}, NULL).code);
    Check(Prog_ReadAudioTags(&arena, converted, NULL, &tags) && StrIsEqual(tags.values[2], S("On Opus")) && StrIsEqual(tags.values[0], title));
    String fromOpus = {0};
    Check(!Prog_ConvertAudio(&arena, converted, 0, S("Again"), 0, NULL, NULL, &fromOpus).code && Prog_ReadAudioTags(&arena, fromOpus, NULL, &tags) && StrIsEqual(tags.values[2], S("On Opus")));
    Check(P__TestRemovePath(fixture, S("Opus/Again/song.mp3"), false) && P__TestRemovePath(fixture, S("Opus/Again"), true));
    // A value of more than one line shows its first, and is not edited, which would keep only that.
    String lined = Prog_JoinPath(&arena, fixture->path, S("lined.mp3"));
    Check(P_RunCommand(&arena, fixture->path, (String[]){ S("ffmpeg"), S("-v"), S("error"), S("-y"), S("-i"), other, S("-c"), S("copy"), S("-metadata"), S("comment=first\n[Chorus] x=1"), lined }, 11, 30000, &said, true));
    Check(Prog_ReadAudioTags(&arena, lined, NULL, &tags) && StrIsEqual(tags.values[7], S("first")) && (tags.cut & (1u << 7)) && !(tags.cut & 1));
    Check(P__TestRemovePath(fixture, S("lined.mp3"), false));
    // A % in the name stays as it is, which the picture's writer would otherwise number.
    String percent = Prog_JoinPath(&arena, fixture->path, S("per %02d.mp3")), percentCover = {0};
    Check(P_RunCommand(&arena, fixture->path, (String[]){ S("ffmpeg"), S("-v"), S("error"), S("-y"), S("-i"), song, S("-map"), S("0"), S("-c"), S("copy"), percent }, 11, 30000, &said, true));
    u64 coverBytes = 0;
    Check(!Prog_ExtractCover(&arena, percent, NULL, &percentCover).code && TestEndsWith(percentCover, S("/per %02d cover.png")) && P_FileSize(percentCover, &coverBytes) && coverBytes > 0);
    Check(P__TestRemovePath(fixture, S("per %02d cover.png"), false) && P__TestRemovePath(fixture, S("per %02d.mp3"), false));
    Check(P__TestRemovePath(fixture, S("MP3/song.mp3"), false) && P__TestRemovePath(fixture, S("MP3"), true));
    Check(P__TestRemovePath(fixture, S("Opus/song.opus"), false) && P__TestRemovePath(fixture, S("Opus"), true) && P__TestRemovePath(fixture, S("other.mp3"), false));
    Check(P__TestRemovePath(fixture, S("song cover.png"), false) && P__TestRemovePath(fixture, S("song.mp3"), false) && P__TestRemovePath(fixture, S("front.png"), false));
    ArenaRelease(&arena);
}

// A video's frame kept is given back by its key, and the one used longest ago goes once the frames pass their budget.
function void TestFrameCache(void)
{
    Arena frames = {0};
    u32 *pixels = ArenaPushArray(&frames, 2048 * 2048, u32);
    pixels[5] = 0xFF00FF00u;
    P_Image big = { pixels, 2048, 2048 }, back = {0};
    i32 sourceWidth = 0, sourceHeight = 0;
    for (u64 k = 1; k <= 5; ++k) Prog__FrameCachePut(UINT64_C(0xF00D0000) + k, &big, 3840, 2160);
    Check(Prog__frameCache.bytes <= Prog_FrameCacheBytes && Prog__frameCache.bytes == UINT64_C(4) * 2048 * 2048 * 4);
    Check(!Prog__FrameCacheGet(&frames, UINT64_C(0xF00D0001), &back, &sourceWidth, &sourceHeight));
    Check(Prog__FrameCacheGet(&frames, UINT64_C(0xF00D0005), &back, &sourceWidth, &sourceHeight) && back.width == 2048 && back.pixels[5] == 0xFF00FF00u && sourceWidth == 3840);
    ArenaRelease(&frames);
}
