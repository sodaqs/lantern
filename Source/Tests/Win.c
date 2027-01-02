// Win/: what only Windows has.

#if defined(_WIN32)
// A command line splits again into the arguments it was made of: spaces and quotes inside quotes, and the backslashes before a quote or the closing quote doubled, others kept as they are.
function void TestCommandLine(void)
{
    Scratch scratch = GetScratch();
    String plain[] = { S("7z"), S("C:\\x\\"), S("a b"), S("") };
    Check(StrIsEqual(P__CommandLine(scratch.arena, plain, CArrayCount(plain)), S("7z C:\\x\\ \"a b\" \"\"")));
    String quoted[] = { S("a\"b"), S("C:\\x y\\"), S("a\\\\\"b c") };
    Check(StrIsEqual(P__CommandLine(scratch.arena, quoted, CArrayCount(quoted)), S("\"a\\\"b\" \"C:\\x y\\\\\" \"a\\\\\\\\\\\"b c\"")));
    ReleaseScratch(scratch);
}

// The install's PATH edit adds its folder at the end, takes it out in any case and with a trailing backslash, and keeps every other entry
// as it was; it never touches the registry here.
function void TestInstallPath(void)
{
    Scratch scratch = GetScratch();
    const wchar *folder = L"C:\\Users\\Me\\AppData\\Local\\Lantern";
    Check(!lstrcmpW(P__EditPath(scratch.arena, NULL, folder, true), folder));
    Check(!lstrcmpW(P__EditPath(scratch.arena, L"C:\\Tools;%USERPROFILE%\\bin", folder, true), L"C:\\Tools;%USERPROFILE%\\bin;C:\\Users\\Me\\AppData\\Local\\Lantern"));
    const wchar *added = L"C:\\Tools;c:\\users\\me\\appdata\\local\\lantern\\;D:\\Bin";
    Check(P__PathHas(added, folder) && !P__PathHas(L"C:\\Tools;C:\\Users\\Me\\AppData\\Local\\Lantern2", folder));
    Check(!lstrcmpW(P__EditPath(scratch.arena, added, folder, false), L"C:\\Tools;D:\\Bin"));
    Check(!lstrcmpW(P__EditPath(scratch.arena, folder, folder, false), L""));
    // Set as default, written under a classes key of the test's own rather than the user's; taking it back leaves another program's command.
    const wchar *classes = L"Software\\LanternTest\\Classes";
    wchar *command = P__OpenCommand(scratch.arena, L"C:\\Users\\Me\\AppData\\Local\\Lantern\\Lantern.exe");
    Check(!lstrcmpW(command, L"\"C:\\Users\\Me\\AppData\\Local\\Lantern\\Lantern.exe\" \"%1\""));
    Check(!P__DefaultIs(HKEY_CURRENT_USER, classes, command));
    Check(!P__SetDefault(HKEY_CURRENT_USER, classes, command, true) && P__DefaultIs(HKEY_CURRENT_USER, classes, command));
    Check(!P__SetDefault(HKEY_CURRENT_USER, classes, command, false) && !P__DefaultIs(HKEY_CURRENT_USER, classes, command));
    HKEY left = NULL;
    Check(RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\LanternTest\\Classes\\Directory\\shell\\open", 0, KEY_READ, &left) != ERROR_SUCCESS);
    Check(RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\LanternTest\\Classes\\CLSID\\{52205fd8-5dfb-447d-801a-d0b52f2e83e1}", 0, KEY_READ, &left) != ERROR_SUCCESS);
    Check(!P__SetDefault(HKEY_CURRENT_USER, classes, L"\"C:\\Other.exe\" \"%1\"", true));
    Check(!P__SetDefault(HKEY_CURRENT_USER, classes, command, false) && P__DefaultIs(HKEY_CURRENT_USER, classes, L"\"C:\\Other.exe\" \"%1\""));
    RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\LanternTest");
    ReleaseScratch(scratch);
}

// A folder picture opaque on noisy black loses the black that reaches its edges, and its darkened rim becomes see-through.
function void TestFolderThumbnailBackground(void)
{
    Arena arena = {0};
    enum { Size = 10 };
    u32 *pixels = ArenaPushArray(&arena, Size * Size, u32);
    for (u32 i = 0; i < Size * Size; ++i) {
        u32 x = i % Size, y = i / Size;
        b32 inside = x >= 2 && x < 8 && y >= 2 && y < 8;
        pixels[i] = inside ? 0xFF3264FAu : 0xFF030102u;
    }
    pixels[4 * Size + 2] = 0xFF19327Du;
    P_Image image = { pixels, Size, Size };
    Check(P__ClearFolderBackground(&arena, &image));
    Check(!pixels[0] && !pixels[Size * Size - 1] && !pixels[4 * Size + 1] && pixels[5 * Size + 5] == 0xFF3264FAu);
    u32 rim = pixels[4 * Size + 2];
    Check((rim >> 24) == 127 && (rim & 0xFF) >= 248 && ((rim >> 8) & 0xFF) >= 98 && ((rim >> 16) & 0xFF) >= 48);
    ArenaRelease(&arena);
}

// A device's path keeps its form, has no Win32 one for the file APIs, and one of no device is not there.
function void TestDevicePaths(void)
{
    Arena arena = {0};
    Check(StrIsEqual(P_AbsolutePath(&arena, S("This PC/Phone/Internal storage/")), S("This PC/Phone/Internal storage")));
    Check(!P__FilePathWide(&arena, S("This PC/Phone/DCIM")) && !P_PathExists(S("This PC/No Such Device ")) && P_PathDriveKind(S("This PC/Phone")) == P_DriveKind_Network);
    ArenaRelease(&arena);
}

// The shell's new names of what it copied find their items by path, whatever the case and the separators, or by name where the folder is named
// another way, each item once.
function void TestNamedItems(void)
{
    Arena arena = {0};
    String paths[] = { S("C:/USER~1/a.txt"), S("C:/Work/a.txt"), S("C:/Work/b"), S("C:/USER~1/c.txt") }, placed[4];
    b8 mapped[4] = {0};
    for (u32 i = 0; i < 4; ++i) placed[i] = P__PlacedPath(&arena, S("D:/To"), paths[i]);
    P__NamedItems items = P__NameItems(&arena, paths, 4);
    Check(P__FindNamedItem(&items, placed, mapped, S("c:\\WORK\\A.TXT")) == 1);
    mapped[1] = true;
    Check(P__FindNamedItem(&items, placed, mapped, S("C:\\Username\\a.txt")) == 0);
    mapped[0] = true;
    Check(P__FindNamedItem(&items, placed, mapped, S("C:\\Username\\a.txt")) == UINT64_MAX);
    Check(P__FindNamedItem(&items, placed, mapped, S("D:\\To\\b")) == 2 && P__FindNamedItem(&items, placed, mapped, S("C:\\Work\\none")) == UINT64_MAX);
    items = P__NameItems(&arena, NULL, 0);
    Check(P__FindNamedItem(&items, NULL, NULL, S("C:\\a")) == UINT64_MAX);
    ArenaRelease(&arena);
}

// A drive read from its file table becomes the walk's tree, breadth first: the root's folders and files in the table's order, then each
// folder's; a link is not gone into, a record whose folder is not in the table is left out, and the room cuts it short.
function void TestVolumeTree(void)
{
    Arena arena = {0};
    u64 root = UINT64_C(0x0005000000000005);
    P__VolumeRecord records[] = {
        { 100, root, FILE_ATTRIBUTE_DIRECTORY, SInit("Alpha") },
        { 101, root, FILE_ATTRIBUTE_HIDDEN, SInit("b.txt") },
        { 102, 100, 0, SInit("c.txt") },
        { 103, root, FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT, SInit("Link") },
        { 104, 103, 0, SInit("d.txt") },
        { 105, 999, 0, SInit("lost.txt") },
        { 106, 100, FILE_ATTRIBUTE_DIRECTORY, SInit("Inner") },
        { 107, 106, 0, SInit("e.txt") },
    };
    P_VolumeTree tree = {0};
    Check(P__VolumeTreeFrom(&arena, records, CArrayCount(records), root, 100, &tree) && tree.count == 6);
    const char *names[] = { "Alpha", "b.txt", "Link", "c.txt", "Inner", "e.txt" };
    u32 parents[] = { UINT32_MAX, UINT32_MAX, UINT32_MAX, 0, 0, 4 };
    for (u32 i = 0; i < 6 && i < tree.count; ++i) Check(StrIsEqual(tree.entries[i].name, StrFromCStr(names[i])) && tree.entries[i].parent == parents[i]);
    Check(tree.entries[0].folder && tree.entries[1].hidden && !tree.entries[1].folder && tree.entries[2].link && tree.entries[4].folder);
    Check(P__VolumeTreeFrom(&arena, records, CArrayCount(records), root, 4, &tree) && tree.count == 4 && StrIsEqual(tree.entries[3].name, S("c.txt")));
    ArenaRelease(&arena);
}

// A drag out of another program that only describes its files, as a browser's picture or an archiver's files are: a picture, a folder with a
// file in it, given as a stream, and a name that would climb out of where they are written.
global const wchar *const TestDescribedNames[] = { L"picture.png", L"folder", L"folder\\inner.txt", L"..\\escape.txt" };
global const char *const TestDescribedContents[] = { "PNGDATA", "", "inner", "out" };

function HRESULT STDMETHODCALLTYPE TestDescribed__QueryInterface(IDataObject *self, REFIID iid, void **object) { *object = self; return S_OK; }
function ULONG STDMETHODCALLTYPE TestDescribed__AddRef(IDataObject *self) { return 1; }
function ULONG STDMETHODCALLTYPE TestDescribed__Release(IDataObject *self) { return 1; }
function HRESULT STDMETHODCALLTYPE TestDescribed__GetData(IDataObject *self, FORMATETC *format, STGMEDIUM *medium)
{
    *medium = (STGMEDIUM){0};
    u32 count = CArrayCount(TestDescribedNames);
    if (format->cfFormat == RegisterClipboardFormatW(L"FileGroupDescriptorW")) {
        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(FILEGROUPDESCRIPTORW) + (count - 1) * sizeof(FILEDESCRIPTORW));
        FILEGROUPDESCRIPTORW *group = GlobalLock(memory);
        group->cItems = count;
        for (u32 i = 0; i < count; ++i) {
            lstrcpynW(group->fgd[i].cFileName, TestDescribedNames[i], MAX_PATH);
            group->fgd[i].dwFlags = FD_ATTRIBUTES;
            group->fgd[i].dwFileAttributes = i == 1 ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
        }
        GlobalUnlock(memory);
        *medium = (STGMEDIUM){ .tymed = TYMED_HGLOBAL, .hGlobal = memory };
        return S_OK;
    }
    if (format->cfFormat == RegisterClipboardFormatW(L"FileContents") && format->lindex >= 0 && (u32)format->lindex < count) {
        const char *text = TestDescribedContents[format->lindex];
        u64 length = StrFromCStr(text).length;
        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, Max(length, (u64)1));
        MemCopy(GlobalLock(memory), text, length);
        GlobalUnlock(memory);
        if (format->lindex != 2) {
            *medium = (STGMEDIUM){ .tymed = TYMED_HGLOBAL, .hGlobal = memory };
            return S_OK;
        }
        IStream *stream = NULL;
        if (FAILED(CreateStreamOnHGlobal(memory, TRUE, &stream))) return E_FAIL;
        ULARGE_INTEGER size = { .QuadPart = length };
        stream->lpVtbl->SetSize(stream, size);
        *medium = (STGMEDIUM){ .tymed = TYMED_ISTREAM, .pstm = stream };
        return S_OK;
    }
    return DV_E_FORMATETC;
}
function HRESULT STDMETHODCALLTYPE TestDescribed__GetDataHere(IDataObject *self, FORMATETC *format, STGMEDIUM *medium) { return E_NOTIMPL; }
function HRESULT STDMETHODCALLTYPE TestDescribed__QueryGetData(IDataObject *self, FORMATETC *format)
{
    return format->cfFormat == RegisterClipboardFormatW(L"FileGroupDescriptorW") || format->cfFormat == RegisterClipboardFormatW(L"FileContents") ? S_OK : DV_E_FORMATETC;
}
function HRESULT STDMETHODCALLTYPE TestDescribed__GetCanonicalFormatEtc(IDataObject *self, FORMATETC *in, FORMATETC *out) { return E_NOTIMPL; }
function HRESULT STDMETHODCALLTYPE TestDescribed__SetData(IDataObject *self, FORMATETC *format, STGMEDIUM *medium, BOOL release) { return E_NOTIMPL; }
function HRESULT STDMETHODCALLTYPE TestDescribed__EnumFormatEtc(IDataObject *self, DWORD direction, IEnumFORMATETC **formats) { return E_NOTIMPL; }
function HRESULT STDMETHODCALLTYPE TestDescribed__DAdvise(IDataObject *self, FORMATETC *format, DWORD flags, IAdviseSink *sink, DWORD *connection) { return E_NOTIMPL; }
function HRESULT STDMETHODCALLTYPE TestDescribed__DUnadvise(IDataObject *self, DWORD connection) { return E_NOTIMPL; }
function HRESULT STDMETHODCALLTYPE TestDescribed__EnumDAdvise(IDataObject *self, IEnumSTATDATA **advises) { return E_NOTIMPL; }

// Described files dropped into a folder inside an archive are written out, and their top level kept to go into it.
function void TestDescribedDrop(TestFileFixture *fixture)
{
    Arena arena = {0};
    IDataObjectVtbl table = {
        TestDescribed__QueryInterface, TestDescribed__AddRef, TestDescribed__Release, TestDescribed__GetData, TestDescribed__GetDataHere, TestDescribed__QueryGetData,
        TestDescribed__GetCanonicalFormatEtc, TestDescribed__SetData, TestDescribed__EnumFormatEtc, TestDescribed__DAdvise, TestDescribed__DUnadvise, TestDescribed__EnumDAdvise,
    };
    IDataObject data = { .lpVtbl = &table };
    String inside = Prog_JoinPath(&arena, fixture->path, S("archive.zip/inner"));
    ArenaClear(&P__drop.boundArena);
    P__drop.bound = StrCopy(&P__drop.boundArena, inside);
    Check(P__DropHasDescribed(&data) && !P__DropHasFiles(&data));
    P__DropKeepFiles(&data);
    String directory = {0}, contents = {0};
    b32 move = true;
    ArrayStr files = P_TakeDroppedFiles(&arena, &directory, &move);
    Check(StrIsEqual(directory, inside) && !move && files.header.count == 2 && TestEndsWith(files.v[0], S("/picture.png")) && TestEndsWith(files.v[1], S("/folder")));
    if (files.header.count == 2) {
        Check(P_ReadFile(&arena, files.v[0], &contents) && StrIsEqual(contents, S("PNGDATA")));
        Check(P_ReadFile(&arena, Prog_JoinPath(&arena, files.v[1], S("inner.txt")), &contents) && StrIsEqual(contents, S("inner")));
        String written = Prog_ParentPath(files.v[0]);
        Check(!P_PathExists(Prog_JoinPath(&arena, Prog_ParentPath(written), S("escape.txt"))));
    }
    ArenaClear(&P__drop.boundArena);
    P__drop.bound = (String){0};
    ArenaRelease(&arena);
}

// A file held open fails to delete with the program that holds it named, rather than the shell's own code.
function void TestLockedDelete(TestFileFixture *fixture)
{
    Arena arena = {0};
    String path = StrFormat(&arena, "%S/Locked.txt", fixture->path);
    HANDLE held = CreateFileW(P__FilePathWide(&arena, path), GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    Check(held != INVALID_HANDLE_VALUE);
    P_FileError error = P_DeleteItems(&arena, &path, 1, false, NULL);
    Check(error.code == ERROR_SHARING_VIOLATION && StrIndexStr(error.message, S("Locked.txt is open in "), SSF_None).exists);
    CloseHandle(held);
    Check(!P_DeleteItems(&arena, &path, 1, false, NULL).code && !P_PathExists(path));
    ArenaRelease(&arena);
}
#endif
