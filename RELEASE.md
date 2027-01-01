# Release process

Assumes release as in working directory ...

## Preliminaries

Update Docs

- Update README.md
- Generate documentation - `cd doc && tclsh makedocs.tcl && tclsh makesite.tcl -nobuild`
- Commit
- Tag release
- Push to github
- Push tag to github
- Verify CI builds pass

## Windows binaries

Run release.cmd to generate Windows binary distribution under
`dist/cffi-VERSION`. The binaries will be under dist/mingw/cffi-VERSION. This
will build the binaries for Tcl 9 for both x86 and x64.

Unzip into distribution into the 9.0 directories for
x86 and x64. Test that the package loads successfully.

## Source code archives

From WSL, after the usual `configure` steps,

```
make dist
```

This will create tgz and zip archives in /tmp/dist.

## Web site documentation

Upload documentation.
