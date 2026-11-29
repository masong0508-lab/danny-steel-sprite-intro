/* Generated native artwork, linked in ROM; never copy into work RAM. */
.section .rodata.potheads_cache,"a",%progbits
.balign 4
.global pot_film_cache_words
.type pot_film_cache_words,%object
pot_film_cache_words:
.incbin "build/potheads-opening-cache.bin"
.size pot_film_cache_words, .-pot_film_cache_words
.balign 4
.global pot_camera_cache_words
.type pot_camera_cache_words,%object
pot_camera_cache_words:
.incbin "build/potheads-camera-cache.bin"
.size pot_camera_cache_words, .-pot_camera_cache_words
.global pot_camera_cache_end
pot_camera_cache_end:
.balign 4
.global pot_montage_cache_words
.type pot_montage_cache_words,%object
pot_montage_cache_words:
.incbin "build/potheads-montage-cache.bin"
.size pot_montage_cache_words, .-pot_montage_cache_words
.global pot_montage_cache_end
pot_montage_cache_end:
.balign 4
.global pot_traffic_cache_bytes
.type pot_traffic_cache_bytes,%object
pot_traffic_cache_bytes:
.incbin "build/potheads-traffic-cache.bin"
.size pot_traffic_cache_bytes, .-pot_traffic_cache_bytes
.global pot_traffic_cache_end
pot_traffic_cache_end:
