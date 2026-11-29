/* Included where StoryPage scripts are defined; the table below also records
   the phase each cue may commit. The cue stays fixed until its final caption. */
SCRIPT(relay_ask,
 {"ANNEX CLERK","Tape comes back in this","box. Nobody hears it."},
 {"DANNY","What if we lent a copy?","No desk to sign it out."},
 {"ANNEX CLERK","Bring a player first.","Try the repair bench."});
SCRIPT(relay_known,
 {"ANNEX CLERK","Your bench slip is here.","The set still runs."},
 {"DANNY","Could we use it to lend","a copy of my tape?"},
 {"ANNEX CLERK","Ask at Repair. They'll","need this blue slip."});
SCRIPT(relay_collect,
 {"REPAIRER","Try the left earpiece.","It used to cut out."},
 {"DANNY","Both sides now. Thanks.","I'll hold the handle."},
 {"REPAIRER","Take the spare lead too.","It fits in the lid."});
SCRIPT(relay_copy,
 {"MUSIC DESK","Four takes on the reel.","Copy from the master."},
 {"DANNY","That gap before the bass","comes in? Keep it."},
 {"MUSIC DESK","One copy for the shelf.","The master stays here."});
SCRIPT(relay_erased,
 {"MUSIC DESK","The early take is gone.","That reel stays empty."},
 {"DANNY","Use the saved master.","Leave the date on it."},
 {"MUSIC DESK","One new listening copy.","No lost credits added."});
SCRIPT(relay_name,
 {"ANNEX CLERK","There's room for a name.","The ink takes a minute."},
 {"DANNY","Put Danny on this one.","I'll slide the card in."});
SCRIPT(relay_street,
 {"ANNEX CLERK","There's room for a name.","The ink takes a minute."},
 {"DANNY","Write OUR STREET here.","I'll slide the card in."});
SCRIPT(relay_laundry,
 {"POST CLERK","The laundry has a ledge","above the folding table."},
 {"DANNY","I'll take it there.","Keep it clear of soap."});
SCRIPT(relay_park,
 {"POST CLERK","The park keeper has room","by the maps and keys."},
 {"DANNY","I'll take it there.","Under cover from rain."});
SCRIPT(relay_set_laundry,
 {"ATTENDANT","The ledge is wiped down.","Lead goes at the back."},
 {"DANNY","There. You can reach it","with a basket in hand."});
SCRIPT(relay_set_park,
 {"PARK KEEPER","The map rack is fixed.","Set it on this shelf."},
 {"DANNY","Leave the handle out.","It clears the key hook."});
SCRIPT(relay_play_laundry,
 {"ATTENDANT","I've got one load left.","Put the tape on."},
 {"DANNY","Here. Take the left ear.","I'll take the right."},
 {"ATTENDANT","I folded that shirt","to the bass coming in."});
SCRIPT(relay_play_park,
 {"PARK KEEPER","Mind if I listen while","I sort the spare keys?"},
 {"DANNY","Here. Take the left ear.","I'll take the right."},
 {"PARK KEEPER","I missed the last bar.","The gate key found it."});
SCRIPT(relay_receipt,
 {"ANNEX CLERK","Where it lives, who has","the lead. That's all."},
 {"DANNY","And if somebody takes","it home for a night?"},
 {"ANNEX CLERK","Leave space on the card.","They can pencil it in."});
SCRIPT(relay_again_laundry,
 {"ATTENDANT","The towels can wait.","Play that side again."},
 {"DANNY","The lead's in the lid.","Take your time."});
SCRIPT(relay_again_park,
 {"PARK KEEPER","It's quiet by the maps.","Give it another spin."},
 {"DANNY","The lead's in the lid.","Take your time."});

enum { RC_ASK,RC_KNOWN,RC_COLLECT,RC_COPY,RC_ERASED,RC_NAME,RC_STREET,
       RC_LAUNDRY,RC_PARK,RC_SET_LAUNDRY,RC_SET_PARK,RC_PLAY_LAUNDRY,
       RC_PLAY_PARK,RC_RECEIPT,RC_AGAIN_LAUNDRY,RC_AGAIN_PARK,RC_COUNT };
#define RELAY_CUE(phase,name) {phase,{name,(uint8_t)(sizeof(name)/sizeof(name[0]))}}
static const struct {uint8_t phase;StoryScript text;} relay_cues[RC_COUNT]={
 RELAY_CUE(0,relay_ask),RELAY_CUE(0,relay_known),RELAY_CUE(1,relay_collect),
 RELAY_CUE(2,relay_copy),RELAY_CUE(2,relay_erased),RELAY_CUE(3,relay_name),
 RELAY_CUE(3,relay_street),RELAY_CUE(4,relay_laundry),RELAY_CUE(4,relay_park),
 RELAY_CUE(5,relay_set_laundry),RELAY_CUE(5,relay_set_park),
 RELAY_CUE(6,relay_play_laundry),RELAY_CUE(6,relay_play_park),RELAY_CUE(7,relay_receipt),
 RELAY_CUE(8,relay_again_laundry),RELAY_CUE(8,relay_again_park)
};
#undef RELAY_CUE
