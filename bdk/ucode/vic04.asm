// Customized Tegra X1 VIC 4.0 microcode

// ---- entry ----
entry:
    mov $r9 0x4200                           // 0x0000
    iord $r9 I[$r9]                          // 0x0003
    shr b32 $r9 0x1                          // 0x0006
    and $r9 0xff00                           // 0x0009
    mov $sp $r9                              // 0x000d
    lcall #sub_00c2                          // 0x0010
    exit                                     // 0x0014
    ret                                      // 0x0016

// ---- sub_0018 ----
sub_0018:
    sethi $r11 0x0                           // 0x0018
    sethi $r12 0x0                           // 0x001b
.enc 0x89
    mov $r9 0x10                             // 0x001e
    ld b16 $r9 D[$r9+0x20]                   // 0x0022
    mov $xtargets $r9                        // 0x0025
    bra b8 $r13 0x0 ne #loc_004c             // 0x0028
.enc 0x89
    mov $r9 0x8                              // 0x002c
    st b32 D[$r9] $r11                       // 0x0030
    lbra #loc_0043                           // 0x0032
loc_0036:
    xcld $r11 $r10                           // 0x0036
    add b32 $r11 $r11 0x100                  // 0x0039
    add b32 $r10 $r10 0x100                  // 0x003e
loc_0043:
    cmp b32 $r11 $r12                        // 0x0043
    bra b #loc_0036                          // 0x0045
    xcwait                                   // 0x0048
    ret                                      // 0x004a
loc_004c:
.enc 0x89
    mov $r9 0x10                             // 0x004c
    ld b32 $r15 D[$r9+0x18]                  // 0x0050
.enc 0x89
    mov $r9 0x2b00                           // 0x0053
    extr $r9 $r9 0x8:0xf                     // 0x0057
    add b32 $r9 $r9 $r15                     // 0x005a
    mov $xdbase $r9                          // 0x005d
    mov $r9 0x60000                          // 0x0060
    add b32 $r10 $r10 $r9                    // 0x0064
    lbra #loc_0078                           // 0x0067
loc_006b:
    xdld $r11 $r10                           // 0x006b
    add b32 $r11 $r11 0x100                  // 0x006e
    add b32 $r10 $r10 0x100                  // 0x0073
loc_0078:
    cmp b32 $r11 $r12                        // 0x0078
    bra b #loc_006b                          // 0x007a
    xdwait                                   // 0x007d
    ret                                      // 0x007f

// ---- sub_0081 ----
sub_0081:
    mov $r9 0x4400                           // 0x0081
    iord $r9 I[$r9]                          // 0x0084
.enc 0x8f
    mov $r15 0x10                            // 0x0087
    st b32 D[$r15+0x18] $r9                  // 0x008b
    mov $xcbase $r9                          // 0x008e
    mov $r9 0x4600                           // 0x0091
    iord $r9 I[$r9]                          // 0x0094
    extr $r9 $r9 0xc:0xe                     // 0x0097
    shl b32 $r15 $r9 0x8                     // 0x009a
    or $r9 $r15                              // 0x009d
.enc 0x8f
    mov $r15 0x10                            // 0x00a0
    st b16 D[$r15+0x20] $r9                  // 0x00a4
    mov $xtargets $r9                        // 0x00a7
.enc 0x8a
    mov $r10 0x300                           // 0x00aa
.enc 0x8b
    mov $r11 0x600                           // 0x00ae
.enc 0x8c
    mov $r12 0x700                           // 0x00b2
    clear b8 $r13                            // 0x00b6
    lcall #sub_0018                          // 0x00b8
    lcall 0x600                              // 0x00bc
    ret                                      // 0x00c0

// ---- sub_00c2 ----
sub_00c2:
    lcall #sub_0081                          // 0x00c2
.enc 0x8a
    mov $r10 0x300                           // 0x00c6
.enc 0x8b
    mov $r11 0x300                           // 0x00ca
.enc 0x8c
    mov $r12 0x600                           // 0x00ce
    clear b8 $r13                            // 0x00d2
    lcall #sub_0018                          // 0x00d4
    bset $flags ie1                          // 0x00d8
    lcall #sub_024d                          // 0x00db
    clear b32 $r10                           // 0x00df
    ret                                      // 0x00e1
    push $r9                                 // 0x00e3
    push $r10                                // 0x00e5
    push $r11                                // 0x00e7
    push $r12                                // 0x00e9
    push $r13                                // 0x00eb
    push $r14                                // 0x00ed
    push $r15                                // 0x00ef
    mov $r10 $flags                          // 0x00f1
    lcall #sub_0159                          // 0x00f4
    mov $flags $r10                          // 0x00f8
    pop $r15                                 // 0x00fb
    pop $r14                                 // 0x00fd
    pop $r13                                 // 0x00ff
    pop $r12                                 // 0x0101
    pop $r11                                 // 0x0103
    pop $r10                                 // 0x0105
    pop $r9                                  // 0x0107
    iret                                     // 0x0109

// ---- sub_010b ----
sub_010b:
    push $r0                                 // 0x010b
    push $r1                                 // 0x010d
    push $r2                                 // 0x010f
    push $r3                                 // 0x0111
    push $r4                                 // 0x0113
    push $r5                                 // 0x0115
    push $r6                                 // 0x0117
    push $r7                                 // 0x0119
    push $r8                                 // 0x011b
    push $r9                                 // 0x011d
    push $r10                                // 0x011f
    push $r11                                // 0x0121
    push $r12                                // 0x0123
    push $r13                                // 0x0125
    push $r14                                // 0x0127
    push $r15                                // 0x0129
    mov $r15 $flags                          // 0x012b
    push $r15                                // 0x012e
    mov $r15 $tstatus                        // 0x0130
    push $r15                                // 0x0133
    pop $r15                                 // 0x0135
    pop $r15                                 // 0x0137
    add $sp 0x40                             // 0x0139
    xcwait                                   // 0x013c
    xdwait                                   // 0x013e
    exit                                     // 0x0140
    iret                                     // 0x0142
    mov $r15 0x5                             // 0x0144
    mov $r9 0x1000                           // 0x0146
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0149
    mov $r15 0x40                            // 0x014c
    clear b32 $r9                            // 0x014e
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0150
    exit                                     // 0x0153
    ret                                      // 0x0155

// ---- sub_0157 ----
sub_0157:
    ret                                      // 0x0157

// ---- sub_0159 ----
sub_0159:
    mpush $r0                                // 0x0159
    clear b32 $r9                            // 0x015b
    mov b32 $r0 $r10                         // 0x015d
    xbit $r9 $r10 0x18                       // 0x015f
    bra b32 $r9 0x0 e #loc_0180              // 0x0162
    bclr $r0 0x18                            // 0x0166
    mov $r15 0x9                             // 0x0169
    mov $r9 0x1000                           // 0x016b
.enc 0xfa
    iowr I[$r9] $r15                         // 0x016e
    mov $r15 0x40                            // 0x0171
    clear b32 $r9                            // 0x0173
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0175
    lcall #sub_010b                          // 0x0178
    lbra #loc_0217                           // 0x017c
loc_0180:
    mov $r9 0x200                            // 0x0180
    iord $r9 I[$r9]                          // 0x0183
    mov $r15 0x600                           // 0x0186
    iord $r15 I[$r15]                        // 0x0189
    and $r15 $r9                             // 0x018c
    and $r9 $r15 0x4                         // 0x018f
    bra e #loc_01fc                          // 0x0192
.enc 0x8c
    mov $r12 0x38                            // 0x0195
.enc 0x7f
    ld b16 $r9 D[$r12]                       // 0x0199
    cmp b16 $r9 0xc7                         // 0x019b
    bra a #loc_01f0                          // 0x019f
.enc 0x89
    mov $r9 0x36                             // 0x01a2
.enc 0x7f
    ld b16 $r13 D[$r9]                       // 0x01a6
    mov $r15 0x1a00                          // 0x01a8
    sethi $r13 0x0                           // 0x01ab
    iord $r15 I[$r15]                        // 0x01ae
.enc 0x8e
    mov $r14 0x368                           // 0x01b1
    shl b32 $r9 $r13 0x1                     // 0x01b5
    add b32 $r9 $r9 $r14                     // 0x01b8
    st b16 D[$r9] $r15                       // 0x01bb
    mov $r9 0x1900                           // 0x01bd
    iord $r9 I[$r9]                          // 0x01c0
.enc 0x7f
    ld b16 $r14 D[$r12]                      // 0x01c3
.enc 0x8f
    mov $r15 0x48                            // 0x01c5
    st b32 D[$r15+$r13*0x4] $r9              // 0x01c9
    add b32 $r13 $r13 0x1                    // 0x01cc
    add b16 $r14 $r14 0x1                    // 0x01cf
    st b16 D[$r12] $r14                      // 0x01d2
.enc 0xb3 0xde
    bra b32 $r13 0xc8 ne #loc_01db           // 0x01d4
    clear b32 $r13                           // 0x01d9
loc_01db:
.enc 0x89
    mov $r9 0x36                             // 0x01db
    mov $r15 0x1                             // 0x01df
    st b16 D[$r9] $r13                       // 0x01e1
    mov $r9 0x1d00                           // 0x01e3
.enc 0xfa
    iowr I[$r9] $r15                         // 0x01e6
    bclr $r0 0x0                             // 0x01e9
    lbra #loc_0217                           // 0x01ec
loc_01f0:
    mov $r15 0x4                             // 0x01f0
    mov $r9 0x500                            // 0x01f2
.enc 0xfa
    iowr I[$r9] $r15                         // 0x01f5
    lbra #loc_0217                           // 0x01f8
loc_01fc:
    and $r9 $r15 0x300                       // 0x01fc
    bra e #loc_0217                          // 0x0200
    add b32 $r15 $r9 0x200                   // 0x0203
    mov $r9 0x1000                           // 0x0208
.enc 0xfa
    iowr I[$r9] $r15                         // 0x020b
    mov $r15 0x40                            // 0x020e
    clear b32 $r9                            // 0x0210
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0212
    exit                                     // 0x0215
loc_0217:
    mov b32 $r10 $r0                         // 0x0217
    mpop $r0                                 // 0x0219
    ret                                      // 0x021b

// ---- sub_021d ----
sub_021d:
    mpush $r0                                // 0x021d
    lcall #sub_045f                          // 0x021f
.enc 0x80
    mov $r0 0x10                             // 0x0223
.enc 0xbf
    ld b32 $r10 D[$r0]                       // 0x0227
    ld b32 $r11 D[$r0+0x8]                   // 0x0229
    ld b32 $r12 D[$r0+0xc]                   // 0x022c
    clear b8 $r13                            // 0x022f
    lcall #sub_0018                          // 0x0231
    ld b32 $r10 D[$r0+0x4]                   // 0x0235
    ld b32 $r11 D[$r0+0x10]                  // 0x0238
    ld b32 $r12 D[$r0+0x14]                  // 0x023b
    mov $r13 0x1                             // 0x023e
    lcall #sub_0018                          // 0x0240
    ld b32 $r10 D[$r0+0x8]                   // 0x0244
    call $r10                                // 0x0247
    mpop $r0                                 // 0x0249
    ret                                      // 0x024b

// ---- sub_024d ----
sub_024d:
    mpush $r1                                // 0x024d
.enc 0x81
    mov $r1 0x10                             // 0x024f
loc_0253:
    lcall #sub_035b                          // 0x0253
    bra b32 $r10 0x0 e #loc_0277             // 0x0257
    lcall #sub_021d                          // 0x025b
    mov b32 $r0 $r10                         // 0x025f
.enc 0xbf
    ld b32 $r10 D[$r1]                       // 0x0261
.enc 0x8b
    mov $r11 0x300                           // 0x0263
.enc 0x8c
    mov $r12 0x600                           // 0x0267
    clear b8 $r13                            // 0x026b
    lcall #sub_0018                          // 0x026d
    mov b32 $r10 $r0                         // 0x0271
    lcall #sub_033b                          // 0x0273
loc_0277:
    sleep $p0                                // 0x0277
    lbra #loc_0253                           // 0x027a
    mov $r0 0x0                              // 0x027e
    mov $r0 0x0                              // 0x0280
    mov $r0 0x0                              // 0x0282
    mov $r0 0x0                              // 0x0284
    mov $r0 0x0                              // 0x0286
    mov $r0 0x0                              // 0x0288
    mov $r0 0x0                              // 0x028a
    mov $r0 0x0                              // 0x028c
    mov $r0 0x0                              // 0x028e
    mov $r0 0x0                              // 0x0290
    mov $r0 0x0                              // 0x0292
    mov $r0 0x0                              // 0x0294
    mov $r0 0x0                              // 0x0296
    mov $r0 0x0                              // 0x0298
    mov $r0 0x0                              // 0x029a
    mov $r0 0x0                              // 0x029c
    mov $r0 0x0                              // 0x029e
    mov $r0 0x0                              // 0x02a0
    mov $r0 0x0                              // 0x02a2
    mov $r0 0x0                              // 0x02a4
    mov $r0 0x0                              // 0x02a6
    mov $r0 0x0                              // 0x02a8
    mov $r0 0x0                              // 0x02aa
    mov $r0 0x0                              // 0x02ac
    mov $r0 0x0                              // 0x02ae
    mov $r0 0x0                              // 0x02b0
    mov $r0 0x0                              // 0x02b2
    mov $r0 0x0                              // 0x02b4
    mov $r0 0x0                              // 0x02b6
    mov $r0 0x0                              // 0x02b8
    mov $r0 0x0                              // 0x02ba
    mov $r0 0x0                              // 0x02bc
    mov $r0 0x0                              // 0x02be
    mov $r0 0x0                              // 0x02c0
    mov $r0 0x0                              // 0x02c2
    mov $r0 0x0                              // 0x02c4
    mov $r0 0x0                              // 0x02c6
    mov $r0 0x0                              // 0x02c8
    mov $r0 0x0                              // 0x02ca
    mov $r0 0x0                              // 0x02cc
    mov $r0 0x0                              // 0x02ce
    mov $r0 0x0                              // 0x02d0
    mov $r0 0x0                              // 0x02d2
    mov $r0 0x0                              // 0x02d4
    mov $r0 0x0                              // 0x02d6
    mov $r0 0x0                              // 0x02d8
    mov $r0 0x0                              // 0x02da
    mov $r0 0x0                              // 0x02dc
    mov $r0 0x0                              // 0x02de
    mov $r0 0x0                              // 0x02e0
    mov $r0 0x0                              // 0x02e2
    mov $r0 0x0                              // 0x02e4
    mov $r0 0x0                              // 0x02e6
    mov $r0 0x0                              // 0x02e8
    mov $r0 0x0                              // 0x02ea
    mov $r0 0x0                              // 0x02ec
    mov $r0 0x0                              // 0x02ee
    mov $r0 0x0                              // 0x02f0
    mov $r0 0x0                              // 0x02f2
    mov $r0 0x0                              // 0x02f4
    mov $r0 0x0                              // 0x02f6
    mov $r0 0x0                              // 0x02f8
    mov $r0 0x0                              // 0x02fa
    mov $r0 0x0                              // 0x02fc
    mov $r0 0x0                              // 0x02fe

// ---- sub_0300 ----
sub_0300:
    bra b8 $r11 0x0 e #loc_030a              // 0x0300
    mov $r9 0x1000                           // 0x0304
.enc 0xfa
    iowr I[$r9] $r10                         // 0x0307
loc_030a:
    mov $r15 0x40                            // 0x030a
    clear b32 $r9                            // 0x030c
.enc 0xfa
    iowr I[$r9] $r15                         // 0x030e
    mov $r15 0x200                           // 0x0311
loc_0314:
    iord $r9 I[$r15]                         // 0x0314
    and $r9 0x40                             // 0x0317
    bra ne #loc_0314                         // 0x031a
    ret                                      // 0x031d
.enc 0x8a
    mov $r10 0x600                           // 0x031f
.enc 0x8b
    mov $r11 0xc00                           // 0x0323
.enc 0x8c
    mov $r12 0xe00                           // 0x0327
    clear b8 $r13                            // 0x032b
    lcall #sub_0018                          // 0x032d
    mov $r15 0x8                             // 0x0331
    mov $r9 0x400                            // 0x0333
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0336
    ret                                      // 0x0339

// ---- sub_033b ----
sub_033b:
    mpush $r0                                // 0x033b
.enc 0x8b
    mov $r11 0xb00                           // 0x033d
    mov b32 $r0 $r10                         // 0x0341
.enc 0x8c
    mov $r12 0xc00                           // 0x0343
    clear b8 $r13                            // 0x0347
.enc 0x8a
    mov $r10 0x600                           // 0x0349
    lcall #sub_0018                          // 0x034d
    mov b32 $r10 $r0                         // 0x0351
    lcall #sub_0b00                          // 0x0353
    mpop $r0                                 // 0x0357
    ret                                      // 0x0359

// ---- sub_035b ----
sub_035b:
    clear b32 $r9                            // 0x035b
    xbit $r9 $flags $p0                      // 0x035d
    bra b32 $r9 0x0 e #loc_0368              // 0x0360
    clear b32 $r10                           // 0x0364
    ret                                      // 0x0366
loc_0368:
    mov $r15 0x8                             // 0x0368
    mov $r9 0x500                            // 0x036a
.enc 0xfa
    iowr I[$r9] $r15                         // 0x036d
.enc 0x8b
    mov $r11 0x700                           // 0x0370
.enc 0x8c
    mov $r12 0xb00                           // 0x0374
    clear b8 $r13                            // 0x0378
.enc 0x8a
    mov $r10 0x600                           // 0x037a
    lcall #sub_0018                          // 0x037e
    lcall #sub_0700                          // 0x0382
    ret                                      // 0x0386

// ---- sub_0388 ----
sub_0388:
    add $sp -0x8                             // 0x0388
.enc 0x89
    mov $r9 0x8e4                            // 0x038b
    mpush $r1                                // 0x038f
    ld b8 $r9 D[$r9+0xa]                     // 0x0391
    mov b32 $r1 $r10                         // 0x0394
    mov b8 $r0 $r11                          // 0x0396
    bra b8 $r9 0x0 e #loc_0428               // 0x0398
    bra b8 $r12 0x0 e #loc_03a5              // 0x039d
    lcall #sub_0157                          // 0x03a1
loc_03a5:
.enc 0x8f
    mov $r15 0x8e4                           // 0x03a5
    ld b32 $r9 D[$r15+0xc]                   // 0x03a9
    bra b32 $r9 0x7 ne #loc_0417             // 0x03ac
.enc 0xbf
    ld b32 $r15 D[$r15]                      // 0x03b0
    clear b32 $r9                            // 0x03b2
    and $r13 $r15 0xff                       // 0x03b4
    mov $xtargets $r9                        // 0x03b7
.enc 0x89
    mov $r9 0x8e4                            // 0x03ba
    ld b8 $r9 D[$r9+0x8]                     // 0x03be
    shr b32 $r15 0x8                         // 0x03c1
    shl b32 $r9 0x18                         // 0x03c4
    or $r9 $r15                              // 0x03c7
    mov $xdbase $r9                          // 0x03ca
    bra b8 $r0 0x1 ne #loc_03ff              // 0x03cd
    mov $r9 0xb00                            // 0x03d1
    iord $r9 I[$r9]                          // 0x03d4
    mov $r14 $sp                             // 0x03d7
    add b32 $r14 $r14 0xc                    // 0x03da
    st b32 D[$r14] $r9                       // 0x03dd
    mov $r9 0xc00                            // 0x03df
    iord $r9 I[$r9]                          // 0x03e2
    mov $r15 $sp                             // 0x03e5
    add b32 $r15 $r15 0x8                    // 0x03e8
    st b32 D[$r15] $r9                       // 0x03eb
    add b32 $r9 $r13 0x8                     // 0x03ed
    xdst $r9 $r14                            // 0x03f0
    mov $r9 $sp                              // 0x03f3
    add b32 $r15 $r13 0xc                    // 0x03f6
    add b32 $r9 $r9 0x8                      // 0x03f9
    xdst $r15 $r9                            // 0x03fc
loc_03ff:
.enc 0x89
    mov $r9 0x8e8                            // 0x03ff
    xdst $r13 $r9                            // 0x0403
    lcall #sub_0157                          // 0x0406
    clear b32 $r15                           // 0x040a
.enc 0x89
    mov $r9 0x8e4                            // 0x040c
    st b32 D[$r9+0xc] $r15                   // 0x0410
    lbra #loc_0428                           // 0x0413
loc_0417:
    ld b32 $r15 D[$r15+0x4]                  // 0x0417
    mov $r9 0x1100                           // 0x041a
.enc 0xfa
    iowr I[$r9] $r15                         // 0x041d
    mov $r10 0x2                             // 0x0420
    mov $r11 0x1                             // 0x0422
    lcall #sub_0300                          // 0x0424
loc_0428:
.enc 0x8f
    mov $r15 0x8e4                           // 0x0428
    ld b8 $r9 D[$r15+0xb]                    // 0x042c
    bra b8 $r9 0x0 e #loc_044c               // 0x042f
    ld b32 $r9 D[$r15+0x4]                   // 0x0433
    mov $r15 0x1100                          // 0x0436
.enc 0xfa
    iowr I[$r15] $r9                         // 0x0439
    lcall #sub_0157                          // 0x043c
    mov $r10 0x100                           // 0x0440
    mov $r11 0x1                             // 0x0443
    shl b32 $r10 $r1                         // 0x0445
    lcall #sub_0300                          // 0x0448
loc_044c:
.enc 0x8f
    mov $r15 0x8e4                           // 0x044c
    clear b8 $r9                             // 0x0450
    clear b32 $r10                           // 0x0452
    st b8 D[$r15+0xb] $r9                    // 0x0454
    st b8 D[$r15+0xa] $r9                    // 0x0457
.enc 0xfb 0x14
    mpopadd $r1 0x8                          // 0x045a
    ret                                      // 0x045d

// ---- sub_045f ----
sub_045f:
.enc 0x89
    mov $r9 0x4f8                            // 0x045f
    ld b32 $r9 D[$r9+0x20]                   // 0x0463
    bra b32 $r9 0x1 ne #loc_048b             // 0x0466
.enc 0x8f
    mov $r15 0x400                           // 0x046a
.enc 0x89
    mov $r9 0x10                             // 0x046e
    st b32 D[$r9+0x14] $r15                  // 0x0472
.enc 0x8f
    mov $r15 0xe00                           // 0x0475
    st b32 D[$r9+0x8] $r15                   // 0x0479
.enc 0x8f
    mov $r15 0x1100                          // 0x047c
    st b32 D[$r9+0xc] $r15                   // 0x0480
.enc 0x8f
    mov $r15 0x0                             // 0x0483
    lbra #loc_04f6                           // 0x0487
loc_048b:
    bra b32 $r9 0x2 ne #loc_04b0             // 0x048b
.enc 0x8f
    mov $r15 0x400                           // 0x048f
.enc 0x89
    mov $r9 0x10                             // 0x0493
    st b32 D[$r9+0x14] $r15                  // 0x0497
.enc 0x8f
    mov $r15 0xe00                           // 0x049a
    st b32 D[$r9+0x8] $r15                   // 0x049e
.enc 0x8f
    mov $r15 0xe00                           // 0x04a1
    st b32 D[$r9+0xc] $r15                   // 0x04a5
.enc 0x8f
    mov $r15 0x400                           // 0x04a8
    lbra #loc_04f6                           // 0x04ac
loc_04b0:
    bra b32 $r9 0x3 ne #loc_04d5             // 0x04b0
.enc 0x8f
    mov $r15 0x400                           // 0x04b4
.enc 0x89
    mov $r9 0x10                             // 0x04b8
    st b32 D[$r9+0x14] $r15                  // 0x04bc
.enc 0x8f
    mov $r15 0xe00                           // 0x04bf
    st b32 D[$r9+0x8] $r15                   // 0x04c3
.enc 0x8f
    mov $r15 0xe00                           // 0x04c6
    st b32 D[$r9+0xc] $r15                   // 0x04ca
.enc 0x8f
    mov $r15 0x400                           // 0x04cd
    lbra #loc_04f6                           // 0x04d1
loc_04d5:
    bra b32 $r9 0x4 ne #loc_04fb             // 0x04d5
.enc 0x8f
    mov $r15 0x600                           // 0x04d9
.enc 0x89
    mov $r9 0x10                             // 0x04dd
    st b32 D[$r9+0x14] $r15                  // 0x04e1
.enc 0x8f
    mov $r15 0x1100                          // 0x04e4
    st b32 D[$r9+0x8] $r15                   // 0x04e8
.enc 0x8f
    mov $r15 0x1200                          // 0x04eb
    st b32 D[$r9+0xc] $r15                   // 0x04ef
.enc 0x8f
    mov $r15 0x400                           // 0x04f2
loc_04f6:
    st b32 D[$r9+0x10] $r15                  // 0x04f6
    ret                                      // 0x04f9
loc_04fb:
    bra b32 $r9 0x5 ne #loc_051f             // 0x04fb
.enc 0x8f
    mov $r15 0x600                           // 0x04ff
.enc 0x89
    mov $r9 0x10                             // 0x0503
    st b32 D[$r9+0x14] $r15                  // 0x0507
.enc 0x8f
    mov $r15 0xe00                           // 0x050a
    st b32 D[$r9+0x8] $r15                   // 0x050e
.enc 0x8f
    mov $r15 0xe00                           // 0x0511
    st b32 D[$r9+0xc] $r15                   // 0x0515
.enc 0x8f
    mov $r15 0x600                           // 0x0518
    st b32 D[$r9+0x10] $r15                  // 0x051c
loc_051f:
    ret                                      // 0x051f
    mov $r0 0x0                              // 0x0521
    mov $r0 0x0                              // 0x0523
    mov $r0 0x0                              // 0x0525
    mov $r0 0x0                              // 0x0527
    mov $r0 0x0                              // 0x0529
    mov $r0 0x0                              // 0x052b
    mov $r0 0x0                              // 0x052d
    mov $r0 0x0                              // 0x052f
    mov $r0 0x0                              // 0x0531
    mov $r0 0x0                              // 0x0533
    mov $r0 0x0                              // 0x0535
    mov $r0 0x0                              // 0x0537
    mov $r0 0x0                              // 0x0539
    mov $r0 0x0                              // 0x053b
    mov $r0 0x0                              // 0x053d
    mov $r0 0x0                              // 0x053f
    mov $r0 0x0                              // 0x0541
    mov $r0 0x0                              // 0x0543
    mov $r0 0x0                              // 0x0545
    mov $r0 0x0                              // 0x0547
    mov $r0 0x0                              // 0x0549
    mov $r0 0x0                              // 0x054b
    mov $r0 0x0                              // 0x054d
    mov $r0 0x0                              // 0x054f
    mov $r0 0x0                              // 0x0551
    mov $r0 0x0                              // 0x0553
    mov $r0 0x0                              // 0x0555
    mov $r0 0x0                              // 0x0557
    mov $r0 0x0                              // 0x0559
    mov $r0 0x0                              // 0x055b
    mov $r0 0x0                              // 0x055d
    mov $r0 0x0                              // 0x055f
    mov $r0 0x0                              // 0x0561
    mov $r0 0x0                              // 0x0563
    mov $r0 0x0                              // 0x0565
    mov $r0 0x0                              // 0x0567
    mov $r0 0x0                              // 0x0569
    mov $r0 0x0                              // 0x056b
    mov $r0 0x0                              // 0x056d
    mov $r0 0x0                              // 0x056f
    mov $r0 0x0                              // 0x0571
    mov $r0 0x0                              // 0x0573
    mov $r0 0x0                              // 0x0575
    mov $r0 0x0                              // 0x0577
    mov $r0 0x0                              // 0x0579
    mov $r0 0x0                              // 0x057b
    mov $r0 0x0                              // 0x057d
    mov $r0 0x0                              // 0x057f
    mov $r0 0x0                              // 0x0581
    mov $r0 0x0                              // 0x0583
    mov $r0 0x0                              // 0x0585
    mov $r0 0x0                              // 0x0587
    mov $r0 0x0                              // 0x0589
    mov $r0 0x0                              // 0x058b
    mov $r0 0x0                              // 0x058d
    mov $r0 0x0                              // 0x058f
    mov $r0 0x0                              // 0x0591
    mov $r0 0x0                              // 0x0593
    mov $r0 0x0                              // 0x0595
    mov $r0 0x0                              // 0x0597
    mov $r0 0x0                              // 0x0599
    mov $r0 0x0                              // 0x059b
    mov $r0 0x0                              // 0x059d
    mov $r0 0x0                              // 0x059f
    mov $r0 0x0                              // 0x05a1
    mov $r0 0x0                              // 0x05a3
    mov $r0 0x0                              // 0x05a5
    mov $r0 0x0                              // 0x05a7
    mov $r0 0x0                              // 0x05a9
    mov $r0 0x0                              // 0x05ab
    mov $r0 0x0                              // 0x05ad
    mov $r0 0x0                              // 0x05af
    mov $r0 0x0                              // 0x05b1
    mov $r0 0x0                              // 0x05b3
    mov $r0 0x0                              // 0x05b5
    mov $r0 0x0                              // 0x05b7
    mov $r0 0x0                              // 0x05b9
    mov $r0 0x0                              // 0x05bb
    mov $r0 0x0                              // 0x05bd
    mov $r0 0x0                              // 0x05bf
    mov $r0 0x0                              // 0x05c1
    mov $r0 0x0                              // 0x05c3
    mov $r0 0x0                              // 0x05c5
    mov $r0 0x0                              // 0x05c7
    mov $r0 0x0                              // 0x05c9
    mov $r0 0x0                              // 0x05cb
    mov $r0 0x0                              // 0x05cd
    mov $r0 0x0                              // 0x05cf
    mov $r0 0x0                              // 0x05d1
    mov $r0 0x0                              // 0x05d3
    mov $r0 0x0                              // 0x05d5
    mov $r0 0x0                              // 0x05d7
    mov $r0 0x0                              // 0x05d9
    mov $r0 0x0                              // 0x05db
    mov $r0 0x0                              // 0x05dd
    mov $r0 0x0                              // 0x05df
    mov $r0 0x0                              // 0x05e1
    mov $r0 0x0                              // 0x05e3
    mov $r0 0x0                              // 0x05e5
    mov $r0 0x0                              // 0x05e7
    mov $r0 0x0                              // 0x05e9
    mov $r0 0x0                              // 0x05eb
    mov $r0 0x0                              // 0x05ed
    mov $r0 0x0                              // 0x05ef
    mov $r0 0x0                              // 0x05f1
    mov $r0 0x0                              // 0x05f3
    mov $r0 0x0                              // 0x05f5
    mov $r0 0x0                              // 0x05f7
    mov $r0 0x0                              // 0x05f9
    mov $r0 0x0                              // 0x05fb
    mov $r0 0x0                              // 0x05fd
    mov $r0 -0x77                            // 0x05ff
    mov $r12 0x0                             // 0x0601
    mov $r0 -0x71                            // 0x0603
    st b8 D[$r0] $r5                         // 0x0605
    mov $r0 0x4d                             // 0x0607
    mov $r0 0x47                             // 0x0609
    st b32 D[$r9] $r15                       // 0x060b
    iord $r13 I[$r13]                        // 0x060d
.enc 0x8e
    mov $r14 0x10                            // 0x0610
    mov $r9 0x4400                           // 0x0614
    st b32 D[$r14+0x1c] $r13                 // 0x0617
    iord $r9 I[$r9]                          // 0x061a
    st b32 D[$r14+0x18] $r9                  // 0x061d
.enc 0x89
    mov $r9 0x900                            // 0x0620
.enc 0x8c
    mov $r12 0x300                           // 0x0624
    st b32 D[$r14+0x4] $r9                   // 0x0628
    st b32 D[$r14] $r12                      // 0x062b
    mov $r9 0x4600                           // 0x062d
    iord $r9 I[$r9]                          // 0x0630
    extr $r9 $r9 0xc:0xe                     // 0x0633
    shl b16 $r15 $r9 0x8                     // 0x0636
    st b8 D[$r14+0x22] $r9                   // 0x0639
    or $r15 $r9                              // 0x063c
    st b16 D[$r14+0x20] $r15                 // 0x063f
    mov $xtargets $r15                       // 0x0642
    mov $r9 0x4500                           // 0x0645
    iord $r9 I[$r9]                          // 0x0648
    add b32 $r9 $r9 0x100                    // 0x064b
    add b32 $r13 $r13 0x100                  // 0x0650
    lbra #loc_0666                           // 0x0655
loc_0659:
    xcld $r13 $r9                            // 0x0659
    add b32 $r13 $r13 0x100                  // 0x065c
    add b32 $r9 $r9 0x100                    // 0x0661
loc_0666:
    cmp b32 $r13 $r12                        // 0x0666
    bra b #loc_0659                          // 0x0668
.enc 0x89
    mov $r9 0x144                            // 0x066b
    mov $iv0 $r9                             // 0x066f
.enc 0x89
    mov $r9 0xe3                             // 0x0672
    mov $iv1 $r9                             // 0x0676
.enc 0x89
    mov $r9 0xe3                             // 0x0679
    mov $tv $r9                              // 0x067d
    bset $flags $p0                          // 0x0680
    mov $r15 0x38c00f2                       // 0x0683
    mov $r9 0x700                            // 0x0688
.enc 0xfa
    iowr I[$r9] $r15                         // 0x068b
    mov $r15 0xfc0c                          // 0x068e
    mov $r9 0x300                            // 0x0692
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0695
.enc 0x89
    mov $r9 0x0                              // 0x0698
.enc 0xbf
    ld b32 $r15 D[$r9]                       // 0x069c
    mov $r9 0x2000                           // 0x069e
.enc 0xfa
    iowr I[$r9] $r15                         // 0x06a1
    clear b32 $r15                           // 0x06a4
    mov $r9 0xe00                            // 0x06a6
.enc 0xfa
    iowr I[$r9] $r15                         // 0x06a9
    mov $r15 0x38d                           // 0x06ac
    mov $r9 0x400                            // 0x06af
.enc 0xfa
    iowr I[$r9] $r15                         // 0x06b2
    bset $flags ie0                          // 0x06b5
    ret                                      // 0x06b8
    mov $r0 0x0                              // 0x06ba
    mov $r0 0x0                              // 0x06bc
    mov $r0 0x0                              // 0x06be
    mov $r0 0x0                              // 0x06c0
    mov $r0 0x0                              // 0x06c2
    mov $r0 0x0                              // 0x06c4
    mov $r0 0x0                              // 0x06c6
    mov $r0 0x0                              // 0x06c8
    mov $r0 0x0                              // 0x06ca
    mov $r0 0x0                              // 0x06cc
    mov $r0 0x0                              // 0x06ce
    mov $r0 0x0                              // 0x06d0
    mov $r0 0x0                              // 0x06d2
    mov $r0 0x0                              // 0x06d4
    mov $r0 0x0                              // 0x06d6
    mov $r0 0x0                              // 0x06d8
    mov $r0 0x0                              // 0x06da
    mov $r0 0x0                              // 0x06dc
    mov $r0 0x0                              // 0x06de
    mov $r0 0x0                              // 0x06e0
    mov $r0 0x0                              // 0x06e2
    mov $r0 0x0                              // 0x06e4
    mov $r0 0x0                              // 0x06e6
    mov $r0 0x0                              // 0x06e8
    mov $r0 0x0                              // 0x06ea
    mov $r0 0x0                              // 0x06ec
    mov $r0 0x0                              // 0x06ee
    mov $r0 0x0                              // 0x06f0
    mov $r0 0x0                              // 0x06f2
    mov $r0 0x0                              // 0x06f4
    mov $r0 0x0                              // 0x06f6
    mov $r0 0x0                              // 0x06f8
    mov $r0 0x0                              // 0x06fa
    mov $r0 0x0                              // 0x06fc
    mov $r0 0x0                              // 0x06fe

// ---- sub_0700 ----
sub_0700:
    mpush $r8                                // 0x0700
    clear b32 $r1                            // 0x0702
    mov $r6 0xf0000000                       // 0x0704
    mov $r7 0xfffffff                        // 0x0709
    mov $r8 0x40140                          // 0x070e
    mov $r2 0x60200                          // 0x0712
    mov $r3 0x60300                          // 0x0716
    mov $r4 0x60400                          // 0x071a
    mov $r5 0x1                              // 0x071e
loc_0720:
.enc 0x8d
    mov $r13 0x34                            // 0x0720
.enc 0x7f
    ld b16 $r9 D[$r13]                       // 0x0724
.enc 0x8f
    mov $r15 0x48                            // 0x0726
    add b16 $r14 $r9 0x1                     // 0x072a
    sethi $r9 0x0                            // 0x072d
    st b16 D[$r13] $r14                      // 0x0730
    ld b32 $r0 D[$r15+$r9*0x4]               // 0x0732
.enc 0x8f
    mov $r15 0x368                           // 0x0735
    shl b32 $r9 0x1                          // 0x0739
    add b32 $r9 $r9 $r15                     // 0x073c
.enc 0x7f
    ld b16 $r15 D[$r9]                       // 0x073f
.enc 0x73 0xee
    bra b16 $r14 0xc8 ne #loc_074a           // 0x0741
    clear b16 $r9                            // 0x0746
    st b16 D[$r13] $r9                       // 0x0748
loc_074a:
    and $r15 0x7ff                           // 0x074a
    bra b32 $r15 0x50 ne #loc_075d           // 0x074e
    mov $r15 0x20000                         // 0x0752
    mov $r9 0x2200                           // 0x0756
    lbra #loc_098a                           // 0x0759
loc_075d:
.enc 0xb3 0xfe
    bra b32 $r15 0x80 ne #loc_0782           // 0x075d
.enc 0x89
    mov $r9 0xc                              // 0x0762
.enc 0xbf
    ld b32 $r14 D[$r9]                       // 0x0766
.enc 0x89
    mov $r9 0x4f8                            // 0x0768
    st b32 D[$r9+0x20] $r0                   // 0x076c
    mov $r15 -0x10000                        // 0x076f
    ld b32 $r9 D[$r14+0x3c0]                 // 0x0773
    clear b32 $r13                           // 0x0776
    and $r9 $r15                             // 0x0778
    st b32 D[$r14+0x3c0] $r9                 // 0x077b
    lbra #loc_0a13                           // 0x077e
loc_0782:
.enc 0x89
    mov $r9 0x51c                            // 0x0782
.enc 0xb3 0xfb
    bra b32 $r15 0x81 e #loc_0877            // 0x0786
.enc 0xb3 0xfe
    bra b32 $r15 0x90 ne #loc_07a5           // 0x078c
.enc 0x8f
    mov $r15 0x8e4                           // 0x0791
    st b8 D[$r15+0x8] $r0                    // 0x0795
    ld b32 $r9 D[$r15+0xc]                   // 0x0798
    bset $r9 $r5                             // 0x079b
    st b32 D[$r15+0xc] $r9                   // 0x079e
    lbra #loc_0a11                           // 0x07a1
loc_07a5:
.enc 0xb3 0xfe
    bra b32 $r15 0x91 ne #loc_07b9           // 0x07a5
.enc 0x89
    mov $r9 0x8e4                            // 0x07aa
    mov $r14 0x2                             // 0x07ae
    st b32 D[$r9] $r0                        // 0x07b0
    ld b32 $r15 D[$r9+0xc]                   // 0x07b2
    lbra #loc_080e                           // 0x07b5
loc_07b9:
.enc 0xb3 0xfe
    bra b32 $r15 0xc1 ne #loc_07fd           // 0x07b9
    extr $r9 $r0 0x10:0x11                   // 0x07be
.enc 0x8f
    mov $r15 0x8e4                           // 0x07c1
    xbit $r9 $flags z                        // 0x07c5
    st b8 D[$r15+0xa] $r9                    // 0x07c8
    bra b8 $r9 0x0 ne #loc_07e1              // 0x07cb
    mov $r15 0x700                           // 0x07cf
    mov $r9 0x1000                           // 0x07d2
.enc 0xfa
    iowr I[$r9] $r15                         // 0x07d5
    mov $r15 0x80                            // 0x07d8
    clear b32 $r9                            // 0x07db
    lbra #loc_098a                           // 0x07dd
loc_07e1:
    extr $r9 $r0 0x8:0x8                     // 0x07e1
    shr b32 $r12 $r0 0x15                    // 0x07e4
    and $r11 $r0 0x1                         // 0x07e7
    st b8 D[$r15+0xb] $r9                    // 0x07ea
    xor $r12 0x1                             // 0x07ed
    mov $r10 0x1                             // 0x07f0
    and $r12 0x1                             // 0x07f2
    lcall #sub_0388                          // 0x07f5
    lbra #loc_0a11                           // 0x07f9
loc_07fd:
.enc 0xb3 0xfe
    bra b32 $r15 0x92 ne #loc_0818           // 0x07fd
.enc 0x89
    mov $r9 0x8e4                            // 0x0802
    ld b32 $r15 D[$r9+0xc]                   // 0x0806
    st b32 D[$r9+0x4] $r0                    // 0x0809
    clear b32 $r14                           // 0x080c
loc_080e:
    bset $r15 $r14                           // 0x080e
    st b32 D[$r9+0xc] $r15                   // 0x0811
    lbra #loc_0a11                           // 0x0814
loc_0818:
.enc 0xb3 0xfe
    bra b32 $r15 0xc0 ne #loc_086e           // 0x0818
.enc 0x89
    mov $r9 0x51c                            // 0x081d
.enc 0xbf
    ld b32 $r15 D[$r9]                       // 0x0821
.enc 0x89
    mov $r9 0x8f4                            // 0x0823
    and $r14 $r0 0x3                         // 0x0827
    st b32 D[$r9] $r0                        // 0x082a
.enc 0x89
    mov $r9 0x8e4                            // 0x082c
    st b8 D[$r9+0xa] $r14                    // 0x0830
    bra b32 $r15 0x0 e #loc_0843             // 0x0833
    mov $r9 0xd00                            // 0x0837
.enc 0xfa
    iowr I[$r9] $r15                         // 0x083a
    mov $r9 0xe00                            // 0x083d
.enc 0xfa
    iowr I[$r9] $r5                          // 0x0840
loc_0843:
    cmp b8 $r14 0x1                          // 0x0843
    bra be #loc_085c                         // 0x0846
    clear b8 $r15                            // 0x0849
.enc 0x89
    mov $r9 0x8e4                            // 0x084b
    clear b32 $r10                           // 0x084f
    st b8 D[$r9+0xb] $r15                    // 0x0851
    clear b8 $r11                            // 0x0854
    mov $r12 0x1                             // 0x0856
    lcall #sub_0388                          // 0x0858
loc_085c:
    extr $r15 $r0 0x8:0x8                    // 0x085c
.enc 0x89
    mov $r9 0x8e4                            // 0x085f
    mov $r1 0x1                              // 0x0863
    st b8 D[$r9+0xb] $r15                    // 0x0865
    mov b32 $r13 $r1                         // 0x0868
    lbra #loc_0a13                           // 0x086a
loc_086e:
.enc 0xb3 0xfe
    bra b32 $r15 0x93 ne #loc_087d           // 0x086e
.enc 0x89
    mov $r9 0x44                             // 0x0873
loc_0877:
    st b32 D[$r9] $r0                        // 0x0877
    lbra #loc_0a11                           // 0x0879
loc_087d:
.enc 0xb3 0xff
    bra b32 $r15 0x94 ne #loc_097e           // 0x087d
.enc 0x89
    mov $r9 0x44                             // 0x0883
.enc 0xbf
    ld b32 $r14 D[$r9]                       // 0x0887
.enc 0x89
    mov $r9 0x40                             // 0x0889
.enc 0xbf
    ld b32 $r10 D[$r9]                       // 0x088d
    extr $r15 $r0 0x8:0x17                   // 0x088f
.enc 0x89
    mov $r9 0x3c                             // 0x0893
    st b16 D[$r9] $r15                       // 0x0897
    and $r13 $r14 $r7                        // 0x0899
    and $r9 $r14 $r6                         // 0x089c
    and $r12 $r10 $r7                        // 0x089f
    cmp b32 $r9 0x0                          // 0x08a2
    xbit $r9 $flags z                        // 0x08a5
    xor $r9 0x1                              // 0x08a8
    mov b8 $r11 $r9                          // 0x08ab
    cmp b32 $r13 $r12                        // 0x08ad
    bra e #loc_08b8                          // 0x08af
    clear b32 $r9                            // 0x08b2
    lbra #loc_08c9                           // 0x08b4
loc_08b8:
.enc 0x89
    mov $r9 0x3a                             // 0x08b8
.enc 0x7f
    ld b16 $r9 D[$r9]                        // 0x08bc
    cmp b16 $r15 $r9                         // 0x08be
    xbit $r9 $flags z                        // 0x08c0
    xor $r9 0x1                              // 0x08c3
    xor $r9 0x1                              // 0x08c6
loc_08c9:
    mov b8 $r15 $r9                          // 0x08c9
    and $r9 $r0 0x1                          // 0x08cb
    bra e #loc_0930                          // 0x08ce
    cmp b8 $r15 $r11                         // 0x08d1
    bra e #loc_0922                          // 0x08d3
    mov $xdbase $r13                         // 0x08d6
    mov $r9 0x40                             // 0x08d9
    xdld $r9 $r8                             // 0x08db
    mov $r9 0x80                             // 0x08de
    mov $r15 0x50180                         // 0x08e1
    xdld $r9 $r15                            // 0x08e5
    mov $r9 0x100                            // 0x08e8
    xdld $r9 $r2                             // 0x08eb
    mov $r9 0x200                            // 0x08ee
    xdld $r9 $r3                             // 0x08f1
    mov $r9 0x300                            // 0x08f4
    xdld $r9 $r4                             // 0x08f7
    mov $r15 0x60500                         // 0x08fa
    mov $r9 0x400                            // 0x08fe
    xdld $r9 $r15                            // 0x0901
    mov $r15 0x50600                         // 0x0904
    mov $r9 0x500                            // 0x0908
    xdld $r9 $r15                            // 0x090b
.enc 0x8f
    mov $r15 0x3c                            // 0x090e
.enc 0x7f
    ld b16 $r15 D[$r15]                      // 0x0912
.enc 0x89
    mov $r9 0x40                             // 0x0914
    st b32 D[$r9] $r14                       // 0x0918
.enc 0x89
    mov $r9 0x3a                             // 0x091a
    st b16 D[$r9] $r15                       // 0x091e
    xdwait                                   // 0x0920
loc_0922:
    and $r9 $r0 0x2                          // 0x0922
    mov $r10 0x900                           // 0x0925
    bra e #loc_0a11                          // 0x0928
    lbra #loc_0978                           // 0x092c
loc_0930:
    and $r9 $r10 $r6                         // 0x0930
    bra e #loc_0975                          // 0x0933
    cmp b8 $r15 $r11                         // 0x0936
    bra e #loc_0975                          // 0x0938
    mov $xdbase $r12                         // 0x093b
    mov $r9 0x40                             // 0x093e
    xdst $r9 $r8                             // 0x0940
    mov $r9 0x80                             // 0x0943
    mov $r15 0x50180                         // 0x0946
    xdst $r9 $r15                            // 0x094a
    mov $r9 0x100                            // 0x094d
    xdst $r9 $r2                             // 0x0950
    mov $r9 0x200                            // 0x0953
    xdst $r9 $r3                             // 0x0956
    mov $r9 0x300                            // 0x0959
    xdst $r9 $r4                             // 0x095c
    mov $r15 0x60500                         // 0x095f
    mov $r9 0x400                            // 0x0963
    xdst $r9 $r15                            // 0x0966
    mov $r15 0x50600                         // 0x0969
    mov $r9 0x500                            // 0x096d
    xdst $r9 $r15                            // 0x0970
    xdwait                                   // 0x0973
loc_0975:
    mov $r10 0x800                           // 0x0975
loc_0978:
    mov $r11 0x1                             // 0x0978
    lbra #loc_0a0d                           // 0x097a
loc_097e:
    bra b32 $r15 0x445 ne #loc_0991          // 0x097e
    mov $r9 0x2200                           // 0x0983
    mov $r15 0x10000                         // 0x0986
loc_098a:
.enc 0xfa
    iowr I[$r9] $r15                         // 0x098a
    lbra #loc_0a11                           // 0x098d
loc_0991:
    sub b32 $r14 $r15 0x100                  // 0x0991
    cmp b32 $r14 0x4ff                       // 0x0996
    bra a #loc_09d7                          // 0x099a
    and $r9 $r15 0xc0                        // 0x099d
.enc 0xb3 0x9e
    bra b32 $r9 0xc0 ne #loc_09c5            // 0x09a0
    cmp b32 $r15 0x3ff                       // 0x09a5
    bra a #loc_09c5                          // 0x09a9
.enc 0x89
    mov $r9 0xc                              // 0x09ac
.enc 0xbf
    ld b32 $r9 D[$r9]                        // 0x09b0
    shl b32 $r15 0x2                         // 0x09b2
    clear b32 $r13                           // 0x09b5
    add b32 $r9 $r9 $r15                     // 0x09b7
    sub b32 $r9 $r9 0x700                    // 0x09ba
    st b32 D[$r9] $r0                        // 0x09bf
    lbra #loc_0a13                           // 0x09c1
loc_09c5:
.enc 0x89
    mov $r9 0xc                              // 0x09c5
.enc 0xbf
    ld b32 $r15 D[$r9]                       // 0x09c9
    clear b32 $r13                           // 0x09cb
    add b32 $r9 $r14 0x30                    // 0x09cd
    st b32 D[$r15+$r9*0x4] $r0               // 0x09d0
    lbra #loc_0a13                           // 0x09d3
loc_09d7:
    bra b32 $r15 0x0 e #loc_0a11             // 0x09d7
    bra b32 $r15 0x40 e #loc_0a11            // 0x09db
    mov $r14 0x1c00                          // 0x09df
    iord $r14 I[$r14]                        // 0x09e2
.enc 0x89
    mov $r9 0x38                             // 0x09e5
.enc 0x7f
    ld b16 $r9 D[$r9]                        // 0x09e9
    shl b32 $r15 0x16                        // 0x09eb
    or $r15 0x3                              // 0x09ee
    add b16 $r9 $r9 $r14                     // 0x09f1
    sethi $r9 0x0                            // 0x09f4
    shl b32 $r9 0xc                          // 0x09f7
    or $r15 $r9                              // 0x09fa
    mov $r9 0x1000                           // 0x09fd
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0a00
    mov $r9 0x1100                           // 0x0a03
.enc 0xfa
    iowr I[$r9] $r0                          // 0x0a06
    mov $r10 0x3                             // 0x0a09
    clear b8 $r11                            // 0x0a0b
loc_0a0d:
    lcall #sub_0300                          // 0x0a0d
loc_0a11:
    clear b32 $r13                           // 0x0a11
loc_0a13:
    mov $r9 0x11                             // 0x0a13
    bclr $flags $r9                          // 0x0a15
    bclr $flags $r9                          // 0x0a17
.enc 0x8f
    mov $r15 0x38                            // 0x0a19
.enc 0x7f
    ld b16 $r9 D[$r15]                       // 0x0a1d
    sub b16 $r9 $r9 0x1                      // 0x0a1f
    st b16 D[$r15] $r9                       // 0x0a22
    bra ne #loc_0a2c                         // 0x0a24
    bset $flags $p0                          // 0x0a27
    mov $r13 0x1                             // 0x0a2a
loc_0a2c:
    bset $flags ie1                          // 0x0a2c
    bra b32 $r13 0x0 e #loc_0720             // 0x0a2f
    mov $r15 0x4                             // 0x0a34
    mov $r9 0x400                            // 0x0a36
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0a39
    mov b32 $r10 $r1                         // 0x0a3c
    mpop $r8                                 // 0x0a3e
    ret                                      // 0x0a40
    mov $r0 0x0                              // 0x0a42
    mov $r0 0x0                              // 0x0a44
    mov $r0 0x0                              // 0x0a46
    mov $r0 0x0                              // 0x0a48
    mov $r0 0x0                              // 0x0a4a
    mov $r0 0x0                              // 0x0a4c
    mov $r0 0x0                              // 0x0a4e
    mov $r0 0x0                              // 0x0a50
    mov $r0 0x0                              // 0x0a52
    mov $r0 0x0                              // 0x0a54
    mov $r0 0x0                              // 0x0a56
    mov $r0 0x0                              // 0x0a58
    mov $r0 0x0                              // 0x0a5a
    mov $r0 0x0                              // 0x0a5c
    mov $r0 0x0                              // 0x0a5e
    mov $r0 0x0                              // 0x0a60
    mov $r0 0x0                              // 0x0a62
    mov $r0 0x0                              // 0x0a64
    mov $r0 0x0                              // 0x0a66
    mov $r0 0x0                              // 0x0a68
    mov $r0 0x0                              // 0x0a6a
    mov $r0 0x0                              // 0x0a6c
    mov $r0 0x0                              // 0x0a6e
    mov $r0 0x0                              // 0x0a70
    mov $r0 0x0                              // 0x0a72
    mov $r0 0x0                              // 0x0a74
    mov $r0 0x0                              // 0x0a76
    mov $r0 0x0                              // 0x0a78
    mov $r0 0x0                              // 0x0a7a
    mov $r0 0x0                              // 0x0a7c
    mov $r0 0x0                              // 0x0a7e
    mov $r0 0x0                              // 0x0a80
    mov $r0 0x0                              // 0x0a82
    mov $r0 0x0                              // 0x0a84
    mov $r0 0x0                              // 0x0a86
    mov $r0 0x0                              // 0x0a88
    mov $r0 0x0                              // 0x0a8a
    mov $r0 0x0                              // 0x0a8c
    mov $r0 0x0                              // 0x0a8e
    mov $r0 0x0                              // 0x0a90
    mov $r0 0x0                              // 0x0a92
    mov $r0 0x0                              // 0x0a94
    mov $r0 0x0                              // 0x0a96
    mov $r0 0x0                              // 0x0a98
    mov $r0 0x0                              // 0x0a9a
    mov $r0 0x0                              // 0x0a9c
    mov $r0 0x0                              // 0x0a9e
    mov $r0 0x0                              // 0x0aa0
    mov $r0 0x0                              // 0x0aa2
    mov $r0 0x0                              // 0x0aa4
    mov $r0 0x0                              // 0x0aa6
    mov $r0 0x0                              // 0x0aa8
    mov $r0 0x0                              // 0x0aaa
    mov $r0 0x0                              // 0x0aac
    mov $r0 0x0                              // 0x0aae
    mov $r0 0x0                              // 0x0ab0
    mov $r0 0x0                              // 0x0ab2
    mov $r0 0x0                              // 0x0ab4
    mov $r0 0x0                              // 0x0ab6
    mov $r0 0x0                              // 0x0ab8
    mov $r0 0x0                              // 0x0aba
    mov $r0 0x0                              // 0x0abc
    mov $r0 0x0                              // 0x0abe
    mov $r0 0x0                              // 0x0ac0
    mov $r0 0x0                              // 0x0ac2
    mov $r0 0x0                              // 0x0ac4
    mov $r0 0x0                              // 0x0ac6
    mov $r0 0x0                              // 0x0ac8
    mov $r0 0x0                              // 0x0aca
    mov $r0 0x0                              // 0x0acc
    mov $r0 0x0                              // 0x0ace
    mov $r0 0x0                              // 0x0ad0
    mov $r0 0x0                              // 0x0ad2
    mov $r0 0x0                              // 0x0ad4
    mov $r0 0x0                              // 0x0ad6
    mov $r0 0x0                              // 0x0ad8
    mov $r0 0x0                              // 0x0ada
    mov $r0 0x0                              // 0x0adc
    mov $r0 0x0                              // 0x0ade
    mov $r0 0x0                              // 0x0ae0
    mov $r0 0x0                              // 0x0ae2
    mov $r0 0x0                              // 0x0ae4
    mov $r0 0x0                              // 0x0ae6
    mov $r0 0x0                              // 0x0ae8
    mov $r0 0x0                              // 0x0aea
    mov $r0 0x0                              // 0x0aec
    mov $r0 0x0                              // 0x0aee
    mov $r0 0x0                              // 0x0af0
    mov $r0 0x0                              // 0x0af2
    mov $r0 0x0                              // 0x0af4
    mov $r0 0x0                              // 0x0af6
    mov $r0 0x0                              // 0x0af8
    mov $r0 0x0                              // 0x0afa
    mov $r0 0x0                              // 0x0afc
    mov $r0 0x0                              // 0x0afe

// ---- sub_0b00 ----
sub_0b00:
    clear b32 $r15                           // 0x0b00
    mov $r9 0xe00                            // 0x0b02
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0b05
    bra b32 $r10 0x0 e #loc_0b1a             // 0x0b08
    mov $r9 0x1100                           // 0x0b0c
.enc 0xfa
    iowr I[$r9] $r10                         // 0x0b0f
    mov $r10 0x8                             // 0x0b12
    mov $r11 0x1                             // 0x0b14
    lcall #sub_0300                          // 0x0b16
loc_0b1a:
    clear b8 $r11                            // 0x0b1a
    mov $r12 0x1                             // 0x0b1c
    clear b32 $r10                           // 0x0b1e
    lcall #sub_0388                          // 0x0b20
.enc 0x89
    mov $r9 0xe3                             // 0x0b24
    mov $iv1 $r9                             // 0x0b28
.enc 0x89
    mov $r9 0x144                            // 0x0b2b
    mov $iv0 $r9                             // 0x0b2f
    ret                                      // 0x0b32
    mov $r0 0x0                              // 0x0b34
    mov $r0 0x0                              // 0x0b36
    mov $r0 0x0                              // 0x0b38
    mov $r0 0x0                              // 0x0b3a
    mov $r0 0x0                              // 0x0b3c
    mov $r0 0x0                              // 0x0b3e
    mov $r0 0x0                              // 0x0b40
    mov $r0 0x0                              // 0x0b42
    mov $r0 0x0                              // 0x0b44
    mov $r0 0x0                              // 0x0b46
    mov $r0 0x0                              // 0x0b48
    mov $r0 0x0                              // 0x0b4a
    mov $r0 0x0                              // 0x0b4c
    mov $r0 0x0                              // 0x0b4e
    mov $r0 0x0                              // 0x0b50
    mov $r0 0x0                              // 0x0b52
    mov $r0 0x0                              // 0x0b54
    mov $r0 0x0                              // 0x0b56
    mov $r0 0x0                              // 0x0b58
    mov $r0 0x0                              // 0x0b5a
    mov $r0 0x0                              // 0x0b5c
    mov $r0 0x0                              // 0x0b5e
    mov $r0 0x0                              // 0x0b60
    mov $r0 0x0                              // 0x0b62
    mov $r0 0x0                              // 0x0b64
    mov $r0 0x0                              // 0x0b66
    mov $r0 0x0                              // 0x0b68
    mov $r0 0x0                              // 0x0b6a
    mov $r0 0x0                              // 0x0b6c
    mov $r0 0x0                              // 0x0b6e
    mov $r0 0x0                              // 0x0b70
    mov $r0 0x0                              // 0x0b72
    mov $r0 0x0                              // 0x0b74
    mov $r0 0x0                              // 0x0b76
    mov $r0 0x0                              // 0x0b78
    mov $r0 0x0                              // 0x0b7a
    mov $r0 0x0                              // 0x0b7c
    mov $r0 0x0                              // 0x0b7e
    mov $r0 0x0                              // 0x0b80
    mov $r0 0x0                              // 0x0b82
    mov $r0 0x0                              // 0x0b84
    mov $r0 0x0                              // 0x0b86
    mov $r0 0x0                              // 0x0b88
    mov $r0 0x0                              // 0x0b8a
    mov $r0 0x0                              // 0x0b8c
    mov $r0 0x0                              // 0x0b8e
    mov $r0 0x0                              // 0x0b90
    mov $r0 0x0                              // 0x0b92
    mov $r0 0x0                              // 0x0b94
    mov $r0 0x0                              // 0x0b96
    mov $r0 0x0                              // 0x0b98
    mov $r0 0x0                              // 0x0b9a
    mov $r0 0x0                              // 0x0b9c
    mov $r0 0x0                              // 0x0b9e
    mov $r0 0x0                              // 0x0ba0
    mov $r0 0x0                              // 0x0ba2
    mov $r0 0x0                              // 0x0ba4
    mov $r0 0x0                              // 0x0ba6
    mov $r0 0x0                              // 0x0ba8
    mov $r0 0x0                              // 0x0baa
    mov $r0 0x0                              // 0x0bac
    mov $r0 0x0                              // 0x0bae
    mov $r0 0x0                              // 0x0bb0
    mov $r0 0x0                              // 0x0bb2
    mov $r0 0x0                              // 0x0bb4
    mov $r0 0x0                              // 0x0bb6
    mov $r0 0x0                              // 0x0bb8
    mov $r0 0x0                              // 0x0bba
    mov $r0 0x0                              // 0x0bbc
    mov $r0 0x0                              // 0x0bbe
    mov $r0 0x0                              // 0x0bc0
    mov $r0 0x0                              // 0x0bc2
    mov $r0 0x0                              // 0x0bc4
    mov $r0 0x0                              // 0x0bc6
    mov $r0 0x0                              // 0x0bc8
    mov $r0 0x0                              // 0x0bca
    mov $r0 0x0                              // 0x0bcc
    mov $r0 0x0                              // 0x0bce
    mov $r0 0x0                              // 0x0bd0
    mov $r0 0x0                              // 0x0bd2
    mov $r0 0x0                              // 0x0bd4
    mov $r0 0x0                              // 0x0bd6
    mov $r0 0x0                              // 0x0bd8
    mov $r0 0x0                              // 0x0bda
    mov $r0 0x0                              // 0x0bdc
    mov $r0 0x0                              // 0x0bde
    mov $r0 0x0                              // 0x0be0
    mov $r0 0x0                              // 0x0be2
    mov $r0 0x0                              // 0x0be4
    mov $r0 0x0                              // 0x0be6
    mov $r0 0x0                              // 0x0be8
    mov $r0 0x0                              // 0x0bea
    mov $r0 0x0                              // 0x0bec
    mov $r0 0x0                              // 0x0bee
    mov $r0 0x0                              // 0x0bf0
    mov $r0 0x0                              // 0x0bf2
    mov $r0 0x0                              // 0x0bf4
    mov $r0 0x0                              // 0x0bf6
    mov $r0 0x0                              // 0x0bf8
    mov $r0 0x0                              // 0x0bfa
    mov $r0 0x0                              // 0x0bfc
    mov $r0 0x0                              // 0x0bfe

// ---- sub_0c00 ----
sub_0c00:
    add $sp -0x1c                            // 0x0c00
    mov $r9 -0x10                            // 0x0c03
    mov $r14 $sp                             // 0x0c05
    shl b32 $r10 0x4                         // 0x0c08
    add b32 $r14 $r14 0xf                    // 0x0c0b
    add b32 $r10 $r10 0x2                    // 0x0c0e
    and $r14 $r9                             // 0x0c11
    mov $xdbase $r10                         // 0x0c14
    mov $r9 0x20000                          // 0x0c17
    mov $r15 0x80                            // 0x0c1b
    or $r9 $r14 $r9                          // 0x0c1e
    xdld $r15 $r9                            // 0x0c21
    xdwait                                   // 0x0c24
    ld b32 $r15 D[$r14+0x4]                  // 0x0c26
.enc 0xbf
    ld b32 $r9 D[$r14]                       // 0x0c29
    shl b32 $r15 0x18                        // 0x0c2b
    shr b32 $r9 0xc                          // 0x0c2e
    shl b32 $r9 0x4                          // 0x0c31
    add b32 $r9 $r9 $r15                     // 0x0c34
    mov $xdbase $r9                          // 0x0c37
    bra b8 $r11 0x0 e #loc_0c77              // 0x0c3a
    mov $r15 0x60100                         // 0x0c3e
    clear b32 $r9                            // 0x0c42
    xdst $r9 $r15                            // 0x0c44
    mov $r9 0x100                            // 0x0c47
    add b32 $r15 $r15 0x100                  // 0x0c4a
    xdst $r9 $r15                            // 0x0c4f
    mov $r9 0x200                            // 0x0c52
    add b32 $r15 $r15 0x100                  // 0x0c55
    xdst $r9 $r15                            // 0x0c5a
    mov $r9 0x300                            // 0x0c5d
    add b32 $r15 $r15 0x100                  // 0x0c60
    xdst $r9 $r15                            // 0x0c65
    mov $r9 0x400                            // 0x0c68
    add b32 $r15 $r15 0x100                  // 0x0c6b
    xdst $r9 $r15                            // 0x0c70
    lbra #loc_0cac                           // 0x0c73
loc_0c77:
    mov $r15 0x60100                         // 0x0c77
    clear b32 $r9                            // 0x0c7b
    xdld $r9 $r15                            // 0x0c7d
    mov $r9 0x100                            // 0x0c80
    add b32 $r15 $r15 0x100                  // 0x0c83
    xdld $r9 $r15                            // 0x0c88
    mov $r9 0x200                            // 0x0c8b
    add b32 $r15 $r15 0x100                  // 0x0c8e
    xdld $r9 $r15                            // 0x0c93
    mov $r9 0x300                            // 0x0c96
    add b32 $r15 $r15 0x100                  // 0x0c99
    xdld $r9 $r15                            // 0x0c9e
    mov $r9 0x400                            // 0x0ca1
    add b32 $r15 $r15 0x100                  // 0x0ca4
    xdld $r9 $r15                            // 0x0ca9
loc_0cac:
    xdwait                                   // 0x0cac
    add $sp 0x1c                             // 0x0cae
    ret                                      // 0x0cb1
    mpush $r0                                // 0x0cb3
    mov $r9 0x1400                           // 0x0cb5
    iord $r0 I[$r9]                          // 0x0cb8
    mov $r9 0x1500                           // 0x0cbb
    iord $r10 I[$r9]                         // 0x0cbe
    mov $r9 0x7700                           // 0x0cc1
    mov $xtargets $r9                        // 0x0cc4
    mov $r15 0x40000000                      // 0x0cc7
    and $r9 $r0 $r15                         // 0x0ccc
    bra ne #loc_0cdc                         // 0x0ccf
    and $r9 $r10 $r15                        // 0x0cd2
    bra ne #loc_0cfc                         // 0x0cd5
    lbra #loc_0d02                           // 0x0cd8
loc_0cdc:
    mov b32 $r10 $r0                         // 0x0cdc
    mov $r11 0x1                             // 0x0cde
    lcall #sub_0c00                          // 0x0ce0
    lcall #sub_0157                          // 0x0ce4
    mov $r9 0xbfffffff                       // 0x0ce8
    mov $r15 0x1400                          // 0x0ced
    and $r9 $r0 $r9                          // 0x0cf0
.enc 0xfa
    iowr I[$r15] $r9                         // 0x0cf3
    mov $r15 0x1                             // 0x0cf6
    lbra #loc_0d04                           // 0x0cf8
loc_0cfc:
    clear b8 $r11                            // 0x0cfc
    lcall #sub_0c00                          // 0x0cfe
loc_0d02:
    mov $r15 0x2                             // 0x0d02
loc_0d04:
    mov $r9 0x1600                           // 0x0d04
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0d07
    mpop $r0                                 // 0x0d0a
    ret                                      // 0x0d0c
    mov $r0 0x0                              // 0x0d0e
    mov $r0 0x0                              // 0x0d10
    mov $r0 0x0                              // 0x0d12
    mov $r0 0x0                              // 0x0d14
    mov $r0 0x0                              // 0x0d16
    mov $r0 0x0                              // 0x0d18
    mov $r0 0x0                              // 0x0d1a
    mov $r0 0x0                              // 0x0d1c
    mov $r0 0x0                              // 0x0d1e
    mov $r0 0x0                              // 0x0d20
    mov $r0 0x0                              // 0x0d22
    mov $r0 0x0                              // 0x0d24
    mov $r0 0x0                              // 0x0d26
    mov $r0 0x0                              // 0x0d28
    mov $r0 0x0                              // 0x0d2a
    mov $r0 0x0                              // 0x0d2c
    mov $r0 0x0                              // 0x0d2e
    mov $r0 0x0                              // 0x0d30
    mov $r0 0x0                              // 0x0d32
    mov $r0 0x0                              // 0x0d34
    mov $r0 0x0                              // 0x0d36
    mov $r0 0x0                              // 0x0d38
    mov $r0 0x0                              // 0x0d3a
    mov $r0 0x0                              // 0x0d3c
    mov $r0 0x0                              // 0x0d3e
    mov $r0 0x0                              // 0x0d40
    mov $r0 0x0                              // 0x0d42
    mov $r0 0x0                              // 0x0d44
    mov $r0 0x0                              // 0x0d46
    mov $r0 0x0                              // 0x0d48
    mov $r0 0x0                              // 0x0d4a
    mov $r0 0x0                              // 0x0d4c
    mov $r0 0x0                              // 0x0d4e
    mov $r0 0x0                              // 0x0d50
    mov $r0 0x0                              // 0x0d52
    mov $r0 0x0                              // 0x0d54
    mov $r0 0x0                              // 0x0d56
    mov $r0 0x0                              // 0x0d58
    mov $r0 0x0                              // 0x0d5a
    mov $r0 0x0                              // 0x0d5c
    mov $r0 0x0                              // 0x0d5e
    mov $r0 0x0                              // 0x0d60
    mov $r0 0x0                              // 0x0d62
    mov $r0 0x0                              // 0x0d64
    mov $r0 0x0                              // 0x0d66
    mov $r0 0x0                              // 0x0d68
    mov $r0 0x0                              // 0x0d6a
    mov $r0 0x0                              // 0x0d6c
    mov $r0 0x0                              // 0x0d6e
    mov $r0 0x0                              // 0x0d70
    mov $r0 0x0                              // 0x0d72
    mov $r0 0x0                              // 0x0d74
    mov $r0 0x0                              // 0x0d76
    mov $r0 0x0                              // 0x0d78
    mov $r0 0x0                              // 0x0d7a
    mov $r0 0x0                              // 0x0d7c
    mov $r0 0x0                              // 0x0d7e
    mov $r0 0x0                              // 0x0d80
    mov $r0 0x0                              // 0x0d82
    mov $r0 0x0                              // 0x0d84
    mov $r0 0x0                              // 0x0d86
    mov $r0 0x0                              // 0x0d88
    mov $r0 0x0                              // 0x0d8a
    mov $r0 0x0                              // 0x0d8c
    mov $r0 0x0                              // 0x0d8e
    mov $r0 0x0                              // 0x0d90
    mov $r0 0x0                              // 0x0d92
    mov $r0 0x0                              // 0x0d94
    mov $r0 0x0                              // 0x0d96
    mov $r0 0x0                              // 0x0d98
    mov $r0 0x0                              // 0x0d9a
    mov $r0 0x0                              // 0x0d9c
    mov $r0 0x0                              // 0x0d9e
    mov $r0 0x0                              // 0x0da0
    mov $r0 0x0                              // 0x0da2
    mov $r0 0x0                              // 0x0da4
    mov $r0 0x0                              // 0x0da6
    mov $r0 0x0                              // 0x0da8
    mov $r0 0x0                              // 0x0daa
    mov $r0 0x0                              // 0x0dac
    mov $r0 0x0                              // 0x0dae
    mov $r0 0x0                              // 0x0db0
    mov $r0 0x0                              // 0x0db2
    mov $r0 0x0                              // 0x0db4
    mov $r0 0x0                              // 0x0db6
    mov $r0 0x0                              // 0x0db8
    mov $r0 0x0                              // 0x0dba
    mov $r0 0x0                              // 0x0dbc
    mov $r0 0x0                              // 0x0dbe
    mov $r0 0x0                              // 0x0dc0
    mov $r0 0x0                              // 0x0dc2
    mov $r0 0x0                              // 0x0dc4
    mov $r0 0x0                              // 0x0dc6
    mov $r0 0x0                              // 0x0dc8
    mov $r0 0x0                              // 0x0dca
    mov $r0 0x0                              // 0x0dcc
    mov $r0 0x0                              // 0x0dce
    mov $r0 0x0                              // 0x0dd0
    mov $r0 0x0                              // 0x0dd2
    mov $r0 0x0                              // 0x0dd4
    mov $r0 0x0                              // 0x0dd6
    mov $r0 0x0                              // 0x0dd8
    mov $r0 0x0                              // 0x0dda
    mov $r0 0x0                              // 0x0ddc
    mov $r0 0x0                              // 0x0dde
    mov $r0 0x0                              // 0x0de0
    mov $r0 0x0                              // 0x0de2
    mov $r0 0x0                              // 0x0de4
    mov $r0 0x0                              // 0x0de6
    mov $r0 0x0                              // 0x0de8
    mov $r0 0x0                              // 0x0dea
    mov $r0 0x0                              // 0x0dec
    mov $r0 0x0                              // 0x0dee
    mov $r0 0x0                              // 0x0df0
    mov $r0 0x0                              // 0x0df2
    mov $r0 0x0                              // 0x0df4
    mov $r0 0x0                              // 0x0df6
    mov $r0 0x0                              // 0x0df8
    mov $r0 0x0                              // 0x0dfa
    mov $r0 0x0                              // 0x0dfc
    mov $r0 0x0                              // 0x0dfe
    mpush $r0                                // 0x0e00
.enc 0x89
    mov $r9 0xfcd                            // 0x0e02
    mov $iv0 $r9                             // 0x0e06
.enc 0x8f
    mov $r15 0x900                           // 0x0e09
    clear b32 $r14                           // 0x0e0d
    mov $r9 0x1                              // 0x0e0f
    st b32 D[$r15+0x238] $r14                // 0x0e11
    st b32 D[$r15+0x234] $r9                 // 0x0e14
    mov $r9 0x24000                          // 0x0e17
.enc 0xfa
    iowr I[$r9] $r14                         // 0x0e1b
    add b32 $r9 $r9 0x900                    // 0x0e1e
    iord $r9 I[$r9]                          // 0x0e23
    and $r9 0x1                              // 0x0e26
    bra ne #loc_0e3a                         // 0x0e29
    mov $r9 0x1                              // 0x0e2c
    mov $r15 0x1f00                          // 0x0e2e
.enc 0xfa
    iowr I[$r15] $r9                         // 0x0e31
    mov $r9 0x1f00                           // 0x0e34
    iord $r9 I[$r9]                          // 0x0e37
loc_0e3a:
    lcall #sub_10a1                          // 0x0e3a
    lcall #sub_1222                          // 0x0e3e
.enc 0x80
    mov $r0 0x900                            // 0x0e42
    ld b32 $r9 D[$r0+0x238]                  // 0x0e46
    bra b32 $r9 0x0 ne #loc_0e8c             // 0x0e49
    lcall #sub_108d                          // 0x0e4d
    lcall #sub_18cb                          // 0x0e51
    ld b32 $r9 D[$r0+0x238]                  // 0x0e55
    bra b32 $r9 0x0 ne #loc_0e8c             // 0x0e58
    lcall #sub_1079                          // 0x0e5c
    lcall 0x1c00                             // 0x0e60
    ld b32 $r9 D[$r0+0x238]                  // 0x0e64
    bra b32 $r9 0x0 ne #loc_0e8c             // 0x0e67
    lcall #sub_1065                          // 0x0e6b
    lcall 0x2100                             // 0x0e6f
    ld b32 $r9 D[$r0+0x238]                  // 0x0e73
    bra b32 $r9 0x0 ne #loc_0e8c             // 0x0e76
.enc 0x89
    mov $r9 0xa6f                            // 0x0e7a
.enc 0x3f
    ld b8 $r9 D[$r9]                         // 0x0e7e
    bra b8 $r9 0x0 e #loc_0e8c               // 0x0e80
    lcall #sub_1051                          // 0x0e84
    lcall 0x2500                             // 0x0e88
loc_0e8c:
.enc 0x8a
    mov $r10 0x900                           // 0x0e8c
    ld b32 $r9 D[$r10+0x238]                 // 0x0e90
    bra b32 $r9 0x0 e #loc_0eac              // 0x0e93
    ld b16 $r9 D[$r10+0x166]                 // 0x0e97
    bra b16 $r9 0x0 ne #loc_0eb2             // 0x0e9a
    mov $r9 0x1                              // 0x0e9e
    mov $r15 0x1f00                          // 0x0ea0
.enc 0xfa
    iowr I[$r15] $r9                         // 0x0ea3
    mov $r9 0x1f00                           // 0x0ea6
    iord $r9 I[$r9]                          // 0x0ea9
loc_0eac:
    clear b32 $r10                           // 0x0eac
    lbra #loc_0eb5                           // 0x0eae
loc_0eb2:
    ld b32 $r10 D[$r10+0x238]                // 0x0eb2
loc_0eb5:
    clear b32 $r15                           // 0x0eb5
    mov $r9 0x400                            // 0x0eb7
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0eba
    mov $r9 0xa00                            // 0x0ebd
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0ec0
    mov $r15 0xc01                           // 0x0ec3
    mov $r9 0x500                            // 0x0ec6
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0ec9
.enc 0x89
    mov $r9 0x900                            // 0x0ecc
    ld b32 $r9 D[$r9+0x238]                  // 0x0ed0
    mpop $r0                                 // 0x0ed3
    ret                                      // 0x0ed5

// ---- sub_0ed7 ----
sub_0ed7:
    mov $r9 0x200                            // 0x0ed7
    iord $r13 I[$r9]                         // 0x0eda
    mov $r15 0xc01                           // 0x0edd
    mov $r9 0x500                            // 0x0ee0
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0ee3
    and $r9 $r13 0x400                       // 0x0ee6
    bra e #loc_0f6d                          // 0x0eea
    mov $r9 0x10900                          // 0x0eee
    iord $r14 I[$r9]                         // 0x0ef2
.enc 0xfa
    iowr I[$r9] $r14                         // 0x0ef5
    and $r9 $r14 0x1                         // 0x0ef8
    bra e #loc_0f0a                          // 0x0efb
    mov $r15 0xb0b600a0                      // 0x0efe
.enc 0x89
    mov $r9 0x900                            // 0x0f03
    st b32 D[$r9+0x238] $r15                 // 0x0f07
loc_0f0a:
    and $r9 $r14 0x2                         // 0x0f0a
    bra e #loc_0f1c                          // 0x0f0d
    mov $r15 0xb0b600a5                      // 0x0f10
.enc 0x89
    mov $r9 0x900                            // 0x0f15
    st b32 D[$r9+0x238] $r15                 // 0x0f19
loc_0f1c:
    and $r9 $r14 0x4                         // 0x0f1c
    bra e #loc_0f2e                          // 0x0f1f
    mov $r15 0xb0b600a1                      // 0x0f22
.enc 0x89
    mov $r9 0x900                            // 0x0f27
    st b32 D[$r9+0x238] $r15                 // 0x0f2b
loc_0f2e:
    and $r9 $r14 0x8                         // 0x0f2e
    bra e #loc_0f40                          // 0x0f31
    mov $r15 0xb0b600a2                      // 0x0f34
.enc 0x89
    mov $r9 0x900                            // 0x0f39
    st b32 D[$r9+0x238] $r15                 // 0x0f3d
loc_0f40:
    and $r9 $r14 0x10                        // 0x0f40
    bra e #loc_0f52                          // 0x0f43
    mov $r15 0xb0b600a3                      // 0x0f46
.enc 0x89
    mov $r9 0x900                            // 0x0f4b
    st b32 D[$r9+0x238] $r15                 // 0x0f4f
loc_0f52:
    and $r9 $r14 0x20                        // 0x0f52
    bra e #loc_0f64                          // 0x0f55
    mov $r15 0xb0b600a4                      // 0x0f58
.enc 0x89
    mov $r9 0x900                            // 0x0f5d
    st b32 D[$r9+0x238] $r15                 // 0x0f61
loc_0f64:
    mov $r15 0x400                           // 0x0f64
    mov $r9 0x100                            // 0x0f67
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0f6a
loc_0f6d:
    and $r9 $r13 0x800                       // 0x0f6d
    bra e #loc_0f8e                          // 0x0f71
    mov $r15 0x1                             // 0x0f74
.enc 0x89
    mov $r9 0xc00                            // 0x0f76
    st b32 D[$r9] $r15                       // 0x0f7a
    clear b32 $r15                           // 0x0f7c
    mov $r9 0x24600                          // 0x0f7e
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0f82
    mov $r15 0x800                           // 0x0f85
    mov $r9 0x100                            // 0x0f88
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0f8b
loc_0f8e:
    and $r9 $r13 0x1                         // 0x0f8e
    bra e #loc_0fb0                          // 0x0f91
    mov $r15 0xb0b60090                      // 0x0f94
.enc 0x89
    mov $r9 0x900                            // 0x0f99
    st b32 D[$r9+0x238] $r15                 // 0x0f9d
    mov $r15 0x1                             // 0x0fa0
    mov $r9 0x100                            // 0x0fa2
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0fa5
    mov $r15 0x2                             // 0x0fa8
    mov $r9 0x2200                           // 0x0faa
.enc 0xfa
    iowr I[$r9] $r15                         // 0x0fad
loc_0fb0:
.enc 0x89
    mov $r9 0x900                            // 0x0fb0
    ld b16 $r9 D[$r9+0x164]                  // 0x0fb4
    mov $r15 0x400                           // 0x0fb7
    or $r9 0xc00                             // 0x0fba
    sethi $r9 0x0                            // 0x0fbe
.enc 0xfa
    iowr I[$r15] $r9                         // 0x0fc1
    mov $r9 0x10900                          // 0x0fc4
    iord $r9 I[$r9]                          // 0x0fc8
    ret                                      // 0x0fcb
    push $r8                                 // 0x0fcd
    push $r9                                 // 0x0fcf
    push $r10                                // 0x0fd1
    push $r11                                // 0x0fd3
    push $r12                                // 0x0fd5
    push $r13                                // 0x0fd7
    push $r14                                // 0x0fd9
    push $r15                                // 0x0fdb
    mov $r8 $flags                           // 0x0fdd
    lcall #sub_0ed7                          // 0x0fe0
.enc 0x8f
    mov $r15 0xc00                           // 0x0fe4
.enc 0xbf
    ld b32 $r9 D[$r15]                       // 0x0fe8
    bra b32 $r9 0x0 e #loc_0ffc              // 0x0fea
    clear b32 $r9                            // 0x0fee
    st b32 D[$r15] $r9                       // 0x0ff0
    mov $flags $r8                           // 0x0ff2
    bclr $flags $p1                          // 0x0ff5
    lbra #loc_0fff                           // 0x0ff8
loc_0ffc:
    mov $flags $r8                           // 0x0ffc
loc_0fff:
    pop $r15                                 // 0x0fff
    pop $r14                                 // 0x1001
    pop $r13                                 // 0x1003
    pop $r12                                 // 0x1005
    pop $r11                                 // 0x1007
    pop $r10                                 // 0x1009
    pop $r9                                  // 0x100b
    pop $r8                                  // 0x100d
    iret                                     // 0x100f
    ret                                      // 0x1011

// ---- sub_1013 ----
sub_1013:
    shl b32 $r10 0x8                         // 0x1013
    mov $xtargets $r10                       // 0x1016
    mov $xdbase $r11                         // 0x1019
    clear b32 $r9                            // 0x101c
    shl b32 $r12 0x10                        // 0x101e
    or $r13 $r12                             // 0x1021
    xdld $r9 $r13                            // 0x1024
    xdwait                                   // 0x1027
    ret                                      // 0x1029

// ---- sub_102b ----
sub_102b:
    shl b32 $r10 0xc                         // 0x102b
    mov $xtargets $r10                       // 0x102e
    mov $xdbase $r11                         // 0x1031
    shl b32 $r13 0x10                        // 0x1034
    or $r14 $r13                             // 0x1037
    xdst $r12 $r14                           // 0x103a
    xdwait                                   // 0x103d
    ret                                      // 0x103f
    mov $r9 0x1                              // 0x1041
    mov $r15 0x1f00                          // 0x1043
.enc 0xfa
    iowr I[$r15] $r9                         // 0x1046
    mov $r9 0x1f00                           // 0x1049
    iord $r9 I[$r9]                          // 0x104c
    ret                                      // 0x104f

// ---- sub_1051 ----
sub_1051:
.enc 0x8a
    mov $r10 0x600                           // 0x1051
.enc 0x8b
    mov $r11 0x2500                          // 0x1055
.enc 0x8c
    mov $r12 0x2a5c                          // 0x1059
    clear b8 $r13                            // 0x105d
    lcall #sub_0018                          // 0x105f
    ret                                      // 0x1063

// ---- sub_1065 ----
sub_1065:
.enc 0x8a
    mov $r10 0x600                           // 0x1065
.enc 0x8b
    mov $r11 0x2100                          // 0x1069
.enc 0x8c
    mov $r12 0x24f3                          // 0x106d
    clear b8 $r13                            // 0x1071
    lcall #sub_0018                          // 0x1073
    ret                                      // 0x1077

// ---- sub_1079 ----
sub_1079:
.enc 0x8a
    mov $r10 0x600                           // 0x1079
.enc 0x8b
    mov $r11 0x1c00                          // 0x107d
.enc 0x8c
    mov $r12 0x20d7                          // 0x1081
    clear b8 $r13                            // 0x1085
    lcall #sub_0018                          // 0x1087
    ret                                      // 0x108b

// ---- sub_108d ----
sub_108d:
.enc 0x8a
    mov $r10 0x600                           // 0x108d
.enc 0x8b
    mov $r11 0x1800                          // 0x1091
.enc 0x8c
    mov $r12 0x1ba1                          // 0x1095
    clear b8 $r13                            // 0x1099
    lcall #sub_0018                          // 0x109b
    ret                                      // 0x109f

// ---- sub_10a1 ----
sub_10a1:
.enc 0x8a
    mov $r10 0x600                           // 0x10a1
.enc 0x8b
    mov $r11 0x1200                          // 0x10a5
.enc 0x8c
    mov $r12 0x17fe                          // 0x10a9
    clear b8 $r13                            // 0x10ad
    lcall #sub_0018                          // 0x10af
    ret                                      // 0x10b3
    mov $r0 0x0                              // 0x10b5
    mov $r0 0x0                              // 0x10b7
    mov $r0 0x0                              // 0x10b9
    mov $r0 0x0                              // 0x10bb
    mov $r0 0x0                              // 0x10bd
    mov $r0 0x0                              // 0x10bf
    mov $r0 0x0                              // 0x10c1
    mov $r0 0x0                              // 0x10c3
    mov $r0 0x0                              // 0x10c5
    mov $r0 0x0                              // 0x10c7
    mov $r0 0x0                              // 0x10c9
    mov $r0 0x0                              // 0x10cb
    mov $r0 0x0                              // 0x10cd
    mov $r0 0x0                              // 0x10cf
    mov $r0 0x0                              // 0x10d1
    mov $r0 0x0                              // 0x10d3
    mov $r0 0x0                              // 0x10d5
    mov $r0 0x0                              // 0x10d7
    mov $r0 0x0                              // 0x10d9
    mov $r0 0x0                              // 0x10db
    mov $r0 0x0                              // 0x10dd
    mov $r0 0x0                              // 0x10df
    mov $r0 0x0                              // 0x10e1
    mov $r0 0x0                              // 0x10e3
    mov $r0 0x0                              // 0x10e5
    mov $r0 0x0                              // 0x10e7
    mov $r0 0x0                              // 0x10e9
    mov $r0 0x0                              // 0x10eb
    mov $r0 0x0                              // 0x10ed
    mov $r0 0x0                              // 0x10ef
    mov $r0 0x0                              // 0x10f1
    mov $r0 0x0                              // 0x10f3
    mov $r0 0x0                              // 0x10f5
    mov $r0 0x0                              // 0x10f7
    mov $r0 0x0                              // 0x10f9
    mov $r0 0x0                              // 0x10fb
    mov $r0 0x0                              // 0x10fd
    mov $r0 -0x77                            // 0x10ff
    mov $r12 0x0                             // 0x1101
    mov $r0 -0x41                            // 0x1103
    .b8 0x9f 0x89 0x08                       // 0x1105
    mov $r9 0x0                              // 0x1108
    mpush $r1                                // 0x110a
.enc 0x80
    mov $r0 0x900                            // 0x110c
    ld b32 $r14 D[$r15+0xd4]                 // 0x1110
.enc 0x8c
    mov $r12 0xa00                           // 0x1113
    ld b32 $r11 D[$r15+0x18]                 // 0x1117
.enc 0x81
    mov $r1 0x904                            // 0x111a
    st b32 D[$r9] $r14                       // 0x111e
    mov $r9 0xacce55ed                       // 0x1120
    ld b32 $r14 D[$r15+0x4]                  // 0x1125
    st b32 D[$r0] $r9                        // 0x1128
    mov $r9 0x60000                          // 0x112a
    or $r13 $r12 $r9                         // 0x112e
.enc 0x89
    mov $r9 0x90c                            // 0x1131
    st b32 D[$r9] $r13                       // 0x1135
.enc 0x89
    mov $r9 0x910                            // 0x1137
    mov $r10 0xaffec7ed                      // 0x113b
    st b32 D[$r9] $r12                       // 0x1140
    mov $r15 0x7e1eca57                      // 0x1142
.enc 0x89
    mov $r9 0x4                              // 0x1147
    st b32 D[$r1] $r10                       // 0x114b
    st b32 D[$r9] $r15                       // 0x114d
    bra b32 $r14 0x7 ne #loc_115e            // 0x114f
    mov $r9 0xde7ec7ed                       // 0x1153
    st b32 D[$r0] $r9                        // 0x1158
    lbra #loc_11c1                           // 0x115a
loc_115e:
    bra b32 $r14 0x8 ne #loc_1174            // 0x115e
    mov $r9 0x300                            // 0x1162
    mov $xtargets $r9                        // 0x1165
    mov $xdbase $r11                         // 0x1168
    clear b32 $r9                            // 0x116b
    xdld $r9 $r13                            // 0x116d
    lbra #loc_118d                           // 0x1170
loc_1174:
    bra b32 $r14 0x9 ne #loc_1193            // 0x1174
    mov $r9 0x3000                           // 0x1178
    mov $xtargets $r9                        // 0x117b
    mov $xdbase $r11                         // 0x117e
    mov $r9 0xaffec7ed                       // 0x1181
    st b32 D[$r12] $r9                       // 0x1186
    clear b32 $r9                            // 0x1188
    xdst $r9 $r13                            // 0x118a
loc_118d:
    xdwait                                   // 0x118d
    lbra #loc_11b4                           // 0x118f
loc_1193:
    bra b32 $r14 0xb ne #loc_119d            // 0x1193
    trap 0x3                                 // 0x1197
    lbra #loc_11b4                           // 0x1199
loc_119d:
    bra b32 $r14 0xc ne #loc_11ad            // 0x119d
    clear b32 $r15                           // 0x11a1
    mov $r9 0xa00                            // 0x11a3
.enc 0xfa
    iowr I[$r9] $r15                         // 0x11a6
loc_11a9:
    lbra #loc_11a9                           // 0x11a9
loc_11ad:
    mov $r9 0xc001d00d                       // 0x11ad
    st b32 D[$r1] $r9                        // 0x11b2
loc_11b4:
    mov $r15 0xde7ec7ed                      // 0x11b4
.enc 0x89
    mov $r9 0x900                            // 0x11b9
    clear b32 $r10                           // 0x11bd
    st b32 D[$r9] $r15                       // 0x11bf
loc_11c1:
    mpop $r1                                 // 0x11c1
    ret                                      // 0x11c3
    mov $r0 0x0                              // 0x11c5
    mov $r0 0x0                              // 0x11c7
    mov $r0 0x0                              // 0x11c9
    mov $r0 0x0                              // 0x11cb
    mov $r0 0x0                              // 0x11cd
    mov $r0 0x0                              // 0x11cf
    mov $r0 0x0                              // 0x11d1
    mov $r0 0x0                              // 0x11d3
    mov $r0 0x0                              // 0x11d5
    mov $r0 0x0                              // 0x11d7
    mov $r0 0x0                              // 0x11d9
    mov $r0 0x0                              // 0x11db
    mov $r0 0x0                              // 0x11dd
    mov $r0 0x0                              // 0x11df
    mov $r0 0x0                              // 0x11e1
    mov $r0 0x0                              // 0x11e3
    mov $r0 0x0                              // 0x11e5
    mov $r0 0x0                              // 0x11e7
    mov $r0 0x0                              // 0x11e9
    mov $r0 0x0                              // 0x11eb
    mov $r0 0x0                              // 0x11ed
    mov $r0 0x0                              // 0x11ef
    mov $r0 0x0                              // 0x11f1
    mov $r0 0x0                              // 0x11f3
    mov $r0 0x0                              // 0x11f5
    mov $r0 0x0                              // 0x11f7
    mov $r0 0x0                              // 0x11f9
    mov $r0 0x0                              // 0x11fb
    mov $r0 0x0                              // 0x11fd
    mov $r0 -0x77                            // 0x11ff
    cmpu b8 $r0 $r11                         // 0x1201
    mov $r0 -0x72                            // 0x1203
    mov $r0 0x9                              // 0x1205
    mov $r0 -0x43                            // 0x1207
    .b8 0xf4 0x0c 0x08                       // 0x1209  intended: bra a 0x1211
.enc 0x8d
    mov $r13 0xb2c                           // 0x120c
loc_1210:
    st b8 D[$r9] $r15                        // 0x1210
    st b32 D[$r14+0x230] $r15                // 0x1212
    st b16 D[$r14+0x168] $r12                // 0x1215
    add b32 $r9 $r9 0x1                      // 0x1218
    cmp b32 $r9 $r13                         // 0x121b
    bra ne #loc_1210                         // 0x121d
    ret                                      // 0x1220

// ---- sub_1222 ----
sub_1222:
    mov $r15 0x2                             // 0x1222
.enc 0x89
    mov $r9 0x900                            // 0x1224
    st b32 D[$r9+0x234] $r15                 // 0x1228
    mov $r15 0x19324457                      // 0x122b
.enc 0x89
    mov $r9 0x4                              // 0x1230
    mpush $r3                                // 0x1234
    st b32 D[$r9] $r15                       // 0x1236
    mov $r15 0x1                             // 0x1238
    mov $r9 0x2300                           // 0x123a
.enc 0xfa
    iowr I[$r9] $r15                         // 0x123d
    mov $r9 0x2200                           // 0x1240
.enc 0xfa
    iowr I[$r9] $r15                         // 0x1243
    lcall 0x1200                             // 0x1246
.enc 0x89
    mov $r9 0xc                              // 0x124a
.enc 0xbf
    ld b32 $r9 D[$r9]                        // 0x124e
.enc 0x8f
    mov $r15 0x900                           // 0x1250
    ld b32 $r12 D[$r9+0x4]                   // 0x1254
    ld b32 $r14 D[$r9+0x18]                  // 0x1257
    st b32 D[$r15+0x100] $r12                // 0x125a
    ld b32 $r12 D[$r9+0x40]                  // 0x125d
    st b32 D[$r15+0x104] $r14                // 0x1260
    ld b32 $r14 D[$r9+0x44]                  // 0x1263
    st b32 D[$r15+0x108] $r12                // 0x1266
    ld b32 $r12 D[$r9+0x48]                  // 0x1269
    st b32 D[$r15+0x10c] $r14                // 0x126c
    ld b32 $r14 D[$r9+0x4c]                  // 0x126f
    st b32 D[$r15+0x110] $r12                // 0x1272
    ld b32 $r12 D[$r9+0x50]                  // 0x1275
    st b32 D[$r15+0x114] $r14                // 0x1278
    ld b32 $r14 D[$r9+0x54]                  // 0x127b
    st b32 D[$r15+0x118] $r12                // 0x127e
    ld b32 $r12 D[$r9+0x58]                  // 0x1281
    st b32 D[$r15+0x11c] $r14                // 0x1284
    ld b32 $r14 D[$r9+0x5c]                  // 0x1287
    st b32 D[$r15+0x120] $r12                // 0x128a
    ld b32 $r12 D[$r9+0x1c]                  // 0x128d
    st b32 D[$r15+0x124] $r14                // 0x1290
    ld b32 $r14 D[$r9+0x8]                   // 0x1293
    st b32 D[$r15+0x128] $r12                // 0x1296
    ld b32 $r12 D[$r9+0xc]                   // 0x1299
    st b32 D[$r15+0x12c] $r14                // 0x129c
    ld b32 $r14 D[$r9+0x10]                  // 0x129f
    st b32 D[$r15+0x138] $r12                // 0x12a2
    ld b32 $r12 D[$r9+0x2c]                  // 0x12a5
    st b32 D[$r15+0x130] $r14                // 0x12a8
    ld b32 $r14 D[$r9+0x80]                  // 0x12ab
    st b32 D[$r15+0x134] $r12                // 0x12ae
    ld b32 $r12 D[$r9+0x84]                  // 0x12b1
    st b32 D[$r15+0x13c] $r14                // 0x12b4
    st b32 D[$r15+0x140] $r12                // 0x12b7
    ld b32 $r12 D[$r9+0x88]                  // 0x12ba
    ld b32 $r14 D[$r9+0x4]                   // 0x12bd
    ld b32 $r13 D[$r9+0x18]                  // 0x12c0
    st b32 D[$r15+0x144] $r12                // 0x12c3
    ld b32 $r12 D[$r9+0x8c]                  // 0x12c6
    st b32 D[$r15+0x148] $r12                // 0x12c9
    ld b32 $r12 D[$r9+0x90]                  // 0x12cc
    st b32 D[$r15+0x14c] $r12                // 0x12cf
    ld b32 $r12 D[$r9+0x94]                  // 0x12d2
    st b32 D[$r15+0x150] $r12                // 0x12d5
    ld b32 $r12 D[$r9+0x98]                  // 0x12d8
    st b32 D[$r15+0x154] $r12                // 0x12db
    ld b32 $r12 D[$r9+0x9c]                  // 0x12de
    st b32 D[$r15+0x158] $r12                // 0x12e1
    ld b32 $r12 D[$r9+0x30]                  // 0x12e4
    ld b32 $r9 D[$r9+0x34]                   // 0x12e7
    st b32 D[$r15+0x15c] $r12                // 0x12ea
    st b32 D[$r15+0x160] $r9                 // 0x12ed
    shr b32 $r9 $r14 0x10                    // 0x12f0
    st b16 D[$r15+0x16a] $r9                 // 0x12f3
    and $r9 $r14 0x1                         // 0x12f6
    st b16 D[$r15+0x164] $r9                 // 0x12f9
    extr $r9 $r14 0x4:0x4                    // 0x12fc
    st b16 D[$r15+0x166] $r9                 // 0x12ff
.enc 0x89
    mov $r9 0xa6c                            // 0x1302
    extr $r14 $r14 0x8:0x8                   // 0x1306
    st b32 D[$r15+0x22c] $r14                // 0x1309
    and $r15 $r13 0xf                        // 0x130c
    st b8 D[$r9] $r15                        // 0x130f
.enc 0x89
    mov $r9 0xa6d                            // 0x1311
    extr $r12 $r13 0xc:0xf                   // 0x1315
    extr $r13 $r13 0x10:0x13                 // 0x1318
    st b8 D[$r9] $r13                        // 0x131b
.enc 0x89
    mov $r9 0xa6e                            // 0x131d
    clear b32 $r15                           // 0x1321
    st b8 D[$r9] $r12                        // 0x1323
    mov $r14 0x300                           // 0x1325
.enc 0x89
    mov $r9 0xc00                            // 0x1328
    st b32 D[$r9] $r15                       // 0x132c
    iord $r9 I[$r14]                         // 0x132e
    mov $r15 -0x801                          // 0x1331
    and $r9 $r15                             // 0x1334
.enc 0xfa
    iowr I[$r14] $r9                         // 0x1337
.enc 0x89
    mov $r9 0x900                            // 0x133a
    ld b16 $r14 D[$r9+0x164]                 // 0x133e
    mov $r15 0x400                           // 0x1341
    or $r9 $r14 0xc00                        // 0x1344
    sethi $r9 0x0                            // 0x1348
.enc 0xfa
    iowr I[$r15] $r9                         // 0x134b
    mov $r9 0x800                            // 0x134e
    shl b32 $r15 $r14 0x1b                   // 0x1351
.enc 0xfa
    iowr I[$r9] $r15                         // 0x1354
    mov $r9 0x900                            // 0x1357
.enc 0xfa
    iowr I[$r9] $r15                         // 0x135a
    mov $r9 0xa00                            // 0x135d
    sethi $r14 0x0                           // 0x1360
.enc 0xfa
    iowr I[$r9] $r14                         // 0x1363
    mov $r15 0x3f                            // 0x1366
    mov $r9 0x10800                          // 0x1368
.enc 0xfa
    iowr I[$r9] $r15                         // 0x136c
.enc 0x8f
    mov $r15 0x900                           // 0x136f
    ld b16 $r9 D[$r15+0x16a]                 // 0x1373
    bra b16 $r9 0x61 e #loc_1382             // 0x1376
    mov $r9 0xb0b60060                       // 0x137a
    st b32 D[$r15+0x238] $r9                 // 0x137f
loc_1382:
.enc 0x8f
    mov $r15 0x900                           // 0x1382
    ld b32 $r9 D[$r15+0x104]                 // 0x1386
    extr $r9 $r9 0x4:0x7                     // 0x1389
    cmp b32 $r9 0x5                          // 0x138c
    bra be #loc_139a                         // 0x138f
    mov $r9 0xb0b60051                       // 0x1392
    st b32 D[$r15+0x238] $r9                 // 0x1397
loc_139a:
.enc 0x89
    mov $r9 0xa6c                            // 0x139a
.enc 0x3f
    ld b8 $r9 D[$r9]                         // 0x139e
    cmp b8 $r9 0x5                           // 0x13a0
    bra be #loc_13b2                         // 0x13a3
    mov $r15 0xb0b60050                      // 0x13a6
.enc 0x89
    mov $r9 0x900                            // 0x13ab
    st b32 D[$r9+0x238] $r15                 // 0x13af
loc_13b2:
.enc 0x8f
    mov $r15 0x900                           // 0x13b2
    ld b32 $r9 D[$r15+0x238]                 // 0x13b6
    bra b32 $r9 0x0 e #loc_13c4              // 0x13b9
    ld b32 $r9 D[$r15+0x238]                 // 0x13bd
    lbra #loc_17fa                           // 0x13c0
loc_13c4:
    ld b32 $r15 D[$r15+0x104]                // 0x13c4
    mov $r9 0x14b00                          // 0x13c7
.enc 0xfa
    iowr I[$r9] $r15                         // 0x13cb
.enc 0x89
    mov $r9 0xa6d                            // 0x13ce
.enc 0x3f
    ld b8 $r9 D[$r9]                         // 0x13d2
    mov $r15 0x20200                         // 0x13d4
    and $r9 0xff                             // 0x13d8
.enc 0xfa
    iowr I[$r15] $r9                         // 0x13db
.enc 0x89
    mov $r9 0xa6e                            // 0x13de
.enc 0x3f
    ld b8 $r9 D[$r9]                         // 0x13e2
    add b32 $r15 $r15 0x2500                 // 0x13e4
    and $r9 0xff                             // 0x13e9
.enc 0xfa
    iowr I[$r15] $r9                         // 0x13ec
.enc 0x89
    mov $r9 0x900                            // 0x13ef
    ld b32 $r15 D[$r9+0x12c]                 // 0x13f3
    mov $r9 0x14000                          // 0x13f6
.enc 0xfa
    iowr I[$r9] $r15                         // 0x13fa
.enc 0x89
    mov $r9 0x900                            // 0x13fd
    ld b16 $r9 D[$r9+0x16a]                  // 0x1401
    mov $r15 0x14100                         // 0x1404
    sethi $r9 0x0                            // 0x1408
.enc 0xfa
    iowr I[$r15] $r9                         // 0x140b
.enc 0x89
    mov $r9 0x900                            // 0x140e
    ld b32 $r15 D[$r9+0x138]                 // 0x1412
    mov $r9 0x14f00                          // 0x1415
.enc 0xfa
    iowr I[$r9] $r15                         // 0x1419
.enc 0x89
    mov $r9 0x900                            // 0x141c
    ld b32 $r1 D[$r9+0x128]                  // 0x1420
.enc 0x89
    mov $r9 0xa6c                            // 0x1423
.enc 0x3f
    ld b8 $r9 D[$r9]                         // 0x1427
    mov b32 $r12 $r1                         // 0x1429
    and $r9 0xff                             // 0x142b
    shl b32 $r9 0x8                          // 0x142e
    mov $xtargets $r9                        // 0x1431
.enc 0x89
    mov $r9 0x900                            // 0x1434
    ld b32 $r9 D[$r9+0x134]                  // 0x1438
    mov $xdbase $r9                          // 0x143b
.enc 0x82
    mov $r2 0x900                            // 0x143e
    mov $r9 0x60000                          // 0x1442
    clear b32 $r11                           // 0x1446
    or $r3 $r2 $r9                           // 0x1448
    clear b32 $r15                           // 0x144b
    mov $r0 0x11200                          // 0x144d
    mov $r10 0x11300                         // 0x1451
    lbra #loc_14aa                           // 0x1455
loc_1459:
    xdld $r11 $r3                            // 0x1459
    xdwait                                   // 0x145c
.enc 0x8e
    mov $r14 0x900                           // 0x145e
    clear b32 $r13                           // 0x1462
    lbra #loc_148c                           // 0x1464
loc_1468:
.enc 0xfa
    iowr I[$r0] $r15                         // 0x1468
.enc 0xbf
    ld b32 $r9 D[$r14]                       // 0x146b
.enc 0xfa
    iowr I[$r10] $r9                         // 0x146d
    add b32 $r9 $r15 0x4                     // 0x1470
.enc 0xfa
    iowr I[$r0] $r9                          // 0x1473
    add b32 $r13 $r13 0x2                    // 0x1476
    ld b32 $r9 D[$r14+0x4]                   // 0x1479
.enc 0xfa
    iowr I[$r10] $r9                         // 0x147c
    sub b32 $r12 $r12 0x8                    // 0x147f
    add b32 $r15 $r15 0x8                    // 0x1482
    add b32 $r14 $r14 0x8                    // 0x1485
    bra b32 $r13 0x40 e #loc_14a5            // 0x1488
loc_148c:
    cmp b32 $r12 0x4                         // 0x148c
    bra g #loc_1468                          // 0x148f
    lbra #loc_17ef                           // 0x1492
loc_1496:
.enc 0xfa
    iowr I[$r0] $r15                         // 0x1496
    ld b32 $r9 D[$r2+$r13*0x4]               // 0x1499
.enc 0xfa
    iowr I[$r10] $r9                         // 0x149c
    sub b32 $r12 $r12 0x4                    // 0x149f
    add b32 $r15 $r15 0x4                    // 0x14a2
loc_14a5:
    add b32 $r11 $r11 0x100                  // 0x14a5
loc_14aa:
    cmp b32 $r11 $r1                         // 0x14aa
    bra b #loc_1459                          // 0x14ac
    mov $r15 0x1                             // 0x14af
    mov $r9 0x11000                          // 0x14b1
.enc 0xfa
    iowr I[$r9] $r15                         // 0x14b5
    mov $r13 0x1300                          // 0x14b8
.enc 0x8f
    mov $r15 0x900                           // 0x14bb
    mov $r14 0x7                             // 0x14bf
loc_14c1:
    iord $r9 I[$r13]                         // 0x14c1
    st b32 D[$r15+0x234] $r14                // 0x14c4
    and $r9 0x21                             // 0x14c7
    bra b32 $r9 0x1 ne #loc_14ec             // 0x14ca
loc_14ce:
.enc 0x8f
    mov $r15 0xa70                           // 0x14ce
    clear b32 $r14                           // 0x14d2
.enc 0x81
    mov $r1 0x900                            // 0x14d4
    mov $r0 0x10b00                          // 0x14d8
    mov $r10 0x10b04                         // 0x14dc
    mov $r11 0x10b08                         // 0x14e0
    mov $r12 0x10b0c                         // 0x14e4
    lbra #loc_1511                           // 0x14e8
loc_14ec:
    ld b32 $r9 D[$r15+0x238]                 // 0x14ec
    bra b32 $r9 0x0 e #loc_14c1              // 0x14ef
    lbra #loc_14ce                           // 0x14f3
loc_14f7:
.enc 0xfa
    iowr I[$r0] $r14                         // 0x14f7
    iord $r9 I[$r10]                         // 0x14fa
    st b32 D[$r15] $r9                       // 0x14fd
    iord $r9 I[$r11]                         // 0x14ff
    st b32 D[$r15+0x20] $r9                  // 0x1502
    iord $r9 I[$r12]                         // 0x1505
    st b32 D[$r15+0x40] $r9                  // 0x1508
    add b32 $r14 $r14 0x1                    // 0x150b
    add b32 $r15 $r15 0x4                    // 0x150e
loc_1511:
    ld b16 $r9 D[$r1+0x168]                  // 0x1511
.enc 0x8d
    mov $r13 0x900                           // 0x1514
    sethi $r9 0x0                            // 0x1518
    cmp b32 $r14 $r9                         // 0x151b
    bra l #loc_14f7                          // 0x151d
    mov $r9 0x22c00                          // 0x1520
    iord $r9 I[$r9]                          // 0x1524
    st b32 D[$r13+0x1d0] $r9                 // 0x1527
    ld b32 $r15 D[$r13+0x130]                // 0x152a
    mov $r9 0x14200                          // 0x152d
.enc 0xfa
    iowr I[$r9] $r15                         // 0x1531
.enc 0x8f
    mov $r15 0x900                           // 0x1534
    ld b32 $r9 D[$r15+0x15c]                 // 0x1538
    bra b32 $r9 0x0 ne #loc_155a             // 0x153b
loc_153f:
.enc 0x89
    mov $r9 0x900                            // 0x153f
    ld b16 $r15 D[$r9+0x168]                 // 0x1543
    mov b32 $r10 $r9                         // 0x1546
    clear b32 $r11                           // 0x1548
.enc 0x89
    mov $r9 0xc                              // 0x154a
    and $r0 $r15 0xffff                      // 0x154e
.enc 0xbf
    ld b32 $r13 D[$r9]                       // 0x1552
    clear b32 $r14                           // 0x1554
    lbra #loc_1743                           // 0x1556
loc_155a:
    ld b32 $r15 D[$r15+0x160]                // 0x155a
    mov $r9 0x24000                          // 0x155d
.enc 0xfa
    iowr I[$r9] $r15                         // 0x1561
    lbra #loc_153f                           // 0x1564
loc_1568:
    mov $r9 0x14360                          // 0x1568
    add b32 $r14 $r14 $r9                    // 0x156c
    shl b32 $r9 $r11 0x4                     // 0x156f
    shl b32 $r15 $r11 0x3                    // 0x1572
    add b32 $r15 $r15 $r9                    // 0x1575
    ld b32 $r9 D[$r10+0x108]                 // 0x1578
.enc 0xfa
    iowr I[$r14] $r9                         // 0x157b
    ld b32 $r12 D[$r10+0x170]                // 0x157e
    mov $r9 -0x14360                         // 0x1581
    add b32 $r14 $r14 $r9                    // 0x1585
    and $r9 $r12 0x100                       // 0x1588
    bra e #loc_15be                          // 0x158c
    mov $r9 0x14300                          // 0x158f
    add b32 $r14 $r14 $r9                    // 0x1593
    add b32 $r9 $r15 0x30                    // 0x1596
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x1599
.enc 0xfa
    iowr I[$r14] $r9                         // 0x159c
    add b32 $r9 $r15 0x31                    // 0x159f
    add b32 $r14 $r14 0x4                    // 0x15a2
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x15a5
.enc 0xfa
    iowr I[$r14] $r9                         // 0x15a8
    add b32 $r9 $r15 0x32                    // 0x15ab
    add b32 $r14 $r14 0x4                    // 0x15ae
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x15b1
.enc 0xfa
    iowr I[$r14] $r9                         // 0x15b4
    mov $r9 -0x14308                         // 0x15b7
    add b32 $r14 $r14 $r9                    // 0x15bb
loc_15be:
    and $r9 $r12 0x200                       // 0x15be
    bra e #loc_15f4                          // 0x15c2
    mov $r9 0x1430c                          // 0x15c5
    add b32 $r14 $r14 $r9                    // 0x15c9
    add b32 $r9 $r15 0x33                    // 0x15cc
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x15cf
.enc 0xfa
    iowr I[$r14] $r9                         // 0x15d2
    add b32 $r9 $r15 0x34                    // 0x15d5
    add b32 $r14 $r14 0x4                    // 0x15d8
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x15db
.enc 0xfa
    iowr I[$r14] $r9                         // 0x15de
    add b32 $r9 $r15 0x35                    // 0x15e1
    add b32 $r14 $r14 0x4                    // 0x15e4
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x15e7
.enc 0xfa
    iowr I[$r14] $r9                         // 0x15ea
    mov $r9 -0x14314                         // 0x15ed
    add b32 $r14 $r14 $r9                    // 0x15f1
loc_15f4:
    and $r9 $r12 0x400                       // 0x15f4
    bra e #loc_162a                          // 0x15f8
    mov $r9 0x14318                          // 0x15fb
    add b32 $r14 $r14 $r9                    // 0x15ff
    add b32 $r9 $r15 0x36                    // 0x1602
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x1605
.enc 0xfa
    iowr I[$r14] $r9                         // 0x1608
    add b32 $r9 $r15 0x37                    // 0x160b
    add b32 $r14 $r14 0x4                    // 0x160e
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x1611
.enc 0xfa
    iowr I[$r14] $r9                         // 0x1614
    add b32 $r9 $r15 0x38                    // 0x1617
    add b32 $r14 $r14 0x4                    // 0x161a
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x161d
.enc 0xfa
    iowr I[$r14] $r9                         // 0x1620
    mov $r9 -0x14320                         // 0x1623
    add b32 $r14 $r14 $r9                    // 0x1627
loc_162a:
    and $r9 $r12 0x800                       // 0x162a
    bra e #loc_1660                          // 0x162e
    mov $r9 0x14324                          // 0x1631
    add b32 $r14 $r14 $r9                    // 0x1635
    add b32 $r9 $r15 0x39                    // 0x1638
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x163b
.enc 0xfa
    iowr I[$r14] $r9                         // 0x163e
    add b32 $r9 $r15 0x3a                    // 0x1641
    add b32 $r14 $r14 0x4                    // 0x1644
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x1647
.enc 0xfa
    iowr I[$r14] $r9                         // 0x164a
    add b32 $r9 $r15 0x3b                    // 0x164d
    add b32 $r14 $r14 0x4                    // 0x1650
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x1653
.enc 0xfa
    iowr I[$r14] $r9                         // 0x1656
    mov $r9 -0x1432c                         // 0x1659
    add b32 $r14 $r14 $r9                    // 0x165d
loc_1660:
    and $r9 $r12 0x1000                      // 0x1660
    bra e #loc_1696                          // 0x1664
    mov $r9 0x14330                          // 0x1667
    add b32 $r14 $r14 $r9                    // 0x166b
    add b32 $r9 $r15 0x3c                    // 0x166e
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x1671
.enc 0xfa
    iowr I[$r14] $r9                         // 0x1674
    add b32 $r9 $r15 0x3d                    // 0x1677
    add b32 $r14 $r14 0x4                    // 0x167a
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x167d
.enc 0xfa
    iowr I[$r14] $r9                         // 0x1680
    add b32 $r9 $r15 0x3e                    // 0x1683
    add b32 $r14 $r14 0x4                    // 0x1686
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x1689
.enc 0xfa
    iowr I[$r14] $r9                         // 0x168c
    mov $r9 -0x14338                         // 0x168f
    add b32 $r14 $r14 $r9                    // 0x1693
loc_1696:
    and $r9 $r12 0x2000                      // 0x1696
    bra e #loc_16cc                          // 0x169a
    mov $r9 0x1433c                          // 0x169d
    add b32 $r14 $r14 $r9                    // 0x16a1
    add b32 $r9 $r15 0x3f                    // 0x16a4
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x16a7
.enc 0xfa
    iowr I[$r14] $r9                         // 0x16aa
    add b32 $r9 $r15 0x40                    // 0x16ad
    add b32 $r14 $r14 0x4                    // 0x16b0
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x16b3
.enc 0xfa
    iowr I[$r14] $r9                         // 0x16b6
    add b32 $r9 $r15 0x41                    // 0x16b9
    add b32 $r14 $r14 0x4                    // 0x16bc
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x16bf
.enc 0xfa
    iowr I[$r14] $r9                         // 0x16c2
    mov $r9 -0x14344                         // 0x16c5
    add b32 $r14 $r14 $r9                    // 0x16c9
loc_16cc:
    and $r9 $r12 0x4000                      // 0x16cc
    bra e #loc_1702                          // 0x16d0
    mov $r9 0x14348                          // 0x16d3
    add b32 $r14 $r14 $r9                    // 0x16d7
    add b32 $r9 $r15 0x42                    // 0x16da
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x16dd
.enc 0xfa
    iowr I[$r14] $r9                         // 0x16e0
    add b32 $r9 $r15 0x43                    // 0x16e3
    add b32 $r14 $r14 0x4                    // 0x16e6
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x16e9
.enc 0xfa
    iowr I[$r14] $r9                         // 0x16ec
    add b32 $r9 $r15 0x44                    // 0x16ef
    add b32 $r14 $r14 0x4                    // 0x16f2
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x16f5
.enc 0xfa
    iowr I[$r14] $r9                         // 0x16f8
    mov $r9 -0x14350                         // 0x16fb
    add b32 $r14 $r14 $r9                    // 0x16ff
loc_1702:
    and $r9 $r12 0x8000                      // 0x1702
    bra e #loc_1738                          // 0x1706
    mov $r12 0x14354                         // 0x1709
    add b32 $r9 $r15 0x45                    // 0x170d
    add b32 $r14 $r14 $r12                   // 0x1710
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x1713
.enc 0xfa
    iowr I[$r14] $r9                         // 0x1716
    add b32 $r9 $r15 0x46                    // 0x1719
    add b32 $r14 $r14 0x4                    // 0x171c
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x171f
.enc 0xfa
    iowr I[$r14] $r9                         // 0x1722
    add b32 $r9 $r15 0x47                    // 0x1725
    add b32 $r14 $r14 0x4                    // 0x1728
    ld b32 $r9 D[$r13+$r9*0x4]               // 0x172b
.enc 0xfa
    iowr I[$r14] $r9                         // 0x172e
    mov $r9 -0x1435c                         // 0x1731
    add b32 $r14 $r14 $r9                    // 0x1735
loc_1738:
    add b32 $r11 $r11 0x1                    // 0x1738
    add b32 $r14 $r14 0x100                  // 0x173b
    add b32 $r10 $r10 0x4                    // 0x1740
loc_1743:
    cmp b32 $r11 $r0                         // 0x1743
    bra l #loc_1568                          // 0x1745
    ld b32 $r15 D[$r13+0x20]                 // 0x1749
.enc 0x89
    mov $r9 0xc                              // 0x174c
.enc 0xbf
    ld b32 $r13 D[$r9]                       // 0x1750
.enc 0x89
    mov $r9 0xa6f                            // 0x1752
    cmp b32 $r15 0x0                         // 0x1756
    xbit $r15 $flags z                       // 0x1759
    xor $r15 0x1                             // 0x175c
    st b8 D[$r9] $r15                        // 0x175f
    mov $r9 0x22000                          // 0x1761
    ld b32 $r14 D[$r13+0x20]                 // 0x1765
.enc 0xfa
    iowr I[$r9] $r14                         // 0x1768
    ld b32 $r14 D[$r13+0x24]                 // 0x176b
.enc 0x89
    mov $r9 0xc                              // 0x176e
.enc 0xbf
    ld b32 $r12 D[$r9]                       // 0x1772
.enc 0x8d
    mov $r13 0xa6f                           // 0x1774
    cmp b32 $r14 0x0                         // 0x1778
    xbit $r9 $flags z                        // 0x177b
    xor $r9 0x1                              // 0x177e
    or $r15 $r9                              // 0x1781
    st b8 D[$r13] $r15                       // 0x1784
    ld b32 $r9 D[$r12+0x28]                  // 0x1786
    cmp b32 $r9 0x0                          // 0x1789
    xbit $r9 $flags z                        // 0x178c
    xor $r9 0x1                              // 0x178f
    or $r15 $r9                              // 0x1792
    mov $r9 0x22004                          // 0x1795
    st b8 D[$r13] $r15                       // 0x1799
    ld b32 $r15 D[$r12+0x24]                 // 0x179b
.enc 0xfa
    iowr I[$r9] $r15                         // 0x179e
    ld b32 $r15 D[$r12+0x28]                 // 0x17a1
    add b32 $r9 $r9 0x4                      // 0x17a4
.enc 0xfa
    iowr I[$r9] $r15                         // 0x17a7
.enc 0x89
    mov $r9 0x900                            // 0x17aa
    ld b16 $r9 D[$r9+0x168]                  // 0x17ae
    mov $r13 0x760                           // 0x17b1
    mov $r14 0x28100                         // 0x17b4
    sethi $r9 0x0                            // 0x17b8
    add b32 $r9 $r9 0x1d8                    // 0x17bb
    shl b32 $r11 $r9 0x2                     // 0x17c0
    lbra #loc_17e3                           // 0x17c3
loc_17c7:
    ld b32 $r9 D[$r12+$r9*0x4]               // 0x17c7
    shl b32 $r15 $r9 0x8                     // 0x17ca
.enc 0xfa
    iowr I[$r14] $r15                        // 0x17cd
    shr b32 $r9 0x18                         // 0x17d0
    add b32 $r15 $r14 0x800                  // 0x17d3
.enc 0xfa
    iowr I[$r15] $r9                         // 0x17d8
    add b32 $r13 $r13 0x4                    // 0x17db
    add b32 $r14 $r14 0x100                  // 0x17de
loc_17e3:
    extr $r9 $r13 0x2:0x7                    // 0x17e3
    cmp b32 $r13 $r11                        // 0x17e6
    bra ne #loc_17c7                         // 0x17e8
    lbra #loc_17fa                           // 0x17eb
loc_17ef:
    cmp b32 $r12 0x0                         // 0x17ef
    bra g #loc_1496                          // 0x17f2
    lbra #loc_14a5                           // 0x17f6
loc_17fa:
    mpop $r3                                 // 0x17fa
    ret                                      // 0x17fc
    mov $r0 0x0                              // 0x17fe
.enc 0x8f
    mov $r15 0x900                           // 0x1800
    ld b32 $r9 D[$r15+0x104]                 // 0x1804
    mpush $r0                                // 0x1807
    extr $r9 $r9 0x8:0xb                     // 0x1809
    cmp b32 $r9 0x5                          // 0x180c
    bra be #loc_181b                         // 0x180f
    mov $r10 0xb0b60052                      // 0x1812
    lbra #loc_18c7                           // 0x1817
loc_181b:
.enc 0x89
    mov $r9 0xa6d                            // 0x181b
.enc 0x3f
    ld b8 $r9 D[$r9]                         // 0x181f
    cmp b8 $r9 0x5                           // 0x1821
    bra be #loc_1830                         // 0x1824
    mov $r10 0xb0b60053                      // 0x1827
    lbra #loc_18c7                           // 0x182c
loc_1830:
.enc 0x89
    mov $r9 0xa6e                            // 0x1830
.enc 0x3f
    ld b8 $r9 D[$r9]                         // 0x1834
    cmp b8 $r9 0x5                           // 0x1836
    bra be #loc_1845                         // 0x1839
    mov $r10 0xb0b60054                      // 0x183c
    lbra #loc_18c7                           // 0x1841
loc_1845:
    mov b32 $r0 $r15                         // 0x1845
    ld b16 $r11 D[$r15+0x168]                // 0x1847
    clear b8 $r13                            // 0x184a
    lbra #loc_18a2                           // 0x184c
loc_1850:
    add b32 $r9 $r10 0x6c                    // 0x1850
    ld b32 $r9 D[$r0+$r9*0x4]                // 0x1853
    and $r15 $r13 0xff                       // 0x1856
    and $r9 0x7f                             // 0x1859
.enc 0xb1
    cmp b32 $r9 0x4e                         // 0x185c
    bra be #loc_186f                         // 0x1860
    mov $r9 0xb0b60070                       // 0x1863
    or $r10 $r9                              // 0x1868
    lbra #loc_18c7                           // 0x186b
loc_186f:
    add b32 $r9 $r15 0x42                    // 0x186f
    ld b32 $r12 D[$r0+$r9*0x4]               // 0x1872
    clear b32 $r14                           // 0x1875
loc_1877:
    shl b32 $r9 $r14 0x2                     // 0x1877
    shr b32 $r9 $r12 $r9                     // 0x187a
    and $r9 0xf                              // 0x187d
    cmp b32 $r9 0x5                          // 0x1880
    bra be #loc_1898                         // 0x1883
    shl b32 $r15 0x4                         // 0x1886
    mov $r9 0xb0b60000                       // 0x1889
    or $r9 $r14 $r9                          // 0x188e
    or $r10 $r9 $r15                         // 0x1891
    lbra #loc_18c7                           // 0x1894
loc_1898:
    add b32 $r14 $r14 0x1                    // 0x1898
    bra b32 $r14 0x8 ne #loc_1877            // 0x189b
    add b8 $r13 $r13 0x1                     // 0x189f
loc_18a2:
    and $r10 $r13 0xff                       // 0x18a2
.enc 0x8f
    mov $r15 0x900                           // 0x18a5
    cmp b16 $r11 $r10                        // 0x18a9
    bra a #loc_1850                          // 0x18ab
    ld b32 $r9 D[$r15+0x1d0]                 // 0x18ae
    and $r9 0x7f                             // 0x18b1
.enc 0xb1
    cmp b32 $r9 0x4e                         // 0x18b4
    bra be #loc_18c4                         // 0x18b8
    mov $r10 0xb0b60080                      // 0x18bb
    lbra #loc_18c7                           // 0x18c0
loc_18c4:
    ld b32 $r10 D[$r15+0x238]                // 0x18c4
loc_18c7:
    mpop $r0                                 // 0x18c7
    ret                                      // 0x18c9

// ---- sub_18cb ----
sub_18cb:
.enc 0x89
    mov $r9 0x900                            // 0x18cb
    ld b16 $r14 D[$r9+0x168]                 // 0x18cf
    add $sp -0x14                            // 0x18d2
    mov $r15 0x3                             // 0x18d5
    mpush $r8                                // 0x18d7
    sethi $r14 0x0                           // 0x18d9
    st b32 D[$r9+0x234] $r15                 // 0x18dc
.enc 0x8a
    mov $r10 0x980                           // 0x18df
    st b32 D[$sp+0x30] $r14                  // 0x18e3
.enc 0x80
    mov $r0 0xad4                            // 0x18e6
    clear b32 $r7                            // 0x18ea
    lbra #loc_1b93                           // 0x18ec
loc_18f0:
    ld b32 $r12 D[$r10+0xf0]                 // 0x18f0
    ld b32 $r15 D[$r10+0x110]                // 0x18f3
    extr $r9 $r12 0x3:0x3                    // 0x18f6
    st b8 D[$r0+0x18] $r9                    // 0x18f9
    extr $r9 $r12 0x4:0x4                    // 0x18fc
    st b8 D[$r0+0x8] $r9                     // 0x18ff
    extr $r9 $r12 0x5:0x5                    // 0x1902
    st b8 D[$r0+0x10] $r9                    // 0x1905
    extr $r9 $r15 0x1d:0x1d                  // 0x1908
    extr $r3 $r15 0x1c:0x1c                  // 0x190b
    extr $r6 $r12 0x1:0x1                    // 0x190e
    st b8 D[$sp+0x24] $r9                    // 0x1911
    st b8 D[$r0+0x40] $r9                    // 0x1914
    st b8 D[$r0+0x38] $r3                    // 0x1917
    extr $r9 $r15 0xc:0xe                    // 0x191a
    st b8 D[$r0] $r6                         // 0x191d
    st b8 D[$r0+0x48] $r9                    // 0x191f
    extr $r13 $r15 0x4:0x7                   // 0x1922
    and $r9 $r15 0xf                         // 0x1925
    bra ne #loc_193c                         // 0x1928
    bra b32 $r13 0x0 e #loc_193c             // 0x192b
    cmp b32 $r13 0x5                         // 0x192f
    xbit $r9 $flags z                        // 0x1932
    xor $r9 0x1                              // 0x1935
    lbra #loc_193e                           // 0x1938
loc_193c:
    clear b32 $r9                            // 0x193c
loc_193e:
    st b8 D[$r0+0x28] $r9                    // 0x193e
    mov b8 $r11 $r9                          // 0x1941
    bra b32 $r13 0x0 e #loc_1952             // 0x1943
    bra b32 $r13 0x5 e #loc_1952             // 0x1947
    and $r9 $r11 0x1                         // 0x194b
    lbra #loc_1954                           // 0x194e
loc_1952:
    mov $r9 0x1                              // 0x1952
loc_1954:
    bra b8 $r9 0x0 ne #loc_195e              // 0x1954
    clear b32 $r9                            // 0x1958
    lbra #loc_196a                           // 0x195a
loc_195e:
    cmp b8 $r6 0x0                           // 0x195e
    xbit $r9 $flags z                        // 0x1961
    xor $r9 0x1                              // 0x1964
    cmp b8 $r6 0x0                           // 0x1967
loc_196a:
    st b8 D[$r0+0x20] $r9                    // 0x196a
    bra b8 $r9 0x0 e #loc_1984               // 0x196d
    bra b8 $r11 0x0 e #loc_1984              // 0x1971
    extr $r9 $r12 0x8:0xf                    // 0x1975
    bra b32 $r9 0x3f e #loc_1984             // 0x1978
    clear b8 $r9                             // 0x197c
    st b8 D[$r0+0x20] $r9                    // 0x197e
    st b8 D[$r0+0x28] $r9                    // 0x1981
loc_1984:
    ld b8 $r9 D[$r0+0x20]                    // 0x1984
    st b8 D[$sp+0x2b] $r9                    // 0x1987
    bra b8 $r9 0x0 e #loc_1999               // 0x198a
    clear b8 $r9                             // 0x198e
    st b8 D[$r0+0x10] $r9                    // 0x1990
    st b8 D[$r0+0x18] $r9                    // 0x1993
    st b8 D[$r0+0x8] $r9                     // 0x1996
loc_1999:
    ld b8 $r14 D[$r0+0x18]                   // 0x1999
    bra b8 $r14 0x0 ne #loc_19b3             // 0x199c
    bra b8 $r6 0x0 ne #loc_19b3              // 0x19a0
    ld b8 $r9 D[$r0+0x8]                     // 0x19a4
    bra b8 $r9 0x0 ne #loc_19b3              // 0x19a7
    ld b8 $r9 D[$r0+0x10]                    // 0x19ab
    bra b8 $r9 0x0 e #loc_1b8a               // 0x19ae
loc_19b3:
    ld b32 $r9 D[$r10+0x130]                 // 0x19b3
    and $r1 $r9 0x7f                         // 0x19b6
    bra b32 $r1 0x20 e #loc_19c9             // 0x19b9
    bra b32 $r1 0x24 e #loc_19c9             // 0x19bd
    bra b32 $r1 0x28 e #loc_19c9             // 0x19c1
    bra b32 $r1 0x21 ne #loc_19dd            // 0x19c5
loc_19c9:
    mov $r9 0x672                            // 0x19c9
    st b32 D[$r10] $r9                       // 0x19cc
    mov $r9 0x20000470                       // 0x19ce
    st b32 D[$r10+0x20] $r9                  // 0x19d3
    mov $r9 0x4859                           // 0x19d6
    lbra #loc_1a47                           // 0x19d9
loc_19dd:
    bra b32 $r1 0x5 ne #loc_19f0             // 0x19dd
    mov $r9 0x20000470                       // 0x19e1
    st b32 D[$r10+0x20] $r9                  // 0x19e6
    mov $r9 0x671                            // 0x19e9
    lbra #loc_1a1b                           // 0x19ec
loc_19f0:
    bra b32 $r1 0x39 ne #loc_1a0c            // 0x19f0
    mov $r9 0x20000472                       // 0x19f4
    st b32 D[$r10+0x20] $r9                  // 0x19f9
    mov $r9 0xa459                           // 0x19fc
    st b32 D[$r10+0x60] $r9                  // 0x1a00
    mov $r9 0x571                            // 0x1a03
    st b32 D[$r10] $r9                       // 0x1a06
    lbra #loc_1a4a                           // 0x1a08
loc_1a0c:
    bra b32 $r1 0x3b ne #loc_1a24            // 0x1a0c
    mov $r9 0x20000472                       // 0x1a10
    st b32 D[$r10+0x20] $r9                  // 0x1a15
    mov $r9 0x471                            // 0x1a18
loc_1a1b:
    st b32 D[$r10] $r9                       // 0x1a1b
    mov $r9 0x5459                           // 0x1a1d
    lbra #loc_1a47                           // 0x1a20
loc_1a24:
    bra b32 $r1 0x44 ne #loc_1a36            // 0x1a24
    mov $r9 0x670                            // 0x1a28
    st b32 D[$r10] $r9                       // 0x1a2b
    mov $r9 0x20000471                       // 0x1a2d
    lbra #loc_1a40                           // 0x1a32
loc_1a36:
    mov $r9 0x670                            // 0x1a36
    st b32 D[$r10] $r9                       // 0x1a39
    mov $r9 0x20000470                       // 0x1a3b
loc_1a40:
    st b32 D[$r10+0x20] $r9                  // 0x1a40
    mov $r9 0xf059                           // 0x1a43
loc_1a47:
    st b32 D[$r10+0x60] $r9                  // 0x1a47
loc_1a4a:
    mov $r9 0x10b00                          // 0x1a4a
.enc 0xfa
    iowr I[$r9] $r7                          // 0x1a4e
    add b32 $r9 $r9 0x10                     // 0x1a51
    iord $r11 I[$r9]                         // 0x1a54
    ld b8 $r2 D[$r0+0x8]                     // 0x1a57
    extr $r9 $r15 0x10:0x1a                  // 0x1a5a
    shl b32 $r4 $r9 0x10                     // 0x1a5e
    and $r9 $r11 0x3fff                      // 0x1a61
    st b32 D[$sp+0x34] $r9                   // 0x1a65
    cmp b32 $r9 0x400                        // 0x1a68
    xbit $r9 $flags c                        // 0x1a6c
    xor $r9 0x1                              // 0x1a6f
    and $r3 0xff                             // 0x1a72
    shl b32 $r13 $r9 0x1e                    // 0x1a75
    and $r14 0xff                            // 0x1a78
    st b8 D[$r0+0x50] $r9                    // 0x1a7b
    shl b32 $r14 0xb                         // 0x1a7e
    and $r9 $r6 0xff                         // 0x1a81
.enc 0xbf
    ld b32 $r12 D[$r10]                      // 0x1a84
    st b32 D[$sp+0x2c] $r3                   // 0x1a86
    ld b8 $r8 D[$r0+0x10]                    // 0x1a89
    shl b32 $r3 $r9 0xd                      // 0x1a8c
    and $r9 $r2 0xff                         // 0x1a8f
    shl b32 $r9 0xe                          // 0x1a92
    or $r9 $r14                              // 0x1a95
    ld b32 $r14 D[$sp+0x2c]                  // 0x1a98
    shl b32 $r15 $r8 0x1f                    // 0x1a9b
    or $r9 $r3                               // 0x1a9e
    or $r15 $r4 $r15                         // 0x1aa1
    shl b32 $r14 0xf                         // 0x1aa4
    or $r15 $r12                             // 0x1aa7
    or $r9 $r14                              // 0x1aaa
    or $r15 $r9                              // 0x1aad
    or $r15 $r13                             // 0x1ab0
    st b32 D[$r10] $r15                      // 0x1ab3
    cmp b32 $r1 0x28                         // 0x1ab5
    xbit $r9 $flags z                        // 0x1ab8
    extr $r5 $r11 0x10:0x1d                  // 0x1abb
    shl b32 $r13 $r9 0xb                     // 0x1abf
    ld b32 $r15 D[$r10+0x20]                 // 0x1ac2
    bra b8 $r2 0x0 ne #loc_1acf              // 0x1ac5
    clear b32 $r14                           // 0x1ac9
    lbra #loc_1adc                           // 0x1acb
loc_1acf:
.enc 0xb1
    cmp b32 $r1 0x48                         // 0x1acf
    xbit $r9 $flags z                        // 0x1ad3
    xor $r9 0x1                              // 0x1ad6
    xor $r14 $r9 0x1                         // 0x1ad9
loc_1adc:
    or $r9 $r4 $r15                          // 0x1adc
    ld b8 $r15 D[$sp+0x24]                   // 0x1adf
    shl b32 $r14 0xe                         // 0x1ae2
    shr b32 $r1 $r5 0x4                      // 0x1ae5
    and $r15 0xff                            // 0x1ae8
    shl b32 $r15 0xf                         // 0x1aeb
    or $r15 $r3                              // 0x1aee
    or $r15 $r13                             // 0x1af1
    or $r15 $r14                             // 0x1af4
    or $r9 $r15                              // 0x1af7
    st b32 D[$r10+0x20] $r9                  // 0x1afa
    ld b8 $r9 D[$sp+0x2b]                    // 0x1afd
    bra b8 $r9 0x0 ne #loc_1b10              // 0x1b00
    clear b32 $r12                           // 0x1b04
    clear b32 $r13                           // 0x1b06
    clear b32 $r14                           // 0x1b08
    clear b32 $r11                           // 0x1b0a
    lbra #loc_1b37                           // 0x1b0c
loc_1b10:
    ld b8 $r9 D[$r0+0x28]                    // 0x1b10
    cmp b8 $r9 0x0                           // 0x1b13
    xbit $r14 $flags z                       // 0x1b16
    cmp b8 $r9 0x0                           // 0x1b19
    xbit $r12 $flags z                       // 0x1b1c
    xor $r12 0x1                             // 0x1b1f
    cmp b8 $r9 0x0                           // 0x1b22
    xbit $r15 $flags z                       // 0x1b25
    cmp b8 $r9 0x0                           // 0x1b28
    xbit $r9 $flags z                        // 0x1b2b
    xor $r13 $r14 0x1                        // 0x1b2e
    xor $r11 $r9 0x1                         // 0x1b31
    xor $r14 $r15 0x1                        // 0x1b34
loc_1b37:
    shr b32 $r9 $r5 0x5                      // 0x1b37
    shl b32 $r15 $r1 $r13                    // 0x1b3a
    shl b32 $r9 $r11                         // 0x1b3d
    add b32 $r15 $r14 $r15                   // 0x1b40
    add b32 $r9 $r12 $r9                     // 0x1b43
    shl b32 $r9 0x10                         // 0x1b46
    or $r9 $r15                              // 0x1b49
    st b32 D[$r10+0x40] $r9                  // 0x1b4c
    ld b32 $r14 D[$r10+0x60]                 // 0x1b4f
    bra b8 $r6 0x0 ne #loc_1b67              // 0x1b52
    bra b8 $r2 0x0 ne #loc_1b67              // 0x1b56
    cmp b8 $r8 0x0                           // 0x1b5a
    xbit $r9 $flags z                        // 0x1b5d
    xor $r9 0x1                              // 0x1b60
    lbra #loc_1b69                           // 0x1b63
loc_1b67:
    mov $r9 0x1                              // 0x1b67
loc_1b69:
    ld b32 $r15 D[$sp+0x2c]                  // 0x1b69
    shl b32 $r9 0x8                          // 0x1b6c
    shl b32 $r15 0x9                         // 0x1b6f
    or $r9 $r15                              // 0x1b72
    or $r9 $r14                              // 0x1b75
    st b32 D[$r10+0x60] $r9                  // 0x1b78
    ld b32 $r9 D[$sp+0x34]                   // 0x1b7b
    shr b32 $r9 0x4                          // 0x1b7e
    shl b32 $r9 0x10                         // 0x1b81
    or $r9 $r1                               // 0x1b84
    st b32 D[$r10+0x1c0] $r9                 // 0x1b87
loc_1b8a:
    add b32 $r7 $r7 0x1                      // 0x1b8a
    add b32 $r10 $r10 0x4                    // 0x1b8d
    add b32 $r0 $r0 0x1                      // 0x1b90
loc_1b93:
    ld b32 $r9 D[$sp+0x30]                   // 0x1b93
    cmp b32 $r7 $r9                          // 0x1b96
    bra b #loc_18f0                          // 0x1b98
.enc 0xfb 0x84
    mpopadd $r8 0x14                         // 0x1b9c
    ret                                      // 0x1b9f
    mov $r0 0x0                              // 0x1ba1
    mov $r0 0x0                              // 0x1ba3
    mov $r0 0x0                              // 0x1ba5
    mov $r0 0x0                              // 0x1ba7
    mov $r0 0x0                              // 0x1ba9
    mov $r0 0x0                              // 0x1bab
    mov $r0 0x0                              // 0x1bad
    mov $r0 0x0                              // 0x1baf
    mov $r0 0x0                              // 0x1bb1
    mov $r0 0x0                              // 0x1bb3
    mov $r0 0x0                              // 0x1bb5
    mov $r0 0x0                              // 0x1bb7
    mov $r0 0x0                              // 0x1bb9
    mov $r0 0x0                              // 0x1bbb
    mov $r0 0x0                              // 0x1bbd
    mov $r0 0x0                              // 0x1bbf
    mov $r0 0x0                              // 0x1bc1
    mov $r0 0x0                              // 0x1bc3
    mov $r0 0x0                              // 0x1bc5
    mov $r0 0x0                              // 0x1bc7
    mov $r0 0x0                              // 0x1bc9
    mov $r0 0x0                              // 0x1bcb
    mov $r0 0x0                              // 0x1bcd
    mov $r0 0x0                              // 0x1bcf
    mov $r0 0x0                              // 0x1bd1
    mov $r0 0x0                              // 0x1bd3
    mov $r0 0x0                              // 0x1bd5
    mov $r0 0x0                              // 0x1bd7
    mov $r0 0x0                              // 0x1bd9
    mov $r0 0x0                              // 0x1bdb
    mov $r0 0x0                              // 0x1bdd
    mov $r0 0x0                              // 0x1bdf
    mov $r0 0x0                              // 0x1be1
    mov $r0 0x0                              // 0x1be3
    mov $r0 0x0                              // 0x1be5
    mov $r0 0x0                              // 0x1be7
    mov $r0 0x0                              // 0x1be9
    mov $r0 0x0                              // 0x1beb
    mov $r0 0x0                              // 0x1bed
    mov $r0 0x0                              // 0x1bef
    mov $r0 0x0                              // 0x1bf1
    mov $r0 0x0                              // 0x1bf3
    mov $r0 0x0                              // 0x1bf5
    mov $r0 0x0                              // 0x1bf7
    mov $r0 0x0                              // 0x1bf9
    mov $r0 0x0                              // 0x1bfb
    mov $r0 0x0                              // 0x1bfd
    mov $r0 -0x71                            // 0x1bff
    mov $r0 0x9                              // 0x1c01
    mov $r0 0x58                             // 0x1c03
    bra $r11                                 // 0x1c05
    add $sp -0x18                            // 0x1c07
    mpush $r8                                // 0x1c0a
.enc 0x8a
    mov $r10 0xab0                           // 0x1c0c
    st b16 D[$sp+0x26] $r9                   // 0x1c10
    ld b16 $r0 D[$sp+0x26]                   // 0x1c13
    mov $r9 0x4                              // 0x1c16
    mov $r2 $sp                              // 0x1c18
    st b32 D[$r15+0x234] $r9                 // 0x1c1b
    sethi $r0 0x0                            // 0x1c1e
    clear b32 $r14                           // 0x1c21
    sub b32 $r1 $r0 0x1                      // 0x1c23
    clear b8 $r12                            // 0x1c26
    clear b8 $r13                            // 0x1c28
    add b32 $r2 $r2 0x34                     // 0x1c2a
    lbra #loc_1c58                           // 0x1c2d
loc_1c31:
.enc 0xbf
    ld b32 $r15 D[$r10]                      // 0x1c31
    and $r9 $r12 0xff                        // 0x1c33
    sub b32 $r11 $r1 $r9                     // 0x1c36
    and $r9 $r13 0xff                        // 0x1c39
    extr $r15 $r15 0x8:0xb                   // 0x1c3c
    bra ne #loc_1c4c                         // 0x1c3f
    st b8 D[$r2+$r11] $r14                   // 0x1c42
    add b8 $r12 $r12 0x1                     // 0x1c45
    lbra #loc_1c52                           // 0x1c48
loc_1c4c:
    st b8 D[$r2+$r9] $r14                    // 0x1c4c
    add b8 $r13 $r13 0x1                     // 0x1c4f
loc_1c52:
    add b32 $r14 $r14 0x1                    // 0x1c52
    add b32 $r10 $r10 0x4                    // 0x1c55
loc_1c58:
    cmp b32 $r14 $r0                         // 0x1c58
    bra l #loc_1c31                          // 0x1c5a
.enc 0x89
    mov $r9 0xa6e                            // 0x1c5d
.enc 0x3f
    ld b8 $r9 D[$r9]                         // 0x1c61
    clear b8 $r8                             // 0x1c63
    and $r9 0xff                             // 0x1c65
    st b32 D[$sp+0x30] $r9                   // 0x1c68
    lbra #loc_20bb                           // 0x1c6b
loc_1c6f:
    mov $r13 $sp                             // 0x1c6f
    add b32 $r13 $r13 0x34                   // 0x1c72
    ld b8 $r9 D[$r13+$r15]                   // 0x1c75
    and $r12 $r9 0xff                        // 0x1c78
.enc 0x89
    mov $r9 0x900                            // 0x1c7b
    add b32 $r15 $r12 $r9                    // 0x1c7f
    add b32 $r9 $r15 0x1ec                   // 0x1c82
.enc 0x3f
    ld b8 $r6 D[$r9]                         // 0x1c87
    add b32 $r9 $r15 0x1fc                   // 0x1c89
.enc 0x3f
    ld b8 $r3 D[$r9]                         // 0x1c8e
    add b32 $r9 $r15 0x1d4                   // 0x1c90
.enc 0x3f
    ld b8 $r2 D[$r9]                         // 0x1c95
    add b32 $r9 $r15 0x1dc                   // 0x1c97
.enc 0x3f
    ld b8 $r5 D[$r9]                         // 0x1c9c
    add b32 $r9 $r15 0x1e4                   // 0x1c9e
    st b32 D[$r14+0x23c] $r12                // 0x1ca3
.enc 0x3f
    ld b8 $r4 D[$r9]                         // 0x1ca6
    add b32 $r9 $r15 0x20c                   // 0x1ca8
.enc 0x3f
    ld b8 $r13 D[$r9]                        // 0x1cad
    add b32 $r9 $r15 0x214                   // 0x1caf
    add b32 $r15 $r15 0x1f4                  // 0x1cb4
.enc 0x3f
    ld b8 $r14 D[$r9]                        // 0x1cb9
.enc 0x3f
    ld b8 $r0 D[$r15]                        // 0x1cbb
    bra b8 $r6 0x0 ne #loc_1cce              // 0x1cbd
    bra b8 $r2 0x0 ne #loc_1cce              // 0x1cc1
    bra b8 $r5 0x0 ne #loc_1cce              // 0x1cc5
    bra b8 $r4 0x0 e #loc_20b8               // 0x1cc9
loc_1cce:
.enc 0x8f
    mov $r15 0x900                           // 0x1cce
    add b32 $r9 $r12 0x6c                    // 0x1cd2
    ld b32 $r1 D[$r15+$r9*0x4]               // 0x1cd5
    add b32 $r9 $r12 0x5c                    // 0x1cd8
    ld b32 $r7 D[$r15+$r9*0x4]               // 0x1cdb
    and $r15 $r13 0xff                       // 0x1cde
    and $r13 $r1 0x7f                        // 0x1ce1
    st b32 D[$sp+0x2c] $r13                  // 0x1ce4
.enc 0x8d
    mov $r13 0xb1c                           // 0x1ce7
    add b32 $r9 $r12 $r13                    // 0x1ceb
.enc 0x3f
    ld b8 $r9 D[$r9]                         // 0x1cee
    shl b32 $r15 0x6                         // 0x1cf0
    shl b32 $r14 0x1f                        // 0x1cf3
    st b8 D[$sp+0x28] $r9                    // 0x1cf6
    and $r9 $r0 0xff                         // 0x1cf9
    shl b32 $r9 0x10                         // 0x1cfc
    or $r15 $r9                              // 0x1cff
    and $r9 $r12 0x7                         // 0x1d02
    or $r15 $r9                              // 0x1d05
    and $r9 $r2 0xff                         // 0x1d08
    shl b32 $r9 0x4                          // 0x1d0b
    or $r15 $r9                              // 0x1d0e
    and $r9 $r3 0xff                         // 0x1d11
    shl b32 $r9 0x11                         // 0x1d14
    or $r15 $r9                              // 0x1d17
    ld b32 $r9 D[$sp+0x2c]                   // 0x1d1a
    or $r15 $r14                             // 0x1d1d
    shl b32 $r9 0x8                          // 0x1d20
    or $r15 $r9                              // 0x1d23
    extr $r9 $r7 0xe:0xe                     // 0x1d26
    shl b32 $r9 0x3                          // 0x1d29
    or $r10 $r15 $r9                         // 0x1d2c
    bra b8 $r2 0x0 e #loc_1d7d               // 0x1d2f
    bra b8 $r0 0x0 ne #loc_1d7d              // 0x1d33
    shl b32 $r9 $r12 0x8                     // 0x1d37
    mov $r14 0x14324                         // 0x1d3a
    add b32 $r9 $r9 $r14                     // 0x1d3e
    iord $r14 I[$r9]                         // 0x1d41
    mov $r15 0x22100                         // 0x1d44
.enc 0xfa
    iowr I[$r15] $r14                        // 0x1d48
    add b32 $r9 $r9 0x8                      // 0x1d4b
    iord $r14 I[$r9]                         // 0x1d4e
    add b32 $r15 $r15 0x8                    // 0x1d51
.enc 0xfa
    iowr I[$r15] $r14                        // 0x1d54
    sub b32 $r9 $r9 0x4                      // 0x1d57
    iord $r9 I[$r9]                          // 0x1d5a
    sub b32 $r15 $r15 0x4                    // 0x1d5d
.enc 0xfa
    iowr I[$r15] $r9                         // 0x1d60
    add b32 $r15 $r12 0x42                   // 0x1d63
.enc 0x89
    mov $r9 0x900                            // 0x1d66
    ld b32 $r9 D[$r9+$r15*0x4]               // 0x1d6a
    ld b32 $r15 D[$sp+0x30]                  // 0x1d6d
    shr b32 $r9 0x8                          // 0x1d70
    and $r9 0xf0                             // 0x1d73
    or $r11 $r9 $r15                         // 0x1d76
    lbra #loc_1d80                           // 0x1d79
loc_1d7d:
    ld b32 $r11 D[$sp+0x30]                  // 0x1d7d
loc_1d80:
    bra b8 $r5 0x0 e #loc_1dc6               // 0x1d80
    shl b32 $r9 $r12 0x8                     // 0x1d84
    mov $r13 0x14330                         // 0x1d87
    or $r10 0x80                             // 0x1d8b
    add b32 $r9 $r9 $r13                     // 0x1d8e
    iord $r14 I[$r9]                         // 0x1d91
    mov $r15 0x22200                         // 0x1d94
.enc 0xfa
    iowr I[$r15] $r14                        // 0x1d98
    add b32 $r9 $r9 0x8                      // 0x1d9b
    iord $r14 I[$r9]                         // 0x1d9e
    add b32 $r15 $r15 0x8                    // 0x1da1
.enc 0xfa
    iowr I[$r15] $r14                        // 0x1da4
    sub b32 $r9 $r9 0x4                      // 0x1da7
    iord $r9 I[$r9]                          // 0x1daa
    sub b32 $r15 $r15 0x4                    // 0x1dad
.enc 0xfa
    iowr I[$r15] $r9                         // 0x1db0
.enc 0x89
    mov $r9 0x900                            // 0x1db3
    add b32 $r15 $r12 0x42                   // 0x1db7
    ld b32 $r9 D[$r9+$r15*0x4]               // 0x1dba
    extr $r9 $r9 0x10:0x13                   // 0x1dbd
    shl b32 $r9 0x8                          // 0x1dc0
    or $r11 $r9                              // 0x1dc3
loc_1dc6:
    bra b8 $r4 0x0 e #loc_1e0d               // 0x1dc6
    shl b32 $r9 $r12 0x8                     // 0x1dca
    mov $r14 0x14354                         // 0x1dcd
    or $r10 0x8000                           // 0x1dd1
    add b32 $r9 $r9 $r14                     // 0x1dd5
    iord $r14 I[$r9]                         // 0x1dd8
    mov $r15 0x22300                         // 0x1ddb
.enc 0xfa
    iowr I[$r15] $r14                        // 0x1ddf
    add b32 $r9 $r9 0x8                      // 0x1de2
    iord $r14 I[$r9]                         // 0x1de5
    add b32 $r15 $r15 0x8                    // 0x1de8
.enc 0xfa
    iowr I[$r15] $r14                        // 0x1deb
    sub b32 $r9 $r9 0x4                      // 0x1dee
    iord $r9 I[$r9]                          // 0x1df1
    sub b32 $r15 $r15 0x4                    // 0x1df4
.enc 0xfa
    iowr I[$r15] $r9                         // 0x1df7
.enc 0x89
    mov $r9 0x900                            // 0x1dfa
    add b32 $r15 $r12 0x42                   // 0x1dfe
    ld b32 $r9 D[$r9+$r15*0x4]               // 0x1e01
    shr b32 $r9 0x1c                         // 0x1e04
    shl b32 $r9 0xc                          // 0x1e07
    or $r11 $r9                              // 0x1e0a
loc_1e0d:
    bra b8 $r0 0x0 e #loc_1ebe               // 0x1e0d
.enc 0x80
    mov $r0 0x900                            // 0x1e12
    shl b32 $r9 $r12 0x8                     // 0x1e16
    add b32 $r13 $r12 0x42                   // 0x1e19
    bra b8 $r3 0x0 e #loc_1e89               // 0x1e1c
    mov $r15 0x14330                         // 0x1e20
    add b32 $r9 $r9 $r15                     // 0x1e24
    iord $r14 I[$r9]                         // 0x1e27
    mov $r15 0x22100                         // 0x1e2a
.enc 0xfa
    iowr I[$r15] $r14                        // 0x1e2e
    add b32 $r9 $r9 0x8                      // 0x1e31
    iord $r14 I[$r9]                         // 0x1e34
    add b32 $r15 $r15 0x8                    // 0x1e37
.enc 0xfa
    iowr I[$r15] $r14                        // 0x1e3a
    sub b32 $r9 $r9 0x4                      // 0x1e3d
    iord $r14 I[$r9]                         // 0x1e40
    sub b32 $r15 $r15 0x4                    // 0x1e43
.enc 0xfa
    iowr I[$r15] $r14                        // 0x1e46
    ld b32 $r14 D[$r0+$r13*0x4]              // 0x1e49
    add b32 $r9 $r9 0x8                      // 0x1e4c
    iord $r13 I[$r9]                         // 0x1e4f
    add b32 $r15 $r15 0x1fc                  // 0x1e52
.enc 0xfa
    iowr I[$r15] $r13                        // 0x1e57
    add b32 $r9 $r9 0x8                      // 0x1e5a
    iord $r13 I[$r9]                         // 0x1e5d
    add b32 $r15 $r15 0x8                    // 0x1e60
.enc 0xfa
    iowr I[$r15] $r13                        // 0x1e63
    sub b32 $r9 $r9 0x4                      // 0x1e66
    iord $r9 I[$r9]                          // 0x1e69
    sub b32 $r15 $r15 0x4                    // 0x1e6c
.enc 0xfa
    iowr I[$r15] $r9                         // 0x1e6f
    shr b32 $r9 $r14 0xc                     // 0x1e72
    shr b32 $r14 0x8                         // 0x1e75
    and $r9 0xf0                             // 0x1e78
    and $r14 0xf000                          // 0x1e7b
    or $r14 $r9                              // 0x1e7f
    or $r11 $r14                             // 0x1e82
    lbra #loc_1ebe                           // 0x1e85
loc_1e89:
    mov $r14 0x14318                         // 0x1e89
    add b32 $r9 $r9 $r14                     // 0x1e8d
    iord $r14 I[$r9]                         // 0x1e90
    mov $r15 0x22100                         // 0x1e93
.enc 0xfa
    iowr I[$r15] $r14                        // 0x1e97
    add b32 $r9 $r9 0x8                      // 0x1e9a
    iord $r14 I[$r9]                         // 0x1e9d
    add b32 $r15 $r15 0x8                    // 0x1ea0
.enc 0xfa
    iowr I[$r15] $r14                        // 0x1ea3
    sub b32 $r9 $r9 0x4                      // 0x1ea6
    iord $r9 I[$r9]                          // 0x1ea9
    sub b32 $r15 $r15 0x4                    // 0x1eac
.enc 0xfa
    iowr I[$r15] $r9                         // 0x1eaf
    ld b32 $r9 D[$r0+$r13*0x4]               // 0x1eb2
    shr b32 $r9 0x4                          // 0x1eb5
    and $r9 0xf0                             // 0x1eb8
    or $r11 $r9                              // 0x1ebb
loc_1ebe:
    mov $r15 0x22700                         // 0x1ebe
.enc 0xfa
    iowr I[$r15] $r11                        // 0x1ec2
    bra b8 $r6 0x0 e #loc_1eee               // 0x1ec5
.enc 0x89
    mov $r9 0x900                            // 0x1ec9
    add b32 $r15 $r12 0x38                   // 0x1ecd
    or $r10 0x20                             // 0x1ed0
    ld b32 $r15 D[$r9+$r15*0x4]              // 0x1ed3
    mov $r9 0x1e000                          // 0x1ed6
.enc 0xfa
    iowr I[$r9] $r15                         // 0x1eda
.enc 0x89
    mov $r9 0x900                            // 0x1edd
    add b32 $r15 $r12 0x90                   // 0x1ee1
    ld b32 $r15 D[$r9+$r15*0x4]              // 0x1ee4
    mov $r9 0x1e100                          // 0x1ee7
.enc 0xfa
    iowr I[$r9] $r15                         // 0x1eeb
loc_1eee:
.enc 0x8f
    mov $r15 0x900                           // 0x1eee
    add b32 $r9 $r12 0x64                    // 0x1ef2
    ld b32 $r9 D[$r15+$r9*0x4]               // 0x1ef5
    extr $r13 $r1 0x8:0xb                    // 0x1ef8
    extr $r15 $r7 0x2:0x2                    // 0x1efb
    extr $r9 $r9 0x8:0xb                     // 0x1efe
    cmp b32 $r9 0x4                          // 0x1f01
    bra a #loc_1f0f                          // 0x1f04
    mov $r9 0x19000c                         // 0x1f07
    lbra #loc_1f21                           // 0x1f0b
loc_1f0f:
    cmp b32 $r9 0xa                          // 0x1f0f
    bra a #loc_1f1d                          // 0x1f12
    mov $r9 0x1b000c                         // 0x1f15
    lbra #loc_1f21                           // 0x1f19
loc_1f1d:
    mov $r9 0x1c0000                         // 0x1f1d
loc_1f21:
    or $r9 $r15 $r9                          // 0x1f21
    mov $r14 0x16500                         // 0x1f24
.enc 0xfa
    iowr I[$r14] $r9                         // 0x1f28
    mov $r15 0x10b00                         // 0x1f2b
    cmp b32 $r13 0x1                         // 0x1f2f
    xbit $r9 $flags z                        // 0x1f32
    xor $r9 0x1                              // 0x1f35
    shl b32 $r7 $r9 0x1b                     // 0x1f38
.enc 0xfa
    iowr I[$r15] $r12                        // 0x1f3b
    mov $r9 0x10b10                          // 0x1f3e
    iord $r3 I[$r9]                          // 0x1f42
    sub b32 $r14 $r14 0x59ec                 // 0x1f45
    iord $r15 I[$r14]                        // 0x1f4a
    add b32 $r14 $r14 0x4                    // 0x1f4d
    iord $r9 I[$r14]                         // 0x1f50
    ld b32 $r14 D[$sp+0x2c]                  // 0x1f53
    and $r15 0x3fff                          // 0x1f56
    and $r9 0x3fff                           // 0x1f5a
    shl b32 $r9 0x10                         // 0x1f5e
    or $r0 $r9 $r15                          // 0x1f61
    extr $r9 $r1 0xc:0xf                     // 0x1f64
    shl b32 $r15 $r13 0x12                   // 0x1f67
    shl b32 $r9 0x16                         // 0x1f6a
    or $r9 $r15                              // 0x1f6d
    or $r9 $r10                              // 0x1f70
.enc 0xb1
    cmp b32 $r14 0x48                        // 0x1f73
    xbit $r14 $flags z                       // 0x1f77
    xor $r14 0x1                             // 0x1f7a
    shl b32 $r14 0x1d                        // 0x1f7d
    or $r14 $r9 $r14                         // 0x1f80
    mov $r9 0x10b1c                          // 0x1f83
    iord $r11 I[$r9]                         // 0x1f87
    add b32 $r9 $r9 0x4                      // 0x1f8a
    iord $r9 I[$r9]                          // 0x1f8d
.enc 0x8d
    mov $r13 0xb24                           // 0x1f90
    add b32 $r15 $r12 $r13                   // 0x1f94
.enc 0x3f
    ld b8 $r15 D[$r15]                       // 0x1f97
    extr $r13 $r9 0x13:0x1d                  // 0x1f99
    extr $r9 $r9 0x3:0xd                     // 0x1f9d
    add b32 $r10 $r9 0x1                     // 0x1fa1
    bra b8 $r15 0x0 e #loc_1faf              // 0x1fa4
    sub b32 $r13 $r13 0x7                    // 0x1fa8
    lbra #loc_1fb2                           // 0x1fab
loc_1faf:
    sub b32 $r13 $r13 0x1                    // 0x1faf
loc_1fb2:
    extr $r15 $r11 0x3:0xd                   // 0x1fb2
    extr $r9 $r11 0x13:0x1d                  // 0x1fb6
    shl b32 $r9 0x10                         // 0x1fba
    or $r9 $r15                              // 0x1fbd
    mov $r15 0x1e400                         // 0x1fc0
.enc 0xfa
    iowr I[$r15] $r9                         // 0x1fc4
    shl b32 $r9 $r13 0x10                    // 0x1fc7
    add b32 $r15 $r15 0x100                  // 0x1fca
    or $r9 $r10                              // 0x1fcf
.enc 0xfa
    iowr I[$r15] $r9                         // 0x1fd2
    bra b8 $r2 0x0 ne #loc_1fe1              // 0x1fd5
    bra b8 $r5 0x0 ne #loc_1fe1              // 0x1fd9
    bra b8 $r4 0x0 e #loc_204d               // 0x1fdd
loc_1fe1:
.enc 0x89
    mov $r9 0x900                            // 0x1fe1
    add b32 $r15 $r12 0x20                   // 0x1fe5
    ld b32 $r15 D[$r9+$r15*0x4]              // 0x1fe8
    mov $r9 0x16000                          // 0x1feb
.enc 0xfa
    iowr I[$r9] $r15                         // 0x1fef
.enc 0x89
    mov $r9 0x900                            // 0x1ff2
    add b32 $r15 $r12 0x28                   // 0x1ff6
    ld b32 $r15 D[$r9+$r15*0x4]              // 0x1ff9
    mov $r9 0x16200                          // 0x1ffc
.enc 0xfa
    iowr I[$r9] $r15                         // 0x2000
    mov $r15 0x34005000                      // 0x2003
    sub b32 $r9 $r9 0x100                    // 0x2008
.enc 0xfa
    iowr I[$r9] $r15                         // 0x200d
    mov $r15 0x40000000                      // 0x2010
    add b32 $r9 $r9 0x200                    // 0x2015
.enc 0xfa
    iowr I[$r9] $r15                         // 0x201a
.enc 0x89
    mov $r9 0x900                            // 0x201d
    add b32 $r15 $r12 0x30                   // 0x2021
    ld b32 $r15 D[$r9+$r15*0x4]              // 0x2024
    mov $r9 0x16400                          // 0x2027
.enc 0xfa
    iowr I[$r9] $r15                         // 0x202b
    mov $r9 0x22400                          // 0x202e
.enc 0xfa
    iowr I[$r9] $r3                          // 0x2032
    add b32 $r9 $r9 0x100                    // 0x2035
.enc 0xfa
    iowr I[$r9] $r0                          // 0x203a
    ld b8 $r9 D[$sp+0x28]                    // 0x203d
    mov $r15 0x22600                         // 0x2040
    shl b32 $r9 0x1a                         // 0x2044
    or $r9 $r14 $r9                          // 0x2047
.enc 0xfa
    iowr I[$r15] $r9                         // 0x204a
loc_204d:
    mov $r9 0x10200                          // 0x204d
.enc 0xfa
    iowr I[$r9] $r3                          // 0x2051
    add b32 $r9 $r9 0x100                    // 0x2054
.enc 0xfa
    iowr I[$r9] $r0                          // 0x2059
    or $r15 $r14 $r7                         // 0x205c
    sub b32 $r9 $r9 0x200                    // 0x205f
.enc 0xfa
    iowr I[$r9] $r15                         // 0x2064
    mov $r15 0x1                             // 0x2067
    mov $r9 0x24600                          // 0x2069
.enc 0xfa
    iowr I[$r9] $r15                         // 0x206d
    iord $r9 I[$r9]                          // 0x2070
    bra b32 $r9 0x1 ne #loc_2093             // 0x2073
loc_2077:
    mov $r14 0x600                           // 0x2077
    iord $r9 I[$r14]                         // 0x207a
    and $r9 0x4                              // 0x207d
    bra e #loc_2089                          // 0x2080
    bset $flags $p1                          // 0x2083
    sleep $p1                                // 0x2086
loc_2089:
    mov $r15 0x1300                          // 0x2089
    iord $r9 I[$r15]                         // 0x208c
    bra b16 $r9 0x1 ne #loc_2077             // 0x208f
loc_2093:
    bra b8 $r6 0x0 e #loc_20b8               // 0x2093
    add b32 $r14 $r12 $r12                   // 0x2097
    mov $r9 0x1e200                          // 0x209a
    iord $r9 I[$r9]                          // 0x209e
.enc 0x8d
    mov $r13 0x900                           // 0x20a1
    add b32 $r15 $r14 0x10                   // 0x20a5
    st b32 D[$r13+$r15*0x4] $r9              // 0x20a8
    mov $r9 0x1e300                          // 0x20ab
    iord $r9 I[$r9]                          // 0x20af
    add b32 $r14 $r14 0x11                   // 0x20b2
    st b32 D[$r13+$r14*0x4] $r9              // 0x20b5
loc_20b8:
    add b8 $r8 $r8 0x1                       // 0x20b8
loc_20bb:
    ld b16 $r9 D[$sp+0x26]                   // 0x20bb
    and $r15 $r8 0xff                        // 0x20be
    cmp b16 $r9 $r15                         // 0x20c1
    bra be #loc_20d2                         // 0x20c3
.enc 0x8e
    mov $r14 0x900                           // 0x20c6
    ld b32 $r9 D[$r14+0x238]                 // 0x20ca
    bra b32 $r9 0x0 e #loc_1c6f              // 0x20cd
loc_20d2:
.enc 0xfb 0x84
    mpopadd $r8 0x18                         // 0x20d2
    ret                                      // 0x20d5
    mov $r0 0x0                              // 0x20d7
    mov $r0 0x0                              // 0x20d9
    mov $r0 0x0                              // 0x20db
    mov $r0 0x0                              // 0x20dd
    mov $r0 0x0                              // 0x20df
    mov $r0 0x0                              // 0x20e1
    mov $r0 0x0                              // 0x20e3
    mov $r0 0x0                              // 0x20e5
    mov $r0 0x0                              // 0x20e7
    mov $r0 0x0                              // 0x20e9
    mov $r0 0x0                              // 0x20eb
    mov $r0 0x0                              // 0x20ed
    mov $r0 0x0                              // 0x20ef
    mov $r0 0x0                              // 0x20f1
    mov $r0 0x0                              // 0x20f3
    mov $r0 0x0                              // 0x20f5
    mov $r0 0x0                              // 0x20f7
    mov $r0 0x0                              // 0x20f9
    mov $r0 0x0                              // 0x20fb
    mov $r0 0x0                              // 0x20fd
    mov $r0 -0x77                            // 0x20ff
    mov $r0 0x9                              // 0x2101
    mov $r0 -0xc                             // 0x2103
    .b8 0x30 0xbc 0x0f                       // 0x2105
    mov $r5 -0x7                             // 0x2108
    mov $r2 -0x72604b                        // 0x210a
.enc 0x83
    mov $r3 0xa3c                            // 0x210e
    clear b32 $r9                            // 0x2112
    mov $r8 $sp                              // 0x2114
.enc 0x82
    mov $r2 0x940                            // 0x2117
    st b32 D[$sp+0x3c] $r3                   // 0x211b
    st b32 D[$sp+0x30] $r9                   // 0x211e
    add b32 $r8 $r8 0x48                     // 0x2121
    lbra #loc_24a9                           // 0x2124
loc_2128:
    ld b32 $r3 D[$sp+0x30]                   // 0x2128
    ld b32 $r15 D[$sp+0x30]                  // 0x212b
.enc 0x8e
    mov $r14 0x900                           // 0x212e
    add b32 $r3 $r3 $r14                     // 0x2132
    add b32 $r9 $r3 0x1ec                    // 0x2135
.enc 0x3f
    ld b8 $r9 D[$r9]                         // 0x213a
    st b32 D[$r13+0x23c] $r15                // 0x213c
    bra b8 $r9 0x0 e #loc_2494               // 0x213f
    ld b32 $r9 D[$r13+0x22c]                 // 0x2144
    bra b32 $r9 0x0 e #loc_215f              // 0x2147
.enc 0x89
    mov $r9 0xa6d                            // 0x214b
.enc 0x3f
    ld b8 $r10 D[$r9]                        // 0x214f
    ld b32 $r9 D[$sp+0x3c]                   // 0x2151
    mov $r12 0x2                             // 0x2154
    and $r10 0xff                            // 0x2156
.enc 0xbf
    ld b32 $r11 D[$r9]                       // 0x2159
    lcall #sub_1013                          // 0x215b
loc_215f:
    mov $r9 0x10b00                          // 0x215f
    ld b32 $r14 D[$sp+0x30]                  // 0x2163
.enc 0xfa
    iowr I[$r9] $r14                         // 0x2166
    mov $r1 0x10b1c                          // 0x2169
    iord $r1 I[$r1]                          // 0x216d
    mov $r0 0x10b20                          // 0x2170
    iord $r0 I[$r0]                          // 0x2174
    extr $r9 $r1 0x3:0xd                     // 0x2177
    extr $r15 $r0 0x13:0x1d                  // 0x217b
    extr $r1 $r1 0x13:0x1d                   // 0x217f
    sub b32 $r1 $r9                          // 0x2183
    mov $r9 0x1                              // 0x2186
    extr $r0 $r0 0x3:0xd                     // 0x2188
    add b32 $r10 $r1 $r9                     // 0x218c
    sub b32 $r0 $r9 $r0                      // 0x218f
    add b32 $r0 $r0 $r15                     // 0x2192
    mov b32 $r11 $r0                         // 0x2195
    lcall #sub_24d9                          // 0x2197
    mov b32 $r11 $r0                         // 0x219b
    shl b32 $r0 $r10 0x6                     // 0x219d
    sub b32 $r10 $r1 0x1                     // 0x21a0
    lcall #sub_24d9                          // 0x21a3
    add b32 $r9 $r3 0x224                    // 0x21a7
.enc 0x3f
    ld b8 $r4 D[$r9]                         // 0x21ac
    shl b32 $r5 $r10 0x5                     // 0x21ae
    mov $r9 0x7d0                            // 0x21b1
    bra b8 $r4 0x0 e #loc_21bc               // 0x21b4
    mov $r9 0x186a0                          // 0x21b8
loc_21bc:
    div $r1 $r0 0x2710                       // 0x21bc
    div $r9 $r5 $r9                          // 0x21c0
    st b32 D[$r8] $r1                        // 0x21c3
    st b32 D[$sp+0x38] $r9                   // 0x21c5
    st b32 D[$sp+0x50] $r1                   // 0x21c8
.enc 0x89
    mov $r9 0x900                            // 0x21cb
.enc 0xbf
    ld b32 $r7 D[$r9]                        // 0x21cf
    bra b8 $r4 0x0 e #loc_21f1               // 0x21d1
    ld b32 $r9 D[$r9+0x8]                    // 0x21d5
    mov b32 $r10 $r0                         // 0x21d8
    mov $r11 0x57                            // 0x21da
    div $r9 $r9 0x3c                         // 0x21dc
    st b32 D[$sp+0x58] $r9                   // 0x21df
    lcall #sub_24d9                          // 0x21e2
    div $r10 $r10 0x7d0                      // 0x21e6
    st b32 D[$r8+0x4] $r10                   // 0x21ea
    lbra #loc_2207                           // 0x21ed
loc_21f1:
    ld b32 $r15 D[$r9+0x8]                   // 0x21f1
    shl b32 $r9 $r0 0x3                      // 0x21f4
    add b32 $r9 $r9 $r0                      // 0x21f7
    div $r9 $r9 0x3e8                        // 0x21fa
    div $r15 $r15 0x1e                       // 0x21fe
    st b32 D[$r8+0x4] $r9                    // 0x2201
    st b32 D[$sp+0x58] $r15                  // 0x2204
loc_2207:
    st b32 D[$sp+0x54] $r1                   // 0x2207
    mov $r6 0x7a                             // 0x220a
    bra b8 $r4 0x0 ne #loc_2212              // 0x220c
    mov $r6 0x57                             // 0x2210
loc_2212:
.enc 0x89
    mov $r9 0x900                            // 0x2212
    ld b32 $r11 D[$r9+0x8]                   // 0x2216
    ld b32 $r9 D[$r9+0xc]                    // 0x2219
    ld b32 $r12 D[$r2+0x4]                   // 0x221c
    extr $r0 $r7 0x8:0xa                     // 0x221f
    st b32 D[$sp+0x24] $r9                   // 0x2222
    ld b32 $r14 D[$sp+0x24]                  // 0x2225
    and $r9 $r7 0xf                          // 0x2228
    st b32 D[$sp+0x40] $r9                   // 0x222b
    extr $r9 $r7 0x4:0x7                     // 0x222e
    st b32 D[$sp+0x34] $r14                  // 0x2231
    st b32 D[$sp+0x44] $r9                   // 0x2234
    add b32 $r9 $r11 $r11                    // 0x2237
    add b32 $r9 $r9 $r11                     // 0x223a
    shl b32 $r9 0x3                          // 0x223d
    add b32 $r9 $r9 $r11                     // 0x2240
    div $r9 $r9 $r6                          // 0x2243
    st b32 D[$sp+0x2c] $r9                   // 0x2246
    st b32 D[$sp+0x5c] $r9                   // 0x2249
    cmp b32 $r14 $r12                        // 0x224c
    bra ae #loc_2254                         // 0x224e
    st b32 D[$sp+0x34] $r12                  // 0x2251
loc_2254:
    mov $r14 $sp                             // 0x2254
    mov $r13 $sp                             // 0x2257
    add b32 $r14 $r14 0x40                   // 0x225a
    add b32 $r13 $r13 0x60                   // 0x225d
    clear b32 $r1                            // 0x2260
    clear b32 $r10                           // 0x2262
loc_2264:
    bra b8 $r4 0x0 e #loc_2273               // 0x2264
    bra b32 $r1 0x0 ne #loc_2273             // 0x2268
    st b32 D[$sp+0x60] $r1                   // 0x226c
    lbra #loc_22fb                           // 0x226f
loc_2273:
    add b32 $r9 $r8 $r10                     // 0x2273
.enc 0xbf
    ld b32 $r15 D[$r9]                       // 0x2276
    cmp b32 $r12 $r15                        // 0x2278
    bra ae #loc_22da                         // 0x227a
    mov $r9 $sp                              // 0x227d
    add b32 $r9 $r9 0x50                     // 0x2280
    add b32 $r9 $r9 $r10                     // 0x2283
.enc 0xbf
    ld b32 $r9 D[$r9]                        // 0x2286
    cmp b32 $r11 $r9                         // 0x2288
    bra be #loc_22b6                         // 0x228a
    ld b32 $r3 D[$sp+0x24]                   // 0x228d
    cmp b32 $r3 $r15                         // 0x2290
    bra ae #loc_22b6                         // 0x2292
    mov $r9 $sp                              // 0x2295
    ld b32 $r3 D[$sp+0x34]                   // 0x2298
    add b32 $r9 $r9 0x58                     // 0x229b
    add b32 $r9 $r9 $r10                     // 0x229e
.enc 0xbf
    ld b32 $r9 D[$r9]                        // 0x22a1
    cmp b32 $r9 $r3                          // 0x22a3
    bra b #loc_22b6                          // 0x22a5
    mov $r9 0x8                              // 0x22a8
    mov $r3 0x2                              // 0x22aa
    st b32 D[$r14] $r9                       // 0x22ac
    st b32 D[$r13] $r3                       // 0x22ae
    mov $r9 0x1                              // 0x22b0
    lbra #loc_22b8                           // 0x22b2
loc_22b6:
    clear b8 $r9                             // 0x22b6
loc_22b8:
    cmp b32 $r11 $r15                        // 0x22b8
    bra ae #loc_22f1                         // 0x22ba
    bra b8 $r9 0x0 ne #loc_22fb              // 0x22bd
.enc 0xbf
    ld b32 $r9 D[$r14]                       // 0x22c1
    sub b32 $r9 $r9 0x1                      // 0x22c3
    st b32 D[$r14] $r9                       // 0x22c6
    bra le #loc_22f5                         // 0x22c8
    mov $r9 0x2                              // 0x22cb
    cmp b32 $r12 $r11                        // 0x22cd
    bra b #loc_22f9                          // 0x22cf
    mov $r15 0x1                             // 0x22d2
    st b32 D[$r13] $r15                      // 0x22d4
    lbra #loc_22fb                           // 0x22d6
loc_22da:
    cmp b32 $r11 $r15                        // 0x22da
    bra ae #loc_22f5                         // 0x22dc
.enc 0xbf
    ld b32 $r9 D[$r14]                       // 0x22df
    sub b32 $r9 $r9 0x1                      // 0x22e1
    st b32 D[$r14] $r9                       // 0x22e4
    bra le #loc_22f5                         // 0x22e6
    mov $r3 0x1                              // 0x22e9
    st b32 D[$r13] $r3                       // 0x22eb
    lbra #loc_22fb                           // 0x22ed
loc_22f1:
    bra b8 $r9 0x1 e #loc_22fb               // 0x22f1
loc_22f5:
    clear b32 $r9                            // 0x22f5
    st b32 D[$r14] $r9                       // 0x22f7
loc_22f9:
    st b32 D[$r13] $r9                       // 0x22f9
loc_22fb:
    add b32 $r1 $r1 0x1                      // 0x22fb
    add b32 $r14 $r14 0x4                    // 0x22fe
    add b32 $r10 $r10 0x4                    // 0x2301
    add b32 $r13 $r13 0x4                    // 0x2304
    bra b32 $r1 0x2 ne #loc_2264             // 0x2307
    bra b32 $r0 0x0 ne #loc_2330             // 0x230c
.enc 0xbf
    ld b32 $r9 D[$r2]                        // 0x2310
    ld b32 $r14 D[$sp+0x38]                  // 0x2312
    cmp b32 $r9 $r14                         // 0x2315
    bra a #loc_23c4                          // 0x2317
    ld b32 $r9 D[$r8+0x4]                    // 0x231b
    cmp b32 $r12 $r9                         // 0x231e
    bra ae #loc_23c4                         // 0x2320
    mov $r10 0x1                             // 0x2324
    cmp b32 $r11 $r9                         // 0x2326
    bra b #loc_24c0                          // 0x2328
    lbra #loc_23c4                           // 0x232c
loc_2330:
    add b32 $r9 $r5 $r5                      // 0x2330
    add b32 $r9 $r9 $r5                      // 0x2333
    div $r10 $r9 0x1388                      // 0x2336
    bra b32 $r0 0x1 e #loc_2342              // 0x233a
    bra b32 $r0 0x3 ne #loc_2369             // 0x233e
loc_2342:
.enc 0xbf
    ld b32 $r9 D[$r2]                        // 0x2342
    cmp b32 $r9 $r10                         // 0x2344
    bra b #loc_23c4                          // 0x2346
    ld b32 $r9 D[$r8+0x4]                    // 0x2349
    cmp b32 $r11 $r9                         // 0x234c
    bra ae #loc_23c4                         // 0x234e
    add b32 $r9 $r12 $r12                    // 0x2351
    add b32 $r9 $r9 $r12                     // 0x2354
    shl b32 $r9 0x3                          // 0x2357
    add b32 $r9 $r9 $r12                     // 0x235a
    div $r9 $r9 $r6                          // 0x235d
    cmp b32 $r9 $r11                         // 0x2360
    bra be #loc_23c4                         // 0x2362
    lbra #loc_239f                           // 0x2365
loc_2369:
    bra b32 $r0 0x2 e #loc_2371              // 0x2369
    bra b32 $r0 0x4 ne #loc_23a6             // 0x236d
loc_2371:
.enc 0xbf
    ld b32 $r14 D[$r2]                       // 0x2371
    cmp b32 $r14 $r10                        // 0x2373
    bra b #loc_23c4                          // 0x2375
    ld b32 $r9 D[$r8+0x4]                    // 0x2378
    cmp b32 $r12 $r9                         // 0x237b
    bra ae #loc_23c4                         // 0x237d
    ld b32 $r15 D[$sp+0x2c]                  // 0x2380
    cmp b32 $r15 $r12                        // 0x2383
    bra be #loc_23c4                         // 0x2385
.enc 0x89
    mov $r9 0x900                            // 0x2388
    ld b32 $r15 D[$r9+0x4]                   // 0x238c
    add b32 $r9 $r15 $r15                    // 0x238f
    cmp b32 $r14 $r9                         // 0x2392
    bra a #loc_23c4                          // 0x2394
    add b32 $r9 $r14 $r14                    // 0x2397
    cmp b32 $r15 $r9                         // 0x239a
    bra a #loc_23c4                          // 0x239c
loc_239f:
    add b32 $r10 $r0 0x1                     // 0x239f
    lbra #loc_24c0                           // 0x23a2
loc_23a6:
    bra b32 $r0 0x5 ne #loc_23c4             // 0x23a6
.enc 0xbf
    ld b32 $r9 D[$r2]                        // 0x23aa
    ld b32 $r3 D[$sp+0x38]                   // 0x23ac
    cmp b32 $r9 $r3                          // 0x23af
    bra a #loc_23c4                          // 0x23b1
    ld b32 $r9 D[$r8+0x4]                    // 0x23b4
    cmp b32 $r12 $r9                         // 0x23b7
    bra ae #loc_23c4                         // 0x23b9
    mov $r10 0x1                             // 0x23bc
    cmp b32 $r11 $r9                         // 0x23be
.enc 0xf5
    bra b #loc_23e7                          // 0x23c0
loc_23c4:
.enc 0xbf
    ld b32 $r9 D[$r2]                        // 0x23c4
    ld b32 $r14 D[$sp+0x38]                  // 0x23c6
    cmp b32 $r9 $r14                         // 0x23c9
    bra a #loc_24cc                          // 0x23cb
    ld b32 $r9 D[$r8+0x4]                    // 0x23cf
    cmp b32 $r12 $r9                         // 0x23d2
    bra ae #loc_24cc                         // 0x23d4
    cmp b32 $r11 $r9                         // 0x23d8
    xbit $r9 $flags c                        // 0x23da
    xor $r9 0x1                              // 0x23dd
    xor $r10 $r9 0x1                         // 0x23e0
    lbra #loc_24ce                           // 0x23e3
loc_23e7:
    ld b32 $r9 D[$sp+0x64]                   // 0x23e7
    mov $r13 0x1                             // 0x23ea
    bra b32 $r9 0x0 e #loc_23fd              // 0x23ec
    cmp b32 $r9 $r13                         // 0x23f0
    xbit $r9 $flags z                        // 0x23f2
    mov b8 $r15 $r13                         // 0x23f5
    mov b8 $r11 $r9                          // 0x23f7
    lbra #loc_2416                           // 0x23f9
loc_23fd:
    ld b32 $r9 D[$sp+0x60]                   // 0x23fd
    bra b32 $r9 0x0 ne #loc_240c             // 0x2400
    clear b8 $r15                            // 0x2404
    clear b8 $r11                            // 0x2406
    lbra #loc_2416                           // 0x2408
loc_240c:
    cmp b32 $r9 0x1                          // 0x240c
    xbit $r9 $flags z                        // 0x240f
    mov $r15 0x1                             // 0x2412
    mov b8 $r11 $r9                          // 0x2414
loc_2416:
.enc 0x89
    mov $r9 0x900                            // 0x2416
    ld b32 $r3 D[$r9+0x8]                    // 0x241a
    ld b32 $r14 D[$r2+0x4]                   // 0x241d
    st b32 D[$r9+0xc] $r3                    // 0x2420
.enc 0xbf
    ld b32 $r3 D[$r2]                        // 0x2423
    st b32 D[$r9+0x8] $r14                   // 0x2425
    st b32 D[$r9+0x4] $r3                    // 0x2428
    ld b32 $r9 D[$sp+0x40]                   // 0x242b
    cmp b32 $r9 0x0                          // 0x242e
    bra ge #loc_243a                         // 0x2431
    clear b32 $r14                           // 0x2434
    lbra #loc_243d                           // 0x2436
loc_243a:
    and $r14 $r9 0xf                         // 0x243a
loc_243d:
    ld b32 $r9 D[$sp+0x44]                   // 0x243d
    cmp b32 $r9 0x0                          // 0x2440
    bra ge #loc_244c                         // 0x2443
    clear b32 $r9                            // 0x2446
    lbra #loc_2452                           // 0x2448
loc_244c:
    shl b32 $r9 0x4                          // 0x244c
    and $r9 0xff                             // 0x244f
loc_2452:
.enc 0x80
    mov $r0 0x900                            // 0x2452
    ld b32 $r12 D[$r0+0x22c]                 // 0x2456
    or $r14 $r9 $r14                         // 0x2459
    and $r9 $r10 0x7                         // 0x245c
    shl b32 $r9 0x8                          // 0x245f
    shl b32 $r13 0xb                         // 0x2462
    or $r14 $r9                              // 0x2465
    and $r15 0xff                            // 0x2468
    or $r14 $r13                             // 0x246b
    and $r9 $r11 0xff                        // 0x246e
    st b32 D[$r2] $r15                       // 0x2471
    st b32 D[$r0] $r14                       // 0x2473
    st b32 D[$r2+0x4] $r9                    // 0x2475
    bra b32 $r12 0x0 e #loc_2494             // 0x2478
.enc 0x89
    mov $r9 0xa6d                            // 0x247c
.enc 0x3f
    ld b8 $r10 D[$r9]                        // 0x2480
    ld b32 $r9 D[$sp+0x3c]                   // 0x2482
    mov b32 $r14 $r0                         // 0x2485
    clear b32 $r12                           // 0x2487
    and $r10 0xff                            // 0x2489
.enc 0xbf
    ld b32 $r11 D[$r9]                       // 0x248c
    mov $r13 0x2                             // 0x248e
    lcall #sub_102b                          // 0x2490
loc_2494:
    ld b32 $r14 D[$sp+0x30]                  // 0x2494
    ld b32 $r15 D[$sp+0x3c]                  // 0x2497
    add b32 $r2 $r2 0x8                      // 0x249a
    add b32 $r14 $r14 0x1                    // 0x249d
    add b32 $r15 $r15 0x4                    // 0x24a0
    st b32 D[$sp+0x30] $r14                  // 0x24a3
    st b32 D[$sp+0x3c] $r15                  // 0x24a6
loc_24a9:
.enc 0x8d
    mov $r13 0x900                           // 0x24a9
    ld b32 $r3 D[$sp+0x30]                   // 0x24ad
    ld b16 $r9 D[$r13+0x168]                 // 0x24b0
    sethi $r9 0x0                            // 0x24b3
    cmp b32 $r3 $r9                          // 0x24b6
    bra l #loc_2128                          // 0x24b8
    lbra #loc_24d4                           // 0x24bc
loc_24c0:
    and $r9 $r7 0x800                        // 0x24c0
    bra ne #loc_23e7                         // 0x24c4
    lbra #loc_24ce                           // 0x24c8
loc_24cc:
    clear b32 $r10                           // 0x24cc
loc_24ce:
    clear b32 $r13                           // 0x24ce
    lbra #loc_23fd                           // 0x24d0
loc_24d4:
.enc 0xfb 0x84
    mpopadd $r8 0x44                         // 0x24d4
    ret                                      // 0x24d7

// ---- sub_24d9 ----
sub_24d9:
    shr b32 $r15 $r10 0x10                   // 0x24d9
    shr b32 $r9 $r11 0x10                    // 0x24dc
    muls $r9 $r10 $r9                        // 0x24df
    mulu $r10 $r11 $r10                      // 0x24e2
    muls $r11 $r15                           // 0x24e5
    add b32 $r11 $r11 $r9                    // 0x24e8
    shl b32 $r11 0x10                        // 0x24eb
    add b32 $r10 $r11 $r10                   // 0x24ee
    ret                                      // 0x24f1
    mov $r0 0x0                              // 0x24f3
    mov $r0 0x0                              // 0x24f5
    mov $r0 0x0                              // 0x24f7
    mov $r0 0x0                              // 0x24f9
    mov $r0 0x0                              // 0x24fb
    mov $r0 0x0                              // 0x24fd
    mov $r0 -0x71                            // 0x24ff
    mov $r0 0x9                              // 0x2501
    mov $r0 -0xc                             // 0x2503
    .b8 0x30 0xe0 0x09                       // 0x2505
    mov $r6 -0x7                             // 0x2508
    mov $r2 -0x4a054e                        // 0x250a
    .b8 0xf9 0x8d                            // 0x250e
    mov b32 $r13 $r15                        // 0x2510
    clear b32 $r11                           // 0x2512
    clear b32 $r14                           // 0x2514
    mov $r3 0x14300                          // 0x2516
    mov $r2 0x14308                          // 0x251a
    mov $r1 0x14304                          // 0x251e
    mov $r0 0x14360                          // 0x2522
    mov b32 $r8 $r15                         // 0x2526
    mov $r5 0x10b00                          // 0x2528
    mov $r4 0x10b04                          // 0x252c
    mov $r6 -0xfc01                          // 0x2530
    lbra #loc_2678                           // 0x2534
loc_2538:
.enc 0x87
    mov $r7 0x900                            // 0x2538
    add b32 $r12 $r11 $r7                    // 0x253c
    add b32 $r9 $r12 0x1ec                   // 0x253f
.enc 0x3f
    ld b8 $r9 D[$r9]                         // 0x2544
    bra b8 $r9 0x0 e #loc_25a0               // 0x2546
    ld b32 $r9 D[$r10+0x40]                  // 0x254a
    bra b32 $r9 0x0 e #loc_25a0              // 0x254d
    ld b32 $r9 D[$r10+0x44]                  // 0x2551
    ld b32 $r15 D[$r13+0x170]                // 0x2554
    bra b32 $r9 0x0 e #loc_2562              // 0x2557
    and $r9 $r15 $r6                         // 0x255b
    lbra #loc_2569                           // 0x255e
loc_2562:
    mov $r7 -0xf201                          // 0x2562
    and $r9 $r15 $r7                         // 0x2566
loc_2569:
    st b32 D[$r13+0x170] $r9                 // 0x2569
    ld b32 $r9 D[$r13+0x1b0]                 // 0x256c
    and $r9 0x7f                             // 0x256f
    bra b32 $r9 0x44 e #loc_2580             // 0x2572
    bra b32 $r9 0x48 e #loc_2580             // 0x2576
    clear b32 $r15                           // 0x257a
    lbra #loc_2582                           // 0x257c
loc_2580:
    mov $r15 0x5                             // 0x2580
loc_2582:
    ld b32 $r9 D[$r13+0x190]                 // 0x2582
    mov $r7 -0x10                            // 0x2585
    and $r9 $r7                              // 0x2587
    or $r9 $r15 $r9                          // 0x258a
    st b32 D[$r13+0x190] $r9                 // 0x258d
.enc 0xfa
    iowr I[$r5] $r11                         // 0x2590
    ld b32 $r15 D[$r13+0x170]                // 0x2593
.enc 0xfa
    iowr I[$r4] $r15                         // 0x2596
    mov $r15 0x10b08                         // 0x2599
.enc 0xfa
    iowr I[$r15] $r9                         // 0x259d
loc_25a0:
    add b32 $r9 $r12 0x1f4                   // 0x25a0
.enc 0x3f
    ld b8 $r9 D[$r9]                         // 0x25a5
    bra b8 $r9 0x0 e #loc_2656               // 0x25a7
    add b32 $r9 $r12 0x1fc                   // 0x25ac
.enc 0x3f
    ld b8 $r9 D[$r9]                         // 0x25b1
    ld b32 $r15 D[$r13+0x170]                // 0x25b3
    ld b32 $r12 D[$r13+0x108]                // 0x25b6
    bra b8 $r9 0x0 e #loc_2617               // 0x25b9
    mov $r7 0x14330                          // 0x25bd
    add b32 $r14 $r14 $r7                    // 0x25c1
    iord $r9 I[$r14]                         // 0x25c4
.enc 0xfa
    iowr I[$r3] $r9                          // 0x25c7
    add b32 $r14 $r14 0x8                    // 0x25ca
    iord $r9 I[$r14]                         // 0x25cd
.enc 0xfa
    iowr I[$r2] $r9                          // 0x25d0
    sub b32 $r14 $r14 0x4                    // 0x25d3
    iord $r9 I[$r14]                         // 0x25d6
.enc 0xfa
    iowr I[$r1] $r9                          // 0x25d9
    add b32 $r14 $r14 0x8                    // 0x25dc
    iord $r9 I[$r14]                         // 0x25df
    sub b32 $r14 $r14 0x30                   // 0x25e2
.enc 0xfa
    iowr I[$r14] $r9                         // 0x25e5
    add b32 $r14 $r14 0x38                   // 0x25e8
    iord $r9 I[$r14]                         // 0x25eb
    sub b32 $r14 $r14 0x30                   // 0x25ee
.enc 0xfa
    iowr I[$r14] $r9                         // 0x25f1
    add b32 $r14 $r14 0x2c                   // 0x25f4
    iord $r9 I[$r14]                         // 0x25f7
    sub b32 $r14 $r14 0x30                   // 0x25fa
.enc 0xfa
    iowr I[$r14] $r9                         // 0x25fd
    extr $r9 $r12 0x10:0x17                  // 0x2600
    mov $r12 -0x14310                        // 0x2603
    st b32 D[$r13+0x108] $r9                 // 0x2607
    add b32 $r14 $r14 $r12                   // 0x260a
.enc 0xfa
    iowr I[$r0] $r9                          // 0x260d
    and $r9 $r15 $r6                         // 0x2610
    lbra #loc_264d                           // 0x2613
loc_2617:
    mov $r7 0x14318                          // 0x2617
    add b32 $r14 $r14 $r7                    // 0x261b
    iord $r9 I[$r14]                         // 0x261e
.enc 0xfa
    iowr I[$r3] $r9                          // 0x2621
    add b32 $r14 $r14 0x8                    // 0x2624
    iord $r9 I[$r14]                         // 0x2627
.enc 0xfa
    iowr I[$r2] $r9                          // 0x262a
    sub b32 $r14 $r14 0x4                    // 0x262d
    iord $r9 I[$r14]                         // 0x2630
    mov $r7 -0x1431c                         // 0x2633
    add b32 $r14 $r14 $r7                    // 0x2637
.enc 0xfa
    iowr I[$r1] $r9                          // 0x263a
    extr $r9 $r12 0x8:0xf                    // 0x263d
    st b32 D[$r13+0x108] $r9                 // 0x2640
.enc 0xfa
    iowr I[$r0] $r9                          // 0x2643
    mov $r12 -0xfe01                         // 0x2646
    and $r9 $r15 $r12                        // 0x264a
loc_264d:
    st b32 D[$r13+0x170] $r9                 // 0x264d
.enc 0xfa
    iowr I[$r5] $r11                         // 0x2650
.enc 0xfa
    iowr I[$r4] $r9                          // 0x2653
loc_2656:
    add b32 $r11 $r11 0x1                    // 0x2656
    add b32 $r14 $r14 0x100                  // 0x2659
    add b32 $r3 $r3 0x100                    // 0x265e
    add b32 $r2 $r2 0x100                    // 0x2663
    add b32 $r1 $r1 0x100                    // 0x2668
    add b32 $r13 $r13 0x4                    // 0x266d
    add b32 $r0 $r0 0x100                    // 0x2670
    add b32 $r10 $r10 0x8                    // 0x2675
loc_2678:
    ld b16 $r9 D[$r8+0x168]                  // 0x2678
    and $r7 $r9 0xffff                       // 0x267b
    cmp b32 $r11 $r7                         // 0x267f
    bra ge #loc_268c                         // 0x2681
    ld b32 $r9 D[$r8+0x238]                  // 0x2684
    bra b32 $r9 0x0 e #loc_2538              // 0x2687
loc_268c:
    mov $r9 0x10b40                          // 0x268c
    iord $r5 I[$r9]                          // 0x2690
    mov $r15 0x28000                         // 0x2693
    iord $r9 I[$r15]                         // 0x2697
    and $r9 0x3400                           // 0x269a
    or $r9 $r5                               // 0x269e
.enc 0xfa
    iowr I[$r15] $r9                         // 0x26a1
    clear b32 $r10                           // 0x26a4
    mov $r1 $sp                              // 0x26a6
    clear b32 $r6                            // 0x26a9
    add b32 $r1 $r1 0x24                     // 0x26ab
    mov $r3 0xff                             // 0x26ae
    mov $r13 0x10b4c                         // 0x26b1
    mov $r2 0x29100                          // 0x26b5
    mov $r8 0x1                              // 0x26b9
    lbra #loc_27a1                           // 0x26bb
loc_26bf:
    mov $r14 0x10b00                         // 0x26bf
.enc 0xfa
    iowr I[$r14] $r10                        // 0x26c3
    mov $r15 0x10b04                         // 0x26c6
    iord $r9 I[$r15]                         // 0x26ca
    clear b32 $r12                           // 0x26cd
    st b32 D[$r1] $r12                       // 0x26cf
    and $r9 0x1                              // 0x26d1
    bra e #loc_2793                          // 0x26d4
    add b32 $r14 $r14 0x1c                   // 0x26d8
    iord $r0 I[$r14]                         // 0x26db
    add b32 $r15 $r15 0x1c                   // 0x26de
    iord $r11 I[$r15]                        // 0x26e1
    extr $r9 $r0 0x10:0x1d                   // 0x26e4
    add b32 $r9 $r9 0x1                      // 0x26e8
    or $r14 $r9 0x7                          // 0x26eb
    shr b32 $r9 $r5 $r10                     // 0x26ee
    and $r12 $r9 0x1                         // 0x26f1
    bra e #loc_2701                          // 0x26f4
    cmp b32 $r14 0xffe                       // 0x26f7
    bra le #loc_2701                         // 0x26fb
    mov $r14 0xfff                           // 0x26fe
loc_2701:
    and $r9 $r0 0x1ff8                       // 0x2701
    sub b32 $r9 $r8 $r9                      // 0x2705
    add b32 $r4 $r9 $r14                     // 0x2708
    mov $r14 0x10b30                         // 0x270b
    iord $r9 I[$r14]                         // 0x270f
    and $r15 $r9 0x3fff                      // 0x2712
    shl b32 $r14 $r4 0x4                     // 0x2716
    extr $r9 $r9 0x10:0x1d                   // 0x2719
    sub b32 $r9 $r15                         // 0x271d
    add b32 $r9 $r9 0x1                      // 0x2720
    and $r9 0x1fff                           // 0x2723
    div $r14 $r14 $r9                        // 0x2727
    st b32 D[$r1] $r14                       // 0x272a
    cmp b32 $r14 0x10                        // 0x272c
    bra a #loc_2743                          // 0x272f
    mov $r15 0x10b18                         // 0x2732
    iord $r9 I[$r15]                         // 0x2736
    bra b32 $r9 0x0 e #loc_2743              // 0x2739
    shl b32 $r9 $r8 $r10                     // 0x273d
    xor $r3 $r9                              // 0x2740
loc_2743:
    bra b32 $r12 0x0 e #loc_2791             // 0x2743
    add b32 $r6 $r6 $r14                     // 0x2747
    iord $r9 I[$r13]                         // 0x274a
.enc 0xfa
    iowr I[$r2] $r9                          // 0x274d
    mov $r9 0x190b4                          // 0x2750
    and $r15 $r11 0x3fff                     // 0x2754
    add b32 $r13 $r13 $r9                    // 0x2758
    extr $r9 $r11 0x10:0x1d                  // 0x275b
    sub b32 $r9 $r15                         // 0x275f
    add b32 $r9 $r9 0x1                      // 0x2762
    and $r9 0x1fff                           // 0x2765
    shl b32 $r9 0x10                         // 0x2769
    or $r9 $r4 $r9                           // 0x276c
.enc 0xfa
    iowr I[$r13] $r9                         // 0x276f
    and $r9 $r11 0xfff                       // 0x2772
    and $r15 $r0 0xff8                       // 0x2776
    shl b32 $r9 0x10                         // 0x277a
    add b32 $r13 $r13 0x20                   // 0x277d
    or $r9 $r15                              // 0x2780
.enc 0xfa
    iowr I[$r13] $r9                         // 0x2783
    mov $r12 -0x190d4                        // 0x2786
    add b32 $r13 $r13 $r12                   // 0x278a
    lbra #loc_2793                           // 0x278d
loc_2791:
    st b32 D[$r1] $r12                       // 0x2791
loc_2793:
    add b32 $r10 $r10 0x1                    // 0x2793
    add b32 $r1 $r1 0x4                      // 0x2796
    add b32 $r13 $r13 0x4                    // 0x2799
    add b32 $r2 $r2 0x100                    // 0x279c
loc_27a1:
    cmp b32 $r10 $r7                         // 0x27a1
    bra l #loc_26bf                          // 0x27a3
    or $r15 $r3 0x100                        // 0x27a7
    mov $r9 0x10d00                          // 0x27ab
.enc 0xfa
    iowr I[$r9] $r15                         // 0x27af
    bra b32 $r5 0x0 e #loc_2847              // 0x27b2
    mov $r11 $sp                             // 0x27b7
    clear b32 $r10                           // 0x27ba
    clear b32 $r0                            // 0x27bc
    clear b32 $r13                           // 0x27be
    add b32 $r11 $r11 0x24                   // 0x27c0
loc_27c3:
    add b32 $r9 $r11 $r13                    // 0x27c3
.enc 0xbf
    ld b32 $r14 D[$r9]                       // 0x27c6
    add b32 $r12 $r13 $r13                   // 0x27c8
    add b32 $r13 $r13 0x4                    // 0x27cb
    shl b32 $r9 $r14 0x5                     // 0x27ce
    shl b32 $r15 $r14 0x7                    // 0x27d1
    add b32 $r9 $r9 $r15                     // 0x27d4
    div $r9 $r9 $r6                          // 0x27d7
    bra b32 $r14 0x0 e #loc_27e4             // 0x27da
    bra b32 $r9 0x0 ne #loc_27e4             // 0x27de
    mov $r9 0x1                              // 0x27e2
loc_27e4:
    add b32 $r10 $r10 $r9                    // 0x27e4
    shl b32 $r9 $r12                         // 0x27e7
    or $r0 $r9                               // 0x27ea
    bra b32 $r13 0x10 ne #loc_27c3           // 0x27ed
    mov $r9 $sp                              // 0x27f1
    clear b32 $r11                           // 0x27f4
    add b32 $r9 $r9 0x24                     // 0x27f6
    clear b32 $r12                           // 0x27f9
    add b32 $r1 $r9 0x1c                     // 0x27fb
    add b32 $r13 $r9 0x10                    // 0x27fe
loc_2801:
.enc 0xbf
    ld b32 $r9 D[$r13]                       // 0x2801
    add b32 $r13 $r13 0x4                    // 0x2803
    shl b32 $r15 $r9 0x5                     // 0x2806
    shl b32 $r14 $r9 0x7                     // 0x2809
    add b32 $r15 $r15 $r14                   // 0x280c
    div $r15 $r15 $r6                        // 0x280f
    bra b32 $r9 0x0 e #loc_281c              // 0x2812
    bra b32 $r15 0x0 ne #loc_281c            // 0x2816
    mov $r15 0x1                             // 0x281a
loc_281c:
    shl b32 $r9 $r15 $r12                    // 0x281c
    add b32 $r10 $r10 $r15                   // 0x281f
    or $r11 $r9                              // 0x2822
    add b32 $r12 $r12 0x8                    // 0x2825
    cmp b32 $r13 $r1                         // 0x2828
    bra ne #loc_2801                         // 0x282a
    mov $r9 0x29a00                          // 0x282d
.enc 0xfa
    iowr I[$r9] $r0                          // 0x2831
    mov $r9 0xa0                             // 0x2834
    mov $r15 0x29b00                         // 0x2837
    sub b32 $r9 $r10                         // 0x283b
    shl b32 $r9 0x18                         // 0x283e
    or $r9 $r11                              // 0x2841
.enc 0xfa
    iowr I[$r15] $r9                         // 0x2844
loc_2847:
    mov $r9 0x10c00                          // 0x2847
    iord $r12 I[$r9]                         // 0x284b
    clear b32 $r14                           // 0x284e
    clear b32 $r13                           // 0x2850
    mov $r0 0x10b00                          // 0x2852
    mov $r10 0x10b04                         // 0x2856
    mov $r11 0xf                             // 0x285a
    lbra #loc_2884                           // 0x285c
loc_2860:
.enc 0xfa
    iowr I[$r0] $r14                         // 0x2860
    iord $r9 I[$r10]                         // 0x2863
    and $r9 0x1                              // 0x2866
    bra e #loc_2881                          // 0x2869
    shl b32 $r15 $r11 $r13                   // 0x286c
    and $r9 $r14 0xf                         // 0x286f
    not b32 $r15 $r15                        // 0x2872
    shl b32 $r9 $r13                         // 0x2875
    add b32 $r13 $r13 0x4                    // 0x2878
    or $r15 $r9                              // 0x287b
    and $r12 $r15                            // 0x287e
loc_2881:
    add b32 $r14 $r14 0x1                    // 0x2881
loc_2884:
    cmp b32 $r14 $r7                         // 0x2884
    bra l #loc_2860                          // 0x2886
    mov $r9 0x10c00                          // 0x2889
.enc 0xfa
    iowr I[$r9] $r12                         // 0x288d
    mov $r15 0x8                             // 0x2890
    mov $r9 0x2200                           // 0x2892
.enc 0xfa
    iowr I[$r9] $r15                         // 0x2895
    mov $r9 0x10b38                          // 0x2898
    iord $r9 I[$r9]                          // 0x289c
    mov $r15 0x10b3c                         // 0x289f
    iord $r14 I[$r15]                        // 0x28a3
    extr $r15 $r9 0x10:0x1d                  // 0x28a6
    and $r9 0x3fff                           // 0x28aa
    cmp b32 $r9 $r15                         // 0x28ae
    bra a #loc_2902                          // 0x28b0
    extr $r15 $r14 0x10:0x1d                 // 0x28b3
    and $r9 $r14 0x3fff                      // 0x28b7
    cmp b32 $r9 $r15                         // 0x28bb
    bra a #loc_2902                          // 0x28bd
    mov $r15 0x22800                         // 0x28c0
    iord $r9 I[$r15]                         // 0x28c4
    or $r9 0x4                               // 0x28c7
.enc 0xfa
    iowr I[$r15] $r9                         // 0x28ca
    clear b32 $r15                           // 0x28cd
    mov $r9 0x10000                          // 0x28cf
.enc 0xfa
    iowr I[$r9] $r15                         // 0x28d3
    mov $r15 0x1                             // 0x28d6
    mov $r9 0x24600                          // 0x28d8
.enc 0xfa
    iowr I[$r9] $r15                         // 0x28dc
    iord $r9 I[$r9]                          // 0x28df
    bra b32 $r9 0x1 ne #loc_2902             // 0x28e2
    mov $r14 0x600                           // 0x28e6
    mov $r15 0x1300                          // 0x28e9
loc_28ec:
    iord $r9 I[$r14]                         // 0x28ec
    and $r9 0x4                              // 0x28ef
    bra e #loc_28fb                          // 0x28f2
    bset $flags $p1                          // 0x28f5
    sleep $p1                                // 0x28f8
loc_28fb:
    iord $r9 I[$r15]                         // 0x28fb
    bra b16 $r9 0x1 ne #loc_28ec             // 0x28fe
loc_2902:
.enc 0x8e
    mov $r14 0x900                           // 0x2902
    ld b32 $r11 D[$r14+0x15c]                // 0x2906
    bra b32 $r11 0x0 e #loc_2a1e             // 0x2909
    ld b32 $r9 D[$r14+0x160]                 // 0x290e
    mov $r15 0x10000                         // 0x2911
    and $r9 $r15                             // 0x2915
    bra e #loc_296e                          // 0x2918
    mov b32 $r11 $r14                        // 0x291b
    clear b32 $r13                           // 0x291d
    mov $r12 0x15100                         // 0x291f
    lbra #loc_294d                           // 0x2923
loc_2927:
    iord $r15 I[$r12]                        // 0x2927
.enc 0x8e
    mov $r14 0x900                           // 0x292a
    shl b32 $r9 $r13 0x3                     // 0x292e
    add b32 $r9 $r9 $r14                     // 0x2931
    st b32 D[$r9] $r15                       // 0x2934
    add b32 $r15 $r12 0x100                  // 0x2936
    iord $r15 I[$r15]                        // 0x293b
    add b32 $r9 $r13 $r13                    // 0x293e
    add b32 $r12 $r12 0x4                    // 0x2941
    add b32 $r9 $r9 0x1                      // 0x2944
    add b32 $r13 $r13 0x1                    // 0x2947
    st b32 D[$r11+$r9*0x4] $r15              // 0x294a
loc_294d:
    ld b16 $r9 D[$r11+0x168]                 // 0x294d
.enc 0x8e
    mov $r14 0x900                           // 0x2950
    sethi $r9 0x0                            // 0x2954
    cmp b32 $r13 $r9                         // 0x2957
    bra l #loc_2927                          // 0x2959
.enc 0x89
    mov $r9 0xa6d                            // 0x295c
.enc 0x3f
    ld b8 $r10 D[$r9]                        // 0x2960
    ld b32 $r11 D[$r14+0x15c]                // 0x2962
    clear b32 $r12                           // 0x2965
    and $r10 0xff                            // 0x2967
    lbra #loc_2a18                           // 0x296a
loc_296e:
    mov $r9 0x24010                          // 0x296e
    iord $r9 I[$r9]                          // 0x2972
    st b32 D[$r14] $r9                       // 0x2975
    mov $r9 0x24014                          // 0x2977
    iord $r9 I[$r9]                          // 0x297b
    st b32 D[$r14+0x4] $r9                   // 0x297e
    mov $r9 0x24018                          // 0x2981
    iord $r9 I[$r9]                          // 0x2985
    st b32 D[$r14+0x8] $r9                   // 0x2988
    mov $r9 0x2401c                          // 0x298b
    iord $r9 I[$r9]                          // 0x298f
    st b32 D[$r14+0xc] $r9                   // 0x2992
    mov $r9 0x24020                          // 0x2995
    iord $r9 I[$r9]                          // 0x2999
    st b32 D[$r14+0x10] $r9                  // 0x299c
    mov $r9 0x24024                          // 0x299f
    iord $r9 I[$r9]                          // 0x29a3
    st b32 D[$r14+0x14] $r9                  // 0x29a6
    mov $r9 0x24028                          // 0x29a9
    iord $r9 I[$r9]                          // 0x29ad
    st b32 D[$r14+0x18] $r9                  // 0x29b0
    mov $r9 0x2402c                          // 0x29b3
    iord $r9 I[$r9]                          // 0x29b7
    st b32 D[$r14+0x1c] $r9                  // 0x29ba
    mov $r9 0x24030                          // 0x29bd
    iord $r9 I[$r9]                          // 0x29c1
    st b32 D[$r14+0x20] $r9                  // 0x29c4
    mov $r9 0x24034                          // 0x29c7
    iord $r9 I[$r9]                          // 0x29cb
    st b32 D[$r14+0x24] $r9                  // 0x29ce
    mov $r9 0x24038                          // 0x29d1
    iord $r9 I[$r9]                          // 0x29d5
    st b32 D[$r14+0x28] $r9                  // 0x29d8
    mov $r9 0x2403c                          // 0x29db
    iord $r9 I[$r9]                          // 0x29df
    st b32 D[$r14+0x2c] $r9                  // 0x29e2
    mov $r9 0x24040                          // 0x29e5
    iord $r9 I[$r9]                          // 0x29e9
    st b32 D[$r14+0x30] $r9                  // 0x29ec
    mov $r9 0x24044                          // 0x29ef
    iord $r9 I[$r9]                          // 0x29f3
    st b32 D[$r14+0x34] $r9                  // 0x29f6
    mov $r9 0x24048                          // 0x29f9
    iord $r9 I[$r9]                          // 0x29fd
    st b32 D[$r14+0x38] $r9                  // 0x2a00
    mov $r9 0x2404c                          // 0x2a03
    iord $r9 I[$r9]                          // 0x2a07
.enc 0x8f
    mov $r15 0xa6d                           // 0x2a0a
.enc 0x3f
    ld b8 $r10 D[$r15]                       // 0x2a0e
    clear b32 $r12                           // 0x2a10
    st b32 D[$r14+0x3c] $r9                  // 0x2a12
    and $r10 0xff                            // 0x2a15
loc_2a18:
    mov $r13 0x4                             // 0x2a18
    lcall #sub_102b                          // 0x2a1a
loc_2a1e:
.enc 0x8f
    mov $r15 0x900                           // 0x2a1e
    ld b32 $r9 D[$r15+0x238]                 // 0x2a22
    bra b32 $r9 0x0 ne #loc_2a2e             // 0x2a25
    mov $r9 0x10                             // 0x2a29
    st b32 D[$r15+0x234] $r9                 // 0x2a2b
loc_2a2e:
    mov $r15 0x2                             // 0x2a2e
    mov $r9 0x2200                           // 0x2a30
.enc 0xfa
    iowr I[$r9] $r15                         // 0x2a33
    mov $r15 0x29d00                         // 0x2a36
    iord $r9 I[$r15]                         // 0x2a3a
    or $r9 0x1                               // 0x2a3d
.enc 0xfa
    iowr I[$r15] $r9                         // 0x2a40
    mov $r15 0x1300                          // 0x2a43
loc_2a46:
    iord $r9 I[$r15]                         // 0x2a46
    bra b16 $r9 0x1 ne #loc_2a46             // 0x2a49
    mov $r15 0x3400                          // 0x2a4d
    mov $r9 0x28000                          // 0x2a50
.enc 0xfa
    iowr I[$r9] $r15                         // 0x2a54
.enc 0xfb 0x84
    mpopadd $r8 0x20                         // 0x2a57
    ret                                      // 0x2a5a
    mov $r0 0x0                              // 0x2a5c
    mov $r0 0x0                              // 0x2a5e
    mov $r0 0x0                              // 0x2a60
    mov $r0 0x0                              // 0x2a62
    mov $r0 0x0                              // 0x2a64
    mov $r0 0x0                              // 0x2a66
    mov $r0 0x0                              // 0x2a68
    mov $r0 0x0                              // 0x2a6a
    mov $r0 0x0                              // 0x2a6c
    mov $r0 0x0                              // 0x2a6e
    mov $r0 0x0                              // 0x2a70
    mov $r0 0x0                              // 0x2a72
    mov $r0 0x0                              // 0x2a74
    mov $r0 0x0                              // 0x2a76
    mov $r0 0x0                              // 0x2a78
    mov $r0 0x0                              // 0x2a7a
    mov $r0 0x0                              // 0x2a7c
    mov $r0 0x0                              // 0x2a7e
    mov $r0 0x0                              // 0x2a80
    mov $r0 0x0                              // 0x2a82
    mov $r0 0x0                              // 0x2a84
    mov $r0 0x0                              // 0x2a86
    mov $r0 0x0                              // 0x2a88
    mov $r0 0x0                              // 0x2a8a
    mov $r0 0x0                              // 0x2a8c
    mov $r0 0x0                              // 0x2a8e
    mov $r0 0x0                              // 0x2a90
    mov $r0 0x0                              // 0x2a92
    mov $r0 0x0                              // 0x2a94
    mov $r0 0x0                              // 0x2a96
    mov $r0 0x0                              // 0x2a98
    mov $r0 0x0                              // 0x2a9a
    mov $r0 0x0                              // 0x2a9c
    mov $r0 0x0                              // 0x2a9e
    mov $r0 0x0                              // 0x2aa0
    mov $r0 0x0                              // 0x2aa2
    mov $r0 0x0                              // 0x2aa4
    mov $r0 0x0                              // 0x2aa6
    mov $r0 0x0                              // 0x2aa8
    mov $r0 0x0                              // 0x2aaa
    mov $r0 0x0                              // 0x2aac
    mov $r0 0x0                              // 0x2aae
    mov $r0 0x0                              // 0x2ab0
    mov $r0 0x0                              // 0x2ab2
    mov $r0 0x0                              // 0x2ab4
    mov $r0 0x0                              // 0x2ab6
    mov $r0 0x0                              // 0x2ab8
    mov $r0 0x0                              // 0x2aba
    mov $r0 0x0                              // 0x2abc
    mov $r0 0x0                              // 0x2abe
    mov $r0 0x0                              // 0x2ac0
    mov $r0 0x0                              // 0x2ac2
    mov $r0 0x0                              // 0x2ac4
    mov $r0 0x0                              // 0x2ac6
    mov $r0 0x0                              // 0x2ac8
    mov $r0 0x0                              // 0x2aca
    mov $r0 0x0                              // 0x2acc
    mov $r0 0x0                              // 0x2ace
    mov $r0 0x0                              // 0x2ad0
    mov $r0 0x0                              // 0x2ad2
    mov $r0 0x0                              // 0x2ad4
    mov $r0 0x0                              // 0x2ad6
    mov $r0 0x0                              // 0x2ad8
    mov $r0 0x0                              // 0x2ada
    mov $r0 0x0                              // 0x2adc
    mov $r0 0x0                              // 0x2ade
    mov $r0 0x0                              // 0x2ae0
    mov $r0 0x0                              // 0x2ae2
    mov $r0 0x0                              // 0x2ae4
    mov $r0 0x0                              // 0x2ae6
    mov $r0 0x0                              // 0x2ae8
    mov $r0 0x0                              // 0x2aea
    mov $r0 0x0                              // 0x2aec
    mov $r0 0x0                              // 0x2aee
    mov $r0 0x0                              // 0x2af0
    mov $r0 0x0                              // 0x2af2
    mov $r0 0x0                              // 0x2af4
    mov $r0 0x0                              // 0x2af6
    mov $r0 0x0                              // 0x2af8
    mov $r0 0x0                              // 0x2afa
    mov $r0 0x0                              // 0x2afc
    mov $r0 0x0                              // 0x2afe
    mov $r0 0x0                              // 0x2b00
    mov $r0 0x0                              // 0x2b02
    mov $r0 0x0                              // 0x2b04
    mov $r0 0x0                              // 0x2b06
    mov $r0 0x0                              // 0x2b08
    mov $r0 0x0                              // 0x2b0a
    mov $r0 0x0                              // 0x2b0c
    mov $r0 0x0                              // 0x2b0e
    mov $r0 0x0                              // 0x2b10
    mov $r0 0x0                              // 0x2b12
    mov $r0 0x0                              // 0x2b14
    mov $r0 0x0                              // 0x2b16
    mov $r0 0x0                              // 0x2b18
    mov $r0 0x0                              // 0x2b1a
    mov $r0 0x0                              // 0x2b1c
    mov $r0 0x0                              // 0x2b1e
    mov $r0 0x0                              // 0x2b20
    mov $r0 0x0                              // 0x2b22
    mov $r0 0x0                              // 0x2b24
    mov $r0 0x0                              // 0x2b26
    mov $r0 0x0                              // 0x2b28
    mov $r0 0x0                              // 0x2b2a
    mov $r0 0x0                              // 0x2b2c
    mov $r0 0x0                              // 0x2b2e
    mov $r0 0x0                              // 0x2b30
    mov $r0 0x0                              // 0x2b32
    mov $r0 0x0                              // 0x2b34
    mov $r0 0x0                              // 0x2b36
    mov $r0 0x0                              // 0x2b38
    mov $r0 0x0                              // 0x2b3a
    mov $r0 0x0                              // 0x2b3c
    mov $r0 0x0                              // 0x2b3e
    mov $r0 0x0                              // 0x2b40
    mov $r0 0x0                              // 0x2b42
    mov $r0 0x0                              // 0x2b44
    mov $r0 0x0                              // 0x2b46
    mov $r0 0x0                              // 0x2b48
    mov $r0 0x0                              // 0x2b4a
    mov $r0 0x0                              // 0x2b4c
    mov $r0 0x0                              // 0x2b4e
    mov $r0 0x0                              // 0x2b50
    mov $r0 0x0                              // 0x2b52
    mov $r0 0x0                              // 0x2b54
    mov $r0 0x0                              // 0x2b56
    mov $r0 0x0                              // 0x2b58
    mov $r0 0x0                              // 0x2b5a
    mov $r0 0x0                              // 0x2b5c
    mov $r0 0x0                              // 0x2b5e
    mov $r0 0x0                              // 0x2b60
    mov $r0 0x0                              // 0x2b62
    mov $r0 0x0                              // 0x2b64
    mov $r0 0x0                              // 0x2b66
    mov $r0 0x0                              // 0x2b68
    mov $r0 0x0                              // 0x2b6a
    mov $r0 0x0                              // 0x2b6c
    mov $r0 0x0                              // 0x2b6e
    mov $r0 0x0                              // 0x2b70
    mov $r0 0x0                              // 0x2b72
    mov $r0 0x0                              // 0x2b74
    mov $r0 0x0                              // 0x2b76
    mov $r0 0x0                              // 0x2b78
    mov $r0 0x0                              // 0x2b7a
    mov $r0 0x0                              // 0x2b7c
    mov $r0 0x0                              // 0x2b7e
    mov $r0 0x0                              // 0x2b80
    mov $r0 0x0                              // 0x2b82
    mov $r0 0x0                              // 0x2b84
    mov $r0 0x0                              // 0x2b86
    mov $r0 0x0                              // 0x2b88
    mov $r0 0x0                              // 0x2b8a
    mov $r0 0x0                              // 0x2b8c
    mov $r0 0x0                              // 0x2b8e
    mov $r0 0x0                              // 0x2b90
    mov $r0 0x0                              // 0x2b92
    mov $r0 0x0                              // 0x2b94
    mov $r0 0x0                              // 0x2b96
    mov $r0 0x0                              // 0x2b98
    mov $r0 0x0                              // 0x2b9a
    mov $r0 0x0                              // 0x2b9c
    mov $r0 0x0                              // 0x2b9e
    mov $r0 0x0                              // 0x2ba0
    mov $r0 0x0                              // 0x2ba2
    mov $r0 0x0                              // 0x2ba4
    mov $r0 0x0                              // 0x2ba6
    mov $r0 0x0                              // 0x2ba8
    mov $r0 0x0                              // 0x2baa
    mov $r0 0x0                              // 0x2bac
    mov $r0 0x0                              // 0x2bae
    mov $r0 0x0                              // 0x2bb0
    mov $r0 0x0                              // 0x2bb2
    mov $r0 0x0                              // 0x2bb4
    mov $r0 0x0                              // 0x2bb6
    mov $r0 0x0                              // 0x2bb8
    mov $r0 0x0                              // 0x2bba
    mov $r0 0x0                              // 0x2bbc
    mov $r0 0x0                              // 0x2bbe
    mov $r0 0x0                              // 0x2bc0
    mov $r0 0x0                              // 0x2bc2
    mov $r0 0x0                              // 0x2bc4
    mov $r0 0x0                              // 0x2bc6
    mov $r0 0x0                              // 0x2bc8
    mov $r0 0x0                              // 0x2bca
    mov $r0 0x0                              // 0x2bcc
    mov $r0 0x0                              // 0x2bce
    mov $r0 0x0                              // 0x2bd0
    mov $r0 0x0                              // 0x2bd2
    mov $r0 0x0                              // 0x2bd4
    mov $r0 0x0                              // 0x2bd6
    mov $r0 0x0                              // 0x2bd8
    mov $r0 0x0                              // 0x2bda
    mov $r0 0x0                              // 0x2bdc
    mov $r0 0x0                              // 0x2bde
    mov $r0 0x0                              // 0x2be0
    mov $r0 0x0                              // 0x2be2
    mov $r0 0x0                              // 0x2be4
    mov $r0 0x0                              // 0x2be6
    mov $r0 0x0                              // 0x2be8
    mov $r0 0x0                              // 0x2bea
    mov $r0 0x0                              // 0x2bec
    mov $r0 0x0                              // 0x2bee
    mov $r0 0x0                              // 0x2bf0
    mov $r0 0x0                              // 0x2bf2
    mov $r0 0x0                              // 0x2bf4
    mov $r0 0x0                              // 0x2bf6
    mov $r0 0x0                              // 0x2bf8
    mov $r0 0x0                              // 0x2bfa
    mov $r0 0x0                              // 0x2bfc
    mov $r0 0x0                              // 0x2bfe
    mov $r0 0x0                              // 0x2c00
    mov $r0 0x0                              // 0x2c02
    mov $r0 0x0                              // 0x2c04
    mov $r0 0x0                              // 0x2c06
    mov $r0 0x0                              // 0x2c08
    mov $r0 0x0                              // 0x2c0a
    mov $r0 0x0                              // 0x2c0c
    mov $r0 0x0                              // 0x2c0e
    mov $r0 0x0                              // 0x2c10
    mov $r0 0x0                              // 0x2c12
    mov $r0 0x0                              // 0x2c14
    mov $r0 0x0                              // 0x2c16
    mov $r0 0x0                              // 0x2c18
    mov $r0 0x0                              // 0x2c1a
    mov $r0 0x0                              // 0x2c1c
    mov $r0 0x0                              // 0x2c1e
    mov $r0 0x0                              // 0x2c20
    mov $r0 0x0                              // 0x2c22
    mov $r0 0x0                              // 0x2c24
    mov $r0 0x0                              // 0x2c26
    mov $r0 0x0                              // 0x2c28
    mov $r0 0x0                              // 0x2c2a
    mov $r0 0x0                              // 0x2c2c
    mov $r0 0x0                              // 0x2c2e
    mov $r0 0x0                              // 0x2c30
    mov $r0 0x0                              // 0x2c32
    mov $r0 0x0                              // 0x2c34
    mov $r0 0x0                              // 0x2c36
    mov $r0 0x0                              // 0x2c38
    mov $r0 0x0                              // 0x2c3a
    mov $r0 0x0                              // 0x2c3c
    mov $r0 0x0                              // 0x2c3e
    mov $r0 0x0                              // 0x2c40
    mov $r0 0x0                              // 0x2c42
    mov $r0 0x0                              // 0x2c44
    mov $r0 0x0                              // 0x2c46
    mov $r0 0x0                              // 0x2c48
    mov $r0 0x0                              // 0x2c4a
    mov $r0 0x0                              // 0x2c4c
    mov $r0 0x0                              // 0x2c4e
    mov $r0 0x0                              // 0x2c50
    mov $r0 0x0                              // 0x2c52
    mov $r0 0x0                              // 0x2c54
    mov $r0 0x0                              // 0x2c56
    mov $r0 0x0                              // 0x2c58
    mov $r0 0x0                              // 0x2c5a
    mov $r0 0x0                              // 0x2c5c
    mov $r0 0x0                              // 0x2c5e
    mov $r0 0x0                              // 0x2c60
    mov $r0 0x0                              // 0x2c62
    mov $r0 0x0                              // 0x2c64
    mov $r0 0x0                              // 0x2c66
    mov $r0 0x0                              // 0x2c68
    mov $r0 0x0                              // 0x2c6a
    mov $r0 0x0                              // 0x2c6c
    mov $r0 0x0                              // 0x2c6e
    mov $r0 0x0                              // 0x2c70
    mov $r0 0x0                              // 0x2c72
    mov $r0 0x0                              // 0x2c74
    mov $r0 0x0                              // 0x2c76
    mov $r0 0x0                              // 0x2c78
    mov $r0 0x0                              // 0x2c7a
    mov $r0 0x0                              // 0x2c7c
    mov $r0 0x0                              // 0x2c7e
    mov $r0 0x0                              // 0x2c80
    mov $r0 0x0                              // 0x2c82
    mov $r0 0x0                              // 0x2c84
    mov $r0 0x0                              // 0x2c86
    mov $r0 0x0                              // 0x2c88
    mov $r0 0x0                              // 0x2c8a
    mov $r0 0x0                              // 0x2c8c
    mov $r0 0x0                              // 0x2c8e
    mov $r0 0x0                              // 0x2c90
    mov $r0 0x0                              // 0x2c92
    mov $r0 0x0                              // 0x2c94
    mov $r0 0x0                              // 0x2c96
    mov $r0 0x0                              // 0x2c98
    mov $r0 0x0                              // 0x2c9a
    mov $r0 0x0                              // 0x2c9c
    mov $r0 0x0                              // 0x2c9e
    mov $r0 0x0                              // 0x2ca0
    mov $r0 0x0                              // 0x2ca2
    mov $r0 0x0                              // 0x2ca4
    mov $r0 0x0                              // 0x2ca6
    mov $r0 0x0                              // 0x2ca8
    mov $r0 0x0                              // 0x2caa
    mov $r0 0x0                              // 0x2cac
    mov $r0 0x0                              // 0x2cae
    mov $r0 0x0                              // 0x2cb0
    mov $r0 0x0                              // 0x2cb2
    mov $r0 0x0                              // 0x2cb4
    mov $r0 0x0                              // 0x2cb6
    mov $r0 0x0                              // 0x2cb8
    mov $r0 0x0                              // 0x2cba
    mov $r0 0x0                              // 0x2cbc
    mov $r0 0x0                              // 0x2cbe
    mov $r0 0x0                              // 0x2cc0
    mov $r0 0x0                              // 0x2cc2
    mov $r0 0x0                              // 0x2cc4
    mov $r0 0x0                              // 0x2cc6
    mov $r0 0x0                              // 0x2cc8
    mov $r0 0x0                              // 0x2cca
    mov $r0 0x0                              // 0x2ccc
    mov $r0 0x0                              // 0x2cce
    mov $r0 0x0                              // 0x2cd0
    mov $r0 0x0                              // 0x2cd2
    mov $r0 0x0                              // 0x2cd4
    mov $r0 0x0                              // 0x2cd6
    mov $r0 0x0                              // 0x2cd8
    mov $r0 0x0                              // 0x2cda
    mov $r0 0x0                              // 0x2cdc
    mov $r0 0x0                              // 0x2cde
    mov $r0 0x0                              // 0x2ce0
    mov $r0 0x0                              // 0x2ce2
    mov $r0 0x0                              // 0x2ce4
    mov $r0 0x0                              // 0x2ce6
    mov $r0 0x0                              // 0x2ce8
    mov $r0 0x0                              // 0x2cea
    mov $r0 0x0                              // 0x2cec
    mov $r0 0x0                              // 0x2cee
    mov $r0 0x0                              // 0x2cf0
    mov $r0 0x0                              // 0x2cf2
    mov $r0 0x0                              // 0x2cf4
    mov $r0 0x0                              // 0x2cf6
    mov $r0 0x0                              // 0x2cf8
    mov $r0 0x0                              // 0x2cfa
    mov $r0 0x0                              // 0x2cfc
    mov $r0 0x0                              // 0x2cfe
    mov $r0 0x0                              // 0x2d00
    mov $r0 0x0                              // 0x2d02
    mov $r0 0x0                              // 0x2d04
    mov $r0 0x0                              // 0x2d06
    mov $r0 0x0                              // 0x2d08
    mov $r0 0x0                              // 0x2d0a
    mov $r0 0x0                              // 0x2d0c
    mov $r0 0x0                              // 0x2d0e
    mov $r0 0x0                              // 0x2d10
    mov $r0 0x0                              // 0x2d12
    mov $r0 0x0                              // 0x2d14
    mov $r0 0x0                              // 0x2d16
    mov $r0 0x0                              // 0x2d18
    mov $r0 0x0                              // 0x2d1a
    mov $r0 0x0                              // 0x2d1c
    mov $r0 0x0                              // 0x2d1e
    mov $r0 0x0                              // 0x2d20
    mov $r0 0x0                              // 0x2d22
    mov $r0 0x0                              // 0x2d24
    mov $r0 0x0                              // 0x2d26
    mov $r0 0x0                              // 0x2d28
    mov $r0 0x0                              // 0x2d2a
    mov $r0 0x0                              // 0x2d2c
    mov $r0 0x0                              // 0x2d2e
    mov $r0 0x0                              // 0x2d30
    mov $r0 0x0                              // 0x2d32
    mov $r0 0x0                              // 0x2d34
    mov $r0 0x0                              // 0x2d36
    mov $r0 0x0                              // 0x2d38
    mov $r0 0x0                              // 0x2d3a
    mov $r0 0x0                              // 0x2d3c
    mov $r0 0x0                              // 0x2d3e
    mov $r0 0x0                              // 0x2d40
    mov $r0 0x0                              // 0x2d42
    mov $r0 0x0                              // 0x2d44
    mov $r0 0x0                              // 0x2d46
    mov $r0 0x0                              // 0x2d48
    mov $r0 0x0                              // 0x2d4a
    mov $r0 0x0                              // 0x2d4c
    mov $r0 0x0                              // 0x2d4e
    mov $r0 0x0                              // 0x2d50
    mov $r0 0x0                              // 0x2d52
    mov $r0 0x0                              // 0x2d54
    mov $r0 0x0                              // 0x2d56
    mov $r0 0x0                              // 0x2d58
    mov $r0 0x0                              // 0x2d5a
    mov $r0 0x0                              // 0x2d5c
    mov $r0 0x0                              // 0x2d5e
    mov $r0 0x0                              // 0x2d60
    mov $r0 0x0                              // 0x2d62
    mov $r0 0x0                              // 0x2d64
    mov $r0 0x0                              // 0x2d66
    mov $r0 0x0                              // 0x2d68
    mov $r0 0x0                              // 0x2d6a
    mov $r0 0x0                              // 0x2d6c
    mov $r0 0x0                              // 0x2d6e
    mov $r0 0x0                              // 0x2d70
    mov $r0 0x0                              // 0x2d72
    mov $r0 0x0                              // 0x2d74
    mov $r0 0x0                              // 0x2d76
    mov $r0 0x0                              // 0x2d78
    mov $r0 0x0                              // 0x2d7a
    mov $r0 0x0                              // 0x2d7c
    mov $r0 0x0                              // 0x2d7e
    mov $r0 0x0                              // 0x2d80
    mov $r0 0x0                              // 0x2d82
    mov $r0 0x0                              // 0x2d84
    mov $r0 0x0                              // 0x2d86
    mov $r0 0x0                              // 0x2d88
    mov $r0 0x0                              // 0x2d8a
    mov $r0 0x0                              // 0x2d8c
    mov $r0 0x0                              // 0x2d8e
    mov $r0 0x0                              // 0x2d90
    mov $r0 0x0                              // 0x2d92
    mov $r0 0x0                              // 0x2d94
    mov $r0 0x0                              // 0x2d96
    mov $r0 0x0                              // 0x2d98
    mov $r0 0x0                              // 0x2d9a
    mov $r0 0x0                              // 0x2d9c
    mov $r0 0x0                              // 0x2d9e
    mov $r0 0x0                              // 0x2da0
    mov $r0 0x0                              // 0x2da2
    mov $r0 0x0                              // 0x2da4
    mov $r0 0x0                              // 0x2da6
    mov $r0 0x0                              // 0x2da8
    mov $r0 0x0                              // 0x2daa
    mov $r0 0x0                              // 0x2dac
    mov $r0 0x0                              // 0x2dae
    mov $r0 0x0                              // 0x2db0
    mov $r0 0x0                              // 0x2db2
    mov $r0 0x0                              // 0x2db4
    mov $r0 0x0                              // 0x2db6
    mov $r0 0x0                              // 0x2db8
    mov $r0 0x0                              // 0x2dba
    mov $r0 0x0                              // 0x2dbc
    mov $r0 0x0                              // 0x2dbe
    mov $r0 0x0                              // 0x2dc0
    mov $r0 0x0                              // 0x2dc2
    mov $r0 0x0                              // 0x2dc4
    mov $r0 0x0                              // 0x2dc6
    mov $r0 0x0                              // 0x2dc8
    mov $r0 0x0                              // 0x2dca
    mov $r0 0x0                              // 0x2dcc
    mov $r0 0x0                              // 0x2dce
    mov $r0 0x0                              // 0x2dd0
    mov $r0 0x0                              // 0x2dd2
    mov $r0 0x0                              // 0x2dd4
    mov $r0 0x0                              // 0x2dd6
    mov $r0 0x0                              // 0x2dd8
    mov $r0 0x0                              // 0x2dda
    mov $r0 0x0                              // 0x2ddc
    mov $r0 0x0                              // 0x2dde
    mov $r0 0x0                              // 0x2de0
    mov $r0 0x0                              // 0x2de2
    mov $r0 0x0                              // 0x2de4
    mov $r0 0x0                              // 0x2de6
    mov $r0 0x0                              // 0x2de8
    mov $r0 0x0                              // 0x2dea
    mov $r0 0x0                              // 0x2dec
    mov $r0 0x0                              // 0x2dee
    mov $r0 0x0                              // 0x2df0
    mov $r0 0x0                              // 0x2df2
    mov $r0 0x0                              // 0x2df4
    mov $r0 0x0                              // 0x2df6
    mov $r0 0x0                              // 0x2df8
    mov $r0 0x0                              // 0x2dfa
    mov $r0 0x0                              // 0x2dfc
    mov $r0 0x0                              // 0x2dfe
    mov $r0 0x0                              // 0x2e00
    mov $r0 0x0                              // 0x2e02
    mov $r0 0x0                              // 0x2e04
    mov $r0 0x0                              // 0x2e06
    mov $r0 0x0                              // 0x2e08
    mov $r0 0x0                              // 0x2e0a
    mov $r0 0x0                              // 0x2e0c
    mov $r0 0x0                              // 0x2e0e
    mov $r0 0x0                              // 0x2e10
    mov $r0 0x0                              // 0x2e12
    mov $r0 0x0                              // 0x2e14
    mov $r0 0x0                              // 0x2e16
    mov $r0 0x0                              // 0x2e18
    mov $r0 0x0                              // 0x2e1a
    mov $r0 0x0                              // 0x2e1c
    mov $r0 0x0                              // 0x2e1e
    mov $r0 0x0                              // 0x2e20
    mov $r0 0x0                              // 0x2e22
    mov $r0 0x0                              // 0x2e24
    mov $r0 0x0                              // 0x2e26
    mov $r0 0x0                              // 0x2e28
    mov $r0 0x0                              // 0x2e2a
    mov $r0 0x0                              // 0x2e2c
    mov $r0 0x0                              // 0x2e2e
    mov $r0 0x0                              // 0x2e30
    mov $r0 0x0                              // 0x2e32
    mov $r0 0x0                              // 0x2e34
    mov $r0 0x0                              // 0x2e36
    mov $r0 0x0                              // 0x2e38
    mov $r0 0x0                              // 0x2e3a
    mov $r0 0x0                              // 0x2e3c
    mov $r0 0x0                              // 0x2e3e
    mov $r0 0x0                              // 0x2e40
    mov $r0 0x0                              // 0x2e42
    mov $r0 0x0                              // 0x2e44
    mov $r0 0x0                              // 0x2e46
    mov $r0 0x0                              // 0x2e48
    mov $r0 0x0                              // 0x2e4a
    mov $r0 0x0                              // 0x2e4c
    mov $r0 0x0                              // 0x2e4e
    mov $r0 0x0                              // 0x2e50
    mov $r0 0x0                              // 0x2e52
    mov $r0 0x0                              // 0x2e54
    mov $r0 0x0                              // 0x2e56
    mov $r0 0x0                              // 0x2e58
    mov $r0 0x0                              // 0x2e5a
    mov $r0 0x0                              // 0x2e5c
    mov $r0 0x0                              // 0x2e5e
    mov $r0 0x0                              // 0x2e60
    mov $r0 0x0                              // 0x2e62
    mov $r0 0x0                              // 0x2e64
    mov $r0 0x0                              // 0x2e66
    mov $r0 0x0                              // 0x2e68
    mov $r0 0x0                              // 0x2e6a
    mov $r0 0x0                              // 0x2e6c
    mov $r0 0x0                              // 0x2e6e
    mov $r0 0x0                              // 0x2e70
    mov $r0 0x0                              // 0x2e72
    mov $r0 0x0                              // 0x2e74
    mov $r0 0x0                              // 0x2e76
    mov $r0 0x0                              // 0x2e78
    mov $r0 0x0                              // 0x2e7a
    mov $r0 0x0                              // 0x2e7c
    mov $r0 0x0                              // 0x2e7e
    mov $r0 0x0                              // 0x2e80
    mov $r0 0x0                              // 0x2e82
    mov $r0 0x0                              // 0x2e84
    mov $r0 0x0                              // 0x2e86
    mov $r0 0x0                              // 0x2e88
    mov $r0 0x0                              // 0x2e8a
    mov $r0 0x0                              // 0x2e8c
    mov $r0 0x0                              // 0x2e8e
    mov $r0 0x0                              // 0x2e90
    mov $r0 0x0                              // 0x2e92
    mov $r0 0x0                              // 0x2e94
    mov $r0 0x0                              // 0x2e96
    mov $r0 0x0                              // 0x2e98
    mov $r0 0x0                              // 0x2e9a
    mov $r0 0x0                              // 0x2e9c
    mov $r0 0x0                              // 0x2e9e
    mov $r0 0x0                              // 0x2ea0
    mov $r0 0x0                              // 0x2ea2
    mov $r0 0x0                              // 0x2ea4
    mov $r0 0x0                              // 0x2ea6
    mov $r0 0x0                              // 0x2ea8
    mov $r0 0x0                              // 0x2eaa
    mov $r0 0x0                              // 0x2eac
    mov $r0 0x0                              // 0x2eae
    mov $r0 0x0                              // 0x2eb0
    mov $r0 0x0                              // 0x2eb2
    mov $r0 0x0                              // 0x2eb4
    mov $r0 0x0                              // 0x2eb6
    mov $r0 0x0                              // 0x2eb8
    mov $r0 0x0                              // 0x2eba
    mov $r0 0x0                              // 0x2ebc
    mov $r0 0x0                              // 0x2ebe
    mov $r0 0x0                              // 0x2ec0
    mov $r0 0x0                              // 0x2ec2
    mov $r0 0x0                              // 0x2ec4
    mov $r0 0x0                              // 0x2ec6
    mov $r0 0x0                              // 0x2ec8
    mov $r0 0x0                              // 0x2eca
    mov $r0 0x0                              // 0x2ecc
    mov $r0 0x0                              // 0x2ece
    mov $r0 0x0                              // 0x2ed0
    mov $r0 0x0                              // 0x2ed2
    mov $r0 0x0                              // 0x2ed4
    mov $r0 0x0                              // 0x2ed6
    mov $r0 0x0                              // 0x2ed8
    mov $r0 0x0                              // 0x2eda
    mov $r0 0x0                              // 0x2edc
    mov $r0 0x0                              // 0x2ede
    mov $r0 0x0                              // 0x2ee0
    mov $r0 0x0                              // 0x2ee2
    mov $r0 0x0                              // 0x2ee4
    mov $r0 0x0                              // 0x2ee6
    mov $r0 0x0                              // 0x2ee8
    mov $r0 0x0                              // 0x2eea
    mov $r0 0x0                              // 0x2eec
    mov $r0 0x0                              // 0x2eee
    mov $r0 0x0                              // 0x2ef0
    mov $r0 0x0                              // 0x2ef2
    mov $r0 0x0                              // 0x2ef4
    mov $r0 0x0                              // 0x2ef6
    mov $r0 0x0                              // 0x2ef8
    mov $r0 0x0                              // 0x2efa
    mov $r0 0x0                              // 0x2efc
    mov $r0 0x0                              // 0x2efe
    mov $r0 0x0                              // 0x2f00
    mov $r0 0x0                              // 0x2f02
    mov $r0 0x0                              // 0x2f04
    mov $r0 0x0                              // 0x2f06
    mov $r0 0x0                              // 0x2f08
    mov $r0 0x0                              // 0x2f0a
    mov $r0 0x0                              // 0x2f0c
    mov $r0 0x0                              // 0x2f0e
    mov $r0 0x0                              // 0x2f10
    mov $r0 0x0                              // 0x2f12
    mov $r0 0x0                              // 0x2f14
    mov $r0 0x0                              // 0x2f16
    mov $r0 0x0                              // 0x2f18
    mov $r0 0x0                              // 0x2f1a
    mov $r0 0x0                              // 0x2f1c
    mov $r0 0x0                              // 0x2f1e
    mov $r0 0x0                              // 0x2f20
    mov $r0 0x0                              // 0x2f22
    mov $r0 0x0                              // 0x2f24
    mov $r0 0x0                              // 0x2f26
    mov $r0 0x0                              // 0x2f28
    mov $r0 0x0                              // 0x2f2a
    mov $r0 0x0                              // 0x2f2c
    mov $r0 0x0                              // 0x2f2e
    mov $r0 0x0                              // 0x2f30
    mov $r0 0x0                              // 0x2f32
    mov $r0 0x0                              // 0x2f34
    mov $r0 0x0                              // 0x2f36
    mov $r0 0x0                              // 0x2f38
    mov $r0 0x0                              // 0x2f3a
    mov $r0 0x0                              // 0x2f3c
    mov $r0 0x0                              // 0x2f3e
    mov $r0 0x0                              // 0x2f40
    mov $r0 0x0                              // 0x2f42
    mov $r0 0x0                              // 0x2f44
    mov $r0 0x0                              // 0x2f46
    mov $r0 0x0                              // 0x2f48
    mov $r0 0x0                              // 0x2f4a
    mov $r0 0x0                              // 0x2f4c
    mov $r0 0x0                              // 0x2f4e
    mov $r0 0x0                              // 0x2f50
    mov $r0 0x0                              // 0x2f52
    mov $r0 0x0                              // 0x2f54
    mov $r0 0x0                              // 0x2f56
    mov $r0 0x0                              // 0x2f58
    mov $r0 0x0                              // 0x2f5a
    mov $r0 0x0                              // 0x2f5c
    mov $r0 0x0                              // 0x2f5e
    mov $r0 0x0                              // 0x2f60
    mov $r0 0x0                              // 0x2f62
    mov $r0 0x0                              // 0x2f64
    mov $r0 0x0                              // 0x2f66
    mov $r0 0x0                              // 0x2f68
    mov $r0 0x0                              // 0x2f6a
    mov $r0 0x0                              // 0x2f6c
    mov $r0 0x0                              // 0x2f6e
    mov $r0 0x0                              // 0x2f70
    mov $r0 0x0                              // 0x2f72
    mov $r0 0x0                              // 0x2f74
    mov $r0 0x0                              // 0x2f76
    mov $r0 0x0                              // 0x2f78
    mov $r0 0x0                              // 0x2f7a
    mov $r0 0x0                              // 0x2f7c
    mov $r0 0x0                              // 0x2f7e
    mov $r0 0x0                              // 0x2f80
    mov $r0 0x0                              // 0x2f82
    mov $r0 0x0                              // 0x2f84
    mov $r0 0x0                              // 0x2f86
    mov $r0 0x0                              // 0x2f88
    mov $r0 0x0                              // 0x2f8a
    mov $r0 0x0                              // 0x2f8c
    mov $r0 0x0                              // 0x2f8e
    mov $r0 0x0                              // 0x2f90
    mov $r0 0x0                              // 0x2f92
    mov $r0 0x0                              // 0x2f94
    mov $r0 0x0                              // 0x2f96
    mov $r0 0x0                              // 0x2f98
    mov $r0 0x0                              // 0x2f9a
    mov $r0 0x0                              // 0x2f9c
    mov $r0 0x0                              // 0x2f9e
    mov $r0 0x0                              // 0x2fa0
    mov $r0 0x0                              // 0x2fa2
    mov $r0 0x0                              // 0x2fa4
    mov $r0 0x0                              // 0x2fa6
    mov $r0 0x0                              // 0x2fa8
    mov $r0 0x0                              // 0x2faa
    mov $r0 0x0                              // 0x2fac
    mov $r0 0x0                              // 0x2fae
    mov $r0 0x0                              // 0x2fb0
    mov $r0 0x0                              // 0x2fb2
    mov $r0 0x0                              // 0x2fb4
    mov $r0 0x0                              // 0x2fb6
    mov $r0 0x0                              // 0x2fb8
    mov $r0 0x0                              // 0x2fba
    mov $r0 0x0                              // 0x2fbc
    mov $r0 0x0                              // 0x2fbe
    mov $r0 0x0                              // 0x2fc0
    mov $r0 0x0                              // 0x2fc2
    mov $r0 0x0                              // 0x2fc4
    mov $r0 0x0                              // 0x2fc6
    mov $r0 0x0                              // 0x2fc8
    mov $r0 0x0                              // 0x2fca
    mov $r0 0x0                              // 0x2fcc
    mov $r0 0x0                              // 0x2fce
    mov $r0 0x0                              // 0x2fd0
    mov $r0 0x0                              // 0x2fd2
    mov $r0 0x0                              // 0x2fd4
    mov $r0 0x0                              // 0x2fd6
    mov $r0 0x0                              // 0x2fd8
    mov $r0 0x0                              // 0x2fda
    mov $r0 0x0                              // 0x2fdc
    mov $r0 0x0                              // 0x2fde
    mov $r0 0x0                              // 0x2fe0
    mov $r0 0x0                              // 0x2fe2
    mov $r0 0x0                              // 0x2fe4
    mov $r0 0x0                              // 0x2fe6
    mov $r0 0x0                              // 0x2fe8
    mov $r0 0x0                              // 0x2fea
    mov $r0 0x0                              // 0x2fec
    mov $r0 0x0                              // 0x2fee
    mov $r0 0x0                              // 0x2ff0
    mov $r0 0x0                              // 0x2ff2
    mov $r0 0x0                              // 0x2ff4
    mov $r0 0x0                              // 0x2ff6
    mov $r0 0x0                              // 0x2ff8
    mov $r0 0x0                              // 0x2ffa
    mov $r0 0x0                              // 0x2ffc
    mov $r0 0x0                              // 0x2ffe
    mov $r0 0x0                              // 0x3000
    mov $r0 0x0                              // 0x3002
    mov $r0 0x0                              // 0x3004
    mov $r0 0x0                              // 0x3006
    mov $r0 0x0                              // 0x3008
    mov $r0 0x0                              // 0x300a
    mov $r0 0x0                              // 0x300c
    mov $r0 0x0                              // 0x300e
    mov $r0 0x0                              // 0x3010
    mov $r0 0x0                              // 0x3012
    mov $r0 0x0                              // 0x3014
    mov $r0 0x0                              // 0x3016
    mov $r0 0x0                              // 0x3018
    mov $r0 0x0                              // 0x301a
    mov $r0 0x0                              // 0x301c
    mov $r0 0x0                              // 0x301e
    mov $r0 0x0                              // 0x3020
    mov $r0 0x0                              // 0x3022
    mov $r0 0x0                              // 0x3024
    mov $r0 0x0                              // 0x3026
    mov $r0 0x0                              // 0x3028
    mov $r0 0x0                              // 0x302a
    mov $r0 0x0                              // 0x302c
    mov $r0 0x0                              // 0x302e
    mov $r0 0x0                              // 0x3030
    mov $r0 0x0                              // 0x3032
    mov $r0 0x0                              // 0x3034
    mov $r0 0x0                              // 0x3036
    mov $r0 0x0                              // 0x3038
    mov $r0 0x0                              // 0x303a
    mov $r0 0x0                              // 0x303c
    mov $r0 0x0                              // 0x303e
    mov $r0 0x0                              // 0x3040
    mov $r0 0x0                              // 0x3042
    mov $r0 0x0                              // 0x3044
    mov $r0 0x0                              // 0x3046
    mov $r0 0x0                              // 0x3048
    mov $r0 0x0                              // 0x304a
    mov $r0 0x0                              // 0x304c
    mov $r0 0x0                              // 0x304e
    mov $r0 0x0                              // 0x3050
    mov $r0 0x0                              // 0x3052
    mov $r0 0x0                              // 0x3054
    mov $r0 0x0                              // 0x3056
    mov $r0 0x0                              // 0x3058
    mov $r0 0x0                              // 0x305a
    mov $r0 0x0                              // 0x305c
    mov $r0 0x0                              // 0x305e
    mov $r0 0x0                              // 0x3060
    mov $r0 0x0                              // 0x3062
    mov $r0 0x0                              // 0x3064
    mov $r0 0x0                              // 0x3066
    mov $r0 0x0                              // 0x3068
    mov $r0 0x0                              // 0x306a
    mov $r0 0x0                              // 0x306c
    mov $r0 0x0                              // 0x306e
    mov $r0 0x0                              // 0x3070
    mov $r0 0x0                              // 0x3072
    mov $r0 0x0                              // 0x3074
    mov $r0 0x0                              // 0x3076
    mov $r0 0x0                              // 0x3078
    mov $r0 0x0                              // 0x307a
    mov $r0 0x0                              // 0x307c
    mov $r0 0x0                              // 0x307e
    mov $r0 0x0                              // 0x3080
    mov $r0 0x0                              // 0x3082
    mov $r0 0x0                              // 0x3084
    mov $r0 0x0                              // 0x3086
    mov $r0 0x0                              // 0x3088
    mov $r0 0x0                              // 0x308a
    mov $r0 0x0                              // 0x308c
    mov $r0 0x0                              // 0x308e
    mov $r0 0x0                              // 0x3090
    mov $r0 0x0                              // 0x3092
    mov $r0 0x0                              // 0x3094
    mov $r0 0x0                              // 0x3096
    mov $r0 0x0                              // 0x3098
    mov $r0 0x0                              // 0x309a
    mov $r0 0x0                              // 0x309c
    mov $r0 0x0                              // 0x309e
    mov $r0 0x0                              // 0x30a0
    mov $r0 0x0                              // 0x30a2
    mov $r0 0x0                              // 0x30a4
    mov $r0 0x0                              // 0x30a6
    mov $r0 0x0                              // 0x30a8
    mov $r0 0x0                              // 0x30aa
    mov $r0 0x0                              // 0x30ac
    mov $r0 0x0                              // 0x30ae
    mov $r0 0x0                              // 0x30b0
    mov $r0 0x0                              // 0x30b2
    mov $r0 0x0                              // 0x30b4
    mov $r0 0x0                              // 0x30b6
    mov $r0 0x0                              // 0x30b8
    mov $r0 0x0                              // 0x30ba
    mov $r0 0x0                              // 0x30bc
    mov $r0 0x0                              // 0x30be
    mov $r0 0x0                              // 0x30c0
    mov $r0 0x0                              // 0x30c2
    mov $r0 0x0                              // 0x30c4
    mov $r0 0x0                              // 0x30c6
    mov $r0 0x0                              // 0x30c8
    mov $r0 0x0                              // 0x30ca
    mov $r0 0x0                              // 0x30cc
    mov $r0 0x0                              // 0x30ce
    mov $r0 0x0                              // 0x30d0
    mov $r0 0x0                              // 0x30d2
    mov $r0 0x0                              // 0x30d4
    mov $r0 0x0                              // 0x30d6
    mov $r0 0x0                              // 0x30d8
    mov $r0 0x0                              // 0x30da
    mov $r0 0x0                              // 0x30dc
    mov $r0 0x0                              // 0x30de
    mov $r0 0x0                              // 0x30e0
    mov $r0 0x0                              // 0x30e2
    mov $r0 0x0                              // 0x30e4
    mov $r0 0x0                              // 0x30e6
    mov $r0 0x0                              // 0x30e8
    mov $r0 0x0                              // 0x30ea
    mov $r0 0x0                              // 0x30ec
    mov $r0 0x0                              // 0x30ee
    mov $r0 0x0                              // 0x30f0
    mov $r0 0x0                              // 0x30f2
    mov $r0 0x0                              // 0x30f4
    mov $r0 0x0                              // 0x30f6
    mov $r0 0x0                              // 0x30f8
    mov $r0 0x0                              // 0x30fa
    mov $r0 0x0                              // 0x30fc
    mov $r0 0x0                              // 0x30fe
    .b8 0xef 0xbe 0xad 0xde                  // 0x3100
    mov $r0 0x0                              // 0x3104
    mov $r0 0x0                              // 0x3106
    mov $r0 0x0                              // 0x3108
    mov $r0 0x0                              // 0x310a
    mov $r0 0x0                              // 0x310c
    mov $r0 0x0                              // 0x310e
    mov $r0 0x0                              // 0x3110
    mov $r0 0x0                              // 0x3112
    mov $r0 0x0                              // 0x3114
    mov $r0 0x0                              // 0x3116
    mov $r0 0x0                              // 0x3118
    mov $r0 0x0                              // 0x311a
    mov $r0 0x0                              // 0x311c
    mov $r0 0x0                              // 0x311e
    mov $r0 0x0                              // 0x3120
    mov $r0 0x0                              // 0x3122
    mov $r0 0x0                              // 0x3124
    mov $r0 0x0                              // 0x3126
    mov $r0 0x0                              // 0x3128
    mov $r0 0x0                              // 0x312a
    mov $r0 0x0                              // 0x312c
    mov $r0 0x0                              // 0x312e
    mov $r0 0x0                              // 0x3130
    mov $r0 0x0                              // 0x3132
    mov $r0 0x0                              // 0x3134
    mov $r0 0x0                              // 0x3136
    mov $r0 0x0                              // 0x3138
    mov $r0 0x0                              // 0x313a
    mov $r0 0x0                              // 0x313c
    mov $r0 0x0                              // 0x313e
    mov $r0 0x0                              // 0x3140
    mov $r0 0x0                              // 0x3142
    mov $r0 0x0                              // 0x3144
    mov $r0 0x0                              // 0x3146
    mov $r0 0x0                              // 0x3148
    mov $r0 0x0                              // 0x314a
    mov $r0 0x0                              // 0x314c
    mov $r0 0x0                              // 0x314e
    mov $r0 0x0                              // 0x3150
    mov $r0 0x0                              // 0x3152
    mov $r0 0x0                              // 0x3154
    mov $r0 0x0                              // 0x3156
    mov $r0 0x0                              // 0x3158
    mov $r0 0x0                              // 0x315a
    mov $r0 0x0                              // 0x315c
    mov $r0 0x0                              // 0x315e
    mov $r0 0x0                              // 0x3160
    mov $r0 0x0                              // 0x3162
    mov $r0 0x0                              // 0x3164
    mov $r0 0x0                              // 0x3166
    mov $r0 0x0                              // 0x3168
    mov $r0 0x0                              // 0x316a
    mov $r0 0x0                              // 0x316c
    mov $r0 0x0                              // 0x316e
    mov $r0 0x0                              // 0x3170
    mov $r0 0x0                              // 0x3172
    mov $r0 0x0                              // 0x3174
    mov $r0 0x0                              // 0x3176
    mov $r0 0x0                              // 0x3178
    mov $r0 0x0                              // 0x317a
    mov $r0 0x0                              // 0x317c
    mov $r0 0x0                              // 0x317e
    mov $r0 0x0                              // 0x3180
    mov $r0 0x0                              // 0x3182
    mov $r0 0x0                              // 0x3184
    mov $r0 0x0                              // 0x3186
    mov $r0 0x0                              // 0x3188
    mov $r0 0x0                              // 0x318a
    mov $r0 0x0                              // 0x318c
    mov $r0 0x0                              // 0x318e
    mov $r0 0x0                              // 0x3190
    mov $r0 0x0                              // 0x3192
    mov $r0 0x0                              // 0x3194
    mov $r0 0x0                              // 0x3196
    mov $r0 0x0                              // 0x3198
    mov $r0 0x0                              // 0x319a
    mov $r0 0x0                              // 0x319c
    mov $r0 0x0                              // 0x319e
    mov $r0 0x0                              // 0x31a0
    mov $r0 0x0                              // 0x31a2
    mov $r0 0x0                              // 0x31a4
    mov $r0 0x0                              // 0x31a6
    mov $r0 0x0                              // 0x31a8
    mov $r0 0x0                              // 0x31aa
    mov $r0 0x0                              // 0x31ac
    mov $r0 0x0                              // 0x31ae
    mov $r0 0x0                              // 0x31b0
    mov $r0 0x0                              // 0x31b2
    mov $r0 0x0                              // 0x31b4
    mov $r0 0x0                              // 0x31b6
    mov $r0 0x0                              // 0x31b8
    mov $r0 0x0                              // 0x31ba
    mov $r0 0x0                              // 0x31bc
    mov $r0 0x0                              // 0x31be
    mov $r0 0x0                              // 0x31c0
    mov $r0 0x0                              // 0x31c2
    mov $r0 0x0                              // 0x31c4
    mov $r0 0x0                              // 0x31c6
    mov $r0 0x0                              // 0x31c8
    mov $r0 0x0                              // 0x31ca
    mov $r0 0x0                              // 0x31cc
    mov $r0 0x0                              // 0x31ce
    mov $r0 0x0                              // 0x31d0
    mov $r0 0x0                              // 0x31d2
    mov $r0 0x0                              // 0x31d4
    mov $r0 0x0                              // 0x31d6
    mov $r0 0x0                              // 0x31d8
    mov $r0 0x0                              // 0x31da
    mov $r0 0x0                              // 0x31dc
    mov $r0 0x0                              // 0x31de
    mov $r0 0x0                              // 0x31e0
    mov $r0 0x0                              // 0x31e2
    mov $r0 0x0                              // 0x31e4
    mov $r0 0x0                              // 0x31e6
    mov $r0 0x0                              // 0x31e8
    mov $r0 0x0                              // 0x31ea
    mov $r0 0x0                              // 0x31ec
    mov $r0 0x0                              // 0x31ee
    mov $r0 0x0                              // 0x31f0
    mov $r0 0x0                              // 0x31f2
    mov $r0 0x0                              // 0x31f4
    mov $r0 0x0                              // 0x31f6
    mov $r0 0x0                              // 0x31f8
    mov $r0 0x0                              // 0x31fa
    mov $r0 0x0                              // 0x31fc
    mov $r0 0x0                              // 0x31fe
    mov $r0 0x0                              // 0x3200
    mov $r0 0x0                              // 0x3202
    mov $r0 0x0                              // 0x3204
    mov $r0 0x0                              // 0x3206
    mov $r0 0x0                              // 0x3208
    mov $r0 0x0                              // 0x320a
    mov $r0 0x0                              // 0x320c
    mov $r0 0x0                              // 0x320e
    mov $r0 0x0                              // 0x3210
    mov $r0 0x0                              // 0x3212
    mov $r0 0x0                              // 0x3214
    mov $r0 0x0                              // 0x3216
    mov $r0 0x0                              // 0x3218
    mov $r0 0x0                              // 0x321a
    mov $r0 0x0                              // 0x321c
    mov $r0 0x0                              // 0x321e
    mov $r0 0x0                              // 0x3220
    mov $r0 0x0                              // 0x3222
    mov $r0 0x0                              // 0x3224
    mov $r0 0x0                              // 0x3226
    mov $r0 0x0                              // 0x3228
    mov $r0 0x0                              // 0x322a
    mov $r0 0x0                              // 0x322c
    mov $r0 0x0                              // 0x322e
    mov $r0 0x0                              // 0x3230
    mov $r0 0x0                              // 0x3232
    mov $r0 0x0                              // 0x3234
    mov $r0 0x0                              // 0x3236
    mov $r0 0x0                              // 0x3238
    mov $r0 0x0                              // 0x323a
    mov $r0 0x0                              // 0x323c
    mov $r0 0x0                              // 0x323e
    mov $r0 0x0                              // 0x3240
    mov $r0 0x0                              // 0x3242
    mov $r0 0x0                              // 0x3244
    mov $r0 0x0                              // 0x3246
    mov $r0 0x0                              // 0x3248
    mov $r0 0x0                              // 0x324a
    mov $r0 0x0                              // 0x324c
    mov $r0 0x0                              // 0x324e
    mov $r0 0x0                              // 0x3250
    mov $r0 0x0                              // 0x3252
    mov $r0 0x0                              // 0x3254
    mov $r0 0x0                              // 0x3256
    mov $r0 0x0                              // 0x3258
    mov $r0 0x0                              // 0x325a
    mov $r0 0x0                              // 0x325c
    mov $r0 0x0                              // 0x325e
    mov $r0 0x0                              // 0x3260
    mov $r0 0x0                              // 0x3262
    mov $r0 0x0                              // 0x3264
    mov $r0 0x0                              // 0x3266
    mov $r0 0x0                              // 0x3268
    mov $r0 0x0                              // 0x326a
    mov $r0 0x0                              // 0x326c
    mov $r0 0x0                              // 0x326e
    mov $r0 0x0                              // 0x3270
    mov $r0 0x0                              // 0x3272
    mov $r0 0x0                              // 0x3274
    mov $r0 0x0                              // 0x3276
    mov $r0 0x0                              // 0x3278
    mov $r0 0x0                              // 0x327a
    mov $r0 0x0                              // 0x327c
    mov $r0 0x0                              // 0x327e
    mov $r0 0x0                              // 0x3280
    mov $r0 0x0                              // 0x3282
    mov $r0 0x0                              // 0x3284
    mov $r0 0x0                              // 0x3286
    mov $r0 0x0                              // 0x3288
    mov $r0 0x0                              // 0x328a
    mov $r0 0x0                              // 0x328c
    mov $r0 0x0                              // 0x328e
    mov $r0 0x0                              // 0x3290
    mov $r0 0x0                              // 0x3292
    mov $r0 0x0                              // 0x3294
    mov $r0 0x0                              // 0x3296
    mov $r0 0x0                              // 0x3298
    mov $r0 0x0                              // 0x329a
    mov $r0 0x0                              // 0x329c
    mov $r0 0x0                              // 0x329e
    mov $r0 0x0                              // 0x32a0
    mov $r0 0x0                              // 0x32a2
    mov $r0 0x0                              // 0x32a4
    mov $r0 0x0                              // 0x32a6
    mov $r0 0x0                              // 0x32a8
    mov $r0 0x0                              // 0x32aa
    mov $r0 0x0                              // 0x32ac
    mov $r0 0x0                              // 0x32ae
    mov $r0 0x0                              // 0x32b0
    mov $r0 0x0                              // 0x32b2
    mov $r0 0x0                              // 0x32b4
    mov $r0 0x0                              // 0x32b6
    mov $r0 0x0                              // 0x32b8
    mov $r0 0x0                              // 0x32ba
    mov $r0 0x0                              // 0x32bc
    mov $r0 0x0                              // 0x32be
    mov $r0 0x0                              // 0x32c0
    mov $r0 0x0                              // 0x32c2
    mov $r0 0x0                              // 0x32c4
    mov $r0 0x0                              // 0x32c6
    mov $r0 0x0                              // 0x32c8
    mov $r0 0x0                              // 0x32ca
    mov $r0 0x0                              // 0x32cc
    mov $r0 0x0                              // 0x32ce
    mov $r0 0x0                              // 0x32d0
    mov $r0 0x0                              // 0x32d2
    mov $r0 0x0                              // 0x32d4
    mov $r0 0x0                              // 0x32d6
    mov $r0 0x0                              // 0x32d8
    mov $r0 0x0                              // 0x32da
    mov $r0 0x0                              // 0x32dc
    mov $r0 0x0                              // 0x32de
    mov $r0 0x0                              // 0x32e0
    mov $r0 0x0                              // 0x32e2
    mov $r0 0x0                              // 0x32e4
    mov $r0 0x0                              // 0x32e6
    mov $r0 0x0                              // 0x32e8
    mov $r0 0x0                              // 0x32ea
    mov $r0 0x0                              // 0x32ec
    mov $r0 0x0                              // 0x32ee
    mov $r0 0x0                              // 0x32f0
    mov $r0 0x0                              // 0x32f2
    mov $r0 0x0                              // 0x32f4
    mov $r0 0x0                              // 0x32f6
    mov $r0 0x0                              // 0x32f8
    mov $r0 0x0                              // 0x32fa
    mov $r0 0x0                              // 0x32fc
    mov $r0 0x0                              // 0x32fe
    mov $r0 0x0                              // 0x3300
    mov $r0 0x0                              // 0x3302
    mov $r0 0x0                              // 0x3304
    mov $r0 0x0                              // 0x3306
    mov $r0 0x0                              // 0x3308
    mov $r0 0x0                              // 0x330a
    mov $r0 0x0                              // 0x330c
    mov $r0 0x0                              // 0x330e
    mov $r0 0x0                              // 0x3310
    mov $r0 0x0                              // 0x3312
    mov $r0 0x0                              // 0x3314
    mov $r0 0x0                              // 0x3316
    mov $r0 0x0                              // 0x3318
    mov $r0 0x0                              // 0x331a
    mov $r0 0x0                              // 0x331c
    mov $r0 0x0                              // 0x331e
    mov $r0 0x0                              // 0x3320
    mov $r0 0x0                              // 0x3322
    mov $r0 0x0                              // 0x3324
    mov $r0 0x0                              // 0x3326
    mov $r0 0x0                              // 0x3328
    mov $r0 0x0                              // 0x332a
    mov $r0 0x0                              // 0x332c
    mov $r0 0x0                              // 0x332e
    mov $r0 0x0                              // 0x3330
    mov $r0 0x0                              // 0x3332
    mov $r0 0x0                              // 0x3334
    mov $r0 0x0                              // 0x3336
    mov $r0 0x0                              // 0x3338
    mov $r0 0x0                              // 0x333a
    mov $r0 0x0                              // 0x333c
    mov $r0 0x0                              // 0x333e
    mov $r0 0x0                              // 0x3340
    mov $r0 0x0                              // 0x3342
    mov $r0 0x0                              // 0x3344
    mov $r0 0x0                              // 0x3346
    mov $r0 0x0                              // 0x3348
    mov $r0 0x0                              // 0x334a
    mov $r0 0x0                              // 0x334c
    mov $r0 0x0                              // 0x334e
    mov $r0 0x0                              // 0x3350
    mov $r0 0x0                              // 0x3352
    mov $r0 0x0                              // 0x3354
    mov $r0 0x0                              // 0x3356
    mov $r0 0x0                              // 0x3358
    mov $r0 0x0                              // 0x335a
    mov $r0 0x0                              // 0x335c
    mov $r0 0x0                              // 0x335e
    mov $r0 0x0                              // 0x3360
    mov $r0 0x0                              // 0x3362
    mov $r0 0x0                              // 0x3364
    mov $r0 0x0                              // 0x3366
    mov $r0 0x0                              // 0x3368
    mov $r0 0x0                              // 0x336a
    mov $r0 0x0                              // 0x336c
    mov $r0 0x0                              // 0x336e
    mov $r0 0x0                              // 0x3370
    mov $r0 0x0                              // 0x3372
    mov $r0 0x0                              // 0x3374
    mov $r0 0x0                              // 0x3376
    mov $r0 0x0                              // 0x3378
    mov $r0 0x0                              // 0x337a
    mov $r0 0x0                              // 0x337c
    mov $r0 0x0                              // 0x337e
    mov $r0 0x0                              // 0x3380
    mov $r0 0x0                              // 0x3382
    mov $r0 0x0                              // 0x3384
    mov $r0 0x0                              // 0x3386
    mov $r0 0x0                              // 0x3388
    mov $r0 0x0                              // 0x338a
    mov $r0 0x0                              // 0x338c
    mov $r0 0x0                              // 0x338e
    mov $r0 0x0                              // 0x3390
    mov $r0 0x0                              // 0x3392
    mov $r0 0x0                              // 0x3394
    mov $r0 0x0                              // 0x3396
    mov $r0 0x0                              // 0x3398
    mov $r0 0x0                              // 0x339a
    mov $r0 0x0                              // 0x339c
    mov $r0 0x0                              // 0x339e
    mov $r0 0x0                              // 0x33a0
    mov $r0 0x0                              // 0x33a2
    mov $r0 0x0                              // 0x33a4
    mov $r0 0x0                              // 0x33a6
    mov $r0 0x0                              // 0x33a8
    mov $r0 0x0                              // 0x33aa
    mov $r0 0x0                              // 0x33ac
    mov $r0 0x0                              // 0x33ae
    mov $r0 0x0                              // 0x33b0
    mov $r0 0x0                              // 0x33b2
    mov $r0 0x0                              // 0x33b4
    mov $r0 0x0                              // 0x33b6
    mov $r0 0x0                              // 0x33b8
    mov $r0 0x0                              // 0x33ba
    mov $r0 0x0                              // 0x33bc
    mov $r0 0x0                              // 0x33be
    mov $r0 0x0                              // 0x33c0
    mov $r0 0x0                              // 0x33c2
    mov $r0 0x0                              // 0x33c4
    mov $r0 0x0                              // 0x33c6
    mov $r0 0x0                              // 0x33c8
    mov $r0 0x0                              // 0x33ca
    mov $r0 0x0                              // 0x33cc
    mov $r0 0x0                              // 0x33ce
    mov $r0 0x0                              // 0x33d0
    mov $r0 0x0                              // 0x33d2
    mov $r0 0x0                              // 0x33d4
    mov $r0 0x0                              // 0x33d6
    mov $r0 0x0                              // 0x33d8
    mov $r0 0x0                              // 0x33da
    mov $r0 0x0                              // 0x33dc
    mov $r0 0x0                              // 0x33de
    mov $r0 0x0                              // 0x33e0
    mov $r0 0x0                              // 0x33e2
    mov $r0 0x0                              // 0x33e4
    mov $r0 0x0                              // 0x33e6
    mov $r0 0x0                              // 0x33e8
    mov $r0 0x0                              // 0x33ea
    mov $r0 0x0                              // 0x33ec
    mov $r0 0x0                              // 0x33ee
    mov $r0 0x0                              // 0x33f0
    mov $r0 0x0                              // 0x33f2
    mov $r0 0x0                              // 0x33f4
    mov $r0 0x0                              // 0x33f6
    mov $r0 0x0                              // 0x33f8
    mov $r0 0x0                              // 0x33fa
    mov $r0 0x0                              // 0x33fc
    mov $r0 0x0                              // 0x33fe
    mov $r0 0x0                              // 0x3400
    mov $r0 0x0                              // 0x3402
    mov $r0 0x0                              // 0x3404
    mov $r0 0x0                              // 0x3406
    mov $r0 0x0                              // 0x3408
    mov $r0 0x0                              // 0x340a
    mov $r0 0x0                              // 0x340c
    mov $r0 0x0                              // 0x340e
    mov $r0 0x0                              // 0x3410
    mov $r0 0x0                              // 0x3412
    mov $r0 0x0                              // 0x3414
    mov $r0 0x0                              // 0x3416
    mov $r0 0x0                              // 0x3418
    mov $r0 0x0                              // 0x341a
    mov $r0 0x0                              // 0x341c
    mov $r0 0x0                              // 0x341e
    mov $r0 0x0                              // 0x3420
    mov $r0 0x0                              // 0x3422
    mov $r0 0x0                              // 0x3424
    mov $r0 0x0                              // 0x3426
    mov $r0 0x0                              // 0x3428
    mov $r0 0x0                              // 0x342a
    mov $r0 0x0                              // 0x342c
    mov $r0 0x0                              // 0x342e
    mov $r0 0x0                              // 0x3430
    mov $r0 0x0                              // 0x3432
    mov $r0 0x0                              // 0x3434
    mov $r0 0x0                              // 0x3436
    mov $r0 0x0                              // 0x3438
    mov $r0 0x0                              // 0x343a
    mov $r0 0x0                              // 0x343c
    mov $r0 0x0                              // 0x343e
    mov $r0 0x0                              // 0x3440
    mov $r0 0x0                              // 0x3442
    mov $r0 0x0                              // 0x3444
    mov $r0 0x0                              // 0x3446
    mov $r0 0x0                              // 0x3448
    mov $r0 0x0                              // 0x344a
    mov $r0 0x0                              // 0x344c
    mov $r0 0x0                              // 0x344e
    mov $r0 0x0                              // 0x3450
    mov $r0 0x0                              // 0x3452
    mov $r0 0x0                              // 0x3454
    mov $r0 0x0                              // 0x3456
    mov $r0 0x0                              // 0x3458
    mov $r0 0x0                              // 0x345a
    mov $r0 0x0                              // 0x345c
    mov $r0 0x0                              // 0x345e
    mov $r0 0x0                              // 0x3460
    mov $r0 0x0                              // 0x3462
    mov $r0 0x0                              // 0x3464
    mov $r0 0x0                              // 0x3466
    mov $r0 0x0                              // 0x3468
    mov $r0 0x0                              // 0x346a
    mov $r0 0x0                              // 0x346c
    mov $r0 0x0                              // 0x346e
    mov $r0 0x0                              // 0x3470
    mov $r0 0x0                              // 0x3472
    mov $r0 0x0                              // 0x3474
    mov $r0 0x0                              // 0x3476
    mov $r0 0x0                              // 0x3478
    mov $r0 0x0                              // 0x347a
    mov $r0 0x0                              // 0x347c
    mov $r0 0x0                              // 0x347e
    mov $r0 0x0                              // 0x3480
    mov $r0 0x0                              // 0x3482
    mov $r0 0x0                              // 0x3484
    mov $r0 0x0                              // 0x3486
    mov $r0 0x0                              // 0x3488
    mov $r0 0x0                              // 0x348a
    mov $r0 0x0                              // 0x348c
    mov $r0 0x0                              // 0x348e
    mov $r0 0x0                              // 0x3490
    mov $r0 0x0                              // 0x3492
    mov $r0 0x0                              // 0x3494
    mov $r0 0x0                              // 0x3496
    mov $r0 0x0                              // 0x3498
    mov $r0 0x0                              // 0x349a
    mov $r0 0x0                              // 0x349c
    mov $r0 0x0                              // 0x349e
    mov $r0 0x0                              // 0x34a0
    mov $r0 0x0                              // 0x34a2
    mov $r0 0x0                              // 0x34a4
    mov $r0 0x0                              // 0x34a6
    mov $r0 0x0                              // 0x34a8
    mov $r0 0x0                              // 0x34aa
    mov $r0 0x0                              // 0x34ac
    mov $r0 0x0                              // 0x34ae
    mov $r0 0x0                              // 0x34b0
    mov $r0 0x0                              // 0x34b2
    mov $r0 0x0                              // 0x34b4
    mov $r0 0x0                              // 0x34b6
    mov $r0 0x0                              // 0x34b8
    mov $r0 0x0                              // 0x34ba
    mov $r0 0x0                              // 0x34bc
    mov $r0 0x0                              // 0x34be
    mov $r0 0x0                              // 0x34c0
    mov $r0 0x0                              // 0x34c2
    mov $r0 0x0                              // 0x34c4
    mov $r0 0x0                              // 0x34c6
    mov $r0 0x0                              // 0x34c8
    mov $r0 0x0                              // 0x34ca
    mov $r0 0x0                              // 0x34cc
    mov $r0 0x0                              // 0x34ce
    mov $r0 0x0                              // 0x34d0
    mov $r0 0x0                              // 0x34d2
    mov $r0 0x0                              // 0x34d4
    mov $r0 0x0                              // 0x34d6
    mov $r0 0x0                              // 0x34d8
    mov $r0 0x0                              // 0x34da
    mov $r0 0x0                              // 0x34dc
    mov $r0 0x0                              // 0x34de
    mov $r0 0x0                              // 0x34e0
    mov $r0 0x0                              // 0x34e2
    mov $r0 0x0                              // 0x34e4
    mov $r0 0x0                              // 0x34e6
    mov $r0 0x0                              // 0x34e8
    mov $r0 0x0                              // 0x34ea
    mov $r0 0x0                              // 0x34ec
    mov $r0 0x0                              // 0x34ee
    mov $r0 0x0                              // 0x34f0
    mov $r0 0x0                              // 0x34f2
    mov $r0 0x0                              // 0x34f4
    mov $r0 0x0                              // 0x34f6
    mov $r0 0x0                              // 0x34f8
    mov $r0 0x0                              // 0x34fa
    mov $r0 0x0                              // 0x34fc
    mov $r0 0x0                              // 0x34fe
    mov $r0 0x0                              // 0x3500
    mov $r0 0x0                              // 0x3502
    mov $r0 0x0                              // 0x3504
    mov $r0 0x0                              // 0x3506
    mov $r0 0x0                              // 0x3508
    mov $r0 0x0                              // 0x350a
    mov $r0 0x0                              // 0x350c
    mov $r0 0x0                              // 0x350e
    mov $r0 0x0                              // 0x3510
    mov $r0 0x0                              // 0x3512
    mov $r0 0x0                              // 0x3514
    mov $r0 0x0                              // 0x3516
    mov $r0 0x0                              // 0x3518
    mov $r0 0x0                              // 0x351a
    mov $r0 0x0                              // 0x351c
    mov $r0 0x0                              // 0x351e
    mov $r0 0x0                              // 0x3520
    mov $r0 0x0                              // 0x3522
    mov $r0 0x0                              // 0x3524
    mov $r0 0x0                              // 0x3526
    mov $r0 0x0                              // 0x3528
    mov $r0 0x0                              // 0x352a
    mov $r0 0x0                              // 0x352c
    mov $r0 0x0                              // 0x352e
    mov $r0 0x0                              // 0x3530
    mov $r0 0x0                              // 0x3532
    mov $r0 0x0                              // 0x3534
    mov $r0 0x0                              // 0x3536
    mov $r0 0x0                              // 0x3538
    mov $r0 0x0                              // 0x353a
    mov $r0 0x0                              // 0x353c
    mov $r0 0x0                              // 0x353e
    mov $r0 0x0                              // 0x3540
    mov $r0 0x0                              // 0x3542
    mov $r0 0x0                              // 0x3544
    mov $r0 0x0                              // 0x3546
    mov $r0 0x0                              // 0x3548
    mov $r0 0x0                              // 0x354a
    mov $r0 0x0                              // 0x354c
    mov $r0 0x0                              // 0x354e
    mov $r0 0x0                              // 0x3550
    mov $r0 0x0                              // 0x3552
    mov $r0 0x0                              // 0x3554
    mov $r0 0x0                              // 0x3556
    mov $r0 0x0                              // 0x3558
    mov $r0 0x0                              // 0x355a
    mov $r0 0x0                              // 0x355c
    mov $r0 0x0                              // 0x355e
    mov $r0 0x0                              // 0x3560
    mov $r0 0x0                              // 0x3562
    mov $r0 0x0                              // 0x3564
    mov $r0 0x0                              // 0x3566
    mov $r0 0x0                              // 0x3568
    mov $r0 0x0                              // 0x356a
    mov $r0 0x0                              // 0x356c
    mov $r0 0x0                              // 0x356e
    mov $r0 0x0                              // 0x3570
    mov $r0 0x0                              // 0x3572
    mov $r0 0x0                              // 0x3574
    mov $r0 0x0                              // 0x3576
    mov $r0 0x0                              // 0x3578
    mov $r0 0x0                              // 0x357a
    mov $r0 0x0                              // 0x357c
    mov $r0 0x0                              // 0x357e
    mov $r0 0x0                              // 0x3580
    mov $r0 0x0                              // 0x3582
    mov $r0 0x0                              // 0x3584
    mov $r0 0x0                              // 0x3586
    mov $r0 0x0                              // 0x3588
    mov $r0 0x0                              // 0x358a
    mov $r0 0x0                              // 0x358c
    mov $r0 0x0                              // 0x358e
    mov $r0 0x0                              // 0x3590
    mov $r0 0x0                              // 0x3592
    mov $r0 0x0                              // 0x3594
    mov $r0 0x0                              // 0x3596
    mov $r0 0x0                              // 0x3598
    mov $r0 0x0                              // 0x359a
    mov $r0 0x0                              // 0x359c
    mov $r0 0x0                              // 0x359e
    mov $r0 0x0                              // 0x35a0
    mov $r0 0x0                              // 0x35a2
    mov $r0 0x0                              // 0x35a4
    mov $r0 0x0                              // 0x35a6
    mov $r0 0x0                              // 0x35a8
    mov $r0 0x0                              // 0x35aa
    mov $r0 0x0                              // 0x35ac
    mov $r0 0x0                              // 0x35ae
    mov $r0 0x0                              // 0x35b0
    mov $r0 0x0                              // 0x35b2
    mov $r0 0x0                              // 0x35b4
    mov $r0 0x0                              // 0x35b6
    mov $r0 0x0                              // 0x35b8
    mov $r0 0x0                              // 0x35ba
    mov $r0 0x0                              // 0x35bc
    mov $r0 0x0                              // 0x35be
    mov $r0 0x0                              // 0x35c0
    mov $r0 0x0                              // 0x35c2
    mov $r0 0x0                              // 0x35c4
    mov $r0 0x0                              // 0x35c6
    mov $r0 0x0                              // 0x35c8
    mov $r0 0x0                              // 0x35ca
    mov $r0 0x0                              // 0x35cc
    mov $r0 0x0                              // 0x35ce
    mov $r0 0x0                              // 0x35d0
    mov $r0 0x0                              // 0x35d2
    mov $r0 0x0                              // 0x35d4
    mov $r0 0x0                              // 0x35d6
    mov $r0 0x0                              // 0x35d8
    mov $r0 0x0                              // 0x35da
    mov $r0 0x0                              // 0x35dc
    mov $r0 0x0                              // 0x35de
    mov $r0 0x0                              // 0x35e0
    mov $r0 0x0                              // 0x35e2
    mov $r0 0x0                              // 0x35e4
    mov $r0 0x0                              // 0x35e6
    mov $r0 0x0                              // 0x35e8
    mov $r0 0x0                              // 0x35ea
    mov $r0 0x0                              // 0x35ec
    mov $r0 0x0                              // 0x35ee
    mov $r0 0x0                              // 0x35f0
    mov $r0 0x0                              // 0x35f2
    mov $r0 0x0                              // 0x35f4
    mov $r0 0x0                              // 0x35f6
    mov $r0 0x0                              // 0x35f8
    mov $r0 0x0                              // 0x35fa
    mov $r0 0x0                              // 0x35fc
    mov $r0 0x0                              // 0x35fe
    mov $r0 0x0                              // 0x3600
    mov $r0 0x0                              // 0x3602
    mov $r0 0x0                              // 0x3604
    mov $r0 0x0                              // 0x3606
    mov $r0 0x0                              // 0x3608
    mov $r0 0x0                              // 0x360a
    mov $r0 0x0                              // 0x360c
    mov $r0 0x0                              // 0x360e
    mov $r0 0x0                              // 0x3610
    mov $r0 0x0                              // 0x3612
    mov $r0 0x0                              // 0x3614
    mov $r0 0x0                              // 0x3616
    mov $r0 0x0                              // 0x3618
    mov $r0 0x0                              // 0x361a
    mov $r0 0x0                              // 0x361c
    mov $r0 0x0                              // 0x361e
    mov $r0 0x0                              // 0x3620
    mov $r0 0x0                              // 0x3622
    mov $r0 0x0                              // 0x3624
    mov $r0 0x0                              // 0x3626
    mov $r0 0x0                              // 0x3628
    mov $r0 0x0                              // 0x362a
    mov $r0 0x0                              // 0x362c
    mov $r0 0x0                              // 0x362e
    mov $r0 0x0                              // 0x3630
    mov $r0 0x0                              // 0x3632
    mov $r0 0x0                              // 0x3634
    mov $r0 0x0                              // 0x3636
    mov $r0 0x0                              // 0x3638
    mov $r0 0x0                              // 0x363a
    mov $r0 0x0                              // 0x363c
    mov $r0 0x0                              // 0x363e
    mov $r0 0x0                              // 0x3640
    mov $r0 0x0                              // 0x3642
    mov $r0 0x0                              // 0x3644
    mov $r0 0x0                              // 0x3646
    mov $r0 0x0                              // 0x3648
    mov $r0 0x0                              // 0x364a
    mov $r0 0x0                              // 0x364c
    mov $r0 0x0                              // 0x364e
    mov $r0 0x0                              // 0x3650
    mov $r0 0x0                              // 0x3652
    mov $r0 0x0                              // 0x3654
    mov $r0 0x0                              // 0x3656
    mov $r0 0x0                              // 0x3658
    mov $r0 0x0                              // 0x365a
    mov $r0 0x0                              // 0x365c
    mov $r0 0x0                              // 0x365e
    mov $r0 0x0                              // 0x3660
    mov $r0 0x0                              // 0x3662
    mov $r0 0x0                              // 0x3664
    mov $r0 0x0                              // 0x3666
    mov $r0 0x0                              // 0x3668
    mov $r0 0x0                              // 0x366a
    mov $r0 0x0                              // 0x366c
    mov $r0 0x0                              // 0x366e
    mov $r0 0x0                              // 0x3670
    mov $r0 0x0                              // 0x3672
    mov $r0 0x0                              // 0x3674
    mov $r0 0x0                              // 0x3676
    mov $r0 0x0                              // 0x3678
    mov $r0 0x0                              // 0x367a
    mov $r0 0x0                              // 0x367c
    mov $r0 0x0                              // 0x367e
    mov $r0 0x0                              // 0x3680
    mov $r0 0x0                              // 0x3682
    mov $r0 0x0                              // 0x3684
    mov $r0 0x0                              // 0x3686
    mov $r0 0x0                              // 0x3688
    mov $r0 0x0                              // 0x368a
    mov $r0 0x0                              // 0x368c
    mov $r0 0x0                              // 0x368e
    mov $r0 0x0                              // 0x3690
    mov $r0 0x0                              // 0x3692
    mov $r0 0x0                              // 0x3694
    mov $r0 0x0                              // 0x3696
    mov $r0 0x0                              // 0x3698
    mov $r0 0x0                              // 0x369a
    mov $r0 0x0                              // 0x369c
    mov $r0 0x0                              // 0x369e
    mov $r0 0x0                              // 0x36a0
    mov $r0 0x0                              // 0x36a2
    mov $r0 0x0                              // 0x36a4
    mov $r0 0x0                              // 0x36a6
    mov $r0 0x0                              // 0x36a8
    mov $r0 0x0                              // 0x36aa
    mov $r0 0x0                              // 0x36ac
    mov $r0 0x0                              // 0x36ae
    mov $r0 0x0                              // 0x36b0
    mov $r0 0x0                              // 0x36b2
    mov $r0 0x0                              // 0x36b4
    mov $r0 0x0                              // 0x36b6
    mov $r0 0x0                              // 0x36b8
    mov $r0 0x0                              // 0x36ba
    mov $r0 0x0                              // 0x36bc
    mov $r0 0x0                              // 0x36be
    mov $r0 0x0                              // 0x36c0
    mov $r0 0x0                              // 0x36c2
    mov $r0 0x0                              // 0x36c4
    mov $r0 0x0                              // 0x36c6
    mov $r0 0x0                              // 0x36c8
    mov $r0 0x0                              // 0x36ca
    mov $r0 0x0                              // 0x36cc
    mov $r0 0x0                              // 0x36ce
    mov $r0 0x0                              // 0x36d0
    mov $r0 0x0                              // 0x36d2
    mov $r0 0x0                              // 0x36d4
    mov $r0 0x0                              // 0x36d6
    mov $r0 0x0                              // 0x36d8
    mov $r0 0x0                              // 0x36da
    mov $r0 0x0                              // 0x36dc
    mov $r0 0x0                              // 0x36de
    mov $r0 0x0                              // 0x36e0
    mov $r0 0x0                              // 0x36e2
    mov $r0 0x0                              // 0x36e4
    mov $r0 0x0                              // 0x36e6
    mov $r0 0x0                              // 0x36e8
    mov $r0 0x0                              // 0x36ea
    mov $r0 0x0                              // 0x36ec
    mov $r0 0x0                              // 0x36ee
    mov $r0 0x0                              // 0x36f0
    mov $r0 0x0                              // 0x36f2
    mov $r0 0x0                              // 0x36f4
    mov $r0 0x0                              // 0x36f6
    mov $r0 0x0                              // 0x36f8
    mov $r0 0x0                              // 0x36fa
    mov $r0 0x0                              // 0x36fc
    mov $r0 0x0                              // 0x36fe
    mov $r0 0x0                              // 0x3700
    mov $r0 0x0                              // 0x3702
    mov $r0 0x0                              // 0x3704
    mov $r0 0x0                              // 0x3706
    mov $r0 0x0                              // 0x3708
    mov $r0 0x0                              // 0x370a
    mov $r0 0x0                              // 0x370c
    mov $r0 0x0                              // 0x370e
    mov $r0 0x0                              // 0x3710
    mov $r0 0x0                              // 0x3712
    mov $r0 0x0                              // 0x3714
    mov $r0 0x0                              // 0x3716
    mov $r0 0x0                              // 0x3718
    mov $r0 0x0                              // 0x371a
    mov $r0 0x0                              // 0x371c
    mov $r0 0x0                              // 0x371e
    mov $r0 0x0                              // 0x3720
    mov $r0 0x0                              // 0x3722
    mov $r0 0x0                              // 0x3724
    mov $r0 0x0                              // 0x3726
    mov $r0 0x0                              // 0x3728
    mov $r0 0x0                              // 0x372a
    mov $r0 0x0                              // 0x372c
    mov $r0 0x0                              // 0x372e
    mov $r0 0x0                              // 0x3730
    mov $r0 0x0                              // 0x3732
    mov $r0 0x0                              // 0x3734
    mov $r0 0x0                              // 0x3736
    mov $r0 0x0                              // 0x3738
    mov $r0 0x0                              // 0x373a
    mov $r0 0x0                              // 0x373c
    mov $r0 0x0                              // 0x373e
    mov $r0 0x0                              // 0x3740
    mov $r0 0x0                              // 0x3742
    mov $r0 0x0                              // 0x3744
    mov $r0 0x0                              // 0x3746
    mov $r0 0x0                              // 0x3748
    mov $r0 0x0                              // 0x374a
    mov $r0 0x0                              // 0x374c
    mov $r0 0x0                              // 0x374e
    mov $r0 0x0                              // 0x3750
    mov $r0 0x0                              // 0x3752
    mov $r0 0x0                              // 0x3754
    mov $r0 0x0                              // 0x3756
    mov $r0 0x0                              // 0x3758
    mov $r0 0x0                              // 0x375a
    mov $r0 0x0                              // 0x375c
    mov $r0 0x0                              // 0x375e
    mov $r0 0x0                              // 0x3760
    mov $r0 0x0                              // 0x3762
    mov $r0 0x0                              // 0x3764
    mov $r0 0x0                              // 0x3766
    mov $r0 0x0                              // 0x3768
    mov $r0 0x0                              // 0x376a
    mov $r0 0x0                              // 0x376c
    mov $r0 0x0                              // 0x376e
    mov $r0 0x0                              // 0x3770
    mov $r0 0x0                              // 0x3772
    mov $r0 0x0                              // 0x3774
    mov $r0 0x0                              // 0x3776
    mov $r0 0x0                              // 0x3778
    mov $r0 0x0                              // 0x377a
    mov $r0 0x0                              // 0x377c
    mov $r0 0x0                              // 0x377e
    mov $r0 0x0                              // 0x3780
    mov $r0 0x0                              // 0x3782
    mov $r0 0x0                              // 0x3784
    mov $r0 0x0                              // 0x3786
    mov $r0 0x0                              // 0x3788
    mov $r0 0x0                              // 0x378a
    mov $r0 0x0                              // 0x378c
    mov $r0 0x0                              // 0x378e
    mov $r0 0x0                              // 0x3790
    mov $r0 0x0                              // 0x3792
    mov $r0 0x0                              // 0x3794
    mov $r0 0x0                              // 0x3796
    mov $r0 0x0                              // 0x3798
    mov $r0 0x0                              // 0x379a
    mov $r0 0x0                              // 0x379c
    mov $r0 0x0                              // 0x379e
    mov $r0 0x0                              // 0x37a0
    mov $r0 0x0                              // 0x37a2
    mov $r0 0x0                              // 0x37a4
    mov $r0 0x0                              // 0x37a6
    mov $r0 0x0                              // 0x37a8
    mov $r0 0x0                              // 0x37aa
    mov $r0 0x0                              // 0x37ac
    mov $r0 0x0                              // 0x37ae
    mov $r0 0x0                              // 0x37b0
    mov $r0 0x0                              // 0x37b2
    mov $r0 0x0                              // 0x37b4
    mov $r0 0x0                              // 0x37b6
    mov $r0 0x0                              // 0x37b8
    mov $r0 0x0                              // 0x37ba
    mov $r0 0x0                              // 0x37bc
    mov $r0 0x0                              // 0x37be
    mov $r0 0x0                              // 0x37c0
    mov $r0 0x0                              // 0x37c2
    mov $r0 0x0                              // 0x37c4
    mov $r0 0x0                              // 0x37c6
    mov $r0 0x0                              // 0x37c8
    mov $r0 0x0                              // 0x37ca
    mov $r0 0x0                              // 0x37cc
    mov $r0 0x0                              // 0x37ce
    mov $r0 0x0                              // 0x37d0
    mov $r0 0x0                              // 0x37d2
    mov $r0 0x0                              // 0x37d4
    mov $r0 0x0                              // 0x37d6
    mov $r0 0x0                              // 0x37d8
    mov $r0 0x0                              // 0x37da
    mov $r0 0x0                              // 0x37dc
    mov $r0 0x0                              // 0x37de
    mov $r0 0x0                              // 0x37e0
    mov $r0 0x0                              // 0x37e2
    mov $r0 0x0                              // 0x37e4
    mov $r0 0x0                              // 0x37e6
    mov $r0 0x0                              // 0x37e8
    mov $r0 0x0                              // 0x37ea
    mov $r0 0x0                              // 0x37ec
    mov $r0 0x0                              // 0x37ee
    mov $r0 0x0                              // 0x37f0
    mov $r0 0x0                              // 0x37f2
    mov $r0 0x0                              // 0x37f4
    mov $r0 0x0                              // 0x37f6
    mov $r0 0x0                              // 0x37f8
    mov $r0 0x0                              // 0x37fa
    mov $r0 0x0                              // 0x37fc
    mov $r0 0x0                              // 0x37fe
    mov $r0 0x0                              // 0x3800
    mov $r0 0x0                              // 0x3802
    mov $r0 0x0                              // 0x3804
    mov $r0 0x0                              // 0x3806
    mov $r0 0x0                              // 0x3808
    mov $r0 0x0                              // 0x380a
    mov $r0 0x0                              // 0x380c
    mov $r0 0x0                              // 0x380e
    mov $r0 0x0                              // 0x3810
    mov $r0 0x0                              // 0x3812
    mov $r0 0x0                              // 0x3814
    mov $r0 0x0                              // 0x3816
    mov $r0 0x0                              // 0x3818
    mov $r0 0x0                              // 0x381a
    mov $r0 0x0                              // 0x381c
    mov $r0 0x0                              // 0x381e
    mov $r0 0x0                              // 0x3820
    mov $r0 0x0                              // 0x3822
    mov $r0 0x0                              // 0x3824
    mov $r0 0x0                              // 0x3826
    mov $r0 0x0                              // 0x3828
    mov $r0 0x0                              // 0x382a
    mov $r0 0x0                              // 0x382c
    mov $r0 0x0                              // 0x382e
    mov $r0 0x0                              // 0x3830
    mov $r0 0x0                              // 0x3832
    mov $r0 0x0                              // 0x3834
    mov $r0 0x0                              // 0x3836
    mov $r0 0x0                              // 0x3838
    mov $r0 0x0                              // 0x383a
    mov $r0 0x0                              // 0x383c
    mov $r0 0x0                              // 0x383e
    mov $r0 0x0                              // 0x3840
    mov $r0 0x0                              // 0x3842
    mov $r0 0x0                              // 0x3844
    mov $r0 0x0                              // 0x3846
    mov $r0 0x0                              // 0x3848
    mov $r0 0x0                              // 0x384a
    mov $r0 0x0                              // 0x384c
    mov $r0 0x0                              // 0x384e
    mov $r0 0x0                              // 0x3850
    mov $r0 0x0                              // 0x3852
    mov $r0 0x0                              // 0x3854
    mov $r0 0x0                              // 0x3856
    mov $r0 0x0                              // 0x3858
    mov $r0 0x0                              // 0x385a
    mov $r0 0x0                              // 0x385c
    mov $r0 0x0                              // 0x385e
    mov $r0 0x0                              // 0x3860
    mov $r0 0x0                              // 0x3862
    mov $r0 0x0                              // 0x3864
    mov $r0 0x0                              // 0x3866
    mov $r0 0x0                              // 0x3868
    mov $r0 0x0                              // 0x386a
    mov $r0 0x0                              // 0x386c
    mov $r0 0x0                              // 0x386e
    mov $r0 0x0                              // 0x3870
    mov $r0 0x0                              // 0x3872
    mov $r0 0x0                              // 0x3874
    mov $r0 0x0                              // 0x3876
    mov $r0 0x0                              // 0x3878
    mov $r0 0x0                              // 0x387a
    mov $r0 0x0                              // 0x387c
    mov $r0 0x0                              // 0x387e
    mov $r0 0x0                              // 0x3880
    mov $r0 0x0                              // 0x3882
    mov $r0 0x0                              // 0x3884
    mov $r0 0x0                              // 0x3886
    mov $r0 0x0                              // 0x3888
    mov $r0 0x0                              // 0x388a
    mov $r0 0x0                              // 0x388c
    mov $r0 0x0                              // 0x388e
    mov $r0 0x0                              // 0x3890
    mov $r0 0x0                              // 0x3892
    mov $r0 0x0                              // 0x3894
    mov $r0 0x0                              // 0x3896
    mov $r0 0x0                              // 0x3898
    mov $r0 0x0                              // 0x389a
    mov $r0 0x0                              // 0x389c
    mov $r0 0x0                              // 0x389e
    mov $r0 0x0                              // 0x38a0
    mov $r0 0x0                              // 0x38a2
    mov $r0 0x0                              // 0x38a4
    mov $r0 0x0                              // 0x38a6
    mov $r0 0x0                              // 0x38a8
    mov $r0 0x0                              // 0x38aa
    mov $r0 0x0                              // 0x38ac
    mov $r0 0x0                              // 0x38ae
    mov $r0 0x0                              // 0x38b0
    mov $r0 0x0                              // 0x38b2
    mov $r0 0x0                              // 0x38b4
    mov $r0 0x0                              // 0x38b6
    mov $r0 0x0                              // 0x38b8
    mov $r0 0x0                              // 0x38ba
    mov $r0 0x0                              // 0x38bc
    mov $r0 0x0                              // 0x38be
    mov $r0 0x0                              // 0x38c0
    mov $r0 0x0                              // 0x38c2
    mov $r0 0x0                              // 0x38c4
    mov $r0 0x0                              // 0x38c6
    mov $r0 0x0                              // 0x38c8
    mov $r0 0x0                              // 0x38ca
    mov $r0 0x0                              // 0x38cc
    mov $r0 0x0                              // 0x38ce
    mov $r0 0x0                              // 0x38d0
    mov $r0 0x0                              // 0x38d2
    mov $r0 0x0                              // 0x38d4
    mov $r0 0x0                              // 0x38d6
    mov $r0 0x0                              // 0x38d8
    mov $r0 0x0                              // 0x38da
    mov $r0 0x0                              // 0x38dc
    mov $r0 0x0                              // 0x38de
    mov $r0 0x0                              // 0x38e0
    mov $r0 0x0                              // 0x38e2
    mov $r0 0x0                              // 0x38e4
    mov $r0 0x0                              // 0x38e6
    mov $r0 0x0                              // 0x38e8
    mov $r0 0x0                              // 0x38ea
    mov $r0 0x0                              // 0x38ec
    mov $r0 0x0                              // 0x38ee
    mov $r0 0x0                              // 0x38f0
    mov $r0 0x0                              // 0x38f2
    mov $r0 0x0                              // 0x38f4
    mov $r0 0x0                              // 0x38f6
    mov $r0 0x0                              // 0x38f8
    mov $r0 0x0                              // 0x38fa
    mov $r0 0x0                              // 0x38fc
    mov $r0 0x0                              // 0x38fe
    mov $r0 0x0                              // 0x3900
    mov $r0 0x0                              // 0x3902
    mov $r0 0x0                              // 0x3904
    mov $r0 0x0                              // 0x3906
    mov $r0 0x0                              // 0x3908
    mov $r0 0x0                              // 0x390a
    mov $r0 0x0                              // 0x390c
    mov $r0 0x0                              // 0x390e
    mov $r0 0x0                              // 0x3910
    mov $r0 0x0                              // 0x3912
    mov $r0 0x0                              // 0x3914
    mov $r0 0x0                              // 0x3916
    mov $r0 0x0                              // 0x3918
    mov $r0 0x0                              // 0x391a
    mov $r0 0x0                              // 0x391c
    mov $r0 0x0                              // 0x391e
    mov $r0 0x0                              // 0x3920
    mov $r0 0x0                              // 0x3922
    mov $r0 0x0                              // 0x3924
    mov $r0 0x0                              // 0x3926
    mov $r0 0x0                              // 0x3928
    mov $r0 0x0                              // 0x392a
    mov $r0 0x0                              // 0x392c
    mov $r0 0x0                              // 0x392e
    mov $r0 0x0                              // 0x3930
    mov $r0 0x0                              // 0x3932
    mov $r0 0x0                              // 0x3934
    mov $r0 0x0                              // 0x3936
    mov $r0 0x0                              // 0x3938
    mov $r0 0x0                              // 0x393a
    mov $r0 0x0                              // 0x393c
    mov $r0 0x0                              // 0x393e
    mov $r0 0x0                              // 0x3940
    mov $r0 0x0                              // 0x3942
    mov $r0 0x0                              // 0x3944
    mov $r0 0x0                              // 0x3946
    mov $r0 0x0                              // 0x3948
    mov $r0 0x0                              // 0x394a
    mov $r0 0x0                              // 0x394c
    mov $r0 0x0                              // 0x394e
    mov $r0 0x0                              // 0x3950
    mov $r0 0x0                              // 0x3952
    mov $r0 0x0                              // 0x3954
    mov $r0 0x0                              // 0x3956
    mov $r0 0x0                              // 0x3958
    mov $r0 0x0                              // 0x395a
    mov $r0 0x0                              // 0x395c
    mov $r0 0x0                              // 0x395e
    mov $r0 0x0                              // 0x3960
    mov $r0 0x0                              // 0x3962
    mov $r0 0x0                              // 0x3964
    mov $r0 0x0                              // 0x3966
    mov $r0 0x0                              // 0x3968
    mov $r0 0x0                              // 0x396a
    mov $r0 0x0                              // 0x396c
    mov $r0 0x0                              // 0x396e
    mov $r0 0x0                              // 0x3970
    mov $r0 0x0                              // 0x3972
    mov $r0 0x0                              // 0x3974
    mov $r0 0x0                              // 0x3976
    mov $r0 0x0                              // 0x3978
    mov $r0 0x0                              // 0x397a
    mov $r0 0x0                              // 0x397c
    mov $r0 0x0                              // 0x397e
    mov $r0 0x0                              // 0x3980
    mov $r0 0x0                              // 0x3982
    mov $r0 0x0                              // 0x3984
    mov $r0 0x0                              // 0x3986
    mov $r0 0x0                              // 0x3988
    mov $r0 0x0                              // 0x398a
    mov $r0 0x0                              // 0x398c
    mov $r0 0x0                              // 0x398e
    mov $r0 0x0                              // 0x3990
    mov $r0 0x0                              // 0x3992
    mov $r0 0x0                              // 0x3994
    mov $r0 0x0                              // 0x3996
    mov $r0 0x0                              // 0x3998
    mov $r0 0x0                              // 0x399a
    mov $r0 0x0                              // 0x399c
    mov $r0 0x0                              // 0x399e
    mov $r0 0x0                              // 0x39a0
    mov $r0 0x0                              // 0x39a2
    mov $r0 0x0                              // 0x39a4
    mov $r0 0x0                              // 0x39a6
    mov $r0 0x0                              // 0x39a8
    mov $r0 0x0                              // 0x39aa
    mov $r0 0x0                              // 0x39ac
    mov $r0 0x0                              // 0x39ae
    mov $r0 0x0                              // 0x39b0
    mov $r0 0x0                              // 0x39b2
    mov $r0 0x0                              // 0x39b4
    mov $r0 0x0                              // 0x39b6
    mov $r0 0x0                              // 0x39b8
    mov $r0 0x0                              // 0x39ba
    mov $r0 0x0                              // 0x39bc
    mov $r0 0x0                              // 0x39be
    mov $r0 0x0                              // 0x39c0
    mov $r0 0x0                              // 0x39c2
    mov $r0 0x0                              // 0x39c4
    mov $r0 0x0                              // 0x39c6
    mov $r0 0x0                              // 0x39c8
    mov $r0 0x0                              // 0x39ca
    mov $r0 0x0                              // 0x39cc
    mov $r0 0x0                              // 0x39ce
    mov $r0 0x0                              // 0x39d0
    mov $r0 0x0                              // 0x39d2
    mov $r0 0x0                              // 0x39d4
    mov $r0 0x0                              // 0x39d6
    mov $r0 0x0                              // 0x39d8
    mov $r0 0x0                              // 0x39da
    mov $r0 0x0                              // 0x39dc
    mov $r0 0x0                              // 0x39de
    mov $r0 0x0                              // 0x39e0
    mov $r0 0x0                              // 0x39e2
    mov $r0 0x0                              // 0x39e4
    mov $r0 0x0                              // 0x39e6
    mov $r0 0x0                              // 0x39e8
    mov $r0 0x0                              // 0x39ea
    mov $r0 0x0                              // 0x39ec
    mov $r0 0x0                              // 0x39ee
    mov $r0 0x0                              // 0x39f0
    mov $r0 0x0                              // 0x39f2
    mov $r0 0x0                              // 0x39f4
    mov $r0 0x0                              // 0x39f6
    mov $r0 0x0                              // 0x39f8
    mov $r0 0x0                              // 0x39fa
    mov $r0 0x0                              // 0x39fc
    mov $r0 0x0                              // 0x39fe
