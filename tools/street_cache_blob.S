.section .rodata.street_bank,"a",%progbits
.balign 4
.global hd_street_bank
.type hd_street_bank,%object
hd_street_bank:
.incbin "build/street-cache.bin"
.size hd_street_bank, .-hd_street_bank
#if !defined(__arm__)
.section .note.GNU-stack,"",%progbits
#endif
