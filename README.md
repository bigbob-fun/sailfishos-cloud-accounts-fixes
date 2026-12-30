# OneDrive, Google contacts and online photos: fixes for Sailfish OS

Packages for the problems described in two forum topics: [OneDrive](https://forum.sailfishos.org/t/36113) and [Google contacts](https://forum.sailfishos.org/t/37387).

Used on a **Jolla Phone (2026)** only, aarch64, Sailfish OS 5.2.0.22 and 5.2.0.23.

## What it fixes

| Problem | Fixed by |
|---|---|
| Backup to a personal OneDrive account always fails | rebuilt `buteo-sync-plugins-social` |
| OneDrive accounts have no name, can be added twice, or sign in with the wrong Microsoft account | patch *OneDrive: reliable account setup* |
| Full-size OneDrive photos do not open, thumbnails turn grey | rebuilt `buteo-sync-plugins-social` and `libsocialcache` |
| Online photos spin forever, no zoom, long account names cut | three *Gallery* patches |
| Sharing to a personal OneDrive account fails, and always goes to Camera Roll | `sailfishos-cloud-accounts-fixes` and the patch *choose the folder* (Dropbox too) |
| A note deleted from a Google contact comes back; changing one phone number deletes the others | rebuilt `buteo-sync-plugins-social` |

## Install

You need [developer mode](https://docs.sailfishos.org/Support/Help_Articles/Enabling_Developer_Mode/) and [Patchmanager](https://openrepos.net/content/patchmanager/patchmanager) 3.x. Back up your data first: system packages are replaced.

**1. Keep the stock packages**, to be able to go back. In a terminal on the phone, open a root shell with `devel-su`, then:

```
mkdir -p /root/stock-cloud && cd /root/stock-cloud
pkcon -p -y download . buteo-sync-plugins-social buteo-sync-plugins-social-onedrive buteo-sync-plugins-social-google buteo-sync-plugins-social-dropbox buteo-sync-plugins-social-knowncontacts libsocialcache libsocialcache-qml-plugin
```

**2. Install.** As root (`devel-su`), download the [release](https://github.com/bigbob-fun/sailfishos-cloud-accounts-fixes/releases/latest) into a dedicated folder and install from there, so no other package can be touched:

```
mkdir -p ~/bigbob-deployments && cd ~/bigbob-deployments && rm -f ./*.rpm
curl -fsSL https://api.github.com/repos/bigbob-fun/sailfishos-cloud-accounts-fixes/releases/latest | grep -oE '"browser_download_url": *"[^"]+\.rpm"' | cut -d '"' -f4 | while read -r u; do curl -JLO "$u"; done
rpm -Uvh ./*.rpm
```

**3. Turn on the patches** you want in Settings → Patchmanager, then restart the phone.

Only want the Google contacts fix? Install the five `buteo-sync-plugins-social` files, without the others, and restart the phone.

A Sailfish OS update may put the stock packages back: install these again only if they are made for the new version.

## Uninstall

As root, then restart the phone:

```
rpm -e sailfishos-cloud-accounts-fixes
cd /root/stock-cloud && rpm -Uvh --oldpackage *.rpm
```

## Good to know

- Not tested in this version: signing in to add a new OneDrive account, right to the end. I tested the page, the refusal of an account already added, and the opening of the Microsoft sign-in page. Please tell me if something goes wrong there.
- An account added before the patch keeps its old name. Remove it and add it again to get the new one.
- The account name is shown masked, like `j***.***@*******.com`.
- Sharing works through a small library loaded into the transfer service of Sailfish OS, because the OneDrive plugin is closed source. It only changes requests to Microsoft and Dropbox.
- The patches show English, or French when the phone is in French.

## Build

- `sailfishos-cloud-accounts-fixes`: `./build.sh` in the build shell of the Sailfish OS SDK.
- `buteo-sync-plugins-social` 0.4.33: from commit `a2197cb` of the [Sailfish OS repository](https://github.com/sailfishos/buteo-sync-plugins-social), `git am` the files of `packages/buteo-sync-plugins-social-0.4.33`, then `sfdk build`.
- `libsocialcache` 0.2.4: same steps from commit `af62d9f` of [its repository](https://github.com/sailfishos/libsocialcache).

My code is under BSD-3-Clause. The rebuilt packages keep their own licences (LGPL and BSD). The Patchmanager patches only contain the differences with the files of Jolla.

*(Written with help from Claude Code; tested and checked by me.)*
