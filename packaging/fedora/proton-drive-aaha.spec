# SPDX-License-Identifier: Apache-2.0
Name:           proton-drive-aaha
Version:        3.0.0
Release:        1%{?dist}
Summary:        Unofficial Qt desktop shell for Proton Drive on Fedora KDE
License:        Apache-2.0 AND CC-BY-4.0
URL:            https://github.com/aaha-repos/proton-drive-tauri-aaha
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  cmake
BuildRequires:  gcc-c++
BuildRequires:  ninja-build
BuildRequires:  desktop-file-utils
BuildRequires:  qt6-qtbase-devel >= 6.12.1
BuildRequires:  qt6-qtwebengine-devel >= 6.140.0
Requires:       qt6-qtbase >= 6.12.1
Requires:       qt6-qtwebengine >= 6.140.0
Conflicts:      proton-drive-aaha-qt-preview

%description
This unofficial AAHA Qt shell opens Proton Drive's hosted web app in a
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
%license LICENSE LICENSES/CC-BY-4.0.txt
%doc README.md PRIVACY.md NOTICE
%doc %{_docdir}/%{name}/docs
%{_bindir}/proton-drive-aaha
%{_datadir}/applications/proton-drive-aaha.desktop
%{_datadir}/icons/hicolor/scalable/apps/proton-drive-aaha.svg

%changelog
* Fri Dec 11 2026 Codex <codex@openai.com> - 3.0.0-1
- Private production identity candidate for Fedora KDE upgrade qualification
