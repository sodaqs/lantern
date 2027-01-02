// Program/Torrents/: web addresses and torrents downloaded, and the torrents waiting to be.

// yt-dlp's marked lines: a playlist's count, the title, how far a part is with its name holding spaces, the finished files and errors; only
// web addresses are downloaded.
function void TestFetch(void)
{
    P_Progress fetched = {0};
    Arena fetchArena = {0};
    ArrayStr fetchedFiles = {0};
    Prog__Fetch fetch = { .progress = &fetched, .arena = &fetchArena, .placed = &fetchedFiles };
    Prog__FetchOutput(&fetch, S("LANTERNITEM 3\nLANTERNTITLE Me at the zoo\nLANTERN 1024 NA 4096 2048.5 3 Me at the zoo.f1.mp4.part\n[info] noise\nERROR: Gone\n"));
    Check(atomic_load(&fetched.totalBytes) == 4096 && atomic_load(&fetched.doneBytes) == 1024 && StrIsEqual(StrMake(fetch.part, fetch.partLength), S("Me at the zoo.f1.mp4.part")));
    Check(atomic_load(&fetched.totalItems) == 3 && StrIsEqual(StrMake(fetch.message, fetch.messageLength), S("Gone")));
    Prog__FetchOutput(&fetch, S("LANTERNDONE C:/v/Me.mp4\nLANTERNITEM NA\nLANTERNDONE C:/v/Next.mp4\n"));
    Check(fetchedFiles.header.count == 2 && StrIsEqual(fetchedFiles.v[0], S("C:/v/Me.mp4")) && StrIsEqual(fetchedFiles.v[1], S("C:/v/Next.mp4")));
    Check(atomic_load(&fetched.doneItems) == 2 && atomic_load(&fetched.totalItems) == 3 && !fetch.partLength);
    ArenaRelease(&fetchArena);
    Check(Prog_IsWebUrl(S("https://youtu.be/x")) && Prog_IsWebUrl(S("HTTP://a.b")) && !Prog_IsWebUrl(S("ftp://a")) && !Prog_IsWebUrl(S("https://a b")));
}

// Aria2 Next's readout, a line at a time, its finished path and why a download failed or never began.
function void TestTorrentOutput(void)
{
    Arena arena = {0};
    P_Progress seeded = {0};
    Prog__Torrent torrent = { .progress = &seeded, .name = S("bbb") };
    Prog__TorrentOutput(&torrent, S("[#9cb939 30.0MiB/263.0MiB(11%) CN:31 DL:22.0MiB ETA:1m10s]\r\n10/23 10:00:01 [notice] Download complete: C:/t/Big Buck Bunny.torrent\n"
                                    "10/23 10:00:02 [error] Worse\n10/23 10:00:03 [notice] Download 9cb9390000000001 failed: Bad\n"));
    Check(atomic_load(&seeded.totalBytes) == (UINT64_C(263) << 20) && atomic_load(&seeded.doneBytes) == (UINT64_C(30) << 20));
    Check(StrIsEqual(Prog_TransferName(&arena, &seeded), S("bbb \u00B7 22 MB/s \u00B7 1:10 \u00B7 31 peers")));
    Check(StrIsEqual(StrMake(torrent.done, torrent.doneLength), S("C:/t/Big Buck Bunny.torrent")) && StrIsEqual(StrMake(torrent.message, torrent.messageLength), S("Bad")));
    Check(Prog__TorrentBytes(S("1.5KiB")) == 1536 && !Prog__TorrentBytes(S("0B")) && !Prog__TorrentBytes(S("99999999999999999999999MiB")));
    Prog__TorrentOutput(&torrent, S("Exception caught: Unknown option\n"));
    Check(StrIsEqual(StrMake(torrent.message, torrent.messageLength), S("Unknown option")));
    ArenaRelease(&arena);
}

// What a torrent is: told by its link or name, its files read from a .torrent and chosen, how far each is, and where they are written.
function void TestTorrentInfo(void)
{
    Arena arena = {0};
    Check(Prog_IsTorrent(S("magnet:?xt=urn:btih:dd82")) && Prog_IsTorrent(S("C:/a/b.TORRENT")) && !Prog_IsTorrent(S("b.torrent.txt")));
    Check(Prog_IsMagnet(S("Magnet:?xt=urn:btih:dd82")) && !Prog_IsMagnet(S("movie.torrent")) && !Prog_IsMagnet(S("magnet")));
    // A .torrent's files in Aria2 Next's order, a padding one among them, by their UTF-8 names; one of a single file is its name, and bytes
    // cut short are none.
    Prog_TorrentInfo info = {0};
    Check(Prog_ReadTorrent(&arena, S("d4:infod5:filesld6:lengthi40e4:pathl6:Season5:a.mkveed4:attr1:p6:lengthi24e4:pathl4:.pad2:24eed6:lengthi50e4:pathl5:b.txteee"
                                                "4:name3:old10:name.utf-83:Newee"), &info));
    Check(StrIsEqual(info.name, S("New")) && info.fileCount == 3 && info.size == 114 && StrIsEqual(info.files[0].path, S("Season/a.mkv")) && info.files[0].size == 40);
    Check(info.files[1].pad && !info.files[0].pad && StrIsEqual(info.files[2].path, S("b.txt")) && info.files[2].size == 50);
    // The files chosen, as --select-file takes them, never the padding; empty chooses all of them.
    b8 skip[5] = {0};
    Prog_TorrentSkip((String){0}, &info, skip);
    Check(!skip[0] && skip[1] && !skip[2] && StrIsEqual(Prog_TorrentSelection(&arena, &info, skip), S("1,3")));
    Prog_TorrentSkip(S("3"), &info, skip);
    Check(skip[0] && skip[1] && !skip[2] && StrIsEqual(Prog_TorrentSelection(&arena, &info, skip), S("3")));
    Prog_TorrentInfo single = {0};
    Check(Prog_ReadTorrent(&arena, S("d4:infod6:lengthi7e4:name5:a.isoee"), &single) && single.fileCount == 1 && StrIsEqual(single.files[0].path, S("a.iso")));
    Check(!Prog_ReadTorrent(&arena, S("d4:infod6:lengthi7e4:name5:a.is"), &single) && !Prog_ReadTorrent(&arena, S("i3e"), &single));
    // Names that would step out of the download's folder make no torrent.
    Check(!Prog_ReadTorrent(&arena, S("d4:infod6:lengthi7e4:name2:..ee"), &single));
    Check(!Prog_ReadTorrent(&arena, S("d4:infod5:filesld6:lengthi1e4:pathl2:..1:xeee4:name1:aee"), &single));
    // A name of nothing but a character's trailing bytes is cut to none, not below.
    u8 trailing[201];
    for (u32 i = 0; i < CArrayCount(trailing); ++i) trailing[i] = 0x80;
    Check(StrIsEqual(Prog__TorrentFileName(&arena, StrMake((const char *)trailing, sizeof(trailing))), S("Torrent")));
    Prog_TorrentFile five[5] = {0};
    Prog_TorrentInfo ranges = { .files = five, .fileCount = 5 };
    b8 picked[5] = { 0, 0, 1, 0, 0 };
    Check(StrIsEqual(Prog_TorrentSelection(&arena, &ranges, picked), S("1-2,4-5")));
    Prog_TorrentSkip(S("2-3,5"), &ranges, picked);
    Check(picked[0] && !picked[1] && !picked[2] && picked[3] && !picked[4]);
    picked[0] = picked[3] = 0;
    Check(!Prog_TorrentSelection(&arena, &ranges, picked).length);
    // Each file's bytes done by the pieces Aria2 Next keeps as there, 16 KiB pieces of which the first three are; none while it keeps
    // none, and what is of another torrent's files, or cut short, says nothing.
#define ResumeInfo "4:infod5:filesld6:lengthi40000e4:pathl1:aeed6:lengthi24000e4:pathl1:beed6:lengthi50000e4:pathl1:ceee4:name1:t12:piece lengthi16384e6:pieces0:e"
    String resume = S("d" ResumeInfo "6:pieces1:\xE0" "8:trackersll3:udpel3:tcpee8:url-listl4:httpee");
    u64 sizes[3] = { 40000, 24000, 50000 }, done[3] = {0}, wrong[3] = { 1, 2, 3 };
    Check(Prog_TorrentResumeDone(resume, sizes, 3, done) && done[0] == 40000 && done[1] == 49152 - 40000 && done[2] == 0);
    Check(!Prog_TorrentResumeDone(resume, wrong, 3, done) && !Prog_TorrentResumeDone(resume, sizes, 2, done) && !Prog_TorrentResumeDone(StrFromTo(resume, 0, 90), sizes, 3, done));
    Check(Prog_TorrentResumeDone(S("d" ResumeInfo "e"), sizes, 3, done) && !done[0] && !done[1] && !done[2]);
    // A magnet link's .torrent, made of the metadata and the addresses kept of its download; none before the metadata came.
    Check(StrIsEqual(Prog__MagnetTorrent(&arena, resume), S("d8:announce3:udp13:announce-listll3:udpel3:tcpee" ResumeInfo "8:url-listl4:httpee")));
    Check(StrIsEqual(Prog__MagnetTorrent(&arena, S("d" ResumeInfo "8:trackersle8:url-listlee")), S("d" ResumeInfo "e")));
    Check(!Prog__MagnetTorrent(&arena, S("d8:trackersll3:udpeee")).length && !Prog__MagnetTorrent(&arena, StrFromTo(resume, 0, 90)).length);
#undef ResumeInfo
    // A torrent's files where Aria2 Next writes them, by its names: characters that show nothing are left out, a name never leads out of
    // its folder, and a long one is cut but for its extension.
    Prog_TorrentInfo named = {0};
    Check(Prog_ReadTorrent(&arena, S("d4:infod5:filesld6:lengthi1e4:pathl3:a\x01" "b5:.\xE2\x80\x8B" ".eed6:lengthi1e4:pathl6:x\xE2\x80\xAEy.eee4:name1:tee"), &named));
    Check(StrIsEqual(Prog_TorrentFilePath(&arena, &named, S("C:/d"), 0), S("C:/d/t/a_b/_")));
    char lengthy[300];
    for (u32 i = 0; i < CArrayCount(lengthy); ++i) lengthy[i] = 'n';
    MemCopy(lengthy + 296, ".mkv", 4);
    String cutName = Prog__TorrentPartName(&arena, StrMake(lengthy, sizeof(lengthy)));
    Check(cutName.length == 244 && StrIsEqual(StrFrom(cutName, 240), S(".mkv")));
    Check(StrIsEqual(Prog__TorrentPartName(&arena, S("caf\xE9.txt")), S("caf_xt")) && StrIsEqual(Prog__TorrentPartName(&arena, S("b\xE9")), S("b_")));
#if defined(_WIN32)
    Check(StrIsEqual(Prog_TorrentFilePath(&arena, &named, S("C:/d"), 1), S("C:/d/t/xy")) && StrIsEqual(Prog__TorrentPartName(&arena, S("a:b?. ")), S("a_b_")));
#else
    Check(StrIsEqual(Prog_TorrentFilePath(&arena, &named, S("/d"), 1), S("/d/t/xy.")) && StrIsEqual(Prog__TorrentPartName(&arena, S("a:b?. ")), S("a:b?. ")));
#endif
    // What a download keeps is found by its .torrent's path, the same each time.
    String kept = Prog_TorrentState(&arena, S("C:/cache"), S("C:/t/a.torrent"));
    Check(StrIsEqual(kept, Prog_TorrentState(&arena, S("C:/cache"), S("C:/t/a.torrent"))) && !StrIsEqual(kept, Prog_TorrentState(&arena, S("C:/cache"), S("C:/t/b.torrent"))));
    Check(StrIsEqual(Prog_ParentPath(kept), S("C:/cache/Torrents")) && !Prog_TorrentState(&arena, (String){0}, S("C:/t/a.torrent")).length);
    // A torrent's name as a file's.
    Check(StrIsEqual(Prog__TorrentFileName(&arena, S("a:b?. ")), S("a_b_")) && StrIsEqual(Prog__TorrentFileName(&arena, S(" .")), S("Torrent")));
#if defined(_WIN32)
    // A device's name is none for a file on Windows.
    Check(StrIsEqual(Prog__TorrentFileName(&arena, S("con")), S("Torrent")));
#endif
    ArenaRelease(&arena);
}

// The downloads noted to be started again, a line each with the files they chose, replaced when noted again and dropped once over.
function void TestTorrentNotes(void)
{
    Prog_State notes = {0};
    Prog_NoteTorrent(&notes, S("C:/t/a.torrent"), S("1,3"), true);
    Prog_NoteTorrent(&notes, S("C:/t/b.torrent"), (String){0}, true);
    Prog_NoteTorrent(&notes, S("C:/t/a.torrent"), S("2"), true);
    Check(notes.torrents.v.header.count == 2 && StrIsEqual(Prog_SavedSelection(&notes, S("C:/t/a.torrent")), S("2")));
    Prog_NoteTorrent(&notes, S("C:/t/b.torrent"), (String){0}, false);
    Check(notes.torrents.v.header.count == 1 && !Prog_SavedSelection(&notes, S("C:/t/b.torrent")).length);
    // A torrent downloads in one of the torrents' own slots, after the others', and one noted without a slot waits at its place in the list.
    String a = S("C:/t/a.torrent"), c = S("C:/t/c.torrent");
    Prog_NoteTorrent(&notes, c, S("2"), true);
    notes.files.transfers[Prog_MaxTransfers + 1] = (Prog_Transfer){ .job = (P_Job *)&notes, .sourceHash = MapHashBytes(a.value, a.length) };
    notes.files.transfers[0] = (Prog_Transfer){ .job = (P_Job *)&notes, .sourceHash = MapHashBytes(c.value, c.length) };
    Check(Prog_TorrentSlot(&notes, a) == Prog_MaxTransfers + 1 && Prog_TorrentWaiting(&notes, a) == UINT64_MAX);
    Check(Prog_TorrentSlot(&notes, c) == UINT32_MAX && Prog_TorrentWaiting(&notes, c) == 1 && Prog_TorrentWaiting(&notes, S("C:/t/d.torrent")) == UINT64_MAX);
    ArenaRelease(&notes.torrents.arena);
}

// A torrent's download stopped and taken back, and one downloaded whole.
function void TestDiscardTorrent(TestFileFixture *fixture)
{
    Arena arena = {0};
    // A torrent's download takes it whole when its selection chooses every file but the padding.
    String torrent = Prog_JoinPath(&arena, fixture->path, S("set.torrent"));
    Check(!P_WriteFile(&arena, torrent, S("d4:infod5:filesld6:lengthi40e4:pathl6:Season5:a.mkveed4:attr1:p6:lengthi24e4:pathl4:.pad2:24eed6:lengthi50e4:pathl5:b.txteee4:name3:Setee")).code);
    Check(Prog_TorrentWhole(torrent, (String){0}) && Prog_TorrentWhole(torrent, S("1,3")) && !Prog_TorrentWhole(torrent, S("3")) && !Prog_TorrentWhole(S("nowhere.torrent"), (String){0}));
    // One stopped from its card takes its files, what is kept of it and their emptied folders with it, leaving what else is there; finished, with
    // nothing kept, or with files that were there before it began, it keeps them.
    {
        String set = Prog_JoinPath(&arena, fixture->path, S("Set")), season = Prog_JoinPath(&arena, set, S("Season")), created = {0}, cache = fixture->path;
        Check(!P_CreateItem(&arena, fixture->path, S("Set"), true, &created).code && !P_CreateItem(&arena, set, S("Season"), true, &created).code);
        String video = Prog_JoinPath(&arena, season, S("a.mkv")), text = Prog_JoinPath(&arena, set, S("b.txt")), mine = Prog_JoinPath(&arena, set, S("mine.txt"));
        Check(!P_WriteFile(&arena, video, S("v")).code && !P_WriteFile(&arena, text, S("t")).code && !P_WriteFile(&arena, mine, S("m")).code);
        Prog_DiscardTorrent(&arena, cache, torrent, fixture->path);
        Check(P_PathExists(video) && P_PathExists(text));
        String kept = Prog__MakeTorrentState(&arena, cache, torrent), all = Prog_ParentPath(kept);
        Check(kept.length && StrIsEqual(kept, Prog_TorrentState(&arena, cache, torrent)) && P_IsDirectory(kept) && StrIsEqual(Prog__MakeTorrentState(&arena, cache, torrent), kept));
        Prog_DiscardTorrent(&arena, cache, torrent, fixture->path);
        Check(!P_PathExists(kept) && P_PathExists(video) && P_PathExists(text));
        // With what is kept goes the file of the pieces that left out files share, named by the info hash.
        String resume = Prog_TorrentResume(&arena, cache, torrent), parts = Prog_JoinPath(&arena, fixture->path, S(".4141414141414141414141414141414141414141.parts"));
        Check(Prog__MakeTorrentState(&arena, cache, torrent).length && !P_CreateItem(&arena, kept, S("bittorrent"), true, &created).code &&
              !P_CreateItem(&arena, Prog_JoinPath(&arena, kept, S("bittorrent")), S("torrents"), true, &created).code);
        Check(!P_WriteFile(&arena, resume, S("d9:info-hash20:AAAAAAAAAAAAAAAAAAAA10:info-hash232:\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0e")).code && !P_WriteFile(&arena, parts, S("p")).code);
        Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, kept, S(Prog__TorrentMark)), torrent).code);
        // Kept for a month, or while its .torrent is among those to be downloaded.
        Prog_TidyTorrents(&arena, cache, NULL, 0);
        Check(P_PathExists(kept));
        Prog_DiscardTorrent(&arena, cache, torrent, fixture->path);
        Check(!P_PathExists(kept) && !P_PathExists(parts) && !P_PathExists(video) && !P_PathExists(season) && !P_PathExists(text) && P_PathExists(mine));
        Check(!P_DeleteItems(&arena, &all, 1, false, NULL).code);
        Check(P__TestRemovePath(fixture, S("Set/mine.txt"), false) && P__TestRemovePath(fixture, S("Set"), true));
    }
    Check(!P_DeleteItems(&arena, &torrent, 1, false, NULL).code);
    ArenaRelease(&arena);
}

// A magnet link's .torrent takes the torrent's name, or gives way to the same one already there; another of its name gets a number.
function void TestMagnetTorrent(TestFileFixture *fixture)
{
    Arena arena = {0};
    String fetched = Prog_JoinPath(&arena, fixture->path, S("Fetched")), created = {0};
    String bytes = S("d4:infod6:lengthi7e4:name7:a?b.isoee"), other = S("d4:infod6:lengthi8e4:name7:a?b.isoee");
    Check(!P_CreateItem(&arena, fixture->path, S("Fetched"), true, &created).code);
    String saved = Prog__SaveMagnetTorrent(&arena, fetched, bytes), there = {0};
    Check(StrIsEqual(saved, Prog_JoinPath(&arena, fetched, S("a_b.iso.torrent"))) && P_ReadFile(&arena, saved, &there) && StrIsEqual(there, bytes));
    Check(StrIsEqual(Prog__SaveMagnetTorrent(&arena, fetched, bytes), saved) && !Prog__SaveMagnetTorrent(&arena, fetched, (String){0}).length);
    String second = Prog__SaveMagnetTorrent(&arena, fetched, other);
    Check(second.length && !StrIsEqual(second, saved) && P_ReadFile(&arena, second, &there) && StrIsEqual(there, other));
    Check(!P_DeleteItems(&arena, &second, 1, false, NULL).code && P__TestRemovePath(fixture, S("Fetched/a_b.iso.torrent"), false) && P__TestRemovePath(fixture, S("Fetched"), true));
    ArenaRelease(&arena);
}
