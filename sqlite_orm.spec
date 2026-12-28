%global debug_package %{nil}

%global common_description %{expand:
SQLite ORM is a header-only C++ library that maps structs to SQLite tables and
builds type-safe queries from C++ expressions. It also has a C++ module
interface, and with C++26 reflection it can derive a table from a struct.}

Name:           sqlite_orm
Version:        1.10
Release:        %autorelease
Summary:        SQLite ORM library for modern C++

# COMM-LICENSE is the MIT terms that upstream sells; it does not apply here
License:        AGPL-3.0-only
URL:            https://github.com/fnc12/sqlite_orm
Source0:        %{url}/archive/v%{version}/%{name}-%{version}.tar.gz
Source1:        module-reflection.cpp
Source2:        number-locale.cpp

# Without it, GCC 16 cannot import the module when it is built with -freflection
Patch:          gcc-module-reflection.patch
# Numbers in SQL text followed the global locale: "PRAGMA busy_timeout = 5,000"
Patch:          number-to-chars.patch

BuildRequires:  cmake
BuildRequires:  gcc-c++
BuildRequires:  pkgconfig(sqlite3)

%description    %{common_description}

%package        devel
BuildArch:      noarch
Summary:        %{summary}
Provides:       %{name}-static = %{version}-%{release}
# sqlite_orm.h includes sqlite3.h: the pkg-config file brings that dependency

%description    devel %{common_description}

This package has the header and the module interface sqlite_orm.cxx, for
projects that compile it themselves.

%prep
%autosetup -p1

# The version file would refuse programs of another word size than the builder's
sed -i 's/COMPATIBILITY SameMajorVersion/& ARCH_INDEPENDENT/' packaging/CMakeLists.txt
grep -q ARCH_INDEPENDENT packaging/CMakeLists.txt

%build
# Upstream's tests are left out: they take long to compile. %%check has a test
# for each patch. The directory is not in lib64, for noarch.
%cmake -DBUILD_TESTING:BOOL=OFF \
  -DSQLITE_ORM_INSTALL_CMAKEDIR:STRING=share/cmake/SqliteOrm
%cmake_build

%install
%cmake_install

# Upstream installs neither the module interface nor a pkg-config file
install -Dpm0644 modules/%{name}.cxx %{buildroot}%{_datadir}/%{name}/%{name}.cxx
mkdir -p %{buildroot}%{_datadir}/pkgconfig
cat > %{buildroot}%{_datadir}/pkgconfig/%{name}.pc <<'PC'
prefix=%{_prefix}
includedir=%{_includedir}
moduledir=%{_datadir}/%{name}

Name: %{name}
Description: SQLite ORM library for modern C++, header-only
URL: %{url}
Version: %{version}
Requires: sqlite3
Cflags: -I${includedir}
PC

%check
# For number-to-chars.patch
g++ -std=c++20 -I%{buildroot}%{_includedir} %{SOURCE2} -o number-locale -lsqlite3
./number-locale

# For gcc-module-reflection.patch: import the module with reflection on
mkdir module-check && cd module-check
flags="-std=c++26 -freflection -fmodules -O1 -I%{buildroot}%{_includedir}"
g++ $flags --compile-std-module -c -x c++ %{buildroot}%{_datadir}/%{name}/%{name}.cxx -o %{name}.o
g++ $flags %{SOURCE1} %{name}.o -o module-reflection -lsqlite3 -lstdc++exp
./module-reflection

%files devel
%license LICENSE
%doc README.md
%{_includedir}/%{name}/
%{_datadir}/%{name}/
%{_datadir}/cmake/SqliteOrm/
%{_datadir}/pkgconfig/%{name}.pc

%changelog
%autochangelog
