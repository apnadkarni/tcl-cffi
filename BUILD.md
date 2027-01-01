# Build instructions for the Tcl CFFI package

The `cffi` package is built using the standard methods for Tcl extensions but
requires the `libffi` library that implement FFI (v3.4.2 or later strongly
recommended).

## Building on Unix-like systems

**NOTE**

If not building against the system-installed Tcl, you may need to add
the options `--with-tcl=/path/to/private/tcl/install/lib` and
`--with-tclinclude=/path/to/private/tcl/install/include`.
This is particularly important if the private and system Tcl versions differ,
for example when the system Tcl is 8.6 and your private Tcl is 9.0

The first step is to install the `libffi` libraries. Most Unix systems will provide
this through the package manager as either `libffi` or `libffi-dev`. In addition,
depending on how your Tcl installation was built, you may also need to install
`libtommath` and `libuuid`.  For example, on Ubuntu, these may be installed as

```
sudo apt install libffi-dev
sudo apt install libtommath-dev
sudo apt install uuid-dev
```

If not available with the package manager, download sources from
http://sourceware.org/libffi/ and follow the instructions in the `README.md`
file in the downloaded sources.

**The libffi version must be at least 3.4.4 as earlier versions have a stack
corruption bug on x86 platforms.**

Once `libffi` is installed in standard system directories, the `cffi` package
itself can be built like any standard Tcl extension. From the top level
source directory,

```
mkdir build-ubuntu-x64
cd build-ubuntu-x64
../configure --with-libffi
make
make test
make install
```

The above assumes Tcl is also installed in standard system locations. The
`--with-libffi` option need not be specified as `libffi` is the default back end.

The above commands will dynamically link `libffi` on all platforms except
MingW64 where it will be statically linked. To explicitly specify static or
dynamic linking, pass `--enable-staticffi` or `--disable-staticffi` to the
`configure` command. This may be necessary with some `libffi` distributions to
avoid link errors.

If `libffi` include files and libraries are not in a standard location in
the compiler or linker search paths, the `CFLAGS` and / or `LDFLAGS` environment
variables may be need to be specified.

For example, on MacOS when `libffi` is installed with `brew`, the required
`configure` will look something like

```
../configure --with-tcl=/usr/local/opt/tcl-tk/lib LDFLAGS="-L/usr/local/opt/libffi/lib" CFLAGS="-I/usr/local/Cellar/libffi/3.4.2/include" --disable-staticffi
```

The TEA build system using gcc does not strip symbols so you may want to
optionally strip the built library if desired. You can either do this using
`strip` after building or include the `-s` flag in `LDFLAGS` on the `configure`
commands above.

## Building on Windows

### Building with Visual C++

The `libffi` distribution has some complications with respect to building
with the Visual C++ tool chain so it is easiest to install it with
[`vcpkg`](https://github.com/microsoft/vcpkg/).
Assuming you have `vcpkg` installed as per the instructions in that link,
install both the 32-bit and 64-bit versions of the library with the
following at the command prompt.

```
vcpkg install libffi:x86-windows-static-md libffi:x64-windows-static-md
```

Note the above installs both the 32-bit and 64-bit libraries and include files
under the `installed` subdirectory under the `vcpkg** root directory.

**The libffi version must be at least 3.4.4 as earlier versions have a stack
corruption bug on x86 platforms.**

Once `libffi` is installed, to build the `cffi` extension, 
start a Visual Studio build command shell (32- or 64-bit depending on the
desired library) and cd to the top level of the `cffi` source directory.
Then run the commands

```
cd win
nmake /f makefile.vc INSTALLDIR=C:\tcl EXTDIR=c:\vcpkg\installed\x64-windows-static-md
nmake /f makefile.vc INSTALLDIR=C:\tcl EXTDIR=c:\vcpkg\installed\x64-windows-static-md install
```

The above assumes a 64-bit build with Tcl installed at `c:\tcl` and the `vcpkg`
root directory at `c:\vcpkg`. For 32-bit builds, change `EXTDIR` to
point to the 32-bit location (`x86` prefix instead of `x64`).

The Nmake based build always links the library statically. There is no option
to link against a DLL.

### Building with MinGW64

The MingW64 toolchain has multiple environments:

- UCRT64 uses the gcc x64 compiler with the UCRT runtime
- CLANG64 uses the clang x64 compiler with the UCRT runtime
- CLANGARM64 uses the clang ARM64 compiler
- MINGW64 ("the original") uses the gcc x64 compiler with the MSVCRT
runtime. This is deprecated by both MingW64 as well Tcl.

Note there is no 32-bit support. In particular, there is no longer a
32-bit libffi library in MingW64.

Building with MinGW64 follows almost the same exact method as the Unix
builds described above. NOTE: one difference - the --enable-64bit option for
64-bit builds must be specified else `make install` installs into the wrong
directory.

For MinGW64, libffi can be installed with a command of the form

```
pacboy sync libffi:?
```

where `?` may be one of `u` for UCRT64, `c` for CLANG64, `a` for CLANGARM64
and `x` for the deprecated MINGW64 environment.

**The libffi version must be at least 3.4.4 as earlier versions have a stack
corruption bug on x86 platforms.**

Then follow the standard procedure for Tcl extensions.
From a MinGW-w64 (not msys2) 64-bit shell in the right environment (UCRT etc.),
run the following commands at the top level

```
mkdir build-mingw-x64
../configure --with-tcl=/d/tcl/mingw/x64/lib --with-tclinclude=/d/tcl/mingw/x64/include --enable-64bit
make
make test
```

Note that the `--with-tcl` and `--with-tclinclude` options have to be specified
pointing to a Tcl installation that was also built with MinGW-w64. Without this,
the build system will use the `tclsh` that comes with the `msys2` installation
in MinGW-w64. That is **not** what you want.

The TEA build system does not strip symbols so you may want to optionally
strip the built library if desired. On Windows, this will shrink the binary by
more than a factor of three. You can either do this using `strip` after building
or include the `-s` flag in `LDFLAGS` on the `configure` commands above.

