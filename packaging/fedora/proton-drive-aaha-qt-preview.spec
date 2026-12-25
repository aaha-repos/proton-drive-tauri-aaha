# SPDX-License-Identifier: Apache-2.0
Name:           proton-drive-aaha-qt-preview
Version:        3.0.0~preview
Release:        6%{?dist}
Summary:        Unofficial Qt preview for Proton Drive on Fedora KDE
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

%description
This unofficial AAHA Qt preview opens Proton Drive's hosted web app in a
dedicated Qt WebEngine window. It does not provide native file sync.

%prep
%autosetup

%build
%cmake -G Ninja -DBUILD_TESTING=ON
%cmake_build

%check
%ctest
desktop-file-validate packaging/fedora/proton-drive-aaha-qt-preview.desktop

%install
%cmake_install

%files
%license LICENSE NOTICE LICENSES/CC-BY-4.0.txt
%license LICENSES/GPL-3.0-only.txt LICENSES/LGPL-3.0-only.txt
%doc README.md PRIVACY.md SECURITY.md
%doc %{_docdir}/%{name}/docs
%{_bindir}/proton-drive-aaha-qt-preview
%{_datadir}/applications/proton-drive-aaha-qt-preview.desktop
%{_datadir}/icons/hicolor/scalable/apps/proton-drive-aaha-qt-preview.svg

%changelog
* Fri Dec 25 2026 Codex <codex@openai.com> - 3.0.0~preview-6
- Filter synthetic dot entries from Drive folder selections while retaining dotfiles

* Mon Dec 21 2026 Codex <codex@openai.com> - 3.0.0~preview-5
- Prepare frame-originated Docs PDF print requests for installed requalification

* Mon Dec 21 2026 Codex <codex@openai.com> - 3.0.0~preview-4
- Rebuild against Fedora 45 WebEngine 6.140.1 for PDF print-path qualification

* Fri Dec 11 2026 Codex <codex@openai.com> - 3.0.0~preview-3
- Rebuild and requalify against Fedora 45 Qt base 6.12.1 and WebEngine 6.140.0

* Thu Dec 10 2026 Codex <codex@openai.com> - 3.0.0~preview-2
- Confirm before closing the last visible window, including provider transfer preparation

* Tue Dec 08 2026 Codex <codex@openai.com> - 3.0.0~preview-1
- Initial isolated Qt preview package
