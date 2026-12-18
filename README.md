# lib3270

lib3270 is the TN3270 library behind [pw3270](https://github.com/PerryWerneck/pw3270). A program uses it to open a terminal session with an IBM host, show the 3270 screen, and send what the user types. It builds on Linux, Windows, and macOS.

A session can use an ordinary TN3270 connection or a secure one, and it can speak TN3270E. The library keeps the screen, the cursor, the fields, and the status line. Commands and settings have names, so a menu, a keyboard shortcut, or a script can call the same action a person would.

[![License: LGPL v3](https://img.shields.io/badge/License-LGPL%20v3-blue.svg)](https://www.gnu.org/licenses/lgpl-3.0)
![CodeQL](https://github.com/PerryWerneck/lib3270/workflows/CodeQL/badge.svg)
[![build result](https://build.opensuse.org/projects/home:PerryWerneck:pw3270/packages/lib3270/badge.svg?type=percent)](https://build.opensuse.org/package/show/home:PerryWerneck:pw3270/lib3270)
[![Publish](https://github.com/PerryWerneck/lib3270/actions/workflows/publish.yml/badge.svg)](https://github.com/PerryWerneck/lib3270/actions/workflows/publish.yml)
![Downloads](https://img.shields.io/github/downloads/PerryWerneck/lib3270/total.svg)

## Guides

The first column of each table is the name you type.

- [actions.md](docs/actions.md) lists the terminal commands: connect, move the cursor, select text, type, and send keys such as Enter, Clear, and PA1.
- [scripts.md](docs/scripts.md) explains how to write a script: a text file that connects, waits for words on the screen, and types.
- [properties.md](docs/properties.md) lists the session properties: the connection, the screen size, the keyboard, and the security of the session.

The library is released under the [GNU LGPL version 3 or later](LICENSE).

## Installation

### Pre-built packages

Packages for supported Linux distributions are on the [Open Build Service](https://software.opensuse.org/download.html?project=home%3APerryWerneck%3Apw3270&package=lib3270). Windows and macOS builds are on the [GitHub releases](https://github.com/PerryWerneck/lib3270/releases) page.

[<img src="https://raw.githubusercontent.com/PerryWerneck/pw3270/develop/branding/obs-badge-en.svg" alt="Download from the open build service" height="80px">](https://software.opensuse.org/download.html?project=home%3APerryWerneck%3Apw3270&package=lib3270)
[<img src="https://raw.githubusercontent.com/PerryWerneck/PerryWerneck/3aa96b8275d4310896c3a0b5b3965ed650fb7c2b/badges/github-msys-macos.svg" alt="Download from GitHub" height="80px">](https://github.com/PerryWerneck/lib3270/releases)

## Building

The library builds with Meson. You need a C compiler, Meson 0.56 or newer, Ninja, pkg-config, gettext, OpenSSL, and libcurl.

### Linux

```shell
git clone https://github.com/PerryWerneck/lib3270.git
cd lib3270
meson setup .build
meson compile -C .build
```

On openSUSE, the packages named in the spec file can be installed with:

```shell
grep -i buildrequires rpm/lib3270.spec | cut -d: -f2 | sudo xargs zypper in
```

Install the library with `meson install -C .build`.

### Windows with MSYS2

1. Download and install [MSYS2](https://www.msys2.org/), then update it from the MinGW shell:

	```shell
	pacman -Syu
	```

	Close the shell and open it again after the update finishes.

2. Install the build tools:

	```shell
	pacman -S --needed zip pkgconf gzip dos2unix \
		mingw-w64-x86_64-uriparser \
		mingw-w64-x86_64-meson \
		mingw-w64-x86_64-gcc \
		mingw-w64-x86_64-gettext \
		mingw-w64-x86_64-openssl
	```

3. Build from the MinGW shell:

	```shell
	git clone https://github.com/PerryWerneck/lib3270.git
	cd lib3270
	meson setup .build
	meson compile -C .build
	```

### macOS with Homebrew

1. Install [Homebrew](https://brew.sh/).

2. Install the build tools:

	```shell
	brew update
	brew install xz meson ninja curl gettext openssl pkgconfig uriparser
	```

3. Build and install:

	```shell
	git clone https://github.com/PerryWerneck/lib3270.git
	cd lib3270
	export PKG_CONFIG_PATH="$(brew --prefix curl)/lib/pkgconfig:$(brew --prefix openssl)/lib/pkgconfig"
	meson setup --prefix=$(brew --prefix)/Cellar/lib3270/$(grep 'version:' meson.build | head -n 1 | cut -d: -f2 | cut -d\' -f2) .build
	meson compile -C .build
	meson install -C .build
	brew link lib3270
	```

Remove the Homebrew install with:

```shell
brew unlink lib3270
rm -fr "$(brew --cellar)/lib3270"
```
