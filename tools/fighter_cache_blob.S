.section .rodata.fighter_cache,"a",%progbits
.balign 4
.global hd_fighter_cache_bank
.type hd_fighter_cache_bank,%object
hd_fighter_cache_bank:
.incbin "build/fighter-cache.bin"
.size hd_fighter_cache_bank, .-hd_fighter_cache_bank
#if !defined(__arm__)
.section .note.GNU-stack,"",%progbits
#endif
