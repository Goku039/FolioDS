<p align="center">
  <a href="https://goku039.github.io/FolioDS/"><img src="docs/folio/folio.svg" width="360" alt="Folio DS"></a>
</p>
<p align="center">
  <strong>Custom Linux firmware for the Anbernic RG DS Plus</strong><br>
  <a href="https://goku039.github.io/FolioDS/">Visit the website</a> &nbsp; · &nbsp;
  <a href="docs/folio/README.md">Screenshots</a> &nbsp; · &nbsp;
  <a href="https://github.com/Goku039/FolioDS/tree/main">Source code</a> &nbsp; · &nbsp;
  <a href="CREDITS.md">Credits</a>
</p>

Remember the clock, the calendar and PictoChat? We missed that little menu. So we built **Folio DS** to bring that feeling back to the **Anbernic RG DS Plus**. Choose your favourite colour, tap a game with the stylus and pick up where you left off.

**Can I download it?** Folio is in private testing on the **RG DS Plus**. There’s no public build yet. You can [watch it in action](https://goku039.github.io/FolioDS/#clips) and [follow development here](https://github.com/Goku039/FolioDS/commits/main/).

And yes, there’s an Easter egg.

<p align="center">
  <img src="docs/folio/home.png" width="32%" alt="Home with the clock, calendar and Continue tile">
  <img src="docs/folio/cart.gif" width="32%" alt="Scrolling to Coral Coast, lifting the cartridge shell and selecting the chips inside">
  <img src="docs/folio/review.png" width="32%" alt="Year in Review with play time for the five most played games">
</p>

## Three pages of Home

Tap the little arrow at the bottom right to turn the page. You can use the stylus or the D-pad and buttons.

| Page | What’s there |
| --- | --- |
| **1 · Home** | Continue your last game, open PictoChat, check for updates or browse Game Library. |
| **2 · Your games** | Sort your games in Play Time, stamp one Cleared in Game Tracker or look back through Play Calendar. There’s also a five-letter word puzzle you can play as often as you like. |
| **3 · A little extra** | Look through Year in Review, play your MP3s in Music, change your menu sounds in Sound Studio or check Achievement Hall. |

Press **Start** on Home to open Settings. The **DS** tab has the clock, birthday and favourite colour. Press **R** for **Folio**, where you’ll find game settings, screens, sound, connections and updates. Highlight an icon and the top screen tells you what it does.

## Wait, you can open the cartridge?

Yep. Press **X** in Game Library. See those two little chips? One’s **SuperDrastic** and the other’s **BananaDS**. Pick whichever works best for that game. The big chip opens the game’s settings on the bottom screen. Just looking? Press **B** to put the lid back on.

Thanks to the [SLOT CFW team](https://github.com/slot-cfw/slot) for inspiring the cartridge opening and chip animations, and for the [insert and eject sounds](CREDITS.md).

**Want all your puzzle games together?** In Game Library, tap **Collections → New collection**, give it a name and pick your games. Open the collection and press **X** to edit it later. A game can belong to several lists and still take up the same space. For a quick favourite, press **Y** in the library.

[See the chips and per-game options up close](docs/folio/README.md#inside-a-cartridge) · [Add your own cartridge artwork](#offline-cartridge-artwork)

## Halfway through two games?

Look for the **Anbernic** logo below the analog stick, just left of Back. Here’s what that button does in a game.

| While you’re playing | What happens |
| --- | --- |
| Tap **Anbernic** | Open the emulator menu |
| Hold **Anbernic** for half a second, then release | Save your spot and open Game Switcher |
| Double-tap **Anbernic** | Go back to the previous game. Only got one? You’ll see Game Switcher |
| **Anbernic + Start** | Save your spot and quit with Quick Resume |

You can also open **Game Switcher** from **Play Time** with **X**. Browse recent games with **Left** and **Right**. Press **Y** for a larger preview or **Select** to see play time. Folio saves your place before switching, so a game may take a moment to reopen.

Changing emulators for the same game? **Save inside the game first.** The two emulators share in-game saves, but each keeps its own save states.

## “Just five more minutes.”

<p align="center">
  <img src="docs/folio/log.gif" width="32%" alt="Opening Play Time and sorting the library by time, play count and recent activity">
  <img src="docs/folio/cleared.png" width="32%" alt="Game Tracker showing a blue Cleared stamp">
  <img src="docs/folio/stats.gif" width="32%" alt="Opening Year in Review and moving from the top five to highlights">
</p>

**Play Time** will tell you how long those five minutes really lasted. Press **A** to sort by time, play count or most recently played.

Forgot the name of that game you tried last Saturday? In **Play Calendar**, use **L** and **R** to browse days you played. Pick a title to go back to its cartridge. You can look at its settings before starting it.

In **Game Tracker**, press **A** to cycle through **Next Up**, **Playing**, **Cleared** and back to unmarked. Press **X** to filter the list. You decide when a game counts as finished.

You don’t have to wait for December. In **Year in Review**, press **X** to switch between a month and a year. See your top five, your busiest day and how much you played compared with the previous period. It all comes from the play history on your handheld.

## Got a few MP3s lying around?

<p align="center">
  <img src="docs/folio/music.png" width="32%" alt="Music with previous, play and next controls on the lower screen">
  <img src="docs/folio/studio.png" width="32%" alt="Sound Studio showing the default startup sound and local files">
  <img src="docs/folio/wayfinder.png" width="32%" alt="Achievement Hall showing example earned, pending and locked awards">
</p>

Drop them into `Folio/Sound Studio/` on TF2 and open **Music**. The bottom screen has Previous, Play/Pause and Next. **Y** switches between playing in order and repeating one track.

**Don’t like the startup and shutdown sounds?** No worries, you can change them! Open **Sound Studio** and choose **Startup**, **Shutdown** or **Background**. Press **Y** to preview, **X** to stop and **A** to apply. Startup and shutdown use short clips. Background music pauses for games and comes back when you return to the menu.

## Offline cartridge artwork

<p align="center">
  <img src="site/screens/scan.png" width="32%" alt="Cartridge scans showing artwork for all five sample games">
  <img src="docs/folio/fronts.gif" width="32%" alt="Scrolling through five illustrated labels on the new matte cartridges">
  <img src="docs/folio/train.png" width="32%" alt="Moon Express with a moonlit train on its label">
</p>

See that little train on Moon Express? That’s one of five labels we made for the [Test 19 gallery](docs/folio/README.md). Folio picked up all five from TF2 with Wi-Fi off.

TF1 is your system card. TF2 is the second card, where you can keep games, artwork and music. Already have pictures of your cartridges? You can use them offline.

1. Put the pictures in `Folio/Cartridge Art/` on TF2. Name each one after the four-character code in the game header, for example `ASCE.jpg`. Use a square or nearly square JPG, JPEG or PNG, up to 4 MiB. A 512 × 512 image works well.
2. Open **Settings → Folio → Display & audio → Cartridge scans** and start the scan with **A**. Leave Wi-Fi off for a local scan.
3. Open Game Library. If you previously chose **Cover** or **Game icon** for a game, select **Auto / scan** to see its cartridge front.

Folio keeps valid scans on TF1, then looks on TF2 for missing fronts. With Wi-Fi on, it can also try GameTDB and LaunchBox for gaps. The counter includes games that already had art. Run another scan when you add games.

**Copying files over Wi-Fi?** Turn on **File sharing** under **Settings → Folio → Connections** with a name and password. Connect over SFTP on port 22. TF2 appears as `/sd2/`. TF2 is protected by default. To copy files to it, open **Device → System → TF2 writes** in Folio settings, press **A** twice and restart. Turn off sharing, restore protection and restart after copying.

## What needs Wi-Fi?

Your play history, collections, word puzzle, local music and saved artwork work offline. **Achievement Hall** needs an initial connection to set up RetroAchievements and cache supported games. Open a game’s list to see earned, locked and pending awards. Offline syncing is experimental. A **Pending** award still needs confirmation from the server.

## How’s testing going?

**Test 19** is our current private build for the RG DS Plus. The [launcher checks](https://github.com/Goku039/FolioDS/actions/runs/53321600659/job/165131407731) compared 296 screen captures at two resolutions and found no differences against the reviewed reference. On the handheld we’re checking updates, artwork after a restart, game switching and sound.

- [Follow the latest checks on main](https://github.com/Goku039/FolioDS/actions/workflows/ci.yml?query=branch%3Amain)
- [How signed updates and rollback work](docs/FOLIO-OTA.md)
- [Save a diagnostic report or log battery readings](docs/FOLIO-DIAGNOSTICS.md)

Wondering where to get Coral Coast? We made it up for the [screenshots](docs/folio/README.md)! The other games, track names and play times are examples too.

## A big thank you

Folio DS started as a fork of [BananaOS](https://github.com/Bananalinux/BananaLinux). Thanks to everyone who built it, made the artwork, translated the menus and put their handhelds through yet another test build.

[Meet the people behind it](CREDITS.md) · [Browse the asset list](docs/folio-assets.csv)
