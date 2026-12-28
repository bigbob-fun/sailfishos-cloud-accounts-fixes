%global debug_package %{nil}
%global patches %{_datadir}/patchmanager/patches

Name:       sailfishos-cloud-accounts-fixes
Summary:    OneDrive account, sharing and Gallery fixes for Sailfish OS
Version:    1.0.0
Release:    1.bigbob.fun
License:    BSD-3-Clause
URL:        https://github.com/bigbob-fun/sailfishos-cloud-accounts-fixes
BuildRequires: pkgconfig(Qt5Core)
BuildRequires: pkgconfig(Qt5Network)
BuildRequires: pkgconfig(nemotransferengine-qt5)
Requires:   nemo-transferengine-qt5
Requires:   transferengine-plugins
Requires:   patchmanager >= 3.0
Provides:   onedrive-share-authfix = 1.2.1
Obsoletes:  onedrive-share-authfix < 1.2.1

%description
- five Patchmanager patches, to be turned on in Settings > Patchmanager:
  OneDrive account setup, share folder, online photos in the Gallery
- a library preloaded in nemo-transfer-engine: sharing to a personal OneDrive
  account works, and the folder chosen in the share page is used

%prep
%setup -q -c -T
cp -r %{_sourcedir}/../share-fix %{_sourcedir}/../patches %{_sourcedir}/../LICENSE .

%build
make -C share-fix

%install
make -C share-fix install DESTDIR=%{buildroot}
strip -g %{buildroot}%{_libdir}/onedrive-share-authfix/*.so
for p in patches/*; do
    install -d %{buildroot}%{patches}/${p##*/}
    install -m 644 $p/patch.json $p/unified_diff.patch %{buildroot}%{patches}/${p##*/}/
done
install -D -m 644 LICENSE %{buildroot}%{_datadir}/licenses/%{name}/LICENSE

%preun
if [ "$1" -eq 0 ]; then
    for p in onedrive-account-setup onedrive-share-folder gallery-cloud-token gallery-cloud-zoom gallery-user-label; do
        busctl --system --timeout=30 call org.SfietKonstantin.patchmanager \
            /org/SfietKonstantin/patchmanager org.SfietKonstantin.patchmanager \
            unapplyPatch s "bigbob.fun-$p" >/dev/null 2>&1 || :
    done
fi

%files
%attr(2755,root,privileged) %{_libexecdir}/onedrive-share-authfix/nemo-transfer-engine-authfix
%{_libdir}/onedrive-share-authfix
/usr/lib/systemd/user/transferengine.service.d/50-onedrive-authfix.conf
%{patches}/bigbob.fun-*
%{_datadir}/licenses/%{name}

%changelog
* Mon Dec 28 2026 Stéphane COLIN <bigbob.fun@gmail.com> 1.0.0-1.bigbob.fun
- First public release
