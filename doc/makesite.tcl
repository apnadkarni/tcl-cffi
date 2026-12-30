# (c) 2026 Ashok P. Nadkarni
# See LICENSE for license terms.
#
# Copies current docs into the website under a version-specific directory

# Extract version from configure
proc get_version {ac_path} {
    set fd [open $ac_path]
    regexp {AC_INIT\(\[cffi\],\s*\[(\d+\.\d+)[.ab]\d+\]\)} [read $fd] -> ver
    close $fd
    return $ver
}

set docRoot [file dirname [file normalize [info script]]]
set siteDir [file join $docRoot site]
file mkdir $siteDir
file mkdir [file join $siteDir assets]

if {"-nobuild" ni $::argv} {
    set version [get_version [file join [file dirname [info script]] .. configure.ac]]
    set targetDir [file join $siteDir v$version]
    file delete -force $targetDir
    exec [info nameofexecutable] makedocs.tcl html -outdir $targetDir
}

set verDirs [lsort -nocase -decreasing -dictionary \
                 [glob -directory $siteDir -type d -tails v*]]
set latest [lindex $verDirs 0]
file copy -force [file join $siteDir $latest assets ruff-min.css] [file join $siteDir assets]
file copy -force [file join $siteDir $latest assets ruff-min.js] [file join $siteDir assets]

set fd [open [file join $siteDir _redirects] w]
puts $fd "/          /index.html      200"
puts $fd "/latest    /$latest/        200"
puts $fd "/latest/    /$latest/       200"
puts $fd "/latest/*  /$latest/:splat  200"
close $fd

set verLinks [string cat <ul>\n \
                  [join [lmap ver [linsert $verDirs 0 latest] {
                     string map [list @ver@ $ver] {<li class='ruff-toc1'><a href='@ver@/cffi.html'>@ver@</a></li>}
}] \n] \
              </ul>\n]

set siteHtml [readFile [file join $docRoot site-template.html]]
writeFile [file join $siteDir index.html] [regsub {(<nav[^>]*>)(.*)(</nav>)} $siteHtml "\\1$verLinks\\3"]


