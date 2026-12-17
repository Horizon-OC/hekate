// Tegra X1 VIC Fetch Control Engine

loc_00:
    fl sleep
    fl ldu $r0 $ififo
    fl sar $r1 $r0 0x8
    fl seteq $p0 $r1 0x20
    fl (not $p0) bra #loc_07
    fl call #sub_a3
    fl bra2 #loc_00
loc_07:
    fl seteq $p0 $r1 0x2
    fl (not $p0) bra #loc_0b
    fl call #sub_9f
    fl bra2 #loc_00
loc_0b:
    fl seteq $p0 $r1 0x8
    fl (not $p0) bra #loc_0f
    fl call #sub_9f
    fl bra2 #loc_00
loc_0f:
    fl mov $r2 0x40
    seteq $p0 $r1 $r2
    fl (not $p0) bra #loc_14
    fl call #sub_c8
    fl bra2 #loc_00
loc_14:
    fl seteq $p0 $r1 0x4
    fl (not $p0) bra #loc_18
    fl call #sub_a6
    fl bra2 #loc_00
loc_18:
    fl seteq $p0 $r1 0x10
    fl (not $p0) bra #loc_1c
    fl call #sub_a6
    fl bra2 #loc_00
loc_1c:
    fl seteq $p0 $r1 0x1
    fl (not $p0) bra #loc_20
    fl call #sub_24
    fl bra2 #loc_00
loc_20:
    fl exp2m1 $r0 0x8
    fl exp2m1 $r1 0x8
    st O[$r0] $r1
    fl bra2 #loc_00
sub_24:
    fl st $memidx $r0
    fl ldu $r1 $ififo
    fl ldu $r2 $ififo
    sub $r1 $r2 $r1
    fl exp2 $r3 0x10
    add $r1 $r1 $r3
    fl ldu $r2 $ififo
    fl ldu $r3 $ififo
    sub $r2 $r3 $r2
    fl add $r2 $r2 0x1
    fl seteq $p0 $r2 0x0
    fl $p0 bra #loc_34
    fl shl $r3 $r1 0x8
    fl sar $r4 $r2 0x1
    add $r4 $r3 $r4
    div $r3 $r4 $r2
loc_34:
    fl exp2m1 $r5 0x1e
    and $r3 $r3 $r5
    fl ldu $r4 $ififo
    fl ldu $r1 $ififo
    fl (not $p0) bra #loc_3e
    fl exp2 $r3 0x18
    fl mov $r4 0x0
    fl mov $r5 0x0
    fl mov $r6 0x0
    fl $p0 bra #loc_68
loc_3e:
    fl exp2m1 $r5 0x4
    and $r5 $r5 $r1
    xor $r1 $r5 $r1
    fl sar $r7 $r0 0x1
    fl exp2m1 $r6 0x4
    and $r7 $r6 $r7
    add $r7 $r1 $r7
    fl seteq $p0 $r2 0x0
    fl $p0 bra #loc_72
    fl exp2 $r5 0x17
    fl exp2m1 $r6 0x6
    fl btest $p0 $r0 0x0
    fl (not $p0) bra #loc_4d
    fl exp2 $r5 0x18
    fl exp2m1 $r6 0x5
loc_4d:
    setgt $p0 $r3 $r5
    fl (not $p0) bra #loc_53
    fl shl $r5 $r5 0x1
    fl sar $r6 $r6 0x1
    fl setlt $p0 $r6 0x1
    fl (not $p0) bra #loc_4d
loc_53:
    fl sar $r6 $r6 0x1
    st O[$r7] $r6
    fl seteq $p0 $r4 0x0
    fl $p0 bra #loc_72
    fl exp2 $r5 0xb
    setlt $p0 $r4 $r5
    fl exp2m1 $r7 0x4
    fl (not $p0) bra #loc_5e
    fl mov $r7 0x0
    fl shl $r4 $r4 0x1
    fl bra2 #loc_60
loc_5e:
    fl exp2 $r5 0xc
    sub $r4 $r4 $r5
loc_60:
    fl mulsrr $r4 $r3 $r4 0x0
    fl sar $r5 $r2 0x1
    add $r4 $r4 $r5
    div $r4 $r4 $r2
    add $r4 $r4 $r5
    div $r4 $r4 $r2
    add $r4 $r4 $r7
    fl sar $r4 $r4 0x4
loc_68:
    fl sar $r3 $r3 0x1
    fl mulsrr $r5 $r4 $r2 0x0
    fl mulsrr $r5 $r5 $r2 0x0
    fl sar $r5 $r5 0x6
    fl st M0[$memidx] $r3
    fl st M1[$memidx] $r4
    fl st M2[$memidx] $r5
    fl st M3[$memidx] $r2
    st O[$r1+0xf] $r0
    fl ret
loc_72:
    fl mov $r4 0x0
    fl bra2 #loc_68
sub_74:
    fl st $memidx $r0
    fl ldu $r0 $ififo
    fl ldu $r1 $ififo
    fl ldu $r2 $ififo
    sub $r0 $r1 $r0
    fl shl $r0 $r0 0x1
    fl add $r0 $r0 0x1
    sub $r7 $r2 $r1
    fl ldu $r4 M3[$memidx]
    sub $r6 $r0 $r4
    fl ldu $r1 M0[$memidx]
    fl mulsrr $r0 $r1 $r0 0x0
    fl exp2 $r3 0x17
    sub $r0 $r0 $r3
    fl shl $r0 $r0 0x2
    fl shl $r1 $r1 0x3
    fl ret
sub_85:
    fl lds $r3 M1[$memidx]
    fl lds $r5 M2[$memidx]
    fl mulsrr $r2 $r5 $r6 0x0
    fl mulsrr $r5 $r3 $r6 0x0
    fl mulsrr $r4 $r5 $r6 0x0
    fl mulsrr $r4 $r4 $r6 0x0
    fl sar $r4 $r4 0x6
    sub $r4 $r4 $r2
    fl sar $r4 $r4 0x1
    add $r0 $r0 $r4
    fl shl $r4 $r3 0x2
    fl shl $r2 $r5 0x1
    add $r2 $r2 $r5
    fl mov $r5 0x6
    fl mulsrr $r3 $r3 $r5 0x0
    add $r2 $r2 $r3
    fl mulsrr $r6 $r2 $r6 0x0
    add $r6 $r6 $r4
    fl sar $r6 $r6 0x6
    fl lds $r5 M2[$memidx]
    sub $r6 $r6 $r5
    add $r1 $r1 $r6
    fl sar $r2 $r2 0x4
    fl sar $r3 $r3 0x4
    fl mov $r5 0x0
    fl ret
sub_9f:
    fl call #sub_74
    fl mulsrr $r1 $r1 $r7 0x0
    add $r1 $r0 $r1
    fl bra2 #loc_b6
sub_a3:
    fl call #sub_74
    fl mov $r5 0x3f
    fl bra2 #loc_ca
sub_a6:
    fl call #sub_74
    fl call #sub_85
    fl mulsrr $r1 $r1 $r7 0x0
    add $r1 $r0 $r1
    fl sub $r6 $r7 0x1
    fl mulsrr $r2 $r2 $r7 0x0
    fl mulsrr $r2 $r2 $r6 0x0
    fl sar $r2 $r2 0x1
    add $r1 $r1 $r2
    fl lds $r3 M1[$memidx]
    fl mulsrr $r3 $r3 $r7 0x0
    fl mulsrr $r3 $r3 $r6 0x0
    fl sub $r6 $r7 0x2
    fl mulsrr $r3 $r3 $r6 0x0
    fl sar $r3 $r3 0x4
    add $r1 $r1 $r3
loc_b6:
    fl ldu $r3 $ififo
    fl ldu $r3 $ififo
    fl exp2m1 $r7 0x10
    and $r7 $r7 $r3
    fl shl $r7 $r7 0xa
    add $r0 $r0 $r7
    add $r1 $r1 $r7
    fl sar $r3 $r3 0x10
    fl shl $r3 $r3 0x2
    fl sar $r0 $r0 0x18
    fl sar $r1 $r1 0x18
    add $r0 $r3 $r0
    add $r1 $r3 $r1
    fl ldu $r7 $ififo
    st O[$r7] $r0
    st O[$r7+0x1] $r1
    st O[$r7+0xf] $r7
    fl ret
sub_c8:
    fl call #sub_74
    fl call #sub_85
loc_ca:
    fl max $r1 $r1 0x0
    fl ldu $r7 $ififo
    fl ldu $r6 $ififo
    fl shl $r6 $r6 0xa
    add $r0 $r0 $r6
    fl mulsrr $r4 $r1 $r7 0x0
    fl sar $r4 $r4 0x2
    fl seteq $p0 $r5 0x3f
    fl (not $p0) bra #loc_db
    fl exp2 $r7 0x1e
    min $r4 $r4 $r7
    fl ldu $r7 $ififo
    st O[$r7] $r0
    st O[$r7+0x1] $r1
    st O[$r7+0x4] $r4
    st O[$r7+0xf] $r7
    fl ret
loc_db:
    fl mulsrr $r5 $r2 $r7 0x0
    fl sar $r5 $r5 0x2
    fl mulsrr $r6 $r3 $r7 0x0
    fl sar $r6 $r6 0x2
    fl exp2 $r7 0x1e
    min $r5 $r5 $r7
    min $r6 $r6 $r7
    not $r7 $r7
    max $r5 $r5 $r7
    max $r6 $r6 $r7
    fl exp2 $r7 0x1e
    min $r4 $r4 $r7
    fl ldu $r7 $ififo
    st O[$r7] $r0
    st O[$r7+0x1] $r1
    st O[$r7+0x2] $r2
    st O[$r7+0x3] $r3
    st O[$r7+0x4] $r4
    st O[$r7+0x5] $r5
    st O[$r7+0x6] $r6
    st O[$r7+0xf] $r7
    fl ret
