.section .rodata.arena_cache,"a",%progbits
.balign 4
.global hd_arena_cache_bank
.type hd_arena_cache_bank,%object
hd_arena_cache_bank:
.incbin "build/arena-cache.bin"
.size hd_arena_cache_bank, .-hd_arena_cache_bank
.global hd_arena_cache_end
hd_arena_cache_end:
#if !defined(__arm__)
.section .note.GNU-stack,"",%progbits
#endif
