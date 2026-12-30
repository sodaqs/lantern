// Folders on servers over SFTP, named "sftp://user@host:port/folder". Windows' own ssh.exe, OpenSSH, makes the connection: it encrypts, checks
// the server's key against ~/.ssh/known_hosts, reads ~/.ssh/config and logs in with the user's keys and agent. Lantern speaks the file protocol,
// SFTP's version 3, over its standard input and output, one ssh for each server, whose answers a thread of its own hands to whoever asked.
// What ssh has to ask, a password or whether to trust a new server, it asks by starting this program as its SSH_ASKPASS, which passes the
// question on over a pipe. A question with no answer yet ends the attempt: the program asks the user and connects again with the answer.
// Requires WinFiles.c's helpers, which it is included after.

#pragma push_macro("function")
#undef function
#include <wincred.h>
#include <sddl.h>
#pragma pop_macro("function")
BOOLEAN NTAPI SystemFunction036(PVOID buffer, ULONG length);  // RtlGenRandom, random bytes from the system

#define P__SftpServers 32
#define P__SftpSlots 256
#define P__SftpInFlight 64                     // one file's reads or writes under way at most, 2 MB
#define P__SftpChunk (32u << 10)               // what every server takes in one read or write
#define P__SftpMostPacket ((256u << 10) + 1024)
#define P__SftpMostAnswers 8
#define P__SftpLoginMilliseconds 60000

enum { P__SftpLost = 0x7F000010, P__SftpRefused, P__SftpGarbled };

typedef enum P__SftpType {
    P__Sftp_Init = 1, P__Sftp_Version, P__Sftp_Open, P__Sftp_Close, P__Sftp_Read, P__Sftp_Write, P__Sftp_LStat, P__Sftp_FStat, P__Sftp_SetStat,
    P__Sftp_FSetStat, P__Sftp_OpenDir, P__Sftp_ReadDir, P__Sftp_Remove, P__Sftp_MkDir, P__Sftp_RmDir, P__Sftp_RealPath, P__Sftp_Stat, P__Sftp_Rename,
    P__Sftp_Status = 101, P__Sftp_Handle, P__Sftp_Data, P__Sftp_Name, P__Sftp_Attrs,
    P__Sftp_Extended = 200,
} P__SftpType;

enum { P__SftpOpen_Read = 1, P__SftpOpen_Write = 2, P__SftpOpen_Create = 8, P__SftpOpen_Truncate = 16, P__SftpOpen_Exclusive = 32 };
enum { P__SftpAttr_Size = 1, P__SftpAttr_Owner = 2, P__SftpAttr_Mode = 4, P__SftpAttr_Times = 8 };

// A request on its way and then its answer. Whoever asked frees it, or, having given up on it, the thread that reads the answers.
typedef struct P__SftpSlot {
    Arena arena;
    StrBuilder request;
    String answer;         // past its type and id
    u64 sent, heard;       // when, in microseconds
    u32 id;                // 0 while free
    u8 type;               // the answer's
    b8 done, left;
} P__SftpSlot;

typedef struct P__SftpServer {
    Arena arena;           // its names, which stay for the run
    String root;           // "sftp://user@host:port", which tells servers apart
    String user, host;
    u32 port;              // 0 for the one ssh's settings say
    atomic_uint state;     // a P_ServerState
    P_Mutex logins;        // one attempt to connect at a time

    // What the last login that worked was given, which connecting again uses without asking.
    Arena keptArena;
    String keyFile, home;
    P_ServerAnswer kept[P__SftpMostAnswers];
    u32 keptCount;

    // The connection.
    HANDLE process, group, thread;
    HANDLE input, output, errors, asked;  // this side of ssh's standard streams and of the pipe its questions come over
    HANDLE written, broken;               // an event for a write under way, and one set once the connection is over
    P_Mutex sending;
    SRWLOCK lock;                         // over the slots and what follows
    CONDITION_VARIABLE answered;
    P__SftpSlot *slots;
    u32 nextId, users;
    b32 ready, garbled, renames;          // the server's version came; what came is no SFTP; posix-rename@openssh.com

    // The attempt to connect under way.
    const P_ServerLogin *login;           // NULL once it is over
    Arena attempt;
    StrBuilder said;                      // the last of what ssh wrote as errors
    String question, answeredQuestion;    // what it asked that has no answer, and the last secret it was given one for
    b32 usedStored;                       // the answer came from the system's password store
    String changedHost, changedFile;      // whose key is no longer the known one, and the file that says so
} P__SftpServer;

global P__SftpServer P__sftpServers[P__SftpServers];
global P_Mutex P__sftpMutex;  // over which servers there are; zero is a valid SRWLOCK

function b32 P_IsServerPath(String path) { return path.length > 7 && MemCompare(path.value, "sftp://", 7) == 0; }

// The part of a server's path that names the server, and in `inside` the path on it, without a slash at its end but for the root's.
function String P__ServerRootOf(String path, String *inside)
{
    u64 at = 7;
    while (at < path.length && path.value[at] != '/') ++at;
    String rest = at < path.length ? StrFrom(path, at) : S("/");
    while (rest.length > 1 && rest.value[rest.length - 1] == '/') --rest.length;
    if (inside) *inside = rest;
    return StrFromTo(path, 0, (i64)at);
}

// A server's path with "." and ".." taken out and one slash between names; its root keeps its slash.
function String P__ServerAbsolute(Arena *arena, String path)
{
    String inside = {0}, root = P__ServerRootOf(path, &inside);
    StrBuilder out = {0};
    StrBuildStr(arena, &out, root);
    u64 start = out.buffer.length;
    for (u64 at = 0; at < inside.length;) {
        u64 end = at;
        while (end < inside.length && inside.value[end] != '/') ++end;
        String name = StrFromTo(inside, at, (i64)end);
        if (StrIsEqual(name, S(".."))) {
            while (out.buffer.length > start && out.buffer.value[out.buffer.length - 1] != '/') --out.buffer.length;
            if (out.buffer.length > start) --out.buffer.length;
        } else if (name.length && !StrIsEqual(name, S("."))) {
            StrBuildChar(arena, &out, '/');
            StrBuildStr(arena, &out, name);
        }
        at = end + 1;
    }
    if (out.buffer.length == start) StrBuildChar(arena, &out, '/');
    return out.buffer;
}

function P_FileError P__ServerError(Arena *arena, u32 code)
{
    switch (code) {
        case P_ServerOffline: return (P_FileError){ code, P_Message("Lantern is not connected to this server.") };
        case P__SftpLost: return (P_FileError){ code, P_Message("The connection to the server was lost.") };
        case P__SftpRefused: return (P_FileError){ code, P_Message("The server could not do it, and did not say why.") };
        case P__SftpGarbled: return (P_FileError){ code, P_Message("The server answered with something other than SFTP, as when its shell prints text at each login.") };
        case ERROR_NOT_SUPPORTED: return (P_FileError){ code, P_Message("The server does not offer this.") };
        default: return P__FileError(arena, code);
    }
}

// Requests and answers. Numbers go with their highest byte first, and a text after its length.

function void P__SftpPut32(P__SftpSlot *slot, u32 value)
{
    u8 bytes[4] = { (u8)(value >> 24), (u8)(value >> 16), (u8)(value >> 8), (u8)value };
    StrBuildBytes(&slot->arena, &slot->request, bytes, sizeof(bytes));
}

function void P__SftpPut64(P__SftpSlot *slot, u64 value)
{
    P__SftpPut32(slot, (u32)(value >> 32));
    P__SftpPut32(slot, (u32)value);
}

function void P__SftpPutText(P__SftpSlot *slot, String text)
{
    P__SftpPut32(slot, (u32)text.length);
    StrBuildBytes(&slot->arena, &slot->request, text.value, text.length);
}

typedef struct P__SftpReader {
    String left;
    b32 bad;  // it ended early
} P__SftpReader;

function String P__SftpTakeBytes(P__SftpReader *reader, u64 count)
{
    if (reader->bad || reader->left.length < count) {
        reader->bad = true;
        return (String){0};
    }
    String result = StrMake(reader->left.value, count);
    reader->left = StrFrom(reader->left, count);
    return result;
}

function u32 P__SftpTake32(P__SftpReader *reader)
{
    String bytes = P__SftpTakeBytes(reader, 4);
    const u8 *b = (const u8 *)bytes.value;
    return bytes.length ? ((u32)b[0] << 24) | ((u32)b[1] << 16) | ((u32)b[2] << 8) | b[3] : 0;
}

function u64 P__SftpTake64(P__SftpReader *reader)
{
    u64 high = P__SftpTake32(reader);
    return (high << 32) | P__SftpTake32(reader);
}

function String P__SftpTakeText(P__SftpReader *reader) { return P__SftpTakeBytes(reader, P__SftpTake32(reader)); }

typedef struct P__SftpInfo {
    u64 size;
    u32 mode;  // with the kind in its high bits, 0 where the server does not say
    u32 accessed, modified;
} P__SftpInfo;

function P__SftpInfo P__SftpTakeInfo(P__SftpReader *reader)
{
    P__SftpInfo result = {0};
    u32 flags = P__SftpTake32(reader);
    if (flags & P__SftpAttr_Size) result.size = P__SftpTake64(reader);
    if (flags & P__SftpAttr_Owner) P__SftpTake64(reader);
    if (flags & P__SftpAttr_Mode) result.mode = P__SftpTake32(reader);
    if (flags & P__SftpAttr_Times) {
        result.accessed = P__SftpTake32(reader);
        result.modified = P__SftpTake32(reader);
    }
    if (flags & UINT32_C(0x80000000)) {
        for (u32 count = P__SftpTake32(reader); count && !reader->bad; --count) {
            P__SftpTakeText(reader);
            P__SftpTakeText(reader);
        }
    }
    return result;
}

function P_FileKind P__SftpKind(u32 mode)
{
    u32 kind = mode & 0170000;
    return kind == 0040000 ? P_FileKind_Directory : kind == 0100000 || !kind ? P_FileKind_File : P_FileKind_Other;
}

// A listed name that can be one: a server that means harm could name an item "../x" to have a copy of it put elsewhere.
function b32 P__SftpNameSafe(String name)
{
    if (!name.length || StrIsEqual(name, S(".")) || StrIsEqual(name, S(".."))) return false;
    for (u64 i = 0; i < name.length; ++i) if (name.value[i] == '/' || name.value[i] == '\0') return false;
    return true;
}

// A slot for a request of `type`, begun; NULL once the connection is over, the request is cancelled or, without `wait`, all are taken.
function P__SftpSlot *P__SftpBegin(P__SftpServer *server, u8 type, b32 wait, const P_CancelToken *cancel)
{
    P__SftpSlot *result = NULL;
    AcquireSRWLockExclusive(&server->lock);
    while (!result && !P_IsCancelled(cancel) && WaitForSingleObject(server->broken, 0) != WAIT_OBJECT_0) {
        for (u32 i = 0; i < P__SftpSlots && !result; ++i) if (!server->slots[i].id) result = &server->slots[i];
        if (!result && !wait) break;
        if (!result) SleepConditionVariableSRW(&server->answered, &server->lock, 50, 0);
    }
    if (result) {
        if (!++server->nextId) ++server->nextId;
        ArenaClear(&result->arena);
        *result = (P__SftpSlot){ .arena = result->arena, .id = server->nextId };
    }
    ReleaseSRWLockExclusive(&server->lock);
    if (!result) return NULL;
    P__SftpPut32(result, 0);  // its length, filled in as it goes
    StrBuildChar(&result->arena, &result->request, (char)type);
    if (type != P__Sftp_Init) P__SftpPut32(result, result->id);
    return result;
}

function void P__SftpFree(P__SftpServer *server, P__SftpSlot *slot)
{
    if (!slot) return;
    AcquireSRWLockExclusive(&server->lock);
    slot->id = 0;
    ReleaseSRWLockExclusive(&server->lock);
    WakeAllConditionVariable(&server->answered);
}

// Ends the connection; whoever waits on it is let go.
function void P__SftpBreak(P__SftpServer *server)
{
    SetEvent(server->broken);
    if (server->group) TerminateJobObject(server->group, 1);
    else if (server->process) TerminateProcess(server->process, 1);
    WakeAllConditionVariable(&server->answered);
}

// Writes all of `bytes` to ssh, whose pipe takes no more while the network holds it up; false once the connection is over. A write cancelled
// partway would leave half a request there, so a cancel that has waited two seconds ends the connection instead.
function b32 P__SftpWrite(P__SftpServer *server, String bytes, const P_CancelToken *cancel)
{
    b32 result = true;
    P_MutexLock(&server->sending);
    u64 cancelledAt = 0;
    while (bytes.length && result) {
        OVERLAPPED wait = { .hEvent = server->written };
        DWORD count = 0;
        ResetEvent(server->written);
        if (!WriteFile(server->input, bytes.value, (DWORD)bytes.length, NULL, &wait) && GetLastError() != ERROR_IO_PENDING) {
            result = false;
            break;
        }
        HANDLE handles[2] = { server->written, server->broken };
        for (DWORD woke = WAIT_TIMEOUT; woke == WAIT_TIMEOUT;) {
            woke = WaitForMultipleObjects(2, handles, FALSE, 100);
            if (woke == WAIT_TIMEOUT && P_IsCancelled(cancel)) {
                u64 now = GetTickCount64();
                if (!cancelledAt) cancelledAt = now;
                else if (now - cancelledAt > 2000) P__SftpBreak(server);
            }
            if (woke == WAIT_OBJECT_0 + 1) CancelIoEx(server->input, &wait);
        }
        result = GetOverlappedResult(server->input, &wait, &count, TRUE) && count;
        bytes = StrFrom(bytes, count);
    }
    P_MutexUnlock(&server->sending);
    return result;
}

// Sends the request; false, having freed it, once the connection is over.
function b32 P__SftpSend(P__SftpServer *server, P__SftpSlot *slot, const P_CancelToken *cancel)
{
    u32 length = (u32)slot->request.buffer.length - 4;
    u8 *at = (u8 *)slot->request.buffer.value;
    at[0] = (u8)(length >> 24), at[1] = (u8)(length >> 16), at[2] = (u8)(length >> 8), at[3] = (u8)length;
    slot->sent = PlatformNowMicroseconds();
    if (P__SftpWrite(server, slot->request.buffer, cancel)) return true;
    P__SftpFree(server, slot);
    return false;
}

// Waits for the slot's answer: 0 once it is there. Otherwise the slot is no longer the caller's, and the answer is dropped as it comes.
function u32 P__SftpWait(P__SftpServer *server, P__SftpSlot *slot, const P_CancelToken *cancel)
{
    u32 error = 0;
    AcquireSRWLockExclusive(&server->lock);
    while (!slot->done && !error) {
        if (WaitForSingleObject(server->broken, 0) == WAIT_OBJECT_0) error = P__SftpLost;
        else if (P_IsCancelled(cancel)) error = ERROR_CANCELLED;
        else SleepConditionVariableSRW(&server->answered, &server->lock, 50, 0);
    }
    if (error == P__SftpLost) slot->id = 0;
    else if (error) slot->left = true;
    ReleaseSRWLockExclusive(&server->lock);
    return error;
}

// What a status answer says, 0 for done; an answer of another type is the caller's to read.
function u32 P__SftpStatusOf(const P__SftpSlot *slot)
{
    if (slot->type != P__Sftp_Status) return 0;
    P__SftpReader reader = { .left = slot->answer };
    switch (P__SftpTake32(&reader)) {
        case 0: return reader.bad ? P__SftpGarbled : 0;
        case 1: return ERROR_HANDLE_EOF;
        case 2: return ERROR_FILE_NOT_FOUND;
        case 3: return ERROR_ACCESS_DENIED;
        case 6: case 7: return P__SftpLost;
        case 8: return ERROR_NOT_SUPPORTED;
        case 11: return ERROR_ALREADY_EXISTS;
        default: return P__SftpRefused;
    }
}

// Sends the request in `slot`, waits for the answer and gives its error; on 0 the answer is in the slot, for P__SftpFree.
function u32 P__SftpAsk(P__SftpServer *server, P__SftpSlot *slot, const P_CancelToken *cancel)
{
    if (!slot) return P_IsCancelled(cancel) ? ERROR_CANCELLED : P__SftpLost;
    if (!P__SftpSend(server, slot, cancel)) return P__SftpLost;
    u32 error = P__SftpWait(server, slot, cancel);
    if (error) return error;
    error = P__SftpStatusOf(slot);
    if (error) P__SftpFree(server, slot);
    return error;
}

// A request of a path, or two, that is answered with whether it was done.
function u32 P__SftpDo(P__SftpServer *server, u8 type, String path, String other, const P_CancelToken *cancel)
{
    P__SftpSlot *slot = P__SftpBegin(server, type, true, cancel);
    if (slot) P__SftpPutText(slot, path);
    if (slot && type == P__Sftp_Rename) P__SftpPutText(slot, other);
    if (slot && type == P__Sftp_MkDir) P__SftpPut32(slot, 0);
    u32 error = P__SftpAsk(server, slot, cancel);
    if (!error) P__SftpFree(server, slot);
    return error;
}

function u32 P__SftpStatus(P__SftpServer *server, String path, b32 follow, P__SftpInfo *info, const P_CancelToken *cancel)
{
    *info = (P__SftpInfo){0};
    P__SftpSlot *slot = P__SftpBegin(server, follow ? P__Sftp_Stat : P__Sftp_LStat, true, cancel);
    if (slot) P__SftpPutText(slot, path);
    u32 error = P__SftpAsk(server, slot, cancel);
    if (error) return error;
    P__SftpReader reader = { .left = slot->answer };
    if (slot->type == P__Sftp_Attrs) *info = P__SftpTakeInfo(&reader);
    else reader.bad = true;
    P__SftpFree(server, slot);
    return reader.bad ? P__SftpGarbled : 0;
}

// The one name a REALPATH answers with.
function u32 P__SftpRealPath(P__SftpServer *server, Arena *arena, String path, String *real, const P_CancelToken *cancel)
{
    *real = (String){0};
    P__SftpSlot *slot = P__SftpBegin(server, P__Sftp_RealPath, true, cancel);
    if (slot) P__SftpPutText(slot, path);
    u32 error = P__SftpAsk(server, slot, cancel);
    if (error) return error;
    P__SftpReader reader = { .left = slot->answer };
    b32 one = slot->type == P__Sftp_Name && P__SftpTake32(&reader) == 1;
    String name = one ? P__SftpTakeText(&reader) : (String){0};
    one = one && !reader.bad && name.length && name.value[0] == '/' && !StrIndexChar(name, '\0', SSF_None).exists;
    if (one) *real = StrCopy(arena, name);
    P__SftpFree(server, slot);
    return one ? 0 : P__SftpGarbled;
}

// The handle an OPEN or OPENDIR answers with.
function u32 P__SftpOpenHandle(P__SftpServer *server, Arena *arena, P__SftpSlot *slot, String *handle, const P_CancelToken *cancel)
{
    u32 error = P__SftpAsk(server, slot, cancel);
    if (error) return error;
    P__SftpReader reader = { .left = slot->answer };
    String text = slot->type == P__Sftp_Handle ? P__SftpTakeText(&reader) : (String){0};
    if (!reader.bad && text.length) *handle = StrCopy(arena, text);
    else error = P__SftpGarbled;
    P__SftpFree(server, slot);
    return error;
}

function u32 P__SftpClose(P__SftpServer *server, String handle)
{
    // Not cancelled with the rest, so that the server is not left with it open.
    return P__SftpDo(server, P__Sftp_Close, handle, (String){0}, NULL);
}

// Adds the items an answer to READDIR names to `files`; false when it is not one.
function b32 P__SftpTakeNames(Arena *arena, String answer, P_FileArray *files)
{
    P__SftpReader reader = { .left = answer };
    for (u32 count = P__SftpTake32(&reader); count && !reader.bad; --count) {
        String name = P__SftpTakeText(&reader);
        P__SftpTakeText(&reader);  // the line `ls -l` would show
        P__SftpInfo info = P__SftpTakeInfo(&reader);
        if (reader.bad || !P__SftpNameSafe(name)) continue;
        ArrayPush(arena, *files, ((P_File){
            .name = StrCopy(arena, name),
            .size = info.size,
            .modifiedTimeUnix = info.modified,
            .accessedTimeUnix = info.accessed,
            .kind = (u8)P__SftpKind(info.mode),
            .hidden = name.value[0] == '.',
            .metadataValid = true,
            .symbolicLink = (info.mode & 0170000) == 0120000,
            .mode = (u16)(info.mode & 07777),
        }));
    }
    return !reader.bad;
}

// The items in the folder `path`, links by what they lead to.
function u32 P__SftpList(P__SftpServer *server, Arena *arena, String path, P_FileArray *files, const P_CancelToken *cancel)
{
    Scratch scratch = GetScratchEx(arena);
    String handle = {0};
    P__SftpSlot *slot = P__SftpBegin(server, P__Sftp_OpenDir, true, cancel);
    if (slot) P__SftpPutText(slot, path);
    u32 error = P__SftpOpenHandle(server, scratch.arena, slot, &handle, cancel);
    if (error) {
        ReleaseScratch(scratch);
        return error;
    }
    // A server gives a hundred items or so at a time, so a folder of many is asked for several at once.
    P__SftpSlot *asked[8];
    u32 count = 0, most = 1;
    b32 ended = false;
    while (!error && (!ended || count)) {
        while (!ended && !error && count < most) {
            slot = P__SftpBegin(server, P__Sftp_ReadDir, !count, cancel);
            if (!slot && count) break;
            if (slot) P__SftpPutText(slot, handle);
            if (!slot || !P__SftpSend(server, slot, cancel)) error = P_IsCancelled(cancel) ? ERROR_CANCELLED : P__SftpLost;
            else asked[count++] = slot;
        }
        if (error || !count) break;
        slot = asked[0];
        MemMove(asked, asked + 1, --count * sizeof(*asked));
        error = P__SftpWait(server, slot, cancel);
        if (error) break;
        u32 status = P__SftpStatusOf(slot);
        if (status == ERROR_HANDLE_EOF) ended = true;
        else if (status) error = status;
        else if (slot->type != P__Sftp_Name || !P__SftpTakeNames(arena, slot->answer, files)) error = P__SftpGarbled;
        P__SftpFree(server, slot);
        most = CArrayCount(asked);
    }
    // Those still under way after an error.
    for (u32 i = 0; i < count; ++i) if (!P__SftpWait(server, asked[i], cancel)) P__SftpFree(server, asked[i]);
    P__SftpClose(server, handle);
    // A link shows as what it leads to, its own kind being no file's or folder's.
    u64 next = 0, waiting = 0;
    struct { P__SftpSlot *slot; u64 file; } links[32];
    while (!error && (next < files->header.count || waiting)) {
        while (next < files->header.count && waiting < CArrayCount(links)) {
            if (!files->v[next].symbolicLink) {
                ++next;
                continue;
            }
            slot = P__SftpBegin(server, P__Sftp_Stat, !waiting, cancel);
            if (!slot) break;
            P__SftpPutText(slot, StrFormat(scratch.arena, "%S/%S", path.length > 1 ? path : S(""), files->v[next].name));
            if (!P__SftpSend(server, slot, cancel)) break;
            links[waiting].slot = slot;
            links[waiting++].file = next++;
        }
        if (!waiting) {
            if (next < files->header.count) error = P_IsCancelled(cancel) ? ERROR_CANCELLED : P__SftpLost;
            break;
        }
        P_File *file = &files->v[links[0].file];
        slot = links[0].slot;
        MemMove(links, links + 1, --waiting * sizeof(*links));
        error = P__SftpWait(server, slot, cancel);
        if (error) break;
        P__SftpReader reader = { .left = slot->answer };
        P__SftpInfo info = slot->type == P__Sftp_Attrs ? P__SftpTakeInfo(&reader) : (P__SftpInfo){0};
        if (slot->type == P__Sftp_Attrs && !reader.bad) {
            file->kind = (u8)P__SftpKind(info.mode);
            file->size = info.size;
            file->modifiedTimeUnix = info.modified;
            file->mode = (u16)(info.mode & 07777);
        } else {
            file->kind = P_FileKind_File;
            file->linkBroken = P__SftpStatusOf(slot) == ERROR_FILE_NOT_FOUND;
        }
        P__SftpFree(server, slot);
    }
    for (u64 i = 0; i < waiting; ++i) if (!P__SftpWait(server, links[i].slot, cancel)) P__SftpFree(server, links[i].slot);
    ReleaseScratch(scratch);
    return error;
}

// Connecting.

function void P__SftpSetState(P__SftpServer *server, P_ServerState state)
{
    if ((P_ServerState)atomic_exchange(&server->state, state) != state) P_WakeWindow();
}

// The text between `before` and the next space or line's end after it in `text`, empty where `before` is not in it.
function String P__WordAfter(String text, String before)
{
    Index at = StrIndexStr(text, before, SSF_None);
    if (!at.exists) return (String){0};
    String rest = StrFrom(text, at.value + before.length);
    u64 end = 0;
    while (end < rest.length && (u8)rest.value[end] > ' ') ++end;
    return StrFromTo(rest, 0, (i64)end);
}

function b32 P__TextHas(String text, String part) { return StrIndexStr(text, part, SSF_None).exists; }

// The key's fingerprint in what ssh asks or says of it, "SHA256:..." without the dot that ends its sentence.
function String P__KeyFingerprint(String text)
{
    String word = P__WordAfter(text, S("SHA256:"));
    while (word.length && word.value[word.length - 1] == '.') --word.length;
    return word.length ? StrMake(word.value - 7, word.length + 7) : word;
}

// Where the system's password store keeps the answer to `question` for the server: its password's, or its key's passphrase's.
function wchar *P__SftpStoreName(Arena *arena, String root, String question)
{
    return P__FilePathWide(arena, StrFormat(arena, "Lantern: %S%s", StrFrom(root, 7), P__TextHas(question, S("passphrase")) ? " (key)" : ""));
}

// Only a password or a passphrase is worth keeping; a code from a phone, which a server may ask for too, is good once.
function b32 P__QuestionKeeps(String question) { return P__TextHas(question, S("assword:")) || P__TextHas(question, S("assword for ")) || P__TextHas(question, S("passphrase")); }

function String P__SftpStored(Arena *arena, String root, String question)
{
    String result = {0};
    if (!P__QuestionKeeps(question)) return result;
    CREDENTIALW *kept = NULL;
    Scratch scratch = GetScratchEx(arena);
    wchar *name = P__SftpStoreName(scratch.arena, root, question);
    if (name && CredReadW(name, CRED_TYPE_GENERIC, 0, &kept)) {
        result = StrCopy(arena, StrMake((const char *)kept->CredentialBlob, kept->CredentialBlobSize));
        SecureZeroMemory(kept->CredentialBlob, kept->CredentialBlobSize);
        CredFree(kept);
    }
    ReleaseScratch(scratch);
    return result;
}

function void P__SftpStore(String root, String user, P_ServerAnswer answer)
{
    if (!P__QuestionKeeps(answer.question) || !answer.answer.length || answer.answer.length > CRED_MAX_CREDENTIAL_BLOB_SIZE) return;
    Scratch scratch = GetScratch();
    wchar *name = P__SftpStoreName(scratch.arena, root, answer.question), *account = P__FilePathWide(scratch.arena, user);
    CREDENTIALW kept = { .Type = CRED_TYPE_GENERIC, .TargetName = name, .UserName = account, .Persist = CRED_PERSIST_LOCAL_MACHINE,
                         .CredentialBlob = (BYTE *)answer.answer.value, .CredentialBlobSize = (DWORD)answer.answer.length };
    if (name) CredWriteW(&kept, 0);
    ReleaseScratch(scratch);
}

function b32 P_ServerTakesKeys(void) { return true; }
function b32 P_ServerRemembers(void) { return true; }

function void P_ServerForget(String address)
{
    Scratch scratch = GetScratch();
    String root = P__ServerRootOf(address, NULL);
    wchar *password = P__SftpStoreName(scratch.arena, root, S("password:")), *key = P__SftpStoreName(scratch.arena, root, S("passphrase"));
    if (password) CredDeleteW(password, CRED_TYPE_GENERIC, 0);
    if (key) CredDeleteW(key, CRED_TYPE_GENERIC, 0);
    ReleaseScratch(scratch);
}

// The answer to what ssh asks, from what the program gave, what worked before in this run or the system's store; false when there is none,
// which ends the attempt for the user to be asked. Runs on the connection's thread.
function b32 P__SftpAnswer(P__SftpServer *server, String question, String *answer)
{
    const P_ServerLogin *login = server->login;
    if (!login) return false;
    server->question = StrCopy(&server->attempt, question);
    if (P__TextHas(question, S("authenticity of host"))) {
        String key = P__KeyFingerprint(question);
        if (!key.length || !StrIsEqual(key, login->trusted)) return false;
        // The fingerprint for an answer has ssh check that the key is still the one the user saw.
        *answer = P__TextHas(question, S("[fingerprint]")) ? key : S("yes");
        server->question = (String){0};
        return true;
    }
    b32 found = false;
    for (u32 i = 0; i < login->answerCount && !found; ++i) {
        if (StrIsEqual(login->answers[i].question, question)) *answer = login->answers[i].answer, found = true;
    }
    for (u32 i = 0; i < server->keptCount && !found; ++i) {
        if (StrIsEqual(server->kept[i].question, question)) *answer = server->kept[i].answer, found = true;
    }
    if (!found) {
        *answer = P__SftpStored(&server->attempt, server->root, question);
        found = server->usedStored = answer->length != 0;
    }
    if (found) {
        server->answeredQuestion = server->question;
        server->question = (String){0};
    }
    return found;
}

// Hands what has come from the server in `input` to the slots it answers and gives how much of it that was; `garbled` for what is no SFTP.
function u64 P__SftpTakeAnswers(P__SftpServer *server, String input, b32 *garbled)
{
    u64 taken = 0;
    b32 woken = false;
    while (input.length - taken >= 4) {
        P__SftpReader reader = { .left = StrFrom(input, taken) };
        u32 length = P__SftpTake32(&reader);
        if (length < 5 || length > P__SftpMostPacket) {
            *garbled = true;
            break;
        }
        if (reader.left.length < length) break;
        reader.left = StrFromTo(reader.left, 0, (i64)length);
        taken += 4 + (u64)length;
        u8 type = (u8)P__SftpTakeBytes(&reader, 1).value[0];
        u32 id = P__SftpTake32(&reader);
        AcquireSRWLockExclusive(&server->lock);
        if (type == P__Sftp_Version) {
            // The version stands where an answer has its id; then come the extensions, a name and a value each.
            while (reader.left.length && !reader.bad) {
                String name = P__SftpTakeText(&reader);
                P__SftpTakeText(&reader);
                if (StrIsEqual(name, S("posix-rename@openssh.com"))) server->renames = true;
            }
            server->ready = woken = true;
        } else if (!server->ready) {
            *garbled = true;
        } else {
            for (u32 i = 0; id && i < P__SftpSlots; ++i) {
                P__SftpSlot *slot = &server->slots[i];
                if (slot->id != id || slot->done) continue;
                if (slot->left) {
                    slot->id = 0;
                } else {
                    ArenaClear(&slot->arena);
                    slot->request = (StrBuilder){0};
                    slot->answer = StrCopy(&slot->arena, reader.left);
                    slot->type = type;
                    slot->heard = PlatformNowMicroseconds();
                    slot->done = true;
                }
                woken = true;
                break;
            }
        }
        ReleaseSRWLockExclusive(&server->lock);
        if (*garbled) break;
    }
    if (woken) WakeAllConditionVariable(&server->answered);
    return taken;
}

// An overlapped read or connection under way on one of ssh's pipes.
typedef struct P__SftpPipe {
    HANDLE pipe;
    OVERLAPPED wait;
    b32 waiting, over;
    u8 *buffer;
    u32 room;
} P__SftpPipe;

function void P__SftpPipeRead(P__SftpPipe *pipe, u8 *buffer, u32 room)
{
    if (pipe->waiting || pipe->over) return;
    ResetEvent(pipe->wait.hEvent);
    pipe->waiting = ReadFile(pipe->pipe, buffer, room, NULL, &pipe->wait) || GetLastError() == ERROR_IO_PENDING;
    pipe->over = !pipe->waiting;
}

function u32 P__SftpPipeTake(P__SftpPipe *pipe)
{
    DWORD count = 0;
    if (!pipe->waiting || !GetOverlappedResult(pipe->pipe, &pipe->wait, &count, TRUE)) count = 0, pipe->over = true;
    pipe->waiting = false;
    return count;
}

// Reads what ssh and the server write until the connection is over, and answers what ssh asks while it logs in.
function DWORD WINAPI P__SftpThread(void *user)
{
    P__SftpServer *server = user;
    Arena arena = {0};
    const u32 room = P__SftpMostPacket + (64u << 10);
    u8 *input = ArenaPushArrayNoZero(&arena, room, u8), *said = ArenaPushArrayNoZero(&arena, 4096, u8), *question = ArenaPushArrayNoZero(&arena, 8192, u8);
    u32 filled = 0;
    P__SftpPipe out = { .pipe = server->output }, errors = { .pipe = server->errors }, asked = { .pipe = server->asked };
    HANDLE events[3] = { CreateEventW(NULL, TRUE, FALSE, NULL), CreateEventW(NULL, TRUE, FALSE, NULL), CreateEventW(NULL, TRUE, FALSE, NULL) };
    out.wait.hEvent = events[0], errors.wait.hEvent = events[1], asked.wait.hEvent = events[2];
    b32 garbled = !events[0] || !events[1] || !events[2], connected = false, unanswered = false;
    while (!garbled && !unanswered) {
        P__SftpPipeRead(&out, input + filled, room - filled);
        P__SftpPipeRead(&errors, said, 4096);
        if (!asked.waiting && !asked.over) {
            if (connected) {
                P__SftpPipeRead(&asked, question, 8192);
            } else {
                // One already there comes back at once, without the event.
                ResetEvent(asked.wait.hEvent);
                if (ConnectNamedPipe(asked.pipe, &asked.wait)) asked.waiting = true;
                else if (GetLastError() == ERROR_IO_PENDING) asked.waiting = true;
                else if (GetLastError() == ERROR_PIPE_CONNECTED) connected = true;
                else if (GetLastError() == ERROR_NO_DATA && DisconnectNamedPipe(asked.pipe)) continue;  // come and gone
                else asked.over = true;
                if (connected) continue;
            }
        }
        // ssh's streams are over once it has closed them and what it wrote is read, or, where another program holds them open too, it is gone.
        if (out.over && errors.over) break;
        HANDLE handles[5];
        DWORD count = 0;
        handles[count++] = server->broken;
        if (out.waiting) handles[count++] = out.wait.hEvent;
        if (errors.waiting) handles[count++] = errors.wait.hEvent;
        if (asked.waiting) handles[count++] = asked.wait.hEvent;
        handles[count++] = server->process;
        DWORD woke = WaitForMultipleObjects(count, handles, FALSE, INFINITE) - WAIT_OBJECT_0;
        if (woke >= count || handles[woke] == server->broken || handles[woke] == server->process) {
            // What it said last may still be in the pipe.
            while (woke < count && handles[woke] == server->process && server->login && errors.waiting && WaitForSingleObject(errors.wait.hEvent, 20) == WAIT_OBJECT_0) {
                u32 got = P__SftpPipeTake(&errors);
                StrBuildStr(&server->attempt, &server->said, StrMake((const char *)said, got));
                P__SftpPipeRead(&errors, said, 4096);
            }
            break;
        }
        if (handles[woke] == out.wait.hEvent) {
            filled += P__SftpPipeTake(&out);
            u64 taken = P__SftpTakeAnswers(server, StrMake((const char *)input, filled), &garbled);
            if (taken) MemMove(input, input + taken, filled - taken), filled -= (u32)taken;
        } else if (handles[woke] == errors.wait.hEvent) {
            u32 got = P__SftpPipeTake(&errors);
            // Only what it says while it logs in tells why it could not.
            if (server->login && server->said.buffer.length < (64u << 10)) StrBuildStr(&server->attempt, &server->said, StrMake((const char *)said, got));
        } else {
            u32 got = P__SftpPipeTake(&asked);
            if (!connected) {
                connected = !asked.over;
                continue;
            }
            String answer = {0};
            unanswered = got && !P__SftpAnswer(server, StrMake((const char *)question, got), &answer);
            if (got && !unanswered) {
                OVERLAPPED wait = { .hEvent = asked.wait.hEvent };
                ResetEvent(wait.hEvent);
                DWORD sent = 0;
                // An empty message would read as the pipe's end.
                String line = StrFormat(&arena, "%S\n", answer);
                if (WriteFile(asked.pipe, line.value, (DWORD)line.length, NULL, &wait) || GetLastError() == ERROR_IO_PENDING) {
                    WaitForSingleObject(wait.hEvent, 2000);
                    CancelIoEx(asked.pipe, &wait);
                    GetOverlappedResult(asked.pipe, &wait, &sent, TRUE);
                    FlushFileBuffers(asked.pipe);
                }
                SecureZeroMemory((void *)line.value, line.length);
            }
            DisconnectNamedPipe(asked.pipe);
            connected = asked.over = false;
        }
    }
    server->garbled = garbled;
    P__SftpBreak(server);
    P__SftpPipe *pipes[3] = { &out, &errors, &asked };
    for (u32 i = 0; i < 3; ++i) {
        if (pipes[i]->waiting) {
            CancelIoEx(pipes[i]->pipe, &pipes[i]->wait);
            P__SftpPipeTake(pipes[i]);
        }
        if (events[i]) CloseHandle(events[i]);
    }
    ArenaRelease(&arena);
    // Lost, unless it was let go or never made.
    u32 on = P_ServerState_On;
    if (atomic_compare_exchange_strong(&server->state, &on, P_ServerState_Lost)) P_WakeWindow();
    ReleaseThreadScratch();
    return 0;
}

// Lets go of the connection, over or not, and waits until nothing uses it.
function void P__SftpDrop(P__SftpServer *server)
{
    if (server->broken) P__SftpBreak(server);
    if (server->thread) {
        WaitForSingleObject(server->thread, INFINITE);
        CloseHandle(server->thread);
    }
    AcquireSRWLockExclusive(&server->lock);
    while (server->users) SleepConditionVariableSRW(&server->answered, &server->lock, 50, 0);
    ReleaseSRWLockExclusive(&server->lock);
    HANDLE *handles[] = { &server->process, &server->group, &server->input, &server->output, &server->errors, &server->asked, &server->written, &server->broken };
    for (u32 i = 0; i < CArrayCount(handles); ++i) {
        if (*handles[i]) CloseHandle(*handles[i]);
        *handles[i] = NULL;
    }
    server->thread = NULL;
    for (u32 i = 0; server->slots && i < P__SftpSlots; ++i) ArenaReset(&server->slots[i].arena, 0), server->slots[i] = (P__SftpSlot){ .arena = server->slots[i].arena };
    server->ready = server->garbled = server->renames = false;
}

// A pipe for one of ssh's streams: this side's end, for waiting on several at once, and the other, which ssh inherits, for that too with `async`.
function b32 P__SftpPipePair(HANDLE *ours, HANDLE *theirs, b32 fromTheirs, b32 async)
{
    local_persist atomic_uint count;
    wchar name[96];
    swprintf(name, CArrayCount(name), L"\\\\.\\pipe\\lantern-ssh-%u-%u-%llx", (u32)GetCurrentProcessId(), atomic_fetch_add(&count, 1) + 1, (unsigned long long)GetTickCount64());
    SECURITY_ATTRIBUTES own = { .nLength = sizeof(own) }, inherit = { .nLength = sizeof(inherit), .bInheritHandle = TRUE };
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(L"D:P(A;;GA;;;OW)(A;;GA;;;SY)", SDDL_REVISION_1, &own.lpSecurityDescriptor, NULL)) return false;
    HANDLE pipe = CreateNamedPipeW(name, (fromTheirs ? PIPE_ACCESS_INBOUND : PIPE_ACCESS_OUTBOUND) | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
                                   PIPE_TYPE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1, 1 << 18, 1 << 18, 0, &own);
    LocalFree(own.lpSecurityDescriptor);
    if (pipe == INVALID_HANDLE_VALUE) return false;
    HANDLE other = CreateFileW(name, fromTheirs ? GENERIC_WRITE : GENERIC_READ, 0, &inherit, OPEN_EXISTING, async ? FILE_FLAG_OVERLAPPED : 0, NULL);
    if (other == INVALID_HANDLE_VALUE) {
        CloseHandle(pipe);
        return false;
    }
    *ours = pipe;
    *theirs = other;
    return true;
}

// Windows' own OpenSSH program `name`, "ssh" or "ssh-keygen", which reads the user's ~/.ssh as the user's other programs do; one on the PATH
// where Windows' is not installed. LANTERN_SSH names another ssh, for the tests.
function String P__SshProgram(Arena *arena, String name)
{
    String own = StrIsEqual(name, S("ssh")) ? P_EnvironmentValue(arena, S("LANTERN_SSH")) : (String){0};
    if (own.length) return own;
    wchar found[MAX_PATH] = {0};
    u32 length = GetSystemDirectoryW(found, CArrayCount(found));
    String system = StrFormat(arena, "%S/OpenSSH/%S.exe", P__FileStringWide(arena, found, length < CArrayCount(found) ? (i32)length : 0), name);
    if (P_PathExists(system)) return system;
    wchar *wide = P__FilePathWide(arena, name);
    length = wide ? SearchPathW(NULL, wide, L".exe", CArrayCount(found), found, NULL) : 0;
    return length && length < CArrayCount(found) ? P__FileStringWide(arena, found, (i32)length) : (String){0};
}

// Starts ssh for the server and the thread that reads it; the error, or 0.
function u32 P__SftpStart(P__SftpServer *server, String program, String keyFile)
{
    Scratch scratch = GetScratch();
    u32 error = 0;
    HANDLE theirs[3] = {0};
    // Windows' ssh starts a thread for each few kilobytes it reads of a stream, unless it is told that it can wait on it, as its own sftp tells it:
    // uploads are over ten times faster so. The value is no inherited handles, then the kinds of the three streams.
    b32 windows = P__TextHas(program, S("/OpenSSH/"));
    server->written = CreateEventW(NULL, TRUE, FALSE, NULL);
    server->broken = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!server->written || !server->broken || !P__SftpPipePair(&server->input, &theirs[0], false, windows) || !P__SftpPipePair(&server->output, &theirs[1], true, windows) ||
        !P__SftpPipePair(&server->errors, &theirs[2], true, false)) error = GetLastError();
    // The pipe its questions come over, whose name only ssh and the program it starts to ask are told.
    u64 secret[2] = {0};
    if (!error && !SystemFunction036(secret, sizeof(secret))) error = ERROR_GEN_FAILURE;
    String askName = StrFormat(scratch.arena, "\\\\.\\pipe\\lantern-ask-%016" PRIx64 "%016" PRIx64, secret[0], secret[1]);
    SECURITY_ATTRIBUTES own = { .nLength = sizeof(own) };
    if (!error && !ConvertStringSecurityDescriptorToSecurityDescriptorW(L"D:P(A;;GA;;;OW)(A;;GA;;;SY)", SDDL_REVISION_1, &own.lpSecurityDescriptor, NULL)) error = GetLastError();
    if (!error) {
        HANDLE pipe = CreateNamedPipeW(P__FilePathWide(scratch.arena, askName), PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
                                       PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1, 8192, 8192, 0, &own);
        if (pipe == INVALID_HANDLE_VALUE) error = GetLastError();
        else server->asked = pipe;
    }
    LocalFree(own.lpSecurityDescriptor);
    // As sftp starts it: nothing of the user's settings that has another use, such as forwarded ports or a command, comes with it.
    String arguments[40];
    u32 count = 0;
    arguments[count++] = program;
    local_persist const char *const options[] = {
        "ForwardX11=no", "ForwardAgent=no", "ClearAllForwardings=yes", "PermitLocalCommand=no", "RemoteCommand=none", "RequestTTY=no",
        "ControlMaster=no", "ControlPath=none", "LogLevel=INFO", "NumberOfPasswordPrompts=1", "ConnectTimeout=15", "ServerAliveInterval=15", "ServerAliveCountMax=2",
    };
    for (u32 i = 0; i < CArrayCount(options); ++i) {
        arguments[count++] = S("-o");
        arguments[count++] = StrFromCStr(options[i]);
    }
    if (server->port) {
        arguments[count++] = S("-p");
        arguments[count++] = StrFormat(scratch.arena, "%u", server->port);
    }
    if (server->user.length) {
        arguments[count++] = S("-l");
        arguments[count++] = server->user;
    }
    if (keyFile.length) {
        arguments[count++] = S("-i");
        arguments[count++] = P_NativePath(scratch.arena, keyFile);
    }
    arguments[count++] = S("-s");
    // A name that starts with a dash is a name, never an option.
    arguments[count++] = S("--");
    arguments[count++] = server->host;
    arguments[count++] = S("sftp");
    String environment[] = {
        StrFormat(scratch.arena, "SSH_ASKPASS=%S", P_NativePath(scratch.arena, P_ExecutablePath(scratch.arena))), S("SSH_ASKPASS_REQUIRE=force"),
        StrFormat(scratch.arena, "LANTERN_ASKPASS=%S", askName), windows ? S("c28fc6f98a2c44abbbd89d6a3037d0d9_POSIX_FD_STATE=AAAAAAICAwA=") : S("SSH_ASYNC_STDIN="),
    };
    String line = P__CommandLine(scratch.arena, arguments, count);
    i32 length = MultiByteToWideChar(CP_UTF8, 0, line.value, (i32)line.length, NULL, 0);
    wchar *wide = ArenaPushArray(scratch.arena, (u64)length + 1, wchar), *wideProgram = P__FilePathWide(scratch.arena, program);
    MultiByteToWideChar(CP_UTF8, 0, line.value, (i32)line.length, wide, length);
    wchar *block = P__EnvironmentBlock(scratch.arena, environment, CArrayCount(environment));
    // It inherits its three streams and nothing else.
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(NULL, 1, 0, &size);
    LPPROC_THREAD_ATTRIBUTE_LIST list = (LPPROC_THREAD_ATTRIBUTE_LIST)(void *)ArenaPushArray(scratch.arena, (u64)size, u8);
    b32 listed = !error && InitializeProcThreadAttributeList(list, 1, 0, &size) != 0;
    if (!error && (!listed || !UpdateProcThreadAttribute(list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, theirs, sizeof(theirs), NULL, NULL))) error = GetLastError();
    if (!error) {
        STARTUPINFOEXW startup = { .StartupInfo = { .cb = sizeof(startup), .dwFlags = STARTF_USESTDHANDLES, .hStdInput = theirs[0], .hStdOutput = theirs[1], .hStdError = theirs[2] },
                                   .lpAttributeList = list };
        PROCESS_INFORMATION process = {0};
        if (CreateProcessW(wideProgram, wide, NULL, NULL, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT | EXTENDED_STARTUPINFO_PRESENT, block, NULL,
                           &startup.StartupInfo, &process)) {
            // It and what it starts, such as a jump host's ssh, end with Lantern.
            server->group = CreateJobObjectW(NULL, NULL);
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = { .BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE };
            if (server->group && (!SetInformationJobObject(server->group, JobObjectExtendedLimitInformation, &limits, sizeof(limits)) ||
                                  !AssignProcessToJobObject(server->group, process.hProcess))) {
                CloseHandle(server->group);
                server->group = NULL;
            }
            server->process = process.hProcess;
            ResumeThread(process.hThread);
            CloseHandle(process.hThread);
        } else {
            error = GetLastError();
        }
    }
    if (listed) DeleteProcThreadAttributeList(list);
    for (u32 i = 0; i < CArrayCount(theirs); ++i) if (theirs[i]) CloseHandle(theirs[i]);
    if (!error) {
        server->thread = CreateThread(NULL, 0, P__SftpThread, server, 0, NULL);
        if (!server->thread) error = GetLastError();
    }
    ReleaseScratch(scratch);
    return error;
}

// The server `address` is on, made known when it is not yet; NULL for an address that names none or once there is no room for more.
function P__SftpServer *P__SftpFind(String address, b32 make)
{
    String root = P__ServerRootOf(address, NULL), authority = StrFrom(root, 7), user = {0}, port = {0};
    Index at = StrIndexChar(authority, '@', SSF_SearchBackwards);
    if (at.exists) user = StrFromTo(authority, 0, (i64)at.value), authority = StrFrom(authority, at.value + 1);
    // An IPv6 address stands in brackets, so that its colons are not a port's.
    Index bracket = StrIndexChar(authority, ']', SSF_SearchBackwards), colon = StrIndexChar(authority, ':', SSF_SearchBackwards);
    if (colon.exists && (!bracket.exists || colon.value > bracket.value)) port = StrFrom(authority, colon.value + 1), authority = StrFromTo(authority, 0, (i64)colon.value);
    if (authority.length > 2 && authority.value[0] == '[' && authority.value[authority.length - 1] == ']') authority = StrFromTo(authority, 1, (i64)authority.length - 1);
    u32 number = 0;
    for (u64 i = 0; i < port.length; ++i) {
        if (port.value[i] < '0' || port.value[i] > '9' || number > 65535) return NULL;
        number = number * 10 + (u32)(port.value[i] - '0');
    }
    if (!authority.length || number > 65535) return NULL;
    P__SftpServer *result = NULL;
    P_MutexLock(&P__sftpMutex);
    for (u32 i = 0; i < P__SftpServers && !result; ++i) {
        P__SftpServer *server = &P__sftpServers[i];
        if (!server->root.length) {
            if (!make) break;
            P_MutexInit(&server->logins);
            P_MutexInit(&server->sending);
            InitializeSRWLock(&server->lock);
            InitializeConditionVariable(&server->answered);
            server->user = StrCopy(&server->arena, user);
            server->host = StrCopy(&server->arena, authority);
            server->port = number;
            server->slots = ArenaPushArray(&server->arena, P__SftpSlots, P__SftpSlot);
            server->root = StrCopy(&server->arena, root);
        }
        if (StrIsEqual(server->root, root)) result = server;
    }
    P_MutexUnlock(&P__sftpMutex);
    return result;
}

// Why ssh gave up, from what it said, in the program's words where they are known; its own last line otherwise.
function String P__SshFailure(Arena *arena, String said)
{
    const struct { const char *said; String message; } known[] = {
        { "UNPROTECTED PRIVATE KEY", P_Message("ssh does not use this key, as other users of the computer may read its file.") },
        { "Could not resolve hostname", P_Message("There is no server by this name.") },
        { "Connection refused", P_Message("The server refuses connections: SSH may not run there, or it runs on another port.") },
        { "timed out", P_Message("The server did not answer.") },
        { "Network is unreachable", P_Message("There is no network to reach the server over.") },
        { "subsystem request failed", P_Message("The server lets in, but offers no SFTP.") },
        { "Unable to negotiate", P_Message("The server and ssh have no way to encrypt in common: one of them is too old.") },
    };
    for (u32 i = 0; i < CArrayCount(known); ++i) if (P__TextHas(said, StrFromCStr(known[i].said))) return known[i].message;
    String last = {0};
    for (u64 at = 0; at < said.length;) {
        u64 end = at;
        while (end < said.length && said.value[end] != '\n') ++end;
        String line = StrFromTo(said, at, (i64)end);
        while (line.length && (u8)line.value[line.length - 1] <= ' ') --line.length;
        if (line.length) last = line;
        at = end + 1;
    }
    return last.length ? StrCopy(arena, last) : P_Message("The server closed the connection.");
}

// The fingerprint of the key known until now for `host`, from ssh-keygen; empty when it does not say.
function String P__KnownFingerprint(Arena *arena, String host, String file, const P_CancelToken *cancel)
{
    Scratch scratch = GetScratchEx(arena);
    String arguments[] = { P__SshProgram(scratch.arena, S("ssh-keygen")), S("-l"), S("-F"), host, S("-f"), P_NativePath(scratch.arena, file) }, output = {0};
    if (arguments[0].length) P_RunCommandWith(scratch.arena, P_RunFolder(scratch.arena), arguments, CArrayCount(arguments), NULL, 0, 5000, &output, false, cancel);
    String result = StrCopy(arena, P__KeyFingerprint(output));
    ReleaseScratch(scratch);
    return result;
}

// Takes `host`'s keys out of the file of known ones, which ssh-keygen keeps a copy of as known_hosts.old.
function void P__ForgetKey(String host, String file, const P_CancelToken *cancel)
{
    Scratch scratch = GetScratch();
    String arguments[] = { P__SshProgram(scratch.arena, S("ssh-keygen")), S("-R"), host, S("-f"), P_NativePath(scratch.arena, file) }, output = {0};
    if (arguments[0].length) P_RunCommandWith(scratch.arena, P_RunFolder(scratch.arena), arguments, CArrayCount(arguments), NULL, 0, 5000, &output, false, cancel);
    ReleaseScratch(scratch);
}

// What the attempt that has failed needs of the user, or why it cannot go on.
function void P__SftpExplain(P__SftpServer *server, Arena *arena, P_ServerReply *reply, const P_CancelToken *cancel)
{
    String said = server->said.buffer, question = server->question;
    if (P__TextHas(said, S("IDENTIFICATION HAS CHANGED"))) {
        reply->need = P_ServerNeed_NewKey;
        reply->fingerprint = StrCopy(arena, P__KeyFingerprint(said));
        // "Offending ED25519 key in C:\Users\me/.ssh/known_hosts:12" and "Host key for example.org has changed and you ...".
        Index offending = StrIndexStr(said, S("Offending "), SSF_None), in = {0};
        if (offending.exists) in = StrIndexStr(StrFrom(said, offending.value), S(" key in "), SSF_None);
        if (in.exists) {
            String file = StrFrom(said, offending.value + in.value + 8);
            u64 end = 0;
            while (end < file.length && file.value[end] != '\r' && file.value[end] != '\n') ++end;
            file = StrFromTo(file, 0, (i64)end);
            Index line = StrIndexChar(file, ':', SSF_SearchBackwards);
            if (line.exists && line.value > 1) file = StrFromTo(file, 0, (i64)line.value);
            ArenaClear(&server->keptArena);
            server->keptCount = 0;
            server->keyFile = server->home = (String){0};
            server->changedHost = StrCopy(&server->keptArena, P__WordAfter(said, S("Host key for ")));
            server->changedFile = StrCopy(&server->keptArena, file);
            reply->known = P__KnownFingerprint(arena, server->changedHost, server->changedFile, cancel);
        }
    } else if (P__TextHas(question, S("authenticity of host"))) {
        reply->need = P_ServerNeed_Trust;
        reply->fingerprint = StrCopy(arena, P__KeyFingerprint(question));
    } else if (question.length) {
        reply->need = P_ServerNeed_Answer;
        reply->question = StrCopy(arena, question);
    } else if (P__TextHas(said, S("Permission denied"))) {
        // An answer was given and refused, or the server takes none, only a key it knows.
        reply->need = server->answeredQuestion.length ? P_ServerNeed_Answer : P_ServerNeed_Key;
        reply->question = StrCopy(arena, server->answeredQuestion);
        reply->refused = server->answeredQuestion.length != 0;
        // One refused is not tried again on its own.
        server->keptCount = 0;
        if (server->usedStored) P_ServerForget(server->root);
    }
    // Every case above is told apart by its need; the message is for whoever connects without asking the user.
    if (reply->need) {
        b32 open = P__TextHas(said, S("UNPROTECTED PRIVATE KEY"));
        reply->error = (P_FileError){ P_ServerOffline, reply->need != P_ServerNeed_Key ? P_Message("Lantern is not connected to this server.") : open ? P__SshFailure(arena, said)
                                                     : P_Message("The server lets in only with a key it knows.") };
    } else {
        reply->error = (P_FileError){ P_ServerOffline, server->garbled ? P__ServerError(arena, P__SftpGarbled).message : P__SshFailure(arena, said) };
    }
}

function P_ServerReply P_ServerConnect(Arena *arena, const P_ServerLogin *login, const P_CancelToken *cancel)
{
    P_ServerReply reply = {0};
    // A Windows share is a path of the system's own.
    if (login->address.length > 6 && StrIsEqual(StrFromTo(login->address, 0, 6), S("smb://"))) {
        reply.folder = StrFormat(arena, "//%S", StrFrom(login->address, 6));
        return reply;
    }
    P__SftpServer *server = P_IsServerPath(login->address) ? P__SftpFind(login->address, true) : NULL;
    if (!server) {
        reply.error = (P_FileError){ ERROR_NOT_SUPPORTED, P_Message("Lantern connects to servers over SFTP, by an address such as sftp://name/folder.") };
        return reply;
    }
    Scratch scratch = GetScratchEx(arena);
    P_MutexLock(&server->logins);
    if (atomic_load(&server->state) != P_ServerState_On) {
        P__SftpSetState(server, P_ServerState_Connecting);
        P__SftpDrop(server);
        ArenaClear(&server->attempt);
        server->said = (StrBuilder){0};
        server->question = server->answeredQuestion = (String){0};
        server->usedStored = false;
        // The user has looked at the key that took the known one's place.
        if (login->trusted.length && server->changedHost.length) P__ForgetKey(server->changedHost, server->changedFile, cancel);
        server->changedHost = server->changedFile = (String){0};
        server->login = login;
        String program = P__SshProgram(scratch.arena, S("ssh")), keyFile = login->keyFile.length ? login->keyFile : server->keyFile;
        u32 error = program.length ? P__SftpStart(server, program, keyFile) : ERROR_FILE_NOT_FOUND;
        if (!program.length) {
            reply.error = (P_FileError){ P_ServerOffline, P_Message("Windows' OpenSSH client is not installed. Settings, System, Optional features has it.") };
        } else if (error) {
            reply.error = P__FileError(arena, error);
        } else {
            P__SftpSlot *hello = P__SftpBegin(server, P__Sftp_Init, true, cancel);
            if (hello) P__SftpPut32(hello, 3);
            b32 ready = hello && P__SftpSend(server, hello, cancel);
            u64 start = GetTickCount64();
            AcquireSRWLockExclusive(&server->lock);
            while (ready && !server->ready) {
                if (WaitForSingleObject(server->broken, 0) == WAIT_OBJECT_0 || P_IsCancelled(cancel) || GetTickCount64() - start > P__SftpLoginMilliseconds) break;
                SleepConditionVariableSRW(&server->answered, &server->lock, 50, 0);
            }
            ready = server->ready;
            b32 slow = GetTickCount64() - start > P__SftpLoginMilliseconds;
            ReleaseSRWLockExclusive(&server->lock);
            if (ready) P__SftpFree(server, hello);
            String home = {0};
            error = ready ? P__SftpRealPath(server, scratch.arena, S("."), &home, cancel) : 0;
            if (!ready || error) {
                P__SftpBreak(server);
                WaitForSingleObject(server->thread, INFINITE);
                if (P_IsCancelled(cancel)) reply.error = P__FileError(arena, ERROR_CANCELLED);
                else if (error) reply.error = P__ServerError(arena, error);
                else if (slow) reply.error = (P_FileError){ P_ServerOffline, P_Message("The server did not answer.") };
                else P__SftpExplain(server, arena, &reply, cancel);
            } else {
                // What let it in is kept for connecting again in this run, and in the system's store when the user says so.
                Scratch keep = GetScratchEx(scratch.arena);
                P_ServerAnswer kept[P__SftpMostAnswers];
                u32 count = 0;
                for (u32 i = 0; i < login->answerCount && count < P__SftpMostAnswers; ++i) {
                    if (!P__QuestionKeeps(login->answers[i].question)) continue;
                    if (login->remember) P__SftpStore(server->root, server->user, login->answers[i]);
                    kept[count++] = (P_ServerAnswer){ StrCopy(keep.arena, login->answers[i].question), StrCopy(keep.arena, login->answers[i].answer) };
                }
                for (u32 i = 0; i < server->keptCount && count < P__SftpMostAnswers; ++i) {
                    b32 given = false;
                    for (u32 k = 0; k < count && !given; ++k) given = StrIsEqual(kept[k].question, server->kept[i].question);
                    if (!given) kept[count++] = (P_ServerAnswer){ StrCopy(keep.arena, server->kept[i].question), StrCopy(keep.arena, server->kept[i].answer) };
                }
                String key = StrCopy(keep.arena, keyFile);
                ArenaClear(&server->keptArena);
                server->keyFile = StrCopy(&server->keptArena, key);
                server->home = StrCopy(&server->keptArena, home);
                server->keptCount = count;
                for (u32 i = 0; i < count; ++i) {
                    server->kept[i] = (P_ServerAnswer){ StrCopy(&server->keptArena, kept[i].question), StrCopy(&server->keptArena, kept[i].answer) };
                }
                ReleaseScratch(keep);
                P__SftpSetState(server, P_ServerState_On);
                // It may have gone in the meantime.
                if (WaitForSingleObject(server->broken, 0) == WAIT_OBJECT_0) P__SftpSetState(server, P_ServerState_Lost);
            }
        }
        server->login = NULL;
        if (atomic_load(&server->state) == P_ServerState_Connecting) P__SftpSetState(server, login->again ? P_ServerState_Lost : P_ServerState_Off);
    }
    if (atomic_load(&server->state) == P_ServerState_On) {
        // An address without a folder opens the one the server starts in.
        String inside = {0};
        P__ServerRootOf(login->address, &inside);
        b32 bare = login->address.length == server->root.length;
        reply.folder = StrFormat(arena, "%S%S", server->root, bare ? server->home : inside);
    }
    P_MutexUnlock(&server->logins);
    ReleaseScratch(scratch);
    return reply;
}

function P_ServerState P_ServerStateOf(String address)
{
    P__SftpServer *server = P_IsServerPath(address) ? P__SftpFind(address, false) : NULL;
    return server ? (P_ServerState)atomic_load(&server->state) : P_ServerState_Off;
}

function void P_ServerDisconnect(String address)
{
    P__SftpServer *server = P_IsServerPath(address) ? P__SftpFind(address, false) : NULL;
    if (!server || atomic_load(&server->state) == P_ServerState_Connecting) return;
    // Its thread sees that it was let go rather than lost.
    P__SftpSetState(server, P_ServerState_Off);
    P_MutexLock(&server->logins);
    if (atomic_load(&server->state) == P_ServerState_Off) {
        if (server->broken) P__SftpBreak(server);
        ArenaClear(&server->keptArena);
        server->keptCount = 0;
        server->keyFile = server->home = server->changedHost = server->changedFile = (String){0};
    }
    P_MutexUnlock(&server->logins);
}

// ssh's question, which it starts this program with as its SSH_ASKPASS: passed on to the Lantern that started it, whose answer goes back over
// the standard output. False in any other run.
function b32 P_AnswerAsk(i32 *code)
{
    Scratch scratch = GetScratch();
    String name = P_EnvironmentValue(scratch.arena, S("LANTERN_ASKPASS"));
    b32 asked = name.length != 0;
    *code = 1;
    if (asked) {
        i32 count = 0;
        LPWSTR *arguments = CommandLineToArgvW(GetCommandLineW(), &count);
        String question = arguments && count > 1 ? P__FileStringWide(scratch.arena, arguments[1], lstrlenW(arguments[1])) : (String){0};
        LocalFree(arguments);
        wchar *wide = P__FilePathWide(scratch.arena, name);
        HANDLE pipe = INVALID_HANDLE_VALUE;
        // The one before may only just have been let go.
        for (u32 i = 0; wide && question.length && pipe == INVALID_HANDLE_VALUE && i < 50; ++i) {
            pipe = CreateFileW(wide, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
            if (pipe == INVALID_HANDLE_VALUE) Sleep(20);
        }
        char answer[8192];
        DWORD sent = 0, got = 0;
        String text = StrFromTo(question, 0, (i64)Min(question.length, (u64)8000));
        if (pipe != INVALID_HANDLE_VALUE && WriteFile(pipe, text.value, (DWORD)text.length, &sent, NULL) && ReadFile(pipe, answer, sizeof(answer), &got, NULL) && got) {
            *code = WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), answer, got, &sent, NULL) ? 0 : 1;
            SecureZeroMemory(answer, sizeof(answer));
        }
        if (pipe != INVALID_HANDLE_VALUE) CloseHandle(pipe);
    }
    ReleaseScratch(scratch);
    return asked;
}

// The connected server of `path`, in use until P__SftpRelease, and in `inside` the path on it; NULL, with `error`, while it is not connected.
function P__SftpServer *P__SftpTake(String path, String *inside, u32 *error)
{
    P__SftpServer *server = P__SftpFind(path, false);
    P__ServerRootOf(path, inside);
    b32 on = false;
    if (server) {
        AcquireSRWLockExclusive(&server->lock);
        on = atomic_load(&server->state) == P_ServerState_On;
        if (on) ++server->users;
        ReleaseSRWLockExclusive(&server->lock);
    }
    *error = on ? 0 : P_ServerOffline;
    return on ? server : NULL;
}

function void P__SftpRelease(P__SftpServer *server)
{
    if (!server) return;
    AcquireSRWLockExclusive(&server->lock);
    --server->users;
    ReleaseSRWLockExclusive(&server->lock);
    WakeAllConditionVariable(&server->answered);
}

// Folders and single items.

// What a listing holds, in any order: the sum of its items' hashes.
function u64 P__ListingHash(const P_FileArray *files)
{
    u64 result = 0;
    for (u64 i = 0; i < files->header.count; ++i) {
        const P_File *file = &files->v[i];
        u64 parts[3] = { MapHashBytes(file->name.value, file->name.length), file->size, (u64)file->modifiedTimeUnix };
        result += MapHashBytes(parts, sizeof(parts));
    }
    return result;
}

// The last listings of servers' folders, by a hash of their paths, so that a watch started after one knows what it is to differ from.
typedef struct P__ServerListing { u64 path, seen; } P__ServerListing;
global P__ServerListing P__serverListings[64];

// The hash of the last listing of `path`; false where it is not known.
function b32 P__ServerListingOf(String path, u64 *seen)
{
    u64 hash = MapHashBytes(path.value, path.length);
    P_MutexLock(&P__sftpMutex);
    P__ServerListing last = P__serverListings[hash % CArrayCount(P__serverListings)];
    P_MutexUnlock(&P__sftpMutex);
    *seen = last.seen;
    return last.path == hash;
}

function P_DirectoryResult P__EnumerateServer(Arena *arena, String path, const P_CancelToken *cancel)
{
    P_DirectoryResult result = {0};
    String inside = {0};
    u32 error = 0;
    P__SftpServer *server = P__SftpTake(path, &inside, &error);
    if (server) error = P__SftpList(server, arena, inside, &result.files, cancel);
    P__SftpRelease(server);
    if (error == ERROR_FILE_NOT_FOUND) error = ERROR_PATH_NOT_FOUND;
    result.cancelled = error == ERROR_CANCELLED;
    String leaf = P__LeafName(inside);
    result.hidden = leaf.length && leaf.value[0] == '.';
    if (error) {
        result.files = (P_FileArray){0};
        P_FileError why = P__ServerError(arena, error);
        result.errorCode = why.code;
        result.errorString = why.message;
    } else {
        u64 hash = MapHashBytes(path.value, path.length), seen = P__ListingHash(&result.files);
        P_MutexLock(&P__sftpMutex);
        P__serverListings[hash % CArrayCount(P__serverListings)] = (P__ServerListing){ hash, seen };
        P_MutexUnlock(&P__sftpMutex);
    }
    return result;
}

// What is at `path`, a link by what it leads to or, broken, by itself; the error where nothing is.
function u32 P__ServerItem(String path, P_File *item, const P_CancelToken *cancel)
{
    *item = (P_File){0};
    String inside = {0};
    u32 error = 0;
    P__SftpServer *server = P__SftpTake(path, &inside, &error);
    P__SftpInfo info = {0};
    if (server) error = P__SftpStatus(server, inside, true, &info, cancel);
    if (server && error == ERROR_FILE_NOT_FOUND) error = P__SftpStatus(server, inside, false, &info, cancel);
    P__SftpRelease(server);
    if (!error) {
        *item = (P_File){ .name = P__LeafName(inside), .size = info.size, .modifiedTimeUnix = info.modified, .accessedTimeUnix = info.accessed, .kind = (u8)P__SftpKind(info.mode),
                          .metadataValid = true, .mode = (u16)(info.mode & 07777) };
    }
    return error;
}

// Makes an empty folder or file, ERROR_ALREADY_EXISTS where something has the name.
function u32 P__ServerMake(String path, b32 folder)
{
    String inside = {0};
    u32 error = 0;
    P__SftpServer *server = P__SftpTake(path, &inside, &error);
    if (!server) return error;
    P__SftpInfo there = {0};
    if (folder) {
        error = P__SftpDo(server, P__Sftp_MkDir, inside, (String){0}, NULL);
    } else {
        Scratch scratch = GetScratch();
        String handle = {0};
        P__SftpSlot *slot = P__SftpBegin(server, P__Sftp_Open, true, NULL);
        if (slot) P__SftpPutText(slot, inside), P__SftpPut32(slot, P__SftpOpen_Write | P__SftpOpen_Create | P__SftpOpen_Exclusive), P__SftpPut32(slot, 0);
        error = P__SftpOpenHandle(server, scratch.arena, slot, &handle, NULL);
        if (!error) error = P__SftpClose(server, handle);
        ReleaseScratch(scratch);
    }
    // A name taken is a plain failure in this version of the protocol.
    if (error && error != P__SftpLost && !P__SftpStatus(server, inside, false, &there, NULL)) error = ERROR_ALREADY_EXISTS;
    P__SftpRelease(server);
    return error;
}

// Gives the item another place on its server, never over another unless `over` takes the place of the file there.
function u32 P__SftpMove(P__SftpServer *server, String from, String to, b32 over, const P_CancelToken *cancel)
{
    P__SftpInfo there = {0};
    if (over && server->renames) {
        // OpenSSH's own rename does it in one step.
        P__SftpSlot *slot = P__SftpBegin(server, P__Sftp_Extended, true, cancel);
        if (slot) P__SftpPutText(slot, S("posix-rename@openssh.com")), P__SftpPutText(slot, from), P__SftpPutText(slot, to);
        u32 moved = P__SftpAsk(server, slot, cancel);
        if (!moved) P__SftpFree(server, slot);
        return moved;
    }
    if (over) {
        u32 gone = P__SftpDo(server, P__Sftp_Remove, to, (String){0}, cancel);
        if (gone && gone != ERROR_FILE_NOT_FOUND) return gone;
    }
    u32 error = P__SftpStatus(server, to, false, &there, cancel);
    if (!error) return ERROR_ALREADY_EXISTS;
    if (error != ERROR_FILE_NOT_FOUND) return error;
    return P__SftpDo(server, P__Sftp_Rename, from, to, cancel);
}

function u32 P__ServerRename(String from, String to, b32 over)
{
    String inside = {0}, target = {0};
    u32 error = 0;
    P__SftpServer *server = P__SftpTake(from, &inside, &error);
    P__ServerRootOf(to, &target);
    if (server) error = P__SftpMove(server, inside, target, over, NULL);
    P__SftpRelease(server);
    return error;
}

function P_FileError P__ServerSetMode(Arena *arena, String path, u16 mode)
{
    String inside = {0};
    u32 error = 0;
    P__SftpServer *server = P__SftpTake(path, &inside, &error);
    if (server) {
        P__SftpSlot *slot = P__SftpBegin(server, P__Sftp_SetStat, true, NULL);
        if (slot) P__SftpPutText(slot, inside), P__SftpPut32(slot, P__SftpAttr_Mode), P__SftpPut32(slot, mode);
        error = P__SftpAsk(server, slot, NULL);
        if (!error) P__SftpFree(server, slot);
    }
    P__SftpRelease(server);
    return error ? P__ServerError(arena, error) : (P_FileError){0};
}

// Requests answered only with whether they were done, several under way at once, as a server far away answers each a while later.
typedef struct P__SftpBatch {
    P__SftpServer *server;
    const P_CancelToken *cancel;
    P__SftpSlot *slots[32];
    u32 count, error;  // the first one's
} P__SftpBatch;

function void P__SftpBatchSettle(P__SftpBatch *batch, u32 left)
{
    while (batch->count > left) {
        P__SftpSlot *slot = batch->slots[0];
        MemMove(batch->slots, batch->slots + 1, --batch->count * sizeof(*batch->slots));
        u32 error = P__SftpWait(batch->server, slot, batch->cancel);
        if (!error) {
            error = P__SftpStatusOf(slot);
            P__SftpFree(batch->server, slot);
        }
        if (!batch->error) batch->error = error;
    }
}

function P__SftpSlot *P__SftpBatchBegin(P__SftpBatch *batch, u8 type)
{
    if (batch->count == CArrayCount(batch->slots)) P__SftpBatchSettle(batch, batch->count - 1);
    P__SftpSlot *slot = P__SftpBegin(batch->server, type, false, batch->cancel);
    if (!slot) P__SftpBatchSettle(batch, 0);
    if (!slot) slot = P__SftpBegin(batch->server, type, true, batch->cancel);
    if (!slot && !batch->error) batch->error = P_IsCancelled(batch->cancel) ? ERROR_CANCELLED : P__SftpLost;
    return slot;
}

function void P__SftpBatchSend(P__SftpBatch *batch, P__SftpSlot *slot)
{
    if (!slot) return;
    if (P__SftpSend(batch->server, slot, batch->cancel)) batch->slots[batch->count++] = slot;
    else if (!batch->error) batch->error = P__SftpLost;
}

// Deletes the item at `path`, a folder with all that is in it; a link goes, never what it leads to.
function u32 P__SftpDelete(P__SftpServer *server, String path, b32 folder, const P_CancelToken *cancel)
{
    if (!folder) return P__SftpDo(server, P__Sftp_Remove, path, (String){0}, cancel);
    Scratch scratch = GetScratch();
    P_FileArray files = {0};
    u32 error = P__SftpList(server, scratch.arena, path, &files, cancel);
    P__SftpBatch batch = { .server = server, .cancel = cancel, .error = error };
    for (u64 i = 0; i < files.header.count && !batch.error; ++i) {
        const P_File *file = &files.v[i];
        String child = StrFormat(scratch.arena, "%S/%S", path.length > 1 ? path : S(""), file->name);
        if (file->kind == P_FileKind_Directory && !file->symbolicLink) {
            P__SftpBatchSettle(&batch, 0);
            if (!batch.error) batch.error = P__SftpDelete(server, child, true, cancel);
            continue;
        }
        P__SftpSlot *slot = P__SftpBatchBegin(&batch, P__Sftp_Remove);
        if (slot) P__SftpPutText(slot, child);
        P__SftpBatchSend(&batch, slot);
    }
    P__SftpBatchSettle(&batch, 0);
    error = batch.error ? batch.error : P__SftpDo(server, P__Sftp_RmDir, path, (String){0}, cancel);
    ReleaseScratch(scratch);
    return error;
}

function P_FileError P__NamedError(Arena *arena, String name, u32 error)
{
    P_FileError result = P__ServerError(arena, error);
    if (error != ERROR_CANCELLED && error != P__SftpLost && error != P_ServerOffline) result.message = StrFormat(arena, "%S: %S", name, result.message);
    return result;
}

function P_FileError P__ServerDelete(Arena *arena, const String *paths, u64 count, const P_CancelToken *cancel)
{
    P_FileError result = {0};
    for (u64 i = 0; i < count && !result.code; ++i) {
        String inside = {0};
        u32 error = 0;
        P__SftpServer *server = P__SftpTake(paths[i], &inside, &error);
        P__SftpInfo info = {0};
        // Never the server's root, whatever asks.
        if (server && inside.length < 2) error = ERROR_ACCESS_DENIED;
        if (server && !error) error = P__SftpStatus(server, inside, false, &info, cancel);
        if (server && !error) error = P__SftpDelete(server, inside, P__SftpKind(info.mode) == P_FileKind_Directory, cancel);
        P__SftpRelease(server);
        if (error) result = P__NamedError(arena, P__LeafName(paths[i]), error);
    }
    return result;
}

// Copies.

// A name from a server as Windows can have it: what it keeps out of names becomes "_".
function String P__LocalName(Arena *arena, String name)
{
    String result = StrCopy(arena, name);
    char *text = (char *)result.value;
    for (u64 i = 0; i < result.length; ++i) {
        u8 c = (u8)text[i];
        if (c < 32 || c == '<' || c == '>' || c == ':' || c == '"' || c == '|' || c == '?' || c == '*' || c == '\\' || c == '/') text[i] = '_';
    }
    if (result.length && (text[result.length - 1] == '.' || text[result.length - 1] == ' ')) text[result.length - 1] = '_';
    Scratch scratch = GetScratchEx(arena);
    if (P_NameError(scratch.arena, result).code) result = StrFormat(arena, "_%S", result);  // a device's name, as "aux.c"
    ReleaseScratch(scratch);
    return result;
}

function String P__NumberedLeaf(Arena *arena, String name, b32 folder, u32 number)
{
    if (number < 2) return name;
    Index dot = folder ? (Index){0} : StrIndexChar(name, '.', SSF_SearchBackwards);
    String stem = dot.exists && dot.value ? StrFromTo(name, 0, (i64)dot.value) : name;
    return StrFormat(arena, "%S (%u)%S", stem, number, dot.exists && dot.value ? StrFrom(name, dot.value) : S(""));
}

// How many reads or writes of a file are under way: more while the server answers as fast as it can, and fewer once they only wait in line, so
// that a folder opened meanwhile on the same connection does not wait behind them for more than a quarter of a second or so.
typedef struct P__SftpPace {
    u32 window;
    u64 best;
} P__SftpPace;

function void P__SftpPaceHeard(P__SftpPace *pace, const P__SftpSlot *slot)
{
    u64 took = slot->heard > slot->sent ? slot->heard - slot->sent : 0;
    pace->best = Min(pace->best, took);
    if (took > pace->best + 250000) pace->window = Max(pace->window - pace->window / 8 - 1, 2u);
    else pace->window = Min(pace->window + 1, (u32)P__SftpInFlight);
}

typedef struct P__SftpPart {
    P__SftpSlot *slot;
    u64 offset;
    u32 length;
} P__SftpPart;

function b32 P__WriteAt(HANDLE file, u64 offset, String bytes)
{
    OVERLAPPED at = { .Offset = (DWORD)offset, .OffsetHigh = (DWORD)(offset >> 32) };
    DWORD written = 0;
    return WriteFile(file, bytes.value, (DWORD)bytes.length, &written, &at) && written == bytes.length;
}

function P__SftpSlot *P__SftpBeginRead(P__SftpServer *server, String handle, u64 offset, u32 length, b32 wait, const P_CancelToken *cancel)
{
    P__SftpSlot *slot = P__SftpBegin(server, P__Sftp_Read, wait, cancel);
    if (slot) P__SftpPutText(slot, handle), P__SftpPut64(slot, offset), P__SftpPut32(slot, length);
    return slot;
}

// Copies the server's file `path`, about `size` bytes, into `file`.
function u32 P__SftpReadInto(P__SftpServer *server, String path, u64 size, HANDLE file, P_Progress *progress, const P_CancelToken *cancel)
{
    Scratch scratch = GetScratch();
    String handle = {0};
    P__SftpSlot *slot = P__SftpBegin(server, P__Sftp_Open, true, cancel);
    if (slot) P__SftpPutText(slot, path), P__SftpPut32(slot, P__SftpOpen_Read), P__SftpPut32(slot, 0);
    u32 error = P__SftpOpenHandle(server, scratch.arena, slot, &handle, cancel);
    b32 open = !error, ended = false;
    P__SftpPart parts[P__SftpInFlight];
    u32 first = 0, count = 0;
    u64 next = 0;
    P__SftpPace pace = { .window = 4, .best = UINT64_MAX };
    while (!error && (!ended || count)) {
        if (!P__Proceed(progress, cancel)) error = ERROR_CANCELLED;
        // Past the size it was listed with, one read at a time finds its end.
        while (!error && !ended && count < pace.window && (next < size || !count)) {
            slot = P__SftpBeginRead(server, handle, next, P__SftpChunk, !count, cancel);
            if (!slot && count) break;
            if (!slot || !P__SftpSend(server, slot, cancel)) {
                error = P_IsCancelled(cancel) ? ERROR_CANCELLED : P__SftpLost;
                break;
            }
            parts[(first + count++) % P__SftpInFlight] = (P__SftpPart){ slot, next, P__SftpChunk };
            next += P__SftpChunk;
        }
        if (error || !count) break;
        P__SftpPart part = parts[first];
        first = (first + 1) % P__SftpInFlight, --count;
        // One answered short of what was asked goes on from there.
        while (part.length && !error) {
            slot = part.slot;
            error = P__SftpWait(server, slot, cancel);
            if (error) break;
            P__SftpPaceHeard(&pace, slot);
            u32 status = P__SftpStatusOf(slot);
            P__SftpReader reader = { .left = slot->answer };
            String bytes = slot->type == P__Sftp_Data ? P__SftpTakeText(&reader) : (String){0};
            if (status == ERROR_HANDLE_EOF || (!status && slot->type == P__Sftp_Data && !reader.bad && !bytes.length)) ended = true;
            else if (status) error = status;
            else if (reader.bad || bytes.length > part.length || slot->type != P__Sftp_Data) error = P__SftpGarbled;
            else if (!P__WriteAt(file, part.offset, bytes)) error = GetLastError();
            else if (progress) atomic_fetch_add(&progress->doneBytes, bytes.length);
            u32 got = (u32)bytes.length;
            P__SftpFree(server, slot);
            if (error || !got) break;
            part.offset += got, part.length -= got;
            if (!part.length) break;
            part.slot = P__SftpBeginRead(server, handle, part.offset, part.length, true, cancel);
            if (!part.slot || !P__SftpSend(server, part.slot, cancel)) error = P_IsCancelled(cancel) ? ERROR_CANCELLED : P__SftpLost;
        }
    }
    for (; count; --count, first = (first + 1) % P__SftpInFlight) if (!P__SftpWait(server, parts[first].slot, cancel)) P__SftpFree(server, parts[first].slot);
    if (open) P__SftpClose(server, handle);
    ReleaseScratch(scratch);
    return error;
}

// Writes `file` whole into the server's file `path`, with `modified` as its time unless 0. `over` writes into the one that is there, which so
// keeps its owner and permissions; without it there must be none.
// ponytail: a connection lost partway leaves the one written into cut short until it is sent again.
function u32 P__SftpWriteFrom(P__SftpServer *server, HANDLE file, String path, b32 over, i64 modified, P_Progress *progress, const P_CancelToken *cancel, b32 *begun)
{
    Scratch scratch = GetScratch();
    String handle = {0};
    P__SftpSlot *slot = P__SftpBegin(server, P__Sftp_Open, true, cancel);
    if (slot) P__SftpPutText(slot, path), P__SftpPut32(slot, P__SftpOpen_Write | P__SftpOpen_Create | (over ? P__SftpOpen_Truncate : P__SftpOpen_Exclusive)), P__SftpPut32(slot, 0);
    u32 error = P__SftpOpenHandle(server, scratch.arena, slot, &handle, cancel);
    b32 open = !error, ended = false;
    // Lost before the server said so, it may have opened it, which empties it, all the same.
    if (begun) *begun = open || error == P__SftpLost;
    P__SftpPart parts[P__SftpInFlight];
    u32 first = 0, count = 0;
    u64 next = 0;
    P__SftpPace pace = { .window = 4, .best = UINT64_MAX };
    u8 *bytes = ArenaPushArrayNoZero(scratch.arena, P__SftpChunk, u8);
    while (!error && (!ended || count)) {
        if (!P__Proceed(progress, cancel)) error = ERROR_CANCELLED;
        while (!error && !ended && count < pace.window) {
            slot = P__SftpBegin(server, P__Sftp_Write, !count, cancel);
            if (!slot && count) break;
            if (!slot) {
                error = P_IsCancelled(cancel) ? ERROR_CANCELLED : P__SftpLost;
                break;
            }
            DWORD got = 0;
            if (!ReadFile(file, bytes, P__SftpChunk, &got, NULL)) error = GetLastError();
            if (error || !got) {
                ended = true;
                P__SftpFree(server, slot);
                break;
            }
            P__SftpPutText(slot, handle), P__SftpPut64(slot, next), P__SftpPutText(slot, StrMake((const char *)bytes, got));
            if (!P__SftpSend(server, slot, cancel)) {
                error = P_IsCancelled(cancel) ? ERROR_CANCELLED : P__SftpLost;
                break;
            }
            parts[(first + count++) % P__SftpInFlight] = (P__SftpPart){ slot, next, got };
            next += got;
        }
        if (error || !count) break;
        P__SftpPart part = parts[first];
        first = (first + 1) % P__SftpInFlight, --count;
        error = P__SftpWait(server, part.slot, cancel);
        if (error) break;
        P__SftpPaceHeard(&pace, part.slot);
        error = P__SftpStatusOf(part.slot);
        P__SftpFree(server, part.slot);
        if (!error && progress) atomic_fetch_add(&progress->doneBytes, part.length);
    }
    for (; count; --count, first = (first + 1) % P__SftpInFlight) if (!P__SftpWait(server, parts[first].slot, cancel)) P__SftpFree(server, parts[first].slot);
    if (open) {
        // Its time, which not every server lets be set, matters less than the file, whose closing goes along, as a server far away answers late.
        P__SftpBatch time = { .server = server };
        slot = !error && modified > 0 && modified <= UINT32_MAX ? P__SftpBatchBegin(&time, P__Sftp_FSetStat) : NULL;
        if (slot) P__SftpPutText(slot, handle), P__SftpPut32(slot, P__SftpAttr_Times), P__SftpPut32(slot, (u32)modified), P__SftpPut32(slot, (u32)modified);
        P__SftpBatchSend(&time, slot);
        // Some servers say only now that the disk is full.
        u32 closed = P__SftpClose(server, handle);
        if (!error) error = closed;
        P__SftpBatchSettle(&time, 0);
    }
    ReleaseScratch(scratch);
    return error;
}

// An item of a copy: `parent` is the folder's it goes into, UINT32_MAX for the copied items themselves.
typedef struct P__CopyItem {
    String source, name, target;
    u64 size;
    i64 modified;
    u32 parent, top;     // the copied item it is, or is in
    b8 folder, replace, done;
} P__CopyItem;

typedef struct P__Copy {
    Arena arena;
    struct { ArrayHeader header; P__CopyItem *v; } items;
    String directory;
    b32 fromServer, toServer;
    b8 *skipped;          // by copied item: something in it could not be copied, such as a socket, so that a move keeps it
    P_Progress *progress;
    const P_CancelToken *cancel;
    atomic_uint next, stop;
    P_Mutex mutex;
    u32 error;            // the first one, and the item it is of
    String failed;
} P__Copy;

// Adds the item to the copy, a folder with everything in it. A folder behind a link is copied as one, but a link in it to another is not
// followed, as one that leads back up would go round without end.
function u32 P__CopyPlan(P__Copy *copy, String source, String name, const P_File *file, u32 parent, u32 top, b32 linked)
{
    if (P_IsCancelled(copy->cancel)) return ERROR_CANCELLED;
    b32 folder = file->kind == P_FileKind_Directory;
    if (file->kind == P_FileKind_Other || file->linkBroken || (folder && file->symbolicLink && linked)) {
        copy->skipped[top] = true;
        return parent == UINT32_MAX ? ERROR_NOT_SUPPORTED : 0;
    }
    u32 at = (u32)copy->items.header.count;
    ArrayPush(&copy->arena, copy->items, ((P__CopyItem){ .source = source, .name = copy->toServer ? name : P__LocalName(&copy->arena, name), .size = file->size,
                                                         .modified = file->modifiedTimeUnix, .parent = parent, .top = top, .folder = (b8)folder }));
    if (!folder) {
        // What goes from one server to another comes here first.
        atomic_fetch_add(&copy->progress->totalBytes, copy->fromServer && copy->toServer ? 2 * file->size : file->size);
        return 0;
    }
    Scratch scratch = GetScratchEx(&copy->arena);
    P_DirectoryResult listing = P_EnumerateDirectory(scratch.arena, source, copy->cancel);
    u32 error = listing.cancelled ? ERROR_CANCELLED : listing.errorCode;
    for (u64 i = 0; i < listing.files.header.count && !error; ++i) {
        const P_File *child = &listing.files.v[i];
        String path = StrFormat(&copy->arena, "%S%s%S", source, source.value[source.length - 1] == '/' ? "" : "/", child->name);
        error = P__CopyPlan(copy, path, StrFrom(path, path.length - child->name.length), child, at, top, linked || file->symbolicLink);
    }
    if (error && error != ERROR_CANCELLED && !copy->failed.length) copy->failed = P__LeafName(source);
    ReleaseScratch(scratch);
    return error;
}

// Opens the local file `path` to be read or, new, to be written.
function HANDLE P__OpenLocal(String path, b32 write)
{
    Scratch scratch = GetScratch();
    wchar *wide = P__FileExtendedPath(scratch.arena, path);
    HANDLE result = !wide ? INVALID_HANDLE_VALUE
                  : write ? CreateFileW(wide, GENERIC_READ | GENERIC_WRITE | DELETE, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL)
                          : CreateFileW(wide, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    ReleaseScratch(scratch);
    return result;
}

function void P__SetLocalTime(HANDLE file, i64 modified)
{
    if (modified <= 0) return;
    u64 ticks = ((u64)modified + UINT64_C(11644473600)) * UINT64_C(10000000);
    FILETIME time = { (DWORD)ticks, (DWORD)(ticks >> 32) };
    SetFileTime(file, NULL, NULL, &time);
}

function void P__DeleteLocal(String path)
{
    Scratch scratch = GetScratch();
    wchar *wide = P__FileExtendedPath(scratch.arena, path);
    if (wide) DeleteFileW(wide);
    ReleaseScratch(scratch);
}

// Copies the server's file `source` to the local `target`, under another name beside it until it is whole. With `number`, a name taken gets a
// number, and `target` is then the one it got; without, it takes the place of the file there.
function u32 P__ServerGet(Arena *arena, String source, u64 size, i64 modified, String *target, b32 number, P_Progress *progress, const P_CancelToken *cancel)
{
    local_persist atomic_uint count;
    String inside = {0};
    u32 error = 0;
    P__SftpServer *server = P__SftpTake(source, &inside, &error);
    if (!server) return error;
    Scratch scratch = GetScratchEx(arena);
    String leaf = P__LeafName(*target), folder = StrFromTo(*target, 0, (i64)(target->length - leaf.length));
    String part = StrFormat(scratch.arena, "%S.lantern-%u-%u.part", folder, (u32)GetCurrentProcessId(), atomic_fetch_add(&count, 1));
    HANDLE file = P__OpenLocal(part, true);
    if (file == INVALID_HANDLE_VALUE) {
        error = GetLastError();
    } else {
        error = P__SftpReadInto(server, inside, size, file, progress, cancel);
        if (!error) P__SetLocalTime(file, modified);
        CloseHandle(file);
        wchar *from = P__FileExtendedPath(scratch.arena, part);
        b32 placed = false;
        for (u32 n = 1; !error && !placed && n < 10000; ++n) {
            String name = number ? StrFormat(scratch.arena, "%S%S", folder, P__NumberedLeaf(scratch.arena, leaf, false, n)) : *target;
            wchar *to = P__FileExtendedPath(scratch.arena, name);
            placed = from && to && MoveFileExW(from, to, number ? 0 : MOVEFILE_REPLACE_EXISTING);
            if (placed && number && n > 1) *target = StrCopy(arena, name);
            else if (!placed && (!number || (GetLastError() != ERROR_ALREADY_EXISTS && GetLastError() != ERROR_FILE_EXISTS))) error = GetLastError();
        }
        if (!placed) P__DeleteLocal(part);
        if (!placed && !error) error = ERROR_ALREADY_EXISTS;
    }
    ReleaseScratch(scratch);
    P__SftpRelease(server);
    return error;
}

// The other way: the local file `source` to the server's `target`.
function u32 P__ServerPut(Arena *arena, String source, i64 modified, String *target, b32 number, P_Progress *progress, const P_CancelToken *cancel)
{
    local_persist atomic_uint count;
    String inside = {0}, root = P__ServerRootOf(*target, NULL);
    u32 error = 0;
    HANDLE file = P__OpenLocal(source, false);
    if (file == INVALID_HANDLE_VALUE) return GetLastError();
    P__SftpServer *server = P__SftpTake(*target, &inside, &error);
    if (server && !number) {
        error = P__SftpWriteFrom(server, file, inside, true, modified, progress, cancel, NULL);
    } else if (server) {
        Scratch scratch = GetScratchEx(arena);
        String leaf = P__LeafName(inside), folder = StrFromTo(inside, 0, (i64)(inside.length - leaf.length));
        String part = StrFormat(scratch.arena, "%S.lantern-%u-%llx-%u.part", folder, (u32)GetCurrentProcessId(), (unsigned long long)GetTickCount64(), atomic_fetch_add(&count, 1));
        error = P__SftpWriteFrom(server, file, part, false, modified, progress, cancel, NULL);
        b32 placed = false, made = error != ERROR_ACCESS_DENIED && error != ERROR_FILE_NOT_FOUND;
        for (u32 n = 1; !error && !placed && n < 10000; ++n) {
            String name = StrFormat(scratch.arena, "%S%S", folder, P__NumberedLeaf(scratch.arena, leaf, false, n));
            u32 moved = P__SftpMove(server, part, name, false, cancel);
            placed = !moved;
            if (placed && n > 1) *target = StrFormat(arena, "%S%S", root, name);
            else if (moved && moved != ERROR_ALREADY_EXISTS) error = moved;
        }
        if (!placed && made) P__SftpDo(server, P__Sftp_Remove, part, (String){0}, NULL);
        ReleaseScratch(scratch);
    }
    P__SftpRelease(server);
    CloseHandle(file);
    return error;
}

function P_FileError P_ServerSend(Arena *arena, String source, String *target, b32 beside, b32 *begun)
{
    *begun = false;
    HANDLE file = P__OpenLocal(source, false);
    for (u32 tries = 0; file == INVALID_HANDLE_VALUE && GetLastError() == ERROR_SHARING_VIOLATION && tries < 30; ++tries) {
        Sleep(100);
        file = P__OpenLocal(source, false);
    }
    if (file == INVALID_HANDLE_VALUE) return P__FileError(arena, GetLastError());
    u32 error = 0;
    P_Progress progress = {0};
    if (beside) {
        error = P__ServerPut(arena, source, 0, target, true, &progress, NULL);
    } else {
        String inside = {0};
        P__SftpServer *server = P__SftpTake(*target, &inside, &error);
        if (server) error = P__SftpWriteFrom(server, file, inside, true, 0, &progress, NULL, begun);
        P__SftpRelease(server);
    }
    CloseHandle(file);
    return error ? P__ServerError(arena, error) : (P_FileError){0};
}

function u32 P__CopyFile(P__Copy *copy, P__CopyItem *item)
{
    b32 number = !item->replace;
    Scratch scratch = GetScratch();
    Arena names = {0};
    String target = item->target;
    u32 error = 0;
    if (copy->fromServer && copy->toServer) {
        String run = P_RunFolder(scratch.arena), through = StrFormat(scratch.arena, "%S/through", run);
        error = run.length ? P__ServerGet(&names, item->source, item->size, item->modified, &through, true, copy->progress, copy->cancel) : ERROR_PATH_NOT_FOUND;
        if (!error) {
            error = P__ServerPut(&names, through, item->modified, &target, number, copy->progress, copy->cancel);
            P__DeleteLocal(through);
        }
    } else if (copy->fromServer) {
        error = P__ServerGet(&names, item->source, item->size, item->modified, &target, number, copy->progress, copy->cancel);
    } else {
        error = P__ServerPut(&names, item->source, item->modified, &target, number, copy->progress, copy->cancel);
    }
    if (!error) {
        P_MutexLock(&copy->mutex);
        item->target = StrCopy(&copy->arena, target);
        P_MutexUnlock(&copy->mutex);
        item->done = true;
    }
    ArenaRelease(&names);
    ReleaseScratch(scratch);
    return error;
}

function void P__CopyLane(void *user, u32 lane)
{
    P__Copy *copy = user;
    (void)lane;
    while (!atomic_load(&copy->stop)) {
        u32 at = atomic_fetch_add(&copy->next, 1);
        if (at >= copy->items.header.count) break;
        P__CopyItem *item = &copy->items.v[at];
        if (item->folder) continue;
        P_MutexLock(&copy->mutex);
        P_ProgressName(copy->progress, item->name);
        P_MutexUnlock(&copy->mutex);
        u32 error = P__CopyFile(copy, item);
        if (error) {
            P_MutexLock(&copy->mutex);
            if (!copy->error) copy->error = error, copy->failed = item->name;
            P_MutexUnlock(&copy->mutex);
            atomic_store(&copy->stop, 1);
        } else if (item->parent == UINT32_MAX) {
            atomic_fetch_add(&copy->progress->doneItems, 1);
        }
    }
}

// P_TransferItems where the items or the folder are on a server, which the shell knows nothing of.
function P_FileError P__ServerTransfer(Arena *arena, const String *paths, u64 count, String directory, b32 move, P_Progress *progress, ArrayStr *placed, const P_CancelToken *cancel)
{
    P_Progress numbered = { .policy = P_Conflict_KeepBoth };
    P__Copy copy = { .directory = directory, .fromServer = count && P_IsServerPath(paths[0]), .toServer = P_IsServerPath(directory), .progress = progress ? progress : &numbered, .cancel = cancel };
    P_MutexInit(&copy.mutex);
    progress = copy.progress;
    Scratch scratch = GetScratchEx(arena);
    copy.skipped = ArenaPushArray(scratch.arena, Max(count, (u64)1), b8);
    b8 *moved = ArenaPushArray(scratch.arena, Max(count, (u64)1), b8);
    String *names = ArenaPushArray(scratch.arena, Max(count, (u64)1), String), *made = ArenaPushArray(scratch.arena, Max(count, (u64)1), String);
    u32 *roots = ArenaPushArray(scratch.arena, Max(count, (u64)1), u32);
    for (u64 i = 0; i < count; ++i) roots[i] = UINT32_MAX;
    atomic_store(&progress->totalItems, count);
    while (directory.length > 3 && directory.value[directory.length - 1] == '/' && !P_IsServerPath(directory)) --directory.length;
    const char *joint = directory.length && directory.value[directory.length - 1] == '/' ? "" : "/";
    // What has the names already, asked for once.
    P_DirectoryResult there = P_EnumerateDirectory(scratch.arena, directory, cancel);
    u32 error = there.cancelled ? ERROR_CANCELLED : there.errorCode;
    if (error) copy.failed = P__LeafName(directory);
    struct { MapHeader header; struct { String key; u32 value; } *v; } taken = {0};
    for (u64 i = 0; i < there.files.header.count; ++i) MapsPut(scratch.arena, taken, there.files.v[i].name, there.files.v[i].kind == P_FileKind_Directory ? 2u : 1u);
    for (u64 i = 0; i < count && !error; ++i) {
        String path = P_AbsolutePath(scratch.arena, paths[i]);
        while (path.length > 3 && path.value[path.length - 1] == '/') --path.length;
        String leaf = P__LeafName(path), parent = StrFromTo(path, 0, (i64)(path.length - leaf.length)), name = copy.toServer ? leaf : P__LocalName(scratch.arena, leaf);
        while (parent.length && parent.value[parent.length - 1] == '/') --parent.length;
        String into = directory;
        while (into.length && into.value[into.length - 1] == '/') --into.length;
        b32 sameFolder = StrIsEqual(parent, into);
        if (P_IsServerPath(path) != copy.fromServer) error = ERROR_NOT_SUPPORTED;
        else if (!leaf.length || StrIsEqual(leaf, S(".")) || StrIsEqual(leaf, S(".."))) error = ERROR_INVALID_NAME;
        // A folder cannot go into itself.
        if (into.length >= path.length && StrIsEqual(StrFromTo(into, 0, (i64)path.length), path) && (into.length == path.length || into.value[path.length] == '/')) error = ERROR_INVALID_PARAMETER;
        P_File file = {0};
        if (!error && P_IsServerPath(path)) {
            error = P__ServerItem(path, &file, cancel);
        } else if (!error) {
            file.kind = P_IsDirectory(path) ? P_FileKind_Directory : P_FileKind_File;
            file.modifiedTimeUnix = P_FileModifiedTime(path);
            if (file.kind == P_FileKind_File && !P_FileSize(path, &file.size)) error = ERROR_FILE_NOT_FOUND;
        }
        if (error) {
            copy.failed = leaf;
            break;
        }
        if (move && sameFolder) {
            made[i] = path;
            atomic_fetch_add(&progress->doneItems, 1);
            continue;
        }
        // A taken name asks what to do, except where the item is copied next to itself, which keeps both. A folder is never replaced.
        // Windows takes "Notes" for "notes" too, which the number the name gets when it is made takes care of.
        u32 other = MapsGet(taken, u32, name);
        P_Conflict conflict = P_Conflict_KeepBoth;
        if (!sameFolder && other) {
            conflict = P__AskConflict(progress, name, other == 2, cancel);
            if (P_IsCancelled(cancel)) error = ERROR_CANCELLED;
            if (conflict == P_Conflict_Replace && (other == 2 || file.kind == P_FileKind_Directory)) conflict = P_Conflict_KeepBoth;
        }
        if (error || conflict == P_Conflict_Skip) {
            atomic_fetch_add(&progress->doneItems, 1);
            continue;
        }
        b32 replace = conflict == P_Conflict_Replace;
        // Within a server a move only gives the item another name.
        if (move && copy.fromServer && copy.toServer && StrIsEqual(P__ServerRootOf(path, NULL), P__ServerRootOf(directory, NULL))) {
            String target = {0};
            error = ERROR_ALREADY_EXISTS;
            for (u32 n = 1; n < 10000 && error == ERROR_ALREADY_EXISTS; ++n) {
                target = StrFormat(scratch.arena, "%S%s%S", directory, joint, P__NumberedLeaf(scratch.arena, name, file.kind == P_FileKind_Directory, n));
                error = P__ServerRename(path, target, replace);
            }
            if (error) copy.failed = leaf;
            else made[i] = target;
            atomic_fetch_add(&progress->doneItems, 1);
            continue;
        }
        names[i] = name;
        moved[i] = (b8)move;
        roots[i] = (u32)copy.items.header.count;
        error = P__CopyPlan(&copy, StrCopy(&copy.arena, path), leaf, &file, UINT32_MAX, (u32)i, false);
        if (!error) copy.items.v[roots[i]].replace = (b8)replace;
        else if (!copy.failed.length) copy.failed = leaf;
    }
    // Folders first, each after the one it is in, so that every file has a place to go to.
    for (u64 i = 0; i < copy.items.header.count && !error; ++i) {
        P__CopyItem *item = &copy.items.v[i];
        String folder = item->parent == UINT32_MAX ? directory : copy.items.v[item->parent].target;
        const char *slash = folder.length && folder.value[folder.length - 1] == '/' ? "" : "/";
        if (item->folder) {
            if (!P__Proceed(progress, cancel)) error = ERROR_CANCELLED;
            String created = {0};
            P_FileError failure = error ? (P_FileError){0} : P_CreateItem(&copy.arena, folder, item->name, true, &created);
            if (!error) error = failure.code;
            item->target = StrFormat(&copy.arena, "%S%s%S", folder, slash, created);
            item->done = !error;
            if (error) copy.failed = item->name;
        } else {
            item->target = StrFormat(&copy.arena, "%S%s%S", folder, slash, item->name);
        }
    }
    if (!error && copy.items.header.count) {
        // Several files at once, as each takes a few answers from a server that may be far away.
        P_RunLanes((u32)Min(copy.items.header.count, (u64)8), P__CopyLane, &copy);
        error = copy.error;
    }
    // Cancelled, the folders that are not whole go again.
    for (u64 i = 0; i < count; ++i) {
        if (roots[i] == UINT32_MAX || roots[i] >= copy.items.header.count) continue;
        P__CopyItem *top = &copy.items.v[roots[i]];
        b32 whole = true;
        for (u64 k = roots[i]; k < copy.items.header.count && copy.items.v[k].top == i && whole; ++k) whole = copy.items.v[k].done;
        if (whole) made[i] = top->target;
        if (whole && top->folder) atomic_fetch_add(&progress->doneItems, 1);
        if (!whole && top->folder && top->done && error == ERROR_CANCELLED) {
            if (copy.toServer) P__ServerDelete(scratch.arena, &top->target, 1, NULL);
            else P__RemoveTree(top->target);
        }
        // What was moved goes from where it was once all of it is there.
        if (!whole || !moved[i] || error) continue;
        if (copy.skipped[i]) {
            error = ERROR_PARTIAL_COPY;
            copy.failed = top->name;
        } else if (copy.fromServer) {
            error = P__ServerDelete(scratch.arena, &top->source, 1, cancel).code;
        } else {
            error = P_DeleteItems(scratch.arena, &top->source, 1, false, cancel).code;
        }
        if (error && !copy.failed.length) copy.failed = top->name;
    }
    if (placed) {
        *placed = (ArrayStr){0};
        for (u64 i = 0; i < count; ++i) ArrayPush(arena, *placed, StrCopy(arena, made[i]));
    }
    P_FileError result = !error ? (P_FileError){0}
                       : error == ERROR_PARTIAL_COPY ? (P_FileError){ error, P_Message("Links and special files in it were not copied, so it was left where it was too.") }
                       : P__NamedError(arena, copy.failed, error);
    ReleaseScratch(scratch);
    ArenaRelease(&copy.arena);
    return result;
}
