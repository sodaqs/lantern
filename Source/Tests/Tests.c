// Headless self-checks. Built and run by `Build test`.

#include "Base/Base.h"
#include "Platform/Platform.h"
#include "Platform/Jobs.h"
#include "Platform/Files.h"
#include "Platform/Profile.h"
#include "Renderer/Renderer.h"
#include "UI/UI.h"
#include "Program/Program.h"

// The same in every build, as the screens the tests draw show it.
#undef LANTERN_VERSION
#define LANTERN_VERSION "9.8.7"

#if defined(_WIN32)
#include "Win/WinPlatform.c"
#include "Win/WinThreads.c"
#include "Win/WinFiles.c"
#include "Win/WinSftp.c"
#include "Win/WinIcons.c"
#include "Win/WinShell.c"
#include "Win/WinLaunch.c"
#include "Win/WinAudio.c"
#elif defined(__linux__)
#include "Linux/LinuxPlatform.c"
#include "Linux/LinuxThreads.c"
#include "Linux/LinuxFiles.c"
#include "Linux/LinuxIcons.c"
#include "Linux/LinuxApps.c"
#include "Linux/LinuxAudio.c"
#endif

#include "Base/Base.c"
#include "Platform/PlatformEvents.c"
#include "Platform/PlatformJobs.c"
#include "Platform/PlatformProfile.c"
#include "Tests/World.c"
#include "UI/UI.c"
#include "Program/Sources.inc"

global i32 CheckFailures;

#define Check(condition) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "%s(%d): check failed: %s\n", __FILE__, __LINE__, #condition); \
            ++CheckFailures; \
        } \
    } while (0)

#include "Tests/Window.c"
#include "Tests/UI.c"
#include "Tests/Fixture.c"
#include "Tests/Base.c"
#include "Tests/Platform.c"
#include "Tests/Win.c"
#include "Tests/Linux.c"
#include "Tests/Common.c"
#include "Tests/Formats.c"
#include "Tests/Models.c"
#include "Tests/Widgets.c"
#include "Tests/Core.c"
#include "Tests/App.c"
#include "Tests/Browser.c"
#include "Tests/Sidebar.c"
#include "Tests/Inspector.c"
#include "Tests/GoTo.c"
#include "Tests/Files.c"
#include "Tests/Menus.c"
#include "Tests/Settings.c"
#include "Tests/Servers.c"
#include "Tests/Git.c"
#include "Tests/Torrents.c"
#include "Tests/Notices.c"
#include "Tests/Updates.c"
#include "Tests/Mcp.c"
#include "Tests/Tools.c"
#include "Tests/Screens.c"
#include "Tests/Jobs.c"
#include "Tests/Commands.c"

// The tests that work on files, in a folder made for them.
function void TestOnFiles(void)
{
    TestFileFixture fixture = {0};
    b32 created = P__TestCreateFixture(&fixture);
    Check(created);
    if (created) {
        TestDirectoryFiles(&fixture);
        TestFileParts(&fixture);
        TestLinkCount(&fixture);
        TestPictures(&fixture);
        TestFileIcons(&fixture);
        TestDiscardTorrent(&fixture);
        TestMagnetTorrent(&fixture);
        TestGitBranch(&fixture);
        TestArchives(&fixture);
        TestLockedZip(&fixture);
        TestAudioTags(&fixture);
        TestContextMenus(&fixture);
#if defined(__linux__)
        P__TestOpenPath(&fixture);
        TestFixedFont(&fixture);
        TestGtkBookmarks(&fixture);
        TestApps(&fixture);
        TestThumbnailers(&fixture);
#endif
        TestProgramBrowsing(&fixture);
        TestCrashReport(&fixture);
        TestTabs(&fixture);
        TestSettingsTab(&fixture);
        TestTree(&fixture);
        TestGrouping(&fixture);
        TestGoTo(&fixture);
        TestGoToWindow(&fixture);
        TestDriveIndex(&fixture);
        TestSettingsFile(&fixture);
        TestPalette(&fixture);
        TestMcp(&fixture);
        TestPanels(&fixture);
        TestNoticeCopy(&fixture);
        TestColumnEdgeDrag(&fixture);
        TestInspectorSelection(&fixture);
        TestInspectorAgain(&fixture);
        TestUnseen(&fixture);
        TestLongLine(&fixture);
        TestDraft(&fixture);
        TestVideoStrip(&fixture);
        TestAudioRows(&fixture);
        TestUndo(&fixture);
        TestSidebar(&fixture);
        TestSaveAgain(&fixture);
        TestRename(&fixture);
        TestFilter(&fixture);
        TestQuickAccessFilter(&fixture);
        TestGitFetchLimit(&fixture);
        TestRepoCommits(&fixture);
        TestPullable(&fixture);
        TestRepoFetch(&fixture);
#if defined(__linux__)
        TestGitDistrust(&fixture);
#endif
        TestTextIndex(&fixture);
        TestEncryptedSevenZip(&fixture);
        TestStaleRunFolders(&fixture);
        TestSchemeFiles(&fixture);
        TestStartupWindowColor(&fixture);
        TestPasteLinkAndQuick(&fixture);
        TestEvenPanels(&fixture);
        TestContainingPath(&fixture);
        TestExpand(&fixture);
        TestWatch(&fixture);
        TestMeasure(&fixture);
        TestUsage(&fixture);
        TestFileOperations(&fixture);
        TestProgramFileCommands(&fixture);
        TestTreeFileCommands(&fixture);
        TestUpdates(&fixture);
        TestUserGroups(&fixture);
        TestSidebarTree(&fixture);
        TestSidebarNames(&fixture);
        TestOpenFlags(&fixture);
#if defined(_WIN32)
        TestDescribedDrop(&fixture);
#endif
        TestTrash(&fixture);
#if defined(_WIN32)
        TestLockedDelete(&fixture);
        P__TestDropForwarding(&fixture);
        P__TestNeighborQuery(&fixture);
#endif
        TestFilesPopup(&fixture);
    }
    P__TestRemoveFixture(&fixture);
}

// How many checks failed, as the process's exit code says it.
function i32 TestEnd(void)
{
    if (CheckFailures != 0) {
        fprintf(stderr, "%d check(s) failed\n", CheckFailures);
        return 1;
    }
    printf("All headless tests passed\n");
    return 0;
}

int main(void)
{
#if defined(_WIN32)
    // The tests are the ssh the SFTP client starts too, and what ssh asks for a password with.
    i32 code = 0;
    if (TestFakeSsh(&code) || P_AnswerAsk(&code)) return code;
#endif
    // The screens alone, taken as they are or compared (Tests/Screens.c).
    if (getenv("LANTERN_SCREENS")) {
        TestScreens();
        return TestEnd();
    }
    // The background jobs alone (Tests/Jobs.c).
    if (getenv("LANTERN_JOBS")) {
        TestJobKinds();
        return TestEnd();
    }
    // The commands alone (Tests/Commands.c).
    if (getenv("LANTERN_COMMANDS")) {
        TestCommands();
        return TestEnd();
    }
    TestArena();
    TestBootstrap();
    TestScratch();
    TestPool();
    TestLists();
    TestStrings();
    TestArrays();
    TestMaps();
    TestModalFrames();
    TestUILayout();
    TestUISpring();
    TestUINestedSizing();
    TestUIPropertiesAndLifetime();
    TestUIInteractions();
    TestUIClippingAndDrawOrder();
    TestUIScrolling();
    TestUISlides();
    TestUILeaving();
    TestUILeavingOrder();
    TestUIScrollBarShown();
    TestUIFrameFontLifetime();
    TestUICommandEventOrder();
    TestProgramCommands();
    TestGoToScore();
    TestInspectorWrap();
    TestIconNameWrap();
    TestSentenceWrap();
    TestCodegenParse();
    TestRules();
    TestHotkeyDispatch();
    TestProgramVirtualRows();
    TestThumbnailSlots();
    TestDriveOrder();
    TestJobs();
    TestLanes();
    TestPaths();
    TestSizes();
    TestExpressions();
    TestLanguages();
    TestSyntax();
    TestMedia();
    TestFrameCache();
    TestSortKeys();
    TestPathOnline();
    TestPlaces();
    TestHexRows();
    TestPlayerFrames();
    TestSeeking();
    TestVideoFrames();
    TestStripTiles();
    TestRunsDropped();
    TestOptionDefaults();
    TestSettings();
    TestSliderEdit();
    TestFetch();
    TestTorrentOutput();
    TestTorrentInfo();
    TestTorrentNotes();
    TestGitChanges();
    TestNotices();
    TestNoticeTime();
    TestSidebarKeys();
    TestIndexPatch();
#if defined(_WIN32)
    TestDevicePaths();
    TestNamedItems();
    TestVolumeTree();
#elif defined(__linux__)
    TestSystemLanguage();
    TestCountProc();
    TestDriveNames();
#endif
    TestOnFiles();
    TestProfiler();
    TestContextMenuModel();
    TestContextMenuInline();
    TestRecentsRanking();
    TestTextEditWords();
    TestTypeFilter();
    TestModels();
    TestOffice();
    TestExpandVariables();
    TestBlp();
    TestTarga();
#if defined(_WIN32)
    TestFolderThumbnailBackground();
    TestCommandLine();
    TestInstallPath();
#endif
    TestServers();
    TestSftp();
    // All but those three, which then run beside this.
    if (getenv("LANTERN_UNITS")) return TestEnd();
    TestScreens();
    TestJobKinds();
    TestCommands();

    return TestEnd();
}
