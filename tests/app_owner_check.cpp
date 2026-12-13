// Checks which installed app a helper executable is counted as on Windows.
// Runs anywhere, no arguments; exit code 1 and the failing path on error.
#include "AppCatalog.h"

#include <cstdio>

int main()
{
    const auto app = [](const char *id, const char *dir) {
        AppEntry e;
        e.id = id;
        e.dir = dir;
        return e;
    };
    const QList<AppEntry> apps{
        app("steam.exe", "C:/Program Files (x86)/Steam"),
        app("update.exe", "C:/Users/a/AppData/Local/Discord"),
        app("swriter.exe", "C:/Program Files/LibreOffice/program"),
        app("scalc.exe", "C:/Program Files/LibreOffice/program"),
        app("regedit.exe", "C:/Windows"),
    };
    const struct { const char *path; const char *owner; } cases[] = {
        {R"(C:\Program Files (x86)\Steam\bin\cef\cef.win7x64\steamwebhelper.exe)", "steam.exe"},
        {R"(c:\program files (x86)\steam\bin\steamwebhelper.exe)", "steam.exe"},
        {R"(C:\Users\a\AppData\Local\Discord\app-1.0.9\Discord.exe)", "update.exe"},
        {R"(C:\Program Files (x86)\Steam\steamapps\common\Game\game.exe)", ""},
        {R"(C:\Program Files (x86)\SteamOther\x.exe)", ""},
        {R"(C:\Program Files\LibreOffice\program\soffice.bin)", ""}, // two apps share it
        {R"(C:\Windows\System32\notepad.exe)", ""},
        {"", ""},
    };
    int failed = 0;
    for (const auto &c : cases) {
        const AppEntry *owner = AppCatalog::ownerOf(apps, c.path);
        const QString got = owner ? owner->id : QString();
        if (got != QLatin1String(c.owner)) {
            std::fprintf(stderr, "%s: got \"%s\", expected \"%s\"\n", c.path, qPrintable(got), c.owner);
            failed = 1;
        }
    }
    return failed;
}
