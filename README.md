# sqlite_orm

[sqlite_orm](https://github.com/fnc12/sqlite_orm), a C++ library that maps
structs to SQLite tables, for `talisein/songbot`. Fedora does not package it.
Built, signed and published by forgejo Actions to the `rpms` owner of git.miku's
RPM registry. There is no copr.

The only package is `sqlite_orm-devel`, `noarch`: the header, upstream's CMake
files, and two things upstream does not install, a pkg-config file and the C++
module interface `/usr/share/sqlite_orm/sqlite_orm.cxx`, for projects to compile
themselves.

The licence is **AGPL-3.0**. Because of the patches, a network service built with
this package has to offer its users the source, the patches included.

## The patches

GCC 16 cannot import the module if it was built with `-freflection`, because of
sqlite_orm's reflection on its own built-in tables. `gcc-module-reflection.patch`
lists those columns instead. `module-reflection.cpp`, run by %check, fails without
it. Try dropping the patch with each new GCC.

sqlite_orm writes some numbers into the SQL text with a stream, which follows the
global C++ locale: in `PRAGMA`s, `DEFAULT`, `CHECK` and literals. With
`en_US.UTF-8`, 5000 became `5,000`: an error, or, in a list, two other numbers.
`number-to-chars.patch` uses `std::to_chars`, which also keeps all digits of a
floating-point number. `number-locale.cpp`, run by %check, fails without it. It
is on trial here before it is offered upstream, where it would need a fallback
for GCC 9 and 10.

## Releases

Renovate opens a PR that changes `Version:` in the spec. The PR builds, runs
%check, and compiles and runs small programs against the installed package.
Merging publishes. If a patch no longer applies, %prep fails; rebase or drop it
in that PR. Upstream's own tests are left out, because they take long to compile.

songbot gets a new version with the next rebuild of its SDK image.

## Working on it

Pushing to a `ci/**` branch builds and tests without publishing. Only `main`
signs and uploads. `Release` and the changelog come from this repository's
history through rpmautospec, so mark commits that don't change the package
`[skip changelog]`.

The playbook for packages here is `CLAUDE.md` in git.miku `talisein/copr`.

## Secrets

The org secrets on `rpms`: `RPM_GPG_PRIVATE_KEY`, `RPM_GPG_PASSPHRASE`,
`RPM_GPG_PUBLIC_KEY` and `PACKAGEPUSH`.
