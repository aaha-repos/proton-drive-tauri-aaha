# SPDX-License-Identifier: Apache-2.0
Name:           proton-drive-aaha
Version:        3.0.0
Release:        4%{?dist}
Summary:        Unofficial desktop app for Proton Drive
License:        Apache-2.0 AND CC-BY-4.0
URL:            https://github.com/aaha-repos/proton-drive-tauri-aaha
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  cmake
BuildRequires:  gcc-c++
BuildRequires:  ninja-build
BuildRequires:  desktop-file-utils
BuildRequires:  qt6-qtbase-devel >= 6.12.1
BuildRequires:  qt6-qtwebengine-devel >= 6.140.1
Requires:       qt6-qtbase >= 6.12.1
Requires:       qt6-qtwebengine >= 6.140.1
Conflicts:      proton-drive-aaha-qt-preview

%description
AAHA Drive is an unofficial desktop app that opens Proton Drive in a
dedicated Qt WebEngine window. It does not provide native file sync.

%prep
%autosetup

%build
%cmake -G Ninja -DBUILD_TESTING=ON -DAAHA_EDITION=production
%cmake_build

%check
%ctest
desktop-file-validate packaging/fedora/proton-drive-aaha.desktop

%install
%cmake_install

%files
%license LICENSE NOTICE LICENSES/CC-BY-4.0.txt
%license LICENSES/GPL-3.0-only.txt LICENSES/LGPL-3.0-only.txt
%doc README.md PRIVACY.md SECURITY.md
%doc %{_docdir}/%{name}/docs
%{_bindir}/proton-drive-aaha
%{_datadir}/applications/proton-drive-aaha.desktop
%{_datadir}/icons/hicolor/scalable/apps/proton-drive-aaha.svg

%changelog
* Fri Dec 25 2026 Codex <codex@openai.com> - 3.0.0-4
- Filter synthetic dot entries from Drive folder selections while retaining dotfiles

* Mon Dec 21 2026 Codex <codex@openai.com> - 3.0.0-3
- Make documentation references usable in the installed RPM

* Mon Dec 21 2026 Codex <codex@openai.com> - 3.0.0-2
- Identify the unofficial desktop app as AAHA Drive
- Keep attribution and Qt license texts installed when documentation is skipped

* Fri Dec 11 2026 Codex <codex@openai.com> - 3.0.0-1
- Private production identity candidate for Fedora KDE upgrade qualification
