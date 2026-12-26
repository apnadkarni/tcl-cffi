# Script component for cffi extension
#
# Copyright (c) Ashok P. Nadkarni
# All rights reserved.
#
# See file LICENSE for licensing information.

namespace eval cffi {
    namespace path ::tcl::mathop
}

proc cffi::help {args} {
    set nargs [llength $args]
    set types [list alias enum function interface struct union]
    if {$nargs == 2} {
        lassign $args type name
        set types [list $type]
    } elseif {$nargs == 1} {
        lassign $args name
        if {$name in $types} {
            error "wrong # args: should be \"cffi::help $name NAME\""
        }
    } else {
        lassign $args name
        if {$name in $types} {
            error "wrong # args: should be \"cffi::help $name NAME\""
        } else {
            error "wrong # args: should be \"cffi::help ?TYPE? NAME\""
        }
    }
    set result {}
    foreach type $types {
        set text ""
        switch $type {
            alias {
                catch {
                    set info [uplevel 1 [list cffi::rtti alias $name]]
                    set name [dict get $info Name]
                    lappend text "Alias: $name"
                    lappend text "  Body: [dict get $info Alias]"
                    lappend result [join $text \n]
                }
            }
            enum {
                catch {
                    set info [uplevel 1 [list cffi::rtti enum $name]]
                    set name [dict get $info Name]
                    lappend text "Enum: $name"
                    lappend text "Members:"
                    foreach {enum_name enum_value} [dict get $info Members] {
                        lappend text [string cat "    " $enum_name " = " $enum_value]
                    }
                    lappend result [join $text \n]
                }
            }
            function {
                catch {
                    set info [uplevel 1 [list cffi::rtti function $name]]
                    set name [dict get $info Name]
                    set param_names [lmap param [dict get $info Params] {
                        dict get $param Name
                    }]
                    set sep " "
                    if {[llength $param_names] == 0} {
                        set sep ""
                    }
                    if {[dict exists $info Return]} {
                        lappend text "Syntax: $name [join $param_names { }]$sep-> [dict get $info Return]"
                    } else {
                        lappend text "Syntax: $name$sep[join $param_names { }]"
                    }
                    foreach param [dict get $info Params] {
                        lappend text "  [dict get $param Name]: [dict get $param Type]"
                    }
                    if {[dict exists $info Doc]} {
                        lappend text "[dict get $info Doc]"
                    }
                    lappend result [join $text \n]
                }
            }
            interface {
                catch {
                    set info [uplevel 1 [list cffi::rtti interface $name]]
                    set name [dict get $info Name]
                    lappend text "Interface: $name"
                    if {[dict exists $info Super]} {
                        lappend text "  Superclass: [dict get $info Super]"
                    }
                    lappend text "  Methods:"
                    foreach {ifc_name methods} [dict get $info Methods] {
                        set method_text [lsort -dictionary $methods]
                        lappend text [string cat \
                                          "    " \
                                          [join $method_text { }] \
                                          " " \
                                          ($ifc_name)]
                    }
                    if {[dict exists $info Doc]} {
                        lappend text "[dict get $info Doc]"
                    }
                    lappend result [join $text \n]
                }
            }
            struct -
            union {
                catch {
                    set info [uplevel 1 [list cffi::rtti $type $name]]
                    set name [dict get $info Name]
                    lappend text "[string totitle $type]: $name"
                    lappend text "  Fields:"
                    foreach field [dict get $info Fields] {
                        lappend text [string cat \
                                          "    " \
                                          [dict get $field Name] \
                                          ": " \
                                          [dict get $field Type]]
                    }
                    if {[dict exists $info Doc]} {
                        lappend text "[dict get $info Doc]"
                    }
                    lappend result [join $text \n]
                }
            }
            default {
                error "Unknown rtti type \"$type\""
            }
        }
    }
    if {[llength $result] == 0} {
        error "Program element named \"$name\" not found."
    }
    return [join $result \n\n]
}

proc cffi::dump {bin args} {

    array set opts {
        -ascii     false
        -columns   0
        -count     -1
        -endian    native
        -offsets   false
        -radix     hex
        -start     0
        -unit      1
    }

    while {[llength $args]} {
        set args [lassign $args opt]
        set opt [tcl::prefix match -message option [array names opts] $opt]
        switch $opt {
            -ascii -
            -offsets {
                set opts($opt) true
            }
            default {
                if {[llength $args] == 0} {
                    error "Missing value for option \"$opt\""
                }
                set args [lassign $args optval]
                switch $opt {
                    -columns -
                    -count -
                    -start { set opts($opt) [incr optval 0]}
                    -endian {
                        set opts(-endian) [tcl::prefix match \
                                               -message "endian value" \
                                               {little big native} $optval]
                    }
                    -radix {
                        set opts(-radix) [tcl::prefix match \
                                              -message "radix" \
                                              {hex decimal octal} $optval]
                    }
                    -unit {
                        if {$optval ni {1 2 4 8}} {
                            error "Invalid value \"$optval\" for option \"$opt\". Must be 1, 2, 4 or 8."
                        }
                        set opts(-unit) $optval
                    }
                }
            }
        }
    }

    # Figure out native endianness. The binary scans for values take
    # care of endianness for the integer values but the ascii representation
    # needs to be potentially swapped.
    if {$opts(-endian) eq "native"} {
        set opts(-endian) [expr {
                                 $::tcl_platform(byteOrder) eq "bigEndian" ?
                                 "big" : "little"
                             }]
    }
    set asciiswap [expr {$opts(-endian) == "little"}]

    set scanfmt [dict get {
        little1 cu   big1 cu   native1 cu
        little2 su   big2 Su   native2 tu
        little4 iu   big4 Iu   native4 nu
        little8 wu   big8 Wu   native8 mu
    } "$opts(-endian)$opts(-unit)"]

    set asciiscanfmt [string repeat a $opts(-unit)]

    set printfmt [dict get {
        hex1 %02x   decimal1 %3u    octal1 %3o
        hex2 %04x   decimal2 %5u    octal2 %6o
        hex4 %08x   decimal4 %10u   octal4 %11o
        hex8 %016lx decimal8 %20lu  octal8 %22lo
    } "$opts(-radix)$opts(-unit)"]

    set asciiprintfmt [dict get {
        hex1 %2s   decimal1 %3s    octal1 %3s
        hex2 %4s   decimal2 %5s    octal2 %6s
        hex4 %8s   decimal4 %10s   octal4 %11s
        hex8 %16s  decimal8 %20s   octal8 %22s
    } "$opts(-radix)$opts(-unit)"]

    # It is not clear how ascii should be displayed with non hex
    # formats as each letter is supposed to display below its byte.
    if {$opts(-ascii) && $opts(-radix) != "hex" && $opts(-unit) != 1} {
        error "Option \"-ascii\" requires either \"-radix\" to be specified as hex or \"-unit\" to be 1."
    }

    if {$opts(-columns) == 0} {
        # Assumed terminal width 80 minus potential offset prefix
        set maxwidth 80
        if {$opts(-offsets)} {
            incr maxwidth -10; # 32-bit hex offset field prefix
        }
        set unitwidth [dict get {
            hex1 2   decimal1 3   octal1 3
            hex2 4   decimal2 5   octal2 6
            hex4 8   decimal4 10  octal4 11
            hex8 16  decimal8 20  octal8 22
        } "$opts(-radix)$opts(-unit)"]
        incr unitwidth 1; # Separator space.
        set opts(-columns) [/ $maxwidth $unitwidth]
        if {$opts(-columns) == 0} {
            set opts(-columns) 1
        } elseif {$opts(-columns) > 16} {
            set opts(-columns) 16
        }
    }

    set maxlen [string length $bin]
    if {$maxlen % $opts(-unit)} {
        error "Data length is not a multiple of specified unit $opts(-unit)."
    }
    set count [/ $maxlen $opts(-unit)]
    if {$opts(-start) < 0} {
        set opts(-start) 0
    }
    if {$opts(-start) >= $count} {
        return
    }
    set count [- $count $opts(-start)]
    if {$opts(-count) >= 0 && $opts(-count) < $count} {
        set count $opts(-count)
    }

    set byteoffset [* $opts(-start) $opts(-unit)]
    set endoffset [expr {$byteoffset + ($count * $opts(-unit))}]
    set curcol 0
    set lines ""
    if {$opts(-offsets)} {
        set asciihdr [string repeat " " 10]
    } else {
        set asciihdr ""
    }
    while {$byteoffset < $endoffset} {
        if {$curcol == 0} {
            set asciiline ""
            if {$opts(-offsets)} {
                append lines [format %08x $byteoffset] ": "
            }
        } else {
            append lines " "
            append asciiline " "
        }
        if {[binary scan $bin "@$byteoffset$scanfmt" value] == 0} {
            error "Internal error: invalid byte offset calculation."
        }
        set value [format $printfmt $value]
        append lines $value
        if {$opts(-ascii)} {
            # NOTE: this ascii formatting is only written for the condition checked
            # earlier - -radix hex or -unit 1
            set nvars [binary scan $bin "@$byteoffset$asciiscanfmt" a(0) a(1) a(2) a(3) a(4) a(5) a(6) a(7)]
            if {$nvars == 0} {
                error "Internal error: invalid byte offset calculation."
            }
            set ascii ""
            for {set i 0} {$i < $nvars} {incr i} {
                append ascii $a($i)
            }
            if {$asciiswap} {
                set ascii [string reverse $ascii]
            }
            regsub -all {[^\x20-\x7e\n\r\t]} $ascii " " ascii
            set ascii [string map [list \n \\n \r \\r \t \\t] \
                           [join [split $ascii ""] " "]]
            append asciiline [format $asciiprintfmt $ascii]
        }
        incr byteoffset $opts(-unit)
        if {[incr curcol] == $opts(-columns)} {
            append lines \n
            if {$opts(-ascii)} {
                append lines $asciihdr $asciiline \n
            }
            set asciiline ""
            set curcol 0
        }
    }
    if {$opts(-ascii) && [string trim $asciiline] ne ""} {
       append lines \n $asciihdr $asciiline
    }
    return $lines
}
