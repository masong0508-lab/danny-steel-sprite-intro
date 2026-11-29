# The Lending Shelf

Once Danny has read the letter, earned the BORE stamp and finished his promise to Mara, he can make a listening copy for a neighborhood shelf. Open **START → A**, move to **LENDING SHELF**, and press **A** to track it. The guide follows the buildings in the current town layout.

| Destination | What Danny does |
| --- | --- |
| Annex | Agree to make a copy. |
| Repair | Finish the repair workshop, then collect the set. |
| Music studio | Save four takes in the editor. Return and choose **COPY MASTER**. |
| Annex | Finish the archive workshop. Credit the sleeve to Danny or to **OUR STREET**. |
| Post | Finish the postal workshop. Choose the laundry ledge or the park map shelf. |
| Chosen venue | Finish its workshop, then set the player down. |
| Chosen venue | Play the saved arrangement and share the earphones. |
| Annex | File the receipt. Danny gains one bond and one spark, each up to five. |

At each guide destination, **A** opens the next activity. A workshop has a front counter, a door to the workroom and three numbered stations. Finished workshops and saved takes count immediately. In the basic studio editor, **R** opens Notes, **Left/Right** select a step, **Up/Down** change the pitch, and **START** saves the take. The copy menu also offers **EDIT MORE**.

The final **A** on a chapter conversation saves the handoff or choice. **B** cancels, including on the last page. Work already finished at a bench or in the editor stays saved. Select **MAIN STORY** in the same guide for ordinary street interactions. **B** retains its usual workshop or risk interaction. **R** revisits an eligible neighborhood story.

After setup, the player and sleeve remain on the chosen entry-room counter. After filing, choose **LISTEN** there to replay the current saved arrangement. The chapter can wait through medical appointments or a rescue. A rescued Mara route can continue, and all three endings remain available with an unfinished shelf.

## Compatibility

The 62-byte Story structure still fits both host and cartridge builds. The eight-byte workshop record at SRAM offset `0x1a0` now stores chapter progress alongside the fourteen completed-workshop bits. Loading a version-one workshop record preserves its completions and starts the chapter at the Annex. The music uses the existing independently saved studio arrangement.
