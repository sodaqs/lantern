#pragma once

// What the program is called and where it comes from, and the headers of all its parts, from the bottom layer up.

// The project's GitHub repository, "owner/name", which releases and updates come from and crashes are reported to as new issues.
// Empty while the project has none: then nothing asks GitHub for updates, and crashes are kept without a button to report them.
#define Prog_Repository "sodaqs/lantern"
#define Prog_HasRepository (sizeof(Prog_Repository) > 1)
#define Prog_RepositoryUrl "https://github.com/" Prog_Repository
#define Prog_IssuesUrl Prog_RepositoryUrl "/issues/new"

// The version Lantern shows; a release build passes its own.
#ifndef LANTERN_VERSION
#define LANTERN_VERSION "0.1.0"
#endif

#include "Common/Common.h"
#include "Formats/Formats.h"
#include "Formats/Model/Model.h"
#include "Widgets/Widgets.h"
#include "Program/Core/Core.h"
#include "Program/Files/FileWork.h"
#include "Program/Git/Git.h"
#include "Program/Torrents/Torrents.h"
#include "Program/Browser/Browser.h"
#include "Program/Sidebar/Sidebar.h"
#include "Program/Inspector/Inspector.h"
#include "Program/GoTo/GoTo.h"
#include "Program/Menus/Menus.h"
#include "Program/Settings/Settings.h"
#include "Program/Servers/Servers.h"
#include "Program/Notices/Notices.h"
#include "Program/Updates/Updates.h"
#include "Program/Mcp/Mcp.h"
#include "Program/App/State.h"
#include "Program/App/App.h"
