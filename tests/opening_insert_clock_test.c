#include "story.h"
#include <assert.h>
#include <stdio.h>

enum { A = 1, B = 2, SUN_TICKS = 180, TRAFFIC_TICKS = 206,
       INSERT_TICKS = SUN_TICKS + TRAFFIC_TICKS, CINEMA_LIMIT = 65530,
       OPENING_FILM_LIMIT = CINEMA_LIMIT - INSERT_TICKS };

static void idle(Story *s, unsigned ticks) {
    for (unsigned i = 0; i < ticks; ++i) story_tick(s, 0u);
}

static Story enter_insert(unsigned read_delay) {
    Story s;
    story_new(&s, 0);
    idle(&s, read_delay);
    story_tick(&s, A);
    assert(s.page == 1u);
    story_tick(&s, 0u);
    story_tick(&s, A);
    assert(s.page == 2u);
    assert(story_opening_insert_elapsed(&s) == 0);
    assert(story_opening_insert_active(&s));
    return s;
}

static void verify_full_insert(unsigned read_delay) {
    Story s = enter_insert(read_delay);
    unsigned held_film_tick = story_opening_film_tick(&s, s.cinema_frame);
    for (unsigned elapsed = 0; elapsed < INSERT_TICKS; ++elapsed) {
        if (!story_opening_insert_active(&s)) {
            fprintf(stderr, "Insert ended at %u of %u ticks (decoded %d)\n",
                    elapsed, INSERT_TICKS, story_opening_insert_elapsed(&s));
        }
        assert(story_opening_insert_active(&s));
        assert(story_opening_insert_elapsed(&s) == (int)elapsed);
        assert(story_opening_film_tick(&s, s.cinema_frame) == held_film_tick);
        if (elapsed == 255u) {
            unsigned paused_cinema_frame = s.cinema_frame;
            s.paused = 1u;
            idle(&s, 12u);
            assert(s.cinema_frame == paused_cinema_frame);
            assert(story_opening_insert_elapsed(&s) == 255);
            s.paused = 0u;
        }
        story_tick(&s, 0u);
    }
    assert(!story_opening_insert_active(&s));
    assert(story_opening_insert_elapsed(&s) == INSERT_TICKS);
    assert(story_opening_film_tick(&s, s.cinema_frame) == held_film_tick);
    idle(&s, 100u);
    assert(story_opening_insert_elapsed(&s) == INSERT_TICKS);
    assert(story_opening_film_tick(&s, s.cinema_frame) == held_film_tick + 100u);
    story_tick(&s, A);
    assert(s.page == 3u);
    assert(story_opening_film_tick(&s, s.cinema_frame) >= held_film_tick + 101u);
}

static void verify_insert_near_clock_limit(unsigned read_delay, unsigned expected_hold) {
    Story s = enter_insert(read_delay);
    unsigned held_film_tick = story_opening_film_tick(&s, s.cinema_frame);
    for (unsigned elapsed = 1; elapsed <= INSERT_TICKS; ++elapsed) {
        story_tick(&s, 0u);
        assert(story_opening_insert_elapsed(&s) == (int)elapsed);
        unsigned film_tick = story_opening_film_tick(&s, s.cinema_frame);
        if (film_tick != held_film_tick) {
            fprintf(stderr, "Late insert film tick moved from %u to %u at elapsed %u\n",
                    held_film_tick, film_tick, elapsed);
        }
        assert(film_tick == held_film_tick);
        assert(s.cinema_frame == held_film_tick + elapsed);
    }
    assert(held_film_tick == expected_hold);
    assert(!story_opening_insert_active(&s));
    for (unsigned tick = held_film_tick; tick < OPENING_FILM_LIMIT; ++tick) {
        story_tick(&s, 0u);
        assert(story_opening_film_tick(&s, s.cinema_frame) == tick + 1u);
    }
    assert(s.cinema_frame == CINEMA_LIMIT);
    story_tick(&s, A);
    assert(s.page == 3u);
    assert(story_opening_film_tick(&s, s.cinema_frame) == OPENING_FILM_LIMIT);
}

static void verify_late_fast_caption_keeps_clock_offset(void) {
    Story s = enter_insert(UINT16_MAX);
    idle(&s, 255u);
    story_tick(&s, A);
    assert(s.page == 3u && !story_opening_insert_active(&s));
    assert(story_opening_insert_elapsed(&s) == 256);
    assert(s.cinema_frame == OPENING_FILM_LIMIT + 256u);
    idle(&s, 12u);
    assert(s.cinema_frame == OPENING_FILM_LIMIT + 256u);
    assert(story_opening_film_tick(&s, s.cinema_frame) == OPENING_FILM_LIMIT);
}

static void verify_work_shift_uses_regular_cinema_limit(void) {
    Story s;
    story_new(&s, 0);
    story_tick(&s, B);
    s.life_stage = STORY_LIFE_WAIT;
    s.energy = 3u;
    story_tick(&s, A);
    assert(s.activity == 'J');
    story_tick(&s, 0u);
    story_tick(&s, A);
    assert(s.dialogue && s.cinema == CINE_OPEN);
    s.cinema_frame = CINEMA_LIMIT - 1u;
    story_tick(&s, 0u);
    assert(s.cinema_frame == CINEMA_LIMIT);
    story_tick(&s, 0u);
    assert(s.cinema_frame == CINEMA_LIMIT);
}

static void verify_fast_caption_advance(unsigned elapsed) {
    Story s = enter_insert(0u);
    idle(&s, elapsed);
    assert(story_opening_insert_elapsed(&s) == (int)elapsed);
    story_tick(&s, A);
    assert(s.page == 3u && !story_opening_insert_active(&s));
    assert(story_opening_insert_elapsed(&s) == (int)elapsed + 1);
    assert(story_opening_film_tick(&s, s.cinema_frame) == 690u);
    story_tick(&s, 0u);
    assert(story_opening_film_tick(&s, s.cinema_frame) == 691u);
    for (unsigned page = 4; page <= 6u; ++page) {
        story_tick(&s, A);
        assert(s.page == page && s.cinema == CINE_OPEN);
        story_tick(&s, 0u);
    }
    story_tick(&s, A);
    assert(!s.dialogue && s.cinema == CINE_NONE);
    assert(s.studio_tab == 0u && s.studio_cursor == 0u);
}

static void verify_skip(unsigned elapsed, unsigned keys) {
    Story s = enter_insert(0u);
    idle(&s, elapsed);
    assert(story_opening_insert_elapsed(&s) == (int)elapsed);
    story_tick(&s, (uint16_t)keys);
    assert(!s.dialogue && s.cinema == CINE_NONE);
    assert(s.studio_tab == 0u && s.studio_cursor == 0u);
    assert(story_opening_insert_elapsed(&s) == -1);
    story_new(&s, 0);
    assert(s.page == 0u && s.cinema == CINE_OPEN);
    assert(story_opening_insert_elapsed(&s) == -1);
}

static void verify_other_scenes_do_not_use_insert_clock(void) {
    Story s = enter_insert(0u);
    idle(&s, 256u);
    assert(story_opening_insert_elapsed(&s) == 256);
    Story editor = s;
    editor.cinema = CINE_MUSIC;
    assert(story_opening_insert_elapsed(&editor) == -1);
    assert(!story_opening_insert_active(&editor));
    assert(story_opening_film_tick(&editor, editor.cinema_frame) == editor.cinema_frame);
    s.page = 1u;
    assert(story_opening_insert_elapsed(&s) == -1);
    s.page = 2u;
    s.dialogue = 0u;
    assert(story_opening_insert_elapsed(&s) == -1);
}

static void verify_elapsed_setter_clamps(void) {
    Story s = enter_insert(0u);
    story_opening_insert_set_elapsed(&s, INSERT_TICKS + 100u);
    assert(story_opening_insert_elapsed(&s) == INSERT_TICKS);
    assert(!story_opening_insert_active(&s));
}

int main(void) {
    _Static_assert(sizeof(Story) == 62u, "Story ABI");
    verify_full_insert(0u);
    verify_full_insert(CINE_OPEN_END + 50u);
    verify_insert_near_clock_limit(UINT16_MAX, OPENING_FILM_LIMIT);
    verify_insert_near_clock_limit(OPENING_FILM_LIMIT - 20u, OPENING_FILM_LIMIT - 17u);
    verify_late_fast_caption_keeps_clock_offset();
    verify_work_shift_uses_regular_cinema_limit();
    verify_fast_caption_advance(12u);
    verify_fast_caption_advance(SUN_TICKS - 1u);
    verify_fast_caption_advance(255u);
    verify_fast_caption_advance(INSERT_TICKS - 1u);
    verify_skip(42u, B);
    verify_skip(260u, A | B);
    verify_other_scenes_do_not_use_insert_clock();
    verify_elapsed_setter_clamps();
    assert(CINE_OPEN_SUN_TICKS == SUN_TICKS);
    assert(CINE_OPEN_TRAFFIC_TICKS == TRAFFIC_TICKS);
    puts("Opening clock: 386 ticks, late-reading hold, exact resume, pause, fast captions, skip and replay passed");
    return 0;
}
