/* onedrive-share-authfix (bigbob.fun): setgid "privileged" launcher for nemo-transfer-engine.
 * booster-qt5 (setgid privileged) does not allow LD_PRELOAD (Qt is already loaded). This launcher gives the
 * same egid, cleans the environment (allow list, fixed paths) and runs the engine with the library preloaded. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define ENGINE "/usr/bin/nemo-transfer-engine"
#define SHIM "/usr/lib64/onedrive-share-authfix/libonedrive-share-authfix.so"
extern char **environ;
static int allowed(const char *e)
{
    static const char *pfx[] = { "HOME=", "USER=", "LOGNAME=", "LANG=", "LANGUAGE=", "LC_", "TZ=",
        "XDG_RUNTIME_DIR=", "XDG_SESSION_ID=", "XDG_SESSION_TYPE=", "DBUS_SESSION_BUS_ADDRESS=",
        "WAYLAND_DISPLAY=", "QT_QPA_PLATFORM=", "QT_IM_MODULE=", "QT_WAYLAND_", "INVOCATION_ID=",
        "JOURNAL_STREAM=", "MANAGERPID=", 0 };
    for (int i = 0; pfx[i]; i++)
        if (strncmp(e, pfx[i], strlen(pfx[i])) == 0) return 1;
    return 0;
}
int main(void)
{
    static char *env[64]; int n = 0;
    for (char **p = environ; *p && n < 60; p++)
        if (allowed(*p)) env[n++] = *p;
    env[n++] = "PATH=/usr/bin:/bin";
    env[n++] = "LD_PRELOAD=" SHIM;
    env[n] = 0;
    /* rgid = egid = privileged: otherwise the kernel marks the exec as secure (AT_SECURE) and ld.so ignores LD_PRELOAD */
    gid_t g = getegid();
    if (setresgid(g, g, g) != 0) { perror("setresgid"); return 126; }
    char *argv[] = { ENGINE, 0 };
    execve(ENGINE, argv, env);
    perror("execve " ENGINE);
    return 127;
}
