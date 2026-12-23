## [Unreleased] - Skerb Reader

### Added (Dec 23, build 31)
- Page setup in a book is a small drawer under the page: Type (font, size, darkness), Layout (spacing, margins, alignment) and More for the rest. The check saves, Back drops the changes.
- Seek is a full screen with chapters and a percentage bar. It keeps one bookmark per book that you place, move or remove yourself, and the Return key goes back through your last five jumps. Hold Return for the bookmark.
- Book info shows the book's own description when it has one.
- The File Transfer page can add or replace sleep photos (any photo is cropped to the screen for you) and set the reader's clock from your phone or computer.
- "More dictionaries" in the dictionary list keeps lore dictionaries apart from the everyday ones.
- Books without a cover get the Skerbie cover with their title on it.

### Changed (Dec 23, build 31)
- New start screen: the relic powers on with the Skerbie lettering, and shows progress only while Tools is being prepared. Home uses the powered relic, or a shelf when there are books.
- Menus are dark and book pages are light, each with its own setting under Display.
- Books has no top bar. Back and one Sort key sit at the bottom.
- The pull-down tray has new keys: tap the sun or flame for off and back, hold for full and back. The level in between is remembered.
- Settings is four tiles (Display, Reading, Sleep, System) plus the Updates and SD Card Firmware Update buttons.
- Saved networks are at the top of the Join Wi-Fi list, also when out of range. Tap one to join, hold one to forget it. The Saved Wi-Fi tile is gone.
- Quotes from every book are under Settings > Reading > Saved quotes. In a book, its own quotes stay in the menu.
- The File Transfer page has a dark CRT look.

### Fixed (Dec 23, build 31)
- With several dictionaries on the card and none chosen, the first by name became the default. It is now the Modern one.

### Added (Dec 22, build 30)
- Saved Wi-Fi: a page in Connections that lists the networks the reader remembers. Tap one to join it first from now on, or to forget it.
- The network list has a scan again button and a saved networks button, both sigils without words.

### Changed (Dec 22, build 30)
- The Updates tile in Settings goes straight to the wireless check. It joins a saved network once; if none is around, it shows the list, where scan again tries once more.
- The pull-down tray has one light button: the sun turns the light off, or back on where it was. The separate Light button is gone, and the middle buttons are equal in size.
- Radios off in the tray is a small connection sigil without words, not a big button. A circle with a line through it means radios are off; tap to turn them back on.

### Fixed (Dec 22, build 30)
- The sun button in the tray did nothing when the light was already at full, and the light could come back too dim to see.
- The Dark button in the tray looked the same in both modes. It now shows the mode a tap switches to.

### Changed (Dec 22 build 29)
- Tools sleeps on the dormant relic, shown in shades of gray like the Reader's sleep pictures.

### Added (Dec 22 build 28)
- Pressing the Home key on an unlocked Home pops out six buttons: Books, Quotes, Connections, Updates, Settings and Lock. Press it again to put them away.
- Tools opens on a tile Home with Skerbie art. SD card update and Switch to Reader are always on it.

### Changed (Dec 22 build 28)
- "Hide books" is now Lock Home, and it works on an empty shelf too. Home also starts locked after a wake or restart when the shelf is empty.
- Tools Labs is one screen with Bluetooth and Wi-Fi tabs. It scans when opened, any row opens its details, codes sit behind Technical details, and Back is always at the bottom left.
- Tools has a fixed sleep screen. Pictures in `/sleep-tools` are no longer used.

### Fixed (Dec 22 build 28)
- Radios off in the pull-down tray did nothing. It is now a real switch that is remembered: Wi-Fi stops at once and stays off, and any screen that needs it asks before turning it back on.

### Added (Dec 22 build 27, wireless updates from Tools)
- Tools > Settings has "Check for updates (Wi-Fi)". It opens the update screen for both apps; Not now, Back or "no update" returns to Tools.

### Fixed (Dec 22 build 27)
- The update check still works when GitHub refuses it because too many people share the phone carrier's address: it falls back to a small file published with each release.

### Changed (Dec 21 build 26)
- Wireless updates use the public skerb-reader releases; `github-token.txt` is optional.
- The update confirm is short: build date, Reader and Tools lines, Install or Not now.

### Removed (Dec 21 build 26)
- The one-time What's New popup and the Changelog rows in Settings.

### Added (Dec 21 build 25, wireless updates)
- Check for updates downloads new Reader and Tools builds from the private skerb-reader GitHub releases over Wi-Fi, using a read-only key in `github-token.txt` on the SD card. Shows the build date and release notes before installing.
- Check for updates button on the Join Wi-Fi screen, Settings > System and Settings > Updates.
- CI publishes a full release `v2.0.0.<build>` with `firmware-x4-pro.bin` and `skerb-tools.bin` for each new release-notes revision.

### Changed (Dec 21 build 25, Settings tiles)
- Settings is an 8-tile menu (Display, Reading, Controls, Light, Sleep, Updates, System, About); each tile is its own page without category tabs.
- Settings rows hidden on Dec 19 are back; Home title/author and Home progress toggles now show in Display; Switch to Tools moved to System > Advanced.

### Changed (Dec 21 everything build, Skerbie Art 01)

- Skerbie Art 01 (ChatGPT, approved by George) replaces the stand-in icons: Home tray, in-book panel, pull-down tray, Settings grid, Connections tiles, the Tools crest (light and dark), Preparing eye, error eyes, the SD update altar and one fallback cover.
- Pull-down tray: vertical Brightness and Warmth rails with %, + and - (accelerating hold), sun and flame buttons that jump to full and back, and Light, Dark, Rotate (over a book) and Radios off tiles.
- Settings opens on a Display / Reading / Sleep / System grid with SD Card Firmware Update one tap away.
- Connections is a 2x2 grid: Join Wi-Fi, Hotspot, USB, Calibre.
- Books: Quotes and View in the header; View sorts by title, author or recently added, shows or hides titles and authors under covers, and switches covers/list. The Quotes export never appears as a book or a recent.
- Home: title and author and the progress line are separate Display settings; quiet Conduit circuit traces sit in the side margins.
- Quotes in a book: a tap goes straight to the passage; a hold offers Delete.

### Changed (Dec 21 big build)

- Home: Books, Connections and Settings always show in the tray under the cover; the Home key press does nothing on Home and a hold locks or unlocks the books. The Tools icon is gone: two taps on the sigil's core show a crest, and a tap on the crest opens Tools ("Preparing..." with progress when Tools has to be put back first).
- In-book panel is a 2x3 grid: Page, Seek (chapters, go to a point, Back after a jump), Book Info, Quotes, Books, Home.
- Body text is left-aligned by default, replacing publisher justification; text the book centres or right-aligns keeps its alignment. The reading status bar is off by default.
- Dictionary: new books use the default dictionary (Settings > Reader > Dictionary, first set to Modern); a book whose chosen dictionary is deleted is left unassigned; lookup shows "Dictionary: name" and tapping it switches.
- Wake back to page only applies after an automatic (idle) sleep; a power-button sleep wakes to Home.
- Boot screen is Conduit B+C in light and dark. File Transfer is now Connections (Join Wi-Fi, Hotspot, USB, Calibre); the web page is called Skerbie Manager. About lists what Skerbie Reader is built on. Cover corner brackets are gone from Home.

### Added

- USB Drive shows an Exit USB Drive button while connected (Back and Power also leave); the reader lets go of the computer and returns Home.

### Changed

- Hidden books (Home key hold on Home) now come back only with another Home key hold; taps and buttons are ignored, books start hidden after a boot or wake, and after 5 minutes hidden (Settings > System > Device > Hidden books sleep: 3/5/10/15 min) the reader goes to sleep.

### Removed

- Settings cleanup (Home-key devices): the Home button submenu, next/previous page tap modes, two-finger rotation and swipes, edge gestures, side-button long-press remaps, Orientation, Indexing method, Focus/Guide reading, Ruled lines, SD font size range, sleep cover mode/filter and quick resume are no longer listed. Saved values are kept. Wi-Fi transmit power, Download languages and the file browser options moved to System > Advanced; clock rows show only while a clock is shown.
- Home's icon row and the empty-Home Ward are gone from the resting Home screen.

### Changed

- Skerb Home: the Home key shows or hides an icon row (Library, Get books, Settings, Tools); holding it hides the books behind the full-screen Home sigil until the next tap or button. Empty Home shows the full-screen sigil (light master; dark mode via panel inversion).
- Visible CrossInk names now read Skerbie (device default name, version label, web portal, error messages). Internal folders, protocol strings and the SD image check are unchanged.

- First-open cover handling is gone: a book you have never opened starts at its first spine document, exactly as the EPUB is made. No guide "start reading" jump, no cover-only page probes, no forward skip past cover copies (supersedes the earlier cover entries below).
- The on-page "Back to page | Jump" bar after a jump is gone, and so is the reading panel's Resume button (tapping outside the panel or the Home key closes it).
- Scalable-font boards (X4 Pro) no longer bundle Lexend Deca; Bitter is the only built-in reading family. Saved Lexend Deca selections read in Bitter, and Bitter's font IDs are pinned (scalableFonts/fingerprint.txt) so existing layout caches stay valid. The font pickers list Bitter plus SD fonts. ESP32-C3 builds keep both bitmap families.

### Changed

- The default boot screen is the approved Conduit art (480 x 800, 1-bit, version v420.69.03 drawn in the art), copied straight into the framebuffer in portrait. It replaces the Skerb logo, "Booting" text and version line. Custom boot pictures still come first.
- Jumps save one return spot only: the page before the first jump. Later jumps leave it alone. While it exists the reading panel shows "Back to page" in Resume's old slot; one tap returns there and clears it.
- A book's first open lands on its one real cover page (the page showing the cover Calibre set); the first forward turn then skips extra cover copies and old publisher covers to where reading starts. Books with no page showing that cover start at the reading start, with nothing skipped.
- X4 Pro books: the middle third of the page ignores taps, swipe up does nothing (the Home key opens the reading panel), and a left-edge swipe is an ordinary back page turn instead of Back.
- Devices with a Home key no longer have a swipe-up Home shortcut or the swipe-up drawer on Home. Home's icon row gains a plus for Get books, which opens File Transfer.
- File Transfer shows only Join a Network, Calibre Wireless, Create Hotspot and USB Drive; OPDS, the sync-server rows and the reader-to-reader rows are hidden.

### Added

- Empty Home shows the approved offset Ward sigil (WardHome-Offset, 192 x 240) in place of the earlier Ward.
- X4 Pro: holding both page buttons while the device starts opens the SD firmware recovery picker, alongside Down at wake.

- X4 Pro books: swipe up opens the reading panel and a middle tap turns the page forward (the middle tap used to open the panel). Outside a book swipe up still goes Home; the Home key goes Home everywhere.
- Jump gains a Notes button when the book has a back-of-book Notes chapter. It opens Notes and finds the first note for the Book you are in (for example 4.x while in Book 4), laying the chapter out ahead as needed.
- Every Jump (Notes, chapter, percent) remembers where it started. While any return point is saved, a bar in the status bar row shows "Back to page" (returns one jump at a time, page turns in between are fine) and "Jump" (opens Jump again).
- The reader menu no longer offers a Footnotes row on a Contents page, whose chapter links are not footnotes.

- X4 Pro: while idle, the next text page's black-and-white frame is drawn into a 48 KB PSRAM buffer; a forward turn onto it copies that frame instead of composing it. Picture pages, chapter ends, back turns and stale frames (older than 2 minutes, or after any other redraw) use the normal path. The timing log adds pre-drawn turns and heap/PSRAM free at book close.
- Starting a book you have never opened skips the book's own cover-only pages, since the Skerb cover page already showed the cover.
- A book whose cover you changed in Calibre no longer opens on the publisher's old cover: a picture-only page at the very start of the book, or right after its cover page, is skipped on first open too.
- Unsized pictures that already fill a large part of the page (charts, maps, plates) grow to fit the page instead of staying at their small native size.
- With hyphenation on, paragraphs use balanced whole-paragraph line breaks and only hyphenate a word when a line would otherwise be left loose (at most two hyphenated lines in a row). Books lay out again once.
- Each closed book appends its page-render and open times (with a slowest-5% figure) to /.crosspoint/skerb-timing.txt on the SD card, so the file stays out of the Library. Only pages that reach the screen are counted.
- First open also skips picture-only pages in the first three spine documents (old publisher covers after a Calibre cover change) and covers whose picture is embedded inline. A different-named picture only counts as the cover when its ZIP CRC and size both match.
- Balanced line breaking plans all loose lines of a pass at once, so long paragraphs need at most a few re-solves.

### Fixed

- Splitting a word for hyphenation no longer inserts two empty ruby slots, which shifted ruby annotations after the split by one word.

- Skerb Style v1 (test): Skerb Rune interface font, Skerb pixel icons and Ward, diamond markers and progress, riveted cover corners on Home, Home shows only the cover and its progress line (test b: title, author and chapter removed), underlined Settings tabs, thin dividers. Reading area unchanged.

- On X4 Pro, a quick tap on the left or right third of a book page turns the page again, and a quick tap in the middle opens the reading panel. Word lookup is hold-only everywhere: hold a word for half a second to define it; a hold never turns the page.
- The swipe-down light panel no longer leaves an empty row on Home and in the Library.
- The Wi-Fi page refreshes free SD space after book uploads and before staging firmware.

- Settings > System > Release Notes is now Changelog: a short per-build log with a "Test these first" list on top. It pops up once after an update that changes it.

- The light panel (swipe down) shows symbols instead of words: a bulb turns the light on and off, a flame switches warm and cool light, and a sun or moon switches dark mode. The icons now stand upright with no button outline, and each one changes look with its state: filled bulb or struck-out bulb, flame or snowflake, moon or sun.
- Rotate is gone. A sideways screen saved by an older build is reset to portrait once, and the two-finger rotate gesture is off. Each book's own settings are kept.
- No hidden key-at-wake shortcut to Tools any more: holding side Down while waking opens the SD firmware picker. Switch apps from the menu.
- The Wi-Fi transfer page puts Send books first (three short steps, into the Books folder), shows only the version and free SD space, and folds the firmware update into its own section.
- The PC cover tool (scripts/skerb/make_reader_covers.py) fits the whole cover on the cover page instead of cropping it, while small Library tiles fill their slot so the grid stays even. Older pictures are remade once without touching reading progress.

- On X4 Pro, turn pages with horizontal swipes or the physical page buttons. Tap an EPUB word to look it up.
- Hold Home or swipe down in an EPUB to open the reading panel. Clips is beside Jump, and both light sliders have fine adjustment buttons.
- The reading panel shows active radio icons. Use Settings > System to switch to Tools and the physical sleep shortcut to sleep.

### Fixed

- Skerb Rune lowercase a no longer looks like a filled blob.

- Library tiles show the whole cover instead of cutting off the top and bottom; the frame fits each cover.

- Old Library tiles are now remade once so every tile fills its slot evenly (the earlier fix touched a picture the Library does not show).

- Home with no current book: the Library and Settings icons now open.

- The reader now makes its own covers the same way as the PC tool: Library tiles fill their slot and Home and the cover page show the whole cover, so books sent over Wi-Fi or Calibre look right without a PC step. Old cropped big covers and uneven Library tiles from the first PC tool are remade once automatically.

- File Transfer's Change network list now scans for nearby networks instead of showing only Add hidden network: the reader stops the current connection attempt first and retries the scan if the radio is still busy.

### Added

- File Transfer: a Change network button while the reader auto-connects to the last Wi-Fi and on the connected screen, so you can pick another network without leaving.

- Wi-Fi page: Sleep pictures upload that saves into the folder the sleep screen reads (/.sleep or /sleep, created if missing). Files now lists the hidden /.sleep folder so pictures can be deleted over Wi-Fi.

- Notes: a notepad on the reader. Open it from the Library or Home menu, or the sheet you get by swiping up in a book. Notes are plain text files in /notes on the card. New note and Add type with the on-screen keyboard; hold a note to delete it.
- Warmth bar in the pull-down, under the light bar, when the light can change color.

- Jump: the book's chapters (tap one to go there) and a bar to scrub to any point, then Go.
- Swipe up in a book opens a small sheet with the cover and Home, Library, Notes and Settings.
- Switch to Tools (Settings > System) restarts into the X4 Pro Tools app when it is installed in the second slot.
- After an SD firmware update, the reader puts Tools back from /firmware/tools.bin (or /tools.bin) on the card.
- Get books on the Home menu opens Calibre Wireless. USB Drive is in Settings.
- Your place in a book is kept when the file is renamed, moved or deleted and put back: books are recognized by their contents. Deleting a book on the reader keeps its place too; Reset Progress is the way to clear it.
- Home shows the book you are reading as one big cover; tap it to read. Under it, a bar shows how far in you are. Two icons at the bottom open the Library and Settings. Swipe left or right for your other recent books, and past the last one into the Library.
- The cover page is just the cover, full screen. Swipe left or tap to read (it picks up where you left off), swipe right or press Back to go back, hold for a menu with Reset Progress.
- Holding a cover, on Home, in the Library or on the cover page, opens a short menu: Reset Progress, Pin to Home (or Unpin), and Remove from Home.
- The Home key works like a phone's: press it to go Home from anywhere (on Home it jumps back to your current book), hold it for the menu.
- Screenshots go into their own /screenshots folder. Screenshots in the Home menu lists them; open one to look at it and swipe through, hold for Delete.
- Library covers on a touch screen show no selected first book and no title line above them.
- Dictionaries work as soon as they are on the SD card, and a word hold of half a second looks it up.
- Each book uses the dictionary of its era by itself, from its publication year (Johnson 1755, Webster 1828, Webster 1913, or modern). The book's dictionary setting is now "Auto (by year)" instead of "Use Global"; picking a dictionary by hand for a book sticks, and picking Auto again goes back to the era pick. It is checked on every open, so a corrected year or a new dictionary takes effect.
- Tap an empty spot on the Library covers to flip a page; a tap on a cover always opens it.
- A-Z in the Library header opens a letter grid to jump straight to a letter.

### Changed

- Progress shows as a bar with its percentage on Home, the cover page and the cockpit.
- Home key: a press or a double tap goes Home at once, from anywhere; hold for the menu. On Home's first page it flashes "Home" so you can tell it was seen. (A double tap used to toggle the light, which made the key look dead.)
- The Home menu uses the Skerb look and no longer lists Clippings (they live with their book, under Jump > Marks).
- The reading menu no longer offers the QR page or reading pace.
- The Library uses the same gestures as everywhere else: swipe from the bottom edge goes Home, from the top edge opens the quick panel; other swipes flip pages.
- Library covers come up fast: a never-opened book reads only its cover, and the next page is made while you look at the current one.
- Sleep always shows a picture from the sleep folder (pin one as favorite to keep just that one).
- Going to sleep is faster, and plain image sleep screens skip the "Entering sleep" popup.
- A book moves to the front of your recent books only after you turn a few pages in it.
- Library title sort skips a leading The, A or An.
- One look: the Skerb theme is always on. Settings from earlier builds get the Skerb defaults once.
- Back goes one step: a book opened from the Library returns to the Library, and from Home returns Home.

### Removed

- Reading stats: no stats screens, Stats icon, time or time-of-day tracking. Only how far you are in each book is kept.
- Settings no longer list Reading Stats, Sync Server, OPDS or Plugins; File Transfer on Home is replaced by Get books. The nearby reader-to-reader code stays in for later.
- The quote sleep screen maker (Make Sleep Screen on clippings) and the sleep queue code.
- Screenshots no longer go into the sleep folder.

## [v2.0.0] - 2026-11-24

### Added

- Support BOOX Picco and EEGO Reader A4 with touch, frontlight controls, and USB Drive support. Picco also supports its slide switch and tilt page turns.
- Connect a reader to a computer running a compatible version of Inky to sync reading progress over USB. Reading stats and clippings can also sync using the computer’s internet connection.
- Sync a selected EPUB’s progress or XTC’s reading stats from Library or File Browser. Sync Books under File Transfer covers the entire SD card. Both folder and whole-card sync include XTC stats, and compatible servers batch folder requests.
- Use `Sync Reading Stats` or `Sync Clippings` to sync those independently of reading progress. After the initial catch-up, stats uploads send only changed books. Clippings sync both ways across local EPUBs.
- Configure the sync server type and custom authentication headers. Compatible servers can receive ISBN, ASIN, and series metadata when sharing is enabled.
- Track active reading time by local day and see today’s total and a 7-day average under This Device. CrossPoint Sync can combine daily reading and streaks from multiple devices while keeping local totals separate.
- Browse OPDS 2 JSON catalogs, groups, facets, descriptions, and indirect EPUB links alongside Atom feeds. OAuth and LCP fulfillment are outside the supported subset (CrossPoint #3629).
- Preview scrollable OPDS book descriptions before downloading and discover searches through linked OpenSearch descriptions. Search can use Basic authentication when requested, with credentials withheld from the initial request.
- Set each OPDS server’s download folder and optionally use its filenames to match reading progress across devices. Downloads fall back to the chosen filename format when the option is off or the server supplies an unsafe or missing name.
- Enable SD card plugins in `Settings > System` and open Plugins from Home. Plugins support browser interfaces, on-device catalogs, sign-in, and download folders. The optional Plugin Hub discovers, installs, and updates compatible plugins. Hold Confirm or long-press an installed plugin to open its uninstall prompt (CrossPoint #4100).
- Install and edit interface language packs from SD. Missing strings fall back to English. Browser editors and release downloads use a versioned English template and compatibility catalog.
- Download Azerbaijani, Bosnian, Bulgarian, Indonesian, Norwegian Bokmål, and Persian for the interface. Only English is built in.
- Install, update, or remove EPUB hyphenation packs. English is built in, and affected book layouts rebuild after a pack changes.
- On your first upgrade to v2.0.0, What’s New explains how to install interface languages and hyphenation packs. It also shows where to enable SD card plugins and sync reading stats and clippings with CrossPoint Sync. Reopen the screen from `Settings > System > Release Notes`.
- On ESP32-S3 readers, install static OpenType fonts from SD or the web uploader, including CFF fonts with .otf or .ttf extensions. EPUBs can also use embedded publisher fonts, including Adobe-obfuscated fonts, through `Off`, `Ignore Body Font`, and `All Text` modes. Variable fonts and collections remain unsupported (CrossPoint #3646, #3717).
- Render EPUB drop caps, borders, shading, fieldsets that span pages, preserved whitespace, and more CSS selectors. Scalable fonts support mixed sizes within a line, and X3/X4 scale their loaded bitmap fonts for larger publisher text (CrossPoint #3891).
- Choose grayscale or black-and-white EPUB images independently of text smoothing, globally or per book. EPUBs also display non-interlaced GIFs, using the first frame of an animation. The web uploader can keep embedded fonts when optimizing an EPUB.
- Choose Normal, Dark, or Darker text with smooth edges and add ruled lines in three shades to EPUB and plain-text books. EEGO has a two-tone text option.
- Adjust word spacing from −4 to +4 and character spacing from −5 to +5, with live previews in Reader settings and the in-book Font menu. When `All Text` is set for Publisher Fonts, the font name is displayed as the reader Font Family.
- Drag EPUB text selection handles on touch devices and use the floating Look Up and Clip toolbar.
- StarDict dictionaries can be read directly from compressed files with a matching uncompressed index, including alternate spellings and long definitions.
- Open chapter selection from a shortcut, Quick Action, or touch gesture in EPUB and XTC. See the current chapter in the button reader menu and X4 Pro drawer, jump to a percentage in XTC/XTCH, and quickly see finished EPUBs and XTCs by their checkmarked icons in the File Browser.
- Set text size and choose Icon + %, Icon Only, or % Only for each status bar. Hide either reader bar while keeping its slots, or center its items in one row with a separator. Chapter Progress Percentage is available for either bar on-device and in web settings.
- Calibrate screen edges in `Settings > Display > Screen Calibration` to keep content clear of the bezel. Calibration stays with the device when changing SD cards.
- Use Home/Reader shortcuts on touch devices, assign separate long-press actions to the front Left and Right buttons, and assign Rotate Page 180° to more buttons and chords. Existing shared long-press assignments carry over.
- Option to toggle menu navigation to the old legacy mode vs. the new directional mode.
- On supported devices, adjust Tilt Sensitivity or use either tilt direction to advance one page.
- Swipe left on File Browser, Library, or bookmark rows to reveal Delete. The reader asks before removing an item (adapted from CrossPoint #3712).
- Use a UI Fallback Font for missing menu and dialog characters, independently of the reading font.
- Layer a transparent sleep image over the current book cover with Cover Overlay (CrossPoint #3770).
- See hardware, display, firmware, FreeInk SDK revision, storage, and memory details in About. Export local support JSON with selected diagnostics and preferences. Optional EPUB overrides are anonymized, and identifiers, credentials, and reading history are excluded.
- Choose whether holding a word opens its definition, saves a clipping, or shows the action toolbar. Dictionary lookup tries other installed dictionaries when the selected one has no match (#966).

### Changed

- `Settings > System > KOReader Sync` is now `Sync Server`. Reading Stats and Clippings are opt-in under `What to Sync` and require server support.
- English is the only built-in interface language. Download other languages through Language settings. On PSRAM-equipped devices with small factory data partitions, including X4 Pro, language and hyphenation packs can use an SD cache without repartitioning.
- Battery display is now set per status bar and carries over the old Hide Battery % preference.
- Page buttons act on press when they have no long-press action. The reader’s long-press threshold is now 600 ms (down from 700 ms).
- Home appears with fewer refreshes after wake, closing a book, or leaving a menu. Cover grids use less temporary memory and refresh once after missing covers are prepared. Home, Library, and sleep screens avoid unnecessary reading-progress cache writes (adapted from CrossPoint #3848).
- Large EPUBs index, open, and resume faster through fewer SD reads, larger writes, quicker stylesheet and font preparation, and smaller chapter-cache directories. CJK books benefit from faster SD-font preparation. Percentage jumps skip preceding-chapter scans, and S3 defaults to Incremental indexing while honoring saved choices.
- EPUB layout reuses CSS and font data and uses less temporary memory for parsing, line breaks, and chapter anchors. X3/X4 read fewer glyphs from SD, S3 can prepare upcoming text while idle, and TXT indexing releases its scratch memory when done (CrossPoint #3948, #4040, #4118, #4126).
- Decode monochrome covers, boot images, and sleep images faster. Lyra Carousel can reuse one cover decode for both background thumbnails. EPUB pages without text skip text smoothing, and display-sized optimized images skip a redundant copy. PSRAM devices can decode JPEGs and PNGs without temporary SD extraction when memory permits.
- Save EPUB progress with fewer SD writes. Periodic reading-stat checkpoints run after five minutes of active reading and wait for a one-second pause after page input and rendering. Session-end, sleep, and restart saves still run.
- Move OPDS Browser into File Transfer. Refresh Calibre upload progress every four seconds and reserve two WebSocket connections for File Transfer.
- Use clearer web dialogs, dropdowns, and upload feedback. Plugin files skip redundant transfers through ETags, and plugin automation waits until a job starts to allocate job storage (CrossPoint #3984, #4090, #4193, adapted from CrossPoint #4085 and #4288).
- Make dictionary lookups quicker, move definition pagination to the bottom right, and add a close button on touch devices. Use side-by-side number pads in landscape and consistent labels for covers, time sync, shortcuts, and loading.
- Reduce font lookup and kerning memory use and validate TTFs faster. Tuned firmware builds omit unused Arduino, Bluetooth, and Zigbee components (adapted from serialx and CrossPoint #3831, #3838, #3857).
- Reopen EPUBs with many chapters faster by reading cached chapter offsets together.

### Fixed

- Fix an occasional reboot when putting an X3 or X4 to sleep with plugins enabled (#973).
- Index EPUBs faster when many table-of-contents entries point to the same chapter file or chapter files are stored out of reading order.
- Credit EPUB and XTC reading to the correct local day across midnight. Preserve live stats if a save fails, retry updates after SD errors, and finish pending saves before sleep, reader restart, or USB Drive handoff.
- Preserve unreadable stats and offer to restore them from a verified backup. Keep daily, manual, and clockless backups separate and prune numbered backups in the correct order beyond 999.
- Sync EPUB positions more accurately in bare body text, nested markup, deep chapters, and the first chapter. Use the configured Document Matching method and each book’s render-mode cache, accept percentage-only positions, and skip uploads when a position cannot be mapped. Return to the original Library or File Browser view after context-menu sync (CrossPoint #3923 and #4472, CrossInk #853).
- Keep highlights tied to the original EPUB passage after changing font, spacing, orientation, or layout, including tight line spacing. Sync stable source positions, upgrade verifiable older clippings, and preserve nearby text and ruled lines (#893, #931).
- Preserve words split across styles at high character spacing and keep authored hyphens in partial EPUB clippings (#968).
- Use less temporary memory when assembling EPUB clippings, with no change to saved text.
- Preserve clippings and bookmarks across failed loads and interrupted rewrites. Open long bookmark lists with less memory and recover missing book titles and authors after moving EPUBs to Read (#892, #945).
- Keep publisher CSS working in low memory. Preserve spacing in long paragraphs, center chapter ornaments and image-only paragraphs as intended, align grouped headings and subtitles, and honor hidden section breaks (CrossPoint #3875 and #4032, CrossInk #856 and #940).
- Fix EPUB drop caps with nested spans or mixed-case selectors and keep words intact as text returns to full width. Honor body text size, align fallback glyphs, and draw image-backed dividers (adapted from CrossPoint #4173, and CrossInk #962).
- Keep words intact across EPUB text chunks and nested quotes or headings, with the latter adapted from yassine-cc (CrossInk #844 and #886). Wrap at dashes without splitting dash runs (adapted from Phạm Bình An, CrossPoint #3883) and render thin, hair, and other Unicode spaces without missing-character boxes.
- Match TrueType, OpenType, and SD-font measurements to the drawn text and preserve CrossPoint’s normal word spacing on import. Honor more publisher heading sizes within the SD-font memory budget and avoid repeated reads when indexing mixed-size text. Affected EPUB layouts rebuild automatically (CrossPoint #3985 and #4431, the latter adapted from gkaindl, and CrossInk #952 and #954).
- Keep the selected SD font after temporary load failures, retry font downloads by touch or button, and report incomplete lists. Damaged glyphs display as blanks with a reinstall warning. Builds without a custom font host download from GitHub Releases (CrossPoint #4091 and #4101, CrossInk #855).
- Include more currency and letterlike symbols, the minus sign, and combining accents in generated Latin-ext SD fonts (Stefan VanBuren, CrossPoint #3801, and CrossPoint #4358).
- Prevent page-turn crashes while EPUB chapters load or at the end of a book. Open EPUB Contents at the current subchapter, resolve links to chapters with duplicate filenames, and keep protected EPUBs readable after moving or renaming (adapted from CrossPoint #3946, #4472).
- Keep EPUB images detailed in Dark Mode and on redraw. Preserve pale artwork, inline PNGs, and text edges on illustrated pages, and use portrait dimensions in the web uploader. Retry image sizing with a lower-memory fallback, discard failed image cache writes, and regenerate affected progressive JPEG covers (YACP 4bfcfb4, CrossPoint #3918, and CrossInk #907).
- Fit and crop custom sleep BMPs correctly, including small images on X3, and preserve detail when scaling large sleep and boot images. The sleep shuffle picks up new files after SD or USB copies and cycles through the entire set without immediate repeats, including across sleep and restart (adapted from CrossPoint #4185 for CrossInk #925).
- Preserve Dark Mode in Page Overlay sleep and suppress the extra shortcut it could trigger. Clear retained sleep images when X3 wakes without a Quick Resume frame, limit Sunlight Fading Fix to supported X3/X4 panels, and fall back to a full refresh on SSD2677 Sticky displays when previous-frame memory is unavailable.
- Avoid an X4 Pro startup crash after KOReader sync and stabilize X4 battery readings across page turns (#904, #938).
- Restore bottom-edge Home swipes outside books, allow page-turn taps near reader screen edges, and carry a touch selection onto the next page when a held finger drifts slightly. Add a touch Select button to the Nearby File Transfer folder picker (#850).
- Recognize French contractions and distinguish dictionary words or alternate spellings that share long prefixes. Honor page-turn power shortcuts in definitions and keep book text clear of button hints.
- Keep reader previews usable in landscape and on touch devices, measure top margins from the header, and keep settings clear of the version footer.
- Show Sleeping and slow-open Loading feedback, keep the reader awake for slow OPDS download results, and prevent redraw races during Calibre naming, OPDS navigation, and settings popups.
- Keep device and web settings in sync for Cover Grid availability and show complete web shortcut lists. Confirm Reset TTF Defaults and report save failures. Ask before setting a sleep cover from the image viewer and show complete translated prompts (CrossPoint #3994, #4097).
- Keep system resource folders out of Library regardless of name casing while retaining ordinary TXT and Markdown books.
- Make large and interrupted book, font, and WebDAV transfers more reliable. Resume or restart safely, use less memory during HTTPS and OPDS downloads, and restore the X3/X4 catalog position after completion or cancellation. OPDS releases partial catalogs on errors and explains authentication, cross-origin, server, and connection failures (adapted from FreeInk SDK #154 and #155 via CrossPoint #4167, and CrossPoint #3872).
- Connect to TLS 1.3 servers using SHA-384 certificate signatures.
- Keep File Transfer responsive when uploads or browser requests stall or fail. Remove incomplete uploads, preserve files after failed WebDAV replacements, report failed copies and web settings saves, and route captive-portal probes without intercepting WebDAV writes (CrossPoint #4472).
- Keep web dialogs open when a selection drag ends outside them, keep font notifications visible while scrolling, and normalize accented filenames on upload and duplicate checks (adapted from CrossPoint #3931, #3961, #3984).
- Retry saved Wi-Fi after scanning, and show clear Forget and Cancel choices on button devices.
- Keep multibyte network names and masked password previews intact (CrossPoint #4079, #4106).
- Keep Nearby and firmware transfers responsive during storage checks and let USB waits yield to other tasks. Preserve serial screenshots and pre-crash logs, including after low-power USB interruptions (CrossPoint #3737).
- Hide tilt controls when the sensor cannot support page turning or fails its startup check, while keeping saved preferences (CrossPoint 8fc2b66 and #4078).
- Make EPUB highlight handles easier to grab and keep them following your finger across lines during e-ink refreshes, including when you lift to look up or clip the selection.
- Reduce repeated SD card reads when indexing EPUBs with ruled lines and a custom reader font.
- Dither EPUB illustrations only after resizing, with separate output for Gray and B&W (including Night Mode).
- Readest and other plugins can send several queued reading sessions on one sleep instead of one per sleep.
- Preserve existing books, fonts, settings, and reading positions when SD saves or transfers are interrupted. Keep USB Drive mounted while the computer sleeps and finish pending writes before ejecting.
- Explain SD card startup errors and show how to reconnect the card or check its filesystem.
- Make reading progress sync more reliable on large SD libraries. Reuse saved book paths to avoid repeatedly scanning the card.
- Keep large EPUB drop caps sharp by drawing them at their intended size.
- Show the Back button hint while viewing EPUB footnotes on button-only readers.
- Releasing Power after starting Picco no longer selects a menu item on the first screen.

## [v1.6.1] - 2026-10-03

### Added

- Assign a physical-button-only Home/Reader shortcut that returns from nested reader menus directly to the open book, and otherwise returns Home.
- Turn reading stats tracking on or off for the whole device or individual EPUB and XTC books, while keeping saved history and Time Left estimates.
- Assign separate short-press and long-press actions to the Left/Up and Right/Down side buttons; existing side-button layouts migrate to matching individual actions.
- Assign a side-button shortcut to flip the reading screen 180°, alongside clockwise and counterclockwise turns.
- TTF font support on ESP32-S3 devices. Whole-point sizes from 8pt to 22pt will be automatically available.
- Library replaces Recent Books with a searchable book list, and adds various book metadata sort options.
- Assign Library to power, long-press, button-chord, Home-button, or Quick Actions shortcuts to open the book list directly.
- Customize the top and bottom reader status bars separately, including item positions and progress bars, in EPUB, TXT, and XTC books. Each bar can be previewed where it appears while reading.
- Assign actions to upward and downward slides along either screen edge on touch devices.
- View a selected book's reading stats from its Library or File Browser action menu.
- Reset a book's reader settings from the in-reader Settings tab.
- View chapter pages and book progress in the X4 Pro frontlight drawer while reading.
- Add a Cover Grid Home theme on devices with PSRAM, showing the current book and six recently opened books.
- Show small EPUB images within the surrounding text line instead of separating them from the paragraph.
- Sort web portal files by name or size, browse folder images from the preview, and control file dialogs with Enter and Escape.
- OPDS catalogs show category book counts and clearer folder names.
- EPUB headings and whole text blocks can use different font sizes with built-in scalable fonts and TTF fonts on ESP32-S3 devices.
- Add a Display toggle to swap Library and File Browser on the Minimal and Dashboard home screens.
- Choose Clock, Date, Battery, or Empty for the left, center, and right of the Display status bar; dates are also available in reader status bars and follow the selected date format.

### Changed

- Set Power short-press and long-press to Sleep, Wake, or Sleep/Wake separately; holding Power can always wake the device. Chord shortcuts and the home button can also now sleep the device.
- Brightness and warmth gestures now respond while you drag, with longer swipes allowing finer one-point adjustments.
- Text drawing resolves clipping and screen rotation once per glyph, reducing work when painting menus and book pages.
- Library reuses its index on return visits and after waking from sleep, and refreshes after file changes instead of scanning the card every time.
- Home reads saved EPUB progress and chapter metadata without opening or indexing the book, and stops saved-item checks after the first file.
- Optional EPUB background work yields immediately when rendering is busy, keeping input polling responsive.
- SD-card fonts share identical character lookup tables across styles, reducing memory use and repeated card reads.
- EPUB reader menus now share five tabs across devices. X3, X4, and X4 Classic gain live font and margin previews, Reading Stats, and in-book transfer options.
- The on-screen keyboard now uses wider outlined keys with clearer spacing on touch and button devices.
- Long status titles shorten faster when they do not fit the screen.
- Leaving an EPUB or TXT reader releases rebuildable font buffers for other screens.
- Global reader spacing and margin controls now show a live text preview on touch and button devices; the font preview also includes the Latin sample text.
- Font previews now separate the sample text from the font name with a horizontal line.
- Menu buttons now follow the device layout: Left/Right switch tabs and Up/Down select rows in reader menus and global settings.
- The KOReader Sync progress choice now shows remote and local progress as clear cards with large percentages, progress bars, and an "Ahead" marker on the further position.
- Saving unchanged reading statistics and session state avoids unnecessary SD card writes.
- Large secure downloads reuse their receive buffer to reduce repeated allocations.
- The web portal uses less firmware space when the pinned esbuild minifier is available.
- Built-in fonts use less firmware space while preserving their supported characters, ligatures, kerning, and rendered appearance.
- SD-card reads keep filesystem metadata cached separately from book and font data to reduce repeated card access.
- Repeated EPUB progress saves avoid rewriting identical positions and Home percentages.
- Restoring a position in a long EPUB chapter reads its page lookup table in small batches.
- Library searches skip reading completion history for books that do not match the search.
- Library scans count the books found so far and can be cancelled with Back or a tap, keeping the previous Library. A card with more books than the Library can hold now says so instead of reporting a generic failure.
- Library keeps book metadata as each EPUB is read, so a cancelled or interrupted scan resumes where it stopped instead of starting over.

### Fixed

- Touch keyboards keep up with faster typing by polling during screen updates and avoiding extra key-highlight redraws.
- File Transfer choices no longer appear preselected when opened on a touch device.
- EPUB paragraphs now inherit first-line indentation from HTML and body styles while retaining paragraph-level overrides.
- Saved clipping lists now show a scrollbar when more clippings are available below the visible rows.
- EPUB Safe Mode no longer pins inherited fonts and page layout as personal book settings.
- The X4 Pro Home button now steps back through dictionary lookup, chapter selection, and nested settings instead of jumping to Home.
- OPDS downloads now use the first listed author for filename templates when a catalog also lists translators or other contributors.
- Retain the CSS spacing supplied by empty inline spans.
- Improve stability when connecting to Wi-Fi for update checks and KOReader authentication on X4 Pro.
- Crash reports now identify the primary CPU core, show task names when available, preserve both cores' backtraces, and include the firmware ELF hash needed to decode them.
- Release clipping index memory after closing a book or clearing its clippings.
- Keep clipped text, exported excerpts, and chapter titles on complete characters when shortened.
- Keep clipping-selection button hints from covering book text.
- Changing a reader font with incremental indexing now returns after the current reading position is ready, instead of waiting for the whole chapter to be re-indexed.
- Release builds use the pinned PlatformIO core during nested ESP-IDF configuration.
- Adding the sleep moon to the last screen no longer flashes white in night mode.
- Waking the reader skips the intermediate loading icon refresh.
- Screenshot folder names keep complete non-English characters when shortened.
- Longer power-on instructions wrap on the finished update screen.
- Sticky now records periodic heap and PSRAM statistics over its ROM logging path.
- RTL EPUBs use reading-order swipe and tap directions.
- Korean text keeps natural syllable spacing when justified and wraps by word.
- Footnote choices can be selected directly on the reading page, with a list fallback for links without a visible target.
- Changing global font or page layout settings from the pull-down panel on touch devices now updates the open book when it inherits those settings.
- KOReader authentication now rejects unexpectedly large server responses to avoid crashes.
- EPUBs rewritten with alternate XML namespace prefixes now open normally instead of jumping straight to End of Book.
- Global font previews load all letters and punctuation in the Latin sample instead of showing missing-character diamonds.
- Touch keyboard key hit-testing no longer waits for a screen refresh on devices with TTF support.
- Touch keyboards show consistent brief key feedback while keeping fast typing responsive.
- Server connection errors during manual stats uploads no longer appear as Wi-Fi failures.
- Folder progress sync follows the global Smart or Ask setting and rebuilds missing book metadata instead of silently skipping saved progress.
- Skip a failed book during folder sync and continue with the remaining books, with failed books counted in the summary.
- Carousel Home screen reuses cached cover artwork after reading and prepares other positions only when viewed, while keeping progress, reading time, and menu choices current.
- Sleep entry skips unnecessary pauses. PSRAM devices show independent sleep screens before saving reader progress, and Direct grayscale images skip an unused decode.
- Renaming books in the web portal preserves reading progress, stats, bookmarks, clippings, reader settings, and cached content.
- Side-button Orientation Aware, optional keyboard layouts, and the XTC reader's touchscreen and reading stats settings now show toggle switches instead of Yes/No or On/Off labels.
- In-book setting choices now open with the current value highlighted and visible, including fonts and font sizes.
- Changing the Home theme or UI scale through the frontlight drawer no longer leaves overlapping covers or stale controls.
- Fix filename-based KOReader sync failing at split-chapter boundaries in optimized EPUBs that already contain sync mapping data.
- Quick Resume wakes without a full-screen clearing flash when the saved page can be restored.
- Discard stale SD-card cache contents after a failed read to prevent incorrect reads or later writes.
- Back and Home can cancel an active HTTP book or font upload and remove its incomplete file.
- BMP images with extended headers now use the correct palette colors, and incomplete palettes are rejected.
- Touch gestures remain responsive while File Transfer is serving requests.
- Closing a settings submenu restores its row and scroll position.
- The image viewer redraws correctly after menus and the frontlight panel close.
- Previous-page and chapter shortcuts do nothing when already at the beginning of an EPUB or XTC book.
- Reader shortcuts and the frontlight panel save the current reading position before flows that can restart the device.
- Short upscaled images are cached after decoding instead of being repeatedly decoded on refresh.
- OPDS asks before replacing books, validates completed downloads, checks available space, and preserves the old book if a transfer or replacement fails.
- Holding Power to wake from sleep no longer also opens Quick Actions or runs a reader shortcut.
- Recently opened Library books appear without waiting for a full scan, and books with saved history remain in the recent list.
- USB Drive restarts preserve the frontlight state.
- German date-setting labels are translated.
- EPUB metadata indexing uses bounded scratch memory for books with very large chapter counts.
- OPDS pagination returns to the parent catalog correctly, and rename dialogs keep file extensions outside the initial selection.
- Correct X3 battery capacity calibration when the fuel gauge still uses its factory default or an oversized learned capacity.
- Reopen EPUBs on the last page read after following in-book links, and retain the three most recent Back destinations across closing, sleep, and KOReader sync. Transient footnote previews still return to their immediate reading page.
- On X4 Pro and Sticky, Library indexes up to 32,767 books instead of failing on cards with more than 4,096.
- On X3 and X4, Library also indexes up to 32,767 books. Sorting uses the SD card once a library outgrows a fixed memory buffer, so a large library uses no more memory than a small one.
- Keep EPUB text visible after changing TTF rendering options through the frontlight drawer settings.
- Preserve reading time already accumulated when turning off EPUB or XTC reading stats.
- Editing reading stats dates from the frontlight drawer or the XTC reader menu no longer counts the current session's reading time twice, and closing the drawer keeps this session's page turns and reading pace.
- EPUB text re-lays out after changing TTF rendering options from the frontlight drawer even when leaving with the Home/Reader shortcut.
- Support the second X4 Classic display panel variant.
- The frontlight drawer stays within the screen at large UI scales.
- Nested EPUB paragraphs and blocks keep inherited bold and italic styles.
- Sync Progress from the File Browser shows one loading notice and returns to the same folder and selection.
- Keep saved clock and date status-bar positions when the clock is temporarily unavailable at startup.
- Stay in Settings if there is not enough memory to open TTF Rendering.
- Translate month names in Library date headings and device dates.

### Security

- OPDS and download logs hide URL tokens, fragments, and embedded credentials.

## [v1.6.0] - 2026-09-21

### Added

- EPUBs with stable page numbers can jump directly to a specific stable page from the reader menu.
- Hidden folders can be created using the web file manager now when prefixed with a dot.
- Choose whole numbers, one decimal, or two decimals for the book progress percentage in status bar settings.
- Two-finger Screen Rotation can be turned off in Settings > Controls > Taps & Gestures on multi-touch devices.
- Go to % and Go to Stable Page use a numeric keypad for typing an exact destination, including decimal percentages. Touch devices use the keypad exclusively; button-only devices keep the slider by default and hold Confirm/Select to switch to the keypad.
- Files can be renamed from the File Browser action menu while keeping reading progress, bookmarks, clippings, and recent-book entries linked to the new name.
- Firmware builds can include only selected UI languages to reduce flash usage while preserving English fallback.

### Changed

- PNG, XTC, and image-dithering scratch buffers use fewer heap allocations to reduce fragmentation.
- The shared settings catalog keeps its initial allocation instead of retaining unused vector capacity.
- SPI SD-card transfers are batched through the ESP32 hardware FIFO for faster reads.
- SD-card font prewarming releases temporary lookup buffers before allocating large glyph bitmaps.
- UC8179 grayscale images use a slightly longer waveform for stronger midtone separation.
- EPUB image preparation writes extracted data in chunks and reuses two cached images on PSRAM readers.
- Font menus and the web portal use a persistent catalog that loads one family's details at a time, preventing crashes with larger font collections.
- Web portal pages reuse browser-cached content after checking for firmware updates.
- Rapid queued EPUB page turns defer text anti-aliasing and image loading until the final page, making intermediate turns faster.
- Grayscale sleep screen images use the panel's direct grayscale waveform where supported, which folds the base frame into the grayscale pass instead of refreshing the screen separately first.

### Fixed

- The web EPUB optimizer now accepts books that use standard Adobe or IDPF font obfuscation, while leaving DRM-protected books unchanged.
- Frontlight schedule time pickers now use the compact number keypad from Go To screens.
- X4 Classic's left/right tilt direction labels now match the physical page-turn direction.
- Touch keyboards no longer show button-only hold and navigation hints.
- The web settings page no longer offers the Up + Down shortcut on devices that cannot use it.
- OPDS Wi-Fi selection and search entry stay awake while the user is actively choosing or typing.
- USB Drive exits cleanly when a connected host is unplugged without ejecting first.
- EPUB ordered lists show numbers, respect marker-free styles, and retain their container indentation.
- EPUB chapter layout releases rebuildable font caches first, reducing low-memory failures on X3/X4.
- KOReader Sync uploads retain exact text-node positions, including zero offsets and UTF-8 text.
- Saved clipping highlights now retain Focus Reading's custom-font glyphs instead of showing replacement characters.
- EPUB dictionary lookup can select an individual part of a hyphenated word.
- Short Power-button frontlight and touchscreen shortcuts in EPUB books no longer run the configured long-press action.
- Silent restarts now preserve the frontlight state instead of applying wake or schedule settings.
- The Home button now returns from Status Bars to the previous menu instead of leaving the reader.
- OPDS book downloads can follow secure redirects without sharing catalog credentials with the download host.
- Larger EPUB stylesheets work on PSRAM readers, including rules that hide duplicate images.
- JPEG-heavy EPUBs can use PSRAM for decoding on supported readers, leaving internal memory available for reading.
- Importing CrossPoint settings preserves tap and swipe modes without carrying over a stale reader touchscreen lock.
- Saved clippings no longer highlight unrelated single words at page boundaries when matching text after a layout change.
- Quick Lock sleep now respects the configured short Power-button wake behavior.
- Quick Lock now clears when the device wakes after an automatic sleep timeout.
- EPUB content marked with the HTML hidden attribute no longer appears in the reader.
- EPUB paragraphs without source indentation no longer gain a synthetic first-line indent.
- End-of-book selection remains consistent during concurrent redraws.
- Image dithering reports low-memory failures instead of aborting during buffer allocation.
- The debugging monitor plots CrossInk heap and PSRAM logs separately; ZIP failures identify the affected EPUB entry.
- Many progressive JPEG images that store brightness and color in separate scans now render instead of appearing blank.
- PNG sleep overlays preserve four evenly spaced grayscale levels on supported displays.
- Exiting Calibre Wireless on X4 now returns Home with one clean screen refresh instead of repeated blank flashes.
- Manage Fonts no longer crashes after Wi-Fi connects on ESP32-S3 readers.
- Editing font settings from the top drawer's global settings within a book now applies those changes when no per-book font settings exist.
- Per-book reading stats now write to a backup file first.
- Paragraph-alignment previews remain available on text-heavy pages instead of disappearing when the preview sample is full.
- Quick Actions assignments stay visible in button-combo settings, and X4 Classic can use the Up + Down shortcut.
- Sync Progress from the reader menu opens KOReader setup when credentials have not been configured.
- Button-combo settings no longer offer Sleep because the same combo cannot wake the reader.
- EPUB variation selectors no longer appear as missing-glyph boxes after otherwise supported symbols.
- Cancelling Word Spacing on button readers no longer briefly changes the slider value.
- The File Browser now displays decomposed Hangul and accented filenames copied from macOS correctly.

## [v1.5.1] - 2026-09-10

### Added

- Xteink X4 Pro and X4 Classic support, including device-specific firmware and USB Drive access; X4 Pro also supports direct USB file transfers.
- The built-in EPUB optimizer can keep cover art in color while still resizing it to a reader-safe baseline JPEG.
- Custom BMP boot screens, selected in the File Browser or rotated from `/bootscreen` or `/.bootscreen`; sleep screens can also be selected from any folder.
- Quick Lock, assignable button combinations, and shortcuts for Previous Page and Nearby Position Sync. Quick Actions can also be assigned to Power + Up and X4 Pro Home-button gestures.
- Configurable touch page-turn gestures, pinch-to-resize text, two-finger rotation and swipe actions, and a tap-to-hide reader status bar.
- Selectable keyboard layouts, switchable from the keyboard's language key.
- Clippings from dictionary lookups on touch devices, plus selection of text inside EPUB tables.

### Changed

- Touch EPUB readers use a half-height, five-tab menu. Sticky opens the menu with a swipe up and book details with a swipe down; X4 Pro frontlight controls include reading stats and reader shortcuts.
- Screen margins have separate Top/Bottom and Left/Right controls, adjustable up to 200 pixels.
- Night Mode applies system-wide on ESP32-S3 devices; frontlit readers can disable periodic full-screen refreshes.
- Waking keeps the sleep screen visible until the reader or Home is ready, unless a custom boot screen is enabled.
- Font choices show available point sizes, Download Fonts replaces the font-manager label, and Wi-Fi passwords are visible during entry.
- Reader controls, shortcut pickers, touch targets, and File Browser settings are easier to reach; Book Options is last in the button reader menu.
- EPUB indexing, image decoding, fonts, and reading-state updates use fewer resources; the web optimizer prefers natural boundaries when splitting chapters.

### Removed

- The undocumented X4 Pro power-button double-click frontlight toggle.
- Built-in reader-font emoticons and hand gestures; SD-card fonts retain emoji fallback support.

### Fixed

- Clipping highlights stay aligned after font changes, retain multi-paragraph text, and remain readable in Dark Mode. Selection stays on its final page, and browsing saved clippings responds reliably.
- Dictionary lookup respects landscape controls and selected fonts, handles repeated lookups more reliably, and returns to the reader cleanly when dismissed.
- EPUB tables retain column widths and wrap long labels; mixed-direction text, Arabic/Persian shaping, ruby annotations, and footnote styling render correctly.
- EPUB contents links, split-chapter navigation, footnote resumes, and end-of-book exits preserve the intended reading position.
- Large EPUBs, image pages, and SD-font preparation recover more safely from limited memory and SD read errors.
- XTC/XTCH page turns no longer overlap, tables of contents show all entries, and covers retain their grayscale detail. TXT font-size controls and Home progress work reliably.
- Quick Resume, custom sleep images, transparent overlays, and X3/X4 wake refreshes avoid blank screens, grid artifacts, and lingering images.
- Long-press shortcuts no longer trigger an extra action on release; Quick Actions, Quick Lock, and Dark Mode shortcuts respond consistently.
- Touch scrolling, page gestures, font-download cancellation, and reader settings behave reliably across orientations and UI scales.
- KOReader Sync preserves orientation and settings, handles missing remote positions, and avoids repeated screen flashes during network transitions.
- Nearby sync, OPDS search, file listings, and image actions handle input and errors more reliably; Calibre Wireless shows the full IP address.
- S3 sleep, charger detection, and power-button wake behavior are more reliable. USB Drive recovers from storage failures, USB transfers avoid watchdog errors, and updates reject firmware for a different board.
- Book-specific settings stay separate from global defaults, and Recent Books and KOReader credentials survive network restarts.

## [v1.5.0] - 2026-08-08

### Added

- X4 Pro readers can lock the Home button while reading, with a Power-button shortcut to toggle it.
- End-of-book suggestions can now be opened directly by tapping their rows on touch devices.
- Quick Actions lets readers assign up to five favorite reader commands to one Power, Back, or Menu shortcut.

### Fixed

- EPUB tables now lay out a row at a time in both Incremental and Full Section indexing, keeping regular tables readable without whole-table buffering.
- Touch support for Seeed Studio Sticky
- Nearby File Transfer can send EPUB, TXT, XTC, XTCH, PNG, and BMP files directly between two CrossInk devices without a Wi-Fi network.
- Recent Books and image-file long-press actions can send files directly to a nearby CrossInk device.
- Dictionary lookup and lookup history
- EPUB books can use a dedicated SD-card dictionary font while keeping a different reader font.
- EPUB books can set a dedicated dictionary font size independently of the reader font size.
- Dictionary font and size defaults can be set globally from Settings > Reader > Font Options, with per-book choices still taking precedence.
- Reusable dictionary SD-font builder with IPA coverage and per-family ZIP packaging
- RTC-enabled devices can now choose the date format and numeric separator shown in headers from Settings > System > Device.
- The web EPUB optimizer now splits oversized chapters into memory-friendlier sections before sending them to the reader.
- Reader indexing can now use `Incremental` or `Full Section` mode globally or per book; changing modes keeps the current chapter readable and applies when the next chapter needs indexing.
- Look Up Word can now be assigned to short- and long-press Power button shortcuts.
- EPUB readers can now choose from five word-spacing levels, from normal through extra-wide.
- EPUB inline-image pages on X3 now use the grayscale-aware display base before the image grayscale overlay, reducing the moment where images appear too dark before settling.
- EPUB publisher small-caps styling now renders ASCII lowercase text as smaller capital letters without needing extra font files.
- When incremental EPUB indexing runs out of memory at the first unindexed page, the reader now silently restarts once and resumes the book with a fresh heap.

### Changed

- PSRAM-equipped readers now keep EPUB grayscale and image-cache working buffers in external memory, preserving more internal RAM for layout and reducing repeated SD reads on image pages.
- Reader font sizes now persist as actual point sizes, keeping the closest matching size when font families or installed files change.
- SD-card fonts now include the built-in reader fallback stack for common symbols, emoji, and selected CJK glyphs while retaining Noto Sans fallback coverage.
- Downloadable SD-card fonts are now rendered with the same darker anti-aliasing as the built-in reading fonts.
- Full-section EPUB indexing now prepares one-page chapters and direct jumps to a chapter's last page, while avoiding repeated checks after the next chapter is ready.
- EPUB grayscale rendering now reuses its 8 KB strip buffer across stable pages, reducing repeated heap allocation and release during long reading sessions.
- Reading progress is now saved in batches during ordinary page turns, immediately after layout changes, and when leaving a book, reducing repeated SD-card writes without carrying stale pagination into the next session.
- SD-card font discovery now waits until a custom font is selected or font settings are opened, reducing SD-card work during normal startup with built-in fonts.
- EPUB page turns using SD-card fonts now prepare the next page's glyphs while the reader is idle.
- Dictionary lookups now reuse open index files for stem matching, reducing repeated SD-card work after a miss.
- The web file manager now batches directory listings into fewer network packets, improving large-folder response time.
- Firmware releases now identify the supported device type: X3/X4 or Seeed Sticky.
- Image-heavy EPUB chapters now index by reading image headers first and extract each full image only when its page is shown.
- EPUB books with repeated byte-identical stylesheets now parse each unique stylesheet only once when building caches.
- SD-card fonts now reuse their page-sized glyph buffers, reducing heap fragmentation during long reading sessions.
- Firmware builds now prioritize usable heap over oversized system timer stacks and maximum WiFi throughput, leaving more memory for reading and network operations.
- Downloaded-font size range options now show their actual point-size ranges instead of firmware build names.
- KOReader Sync and authentication, OTA updates, and OPDS browsing now restart into a lightweight network mode that leaves reader and Home data unloaded, providing more contiguous memory for WiFi and secure connections.
- The web file manager can now delete non-empty folders recursively and, when hidden files are shown, remove hidden or system-managed SD card items after confirmation.
- SD-font, OPDS catalogs, and other unneeded settings now stay out of memory while reading unless their settings are open.
- EPUB books can now keep more saved clippings without loading every clipping's text into memory while reading.

### Removed

- The font download manager no longer offers a Download All action; fonts can still be downloaded individually or updated together.

### Fixed

- Book menu tab navigation, popup scrolling, customized Reading Stats hints, and short button presses after low-power mode now work reliably.
- Sleep screens now honor the current orientation, avoid X4 transition flashes, fall back to a valid wallpaper when needed, and handle low-memory image decoding without rebooting.
- Choosing Set Cover uses the selected image in place, and Home no longer repeatedly generates missing EPUB covers.
- Finished-book suggestions are now collected before an EPUB is moved to `/Read`.
- Manage Fonts now opens and scans large catalogs more safely on X3/X4, reports low-memory failures instead of restarting, and returns to Font Options when cancelled.
- Network screens refresh cleanly on X4; long errors wrap correctly; saved Wi-Fi networks and KOReader connections recover more reliably after restart or a missing address.
- Translated Wi-Fi and clock labels no longer truncate text or time values, and clock sync no longer risks a reboot while saving settings on memory-constrained X3/X4 devices.
- KOReader Sync no longer crashes during time setup, re-triggers while connecting, or loses precise EPUB positions; CrossPoint-only data stays on the official CrossPoint Sync server.
- Firmware updates reject images for the wrong chip family, and saved Wi-Fi settings safely handle concurrent access and corrupted values.
- EPUB opening, reflow, and background indexing now handle fragmented memory more safely, retry recoverable work, remain responsive to input and setting changes, and show useful errors instead of rebooting or silently returning Home.
- Low-memory EPUB grayscale and sleep rendering now fall back safely without leaving stale display content.
- Full-section indexing preserves more memory for large chapters and cancels speculative work on page turns, keeping the reader responsive.
- SD-card font and clipping work now release temporary data at the right time, preserving memory for reflow, dictionary use, covers, and thumbnails on X3/X4.
- EPUBs with book-specific built-in fonts no longer load an unnecessary global SD-card font, and custom fonts retain ligatures.
- EPUB styling choices apply before style caches load; CSS-heavy books use less temporary memory; and disabling Embedded Style consistently skips unused stylesheet work.
- EPUB layout now keeps CJK ruby and spaces, Russian paragraph continuations, Focus Reading, underline/strikethrough runs, and right-to-left text correct.
- EPUBs with flowing `<br> ` elements, image-led or decorative chapter headings, unsupported images, and dense final pages now lay out without excess gaps, clipping, dropped images, or misleading low-memory warnings.
- EPUB footnote and cross-reference previews now show complete notes, including targets in the middle of a paragraph.
- Saved EPUB positions, clipping highlights, and selections now stay accurate after font, orientation, or indexing changes; selections also remain readable in dark mode and on memory-tight pages.
- Dictionary misses can switch dictionaries without leaving the reader, and dictionary read failures now report an error instead of a false “not found.”
- Reader popups, KOReader Wi-Fi labels, Lyra battery headers, and the sleep message now remain correctly oriented and positioned.
- Manual refreshes preserve EPUB and TXT text anti-aliasing; XTC and XTCH status bars show the configured time-left estimate.
- Watchdog panics with captured diagnostics open crash reporting, while reset-only events return normally; power-button wake timing no longer depends on SD-card startup.
- The web file manager and uploads now handle simulator/device ports and stalled connections safely; unsupported settings stay hidden, and the optimizer removes empty chapter stubs without breaking table-of-contents links.

## [v1.4.0.1] - 2026-07-28

### Added

- Updates to support Xteink device detection so the correct display panel driver is used.

## [v1.4.0] - 2026-07-10

### Added

- Dashboard UI theme for the Home screen, showing the current book cover and reading stats.
- Nearby Position Sync for sending or applying the current EPUB position between two CrossInk devices over ESP-NOW.
- Web EPUB optimizer support for CrossInk location metadata, so optimized EPUBs can keep better progress and stable page numbers.
- Reading Stats support for XTC and XTCH books, including reader menus, Home and sleep screen stats, mark finished, delete stats, and preserving stats when clearing book caches.
- Web file manager image previews, so PNG, JPEG, BMP, GIF, and WebP files can be viewed inline before downloading.

### Changed

- Large EPUBs, SD-card font-heavy books, and cover thumbnails now open, index, and generate more reliably under low-memory conditions.
- Home and sleep screens now load more cover and thumbnail data only when needed, reducing reader startup work and reusing cached cover data where possible.
- Built-in reader font choices have been reduced to Lexend Deca and Bitter, reducing firmware size while keeping fallback glyph coverage.

### Removed

- Teensy firmware builds are no longer produced for releases or release candidates.

### Fixed

- EPUB render-mode and Safe Mode toast messages now clear reliably, even when the reader is low on memory.
- EPUB Reading Stats no longer drops unsaved page-turn counts after viewing the stats screen mid-session.
- KOSync is more reliable with many SD-card fonts installed, reducing low-memory failures during secure sync requests and uploads.
- Web file manager actions now handle filenames with special characters safely and reject unsafe rename characters before saving.
- Auto Turn interval settings and related action prompts opened from long-press shortcuts now stay open after releasing the shortcut button.
- EPUB footnote previews no longer show clipped status-bar labels or misleading reader progress indicators, and clipping selection now works from footnote previews.
- Font selection no longer reopens the font preview after choosing a font.
- EPUB chapters with stale publisher style data now rebuild it instead of opening without the book's styling.
- Large SD-card font EPUBs no longer overlap characters after font or line-spacing changes, and clipping selection can fall back to a built-in UI font when needed.
- EPUB cover and thumbnail generation is more reliable with custom SD-card fonts selected and optimized books under low-memory conditions.
- Web EPUB optimizer now preserves more PNG and SVG artwork on-device, including transparent PNGs, dividers, and images in malformed or XML-declared chapters.
- Unsupported SVG images in EPUB chapters are now skipped silently instead of triggering low-memory image warnings.
- Nearby Position Sync now silently restarts back into the reader after using ESP-NOW, matching other WiFi sync flows and reducing post-sync memory fragmentation.
- EPUB page cache loading now uses fewer small heap allocations, reducing fragmentation-related reader failures.
- EPUB grayscale page turns on X3 now use the grayscale-aware display base, reducing the moment where new text appears too dark before the anti-aliased overlay finishes.
- EPUB chapters with many inline anchors, footnote links, malformed XHTML, large publisher styles, or SD-card fonts are less likely to fail or get stuck on the indexing screen.
- EPUB opening and image rendering now recover from more low-memory conditions instead of rebooting, including landscape image pages and books that need lighter render modes.
- EPUB clipping selection now follows right-to-left line order when selecting Hebrew and other RTL text.
- Lyra Carousel no longer shows a blank carousel after returning from WiFi-related File Transfer screens and moving between the menu row and book row.
- Generated SD-card font packages now include the same core glyph coverage as built-in reader fonts.
- Manage Fonts no longer crashes while loading or reloading large SD-card font lists.
- Minimal Home no longer swaps to another recent book when returning from Settings when Back button is mapped to the first button.
- Cancelling a font download now stops on the first Cancel button press instead of needing several presses.
- The `Inverted` sleep cover filter now keeps book covers unchanged on Minimal and Dashboard sleep screens while switching the background to white.
- Rare EPUB open or thumbnail crashes during ZIP decompression are fixed.

## [v1.3.4] - 2026-06-24

### Added

- File Browser now indexes large SD-card folders so directories with many books can be browsed without loading every filename into memory at once.
- EPUB text clipping with saved highlights, clipping lists, and Kindle-style `/My Clippings.txt` export.
- `Create Clipping` is now available as a reader shortcut for short/long Power, long-press Menu, and long-press Back actions.
- Per-book EPUB options for font, layout, styling, reading aids, and render modes, including `CrossInk Default`, `Balanced`, and `Light` modes for difficult books.
- Arena allocator (`lib/Memory/Arena.h`) for burst-then-discard allocation patterns - reduces heap fragmentation during EPUB parsing and page layout over long reading sessions.
- Optimized EPUBs now store location metadata at `META-INF/x-locations.json`.
- X3 SD-card writes now use the RTC for file timestamps when the clock is available.

### Changed

- The EPUB reader menu now splits the growing menu into 3 screens, labels per-book settings as `Book Options`, and avoids showing duplicate `Orientation` controls.
- The `Inverted` sleep cover filter now flips Minimal and Reading Stats sleep screens to black text on a white background.

### Fixed

- Quick Resume no longer shows a blank page after EPUB next-chapter indexing.
- Calibre Wireless transfer status no longer stacks the last received-file message on top of the upload percentage.
- X3 Tilt Direction now labels left/right choices as `Left-Right` and `Right-Left`, with existing left/right preferences migrated to keep the same physical tilt behavior.
- EPUB layout now honors publisher page-break CSS, avoids stretching justified spaces before closing punctuation, and keeps large CSS rule sets in a smaller disk-backed lookup cache.
- EPUB first-open conversion now uses more compact OPF manifest lookups and streams cover-wrapper parsing to avoid large temporary heap buffers on books with huge manifests.
- EPUB chapters that run out of memory now retry with `Balanced`, `Light`, and final `Safe Mode` rendering before showing an error, apply the same fallbacks during next-chapter pre-indexing, and let book action menus reset a book's reader settings if Safe Mode still cannot open it.
- EPUB reader font-size changes now restore the current chapter position by content instead of jumping far backward after re-indexing.
- Reading Stats now use the reader's last live book time-left estimate instead of showing a separate fallback estimate.
- Per-book reading stats now migrate compatible legacy `stats.bin` files into the `stats_v5.bin` flow instead of resetting when only the old filename exists.
- Lyra Carousel Home menu rendering now avoids extra label allocations that could crash builds under low memory.
- Lyra Carousel Home cover refresh no longer risks a reboot when memory is tight after returning to or selecting a recent book.
- EPUB image-heavy chapters no longer risk a reboot while saving their reading cache under low memory.
- TXT readers now stay open when pressing a page-turn button at the end of the file.
- Long-press reader shortcuts that open another screen no longer close or confirm it again when releasing the shortcut button.
- RoundedRaff's header battery icon and percentage now sit lower to avoid clipping at the top edge.
- Lyra Carousel now keeps the Home header current when rendering the menu or restoring cached carousel frames, preventing stale battery and clock values while navigating between books.
- Web file manager multi-delete now handles larger selections without failing after a small batch.
- Portuguese EPUBs now use Portuguese hyphenation rules instead of leaving long words unhyphenated when Hyphenation is enabled.
- Progressive JPEG EPUB covers now render more smoothly in generated cover and thumbnail BMP assets.
- EPUB section layout now flushes long text runs earlier when Focus Reading or Guide Dots are enabled, reducing low-memory failures on difficult books.
- Footnotes in EPUBs with very large shared notes sections no longer cause long stalls when opened.
- Firmware updates now follow GitHub asset redirects before streaming the install.
- Tiled grayscale rendering now serializes display transfers on the shared SPI bus to avoid display glitches during SD activity.

## [v1.3.3] - 2026-06-13

### Added

- `File Browser Display` in `Settings >  System >  Files & Cache` for choosing one-line or two-line file browser rows across all themes, while preserving Minimal users' existing two-line display on upgrade.
- `Hide File Extension` in `Settings >  System >  Files & Cache` for expanding file-browser filenames by hiding the right-side extension label.
- Device Name in Settings > System > Device for customizing the KOReader Sync and Nearby Stats Sync device label.
- Additional shortcut options and new ability to add custom shortcuts for Long-press Back Action.
- Delete Reading Stats actions in the EPUB reader and book action menus for clearing one book's stats without deleting its cache.

### Changed

- CrossInk settings now save to `/.crosspoint/crossink-settings.json`, with a one-time fallback migration from `/.crosspoint/settings.json`, so switching between firmware builds is less likely to reset preferences.
- The X3 clock visibility setting is now phrased as `Hide Clock`, with existing `Show Clock` preferences migrated to the matching hide behavior.

### Fixed

- RoundedRaff's date shown in settings now sits lower on X3 devices instead of overlapping the battery.
- Clear Bookmark List now asks for confirmation before deleting a book's bookmarks.
- Clear Reading Cache now preserves per-book reading stats while continuing to leave all-time reading stats untouched.
- Moving finished EPUBs to `/Read` now consistently preserves reading progress, per-book stats, bookmarks, and resume state.
- Book settings option lists now return to the submenu they were opened from when pressing Back.
- Lyra Carousel now refreshes its cached Home icon row after OPDS, Reading Stats, or Bookmarks icons appear or disappear.
- KOReader Sync failure screens now wrap long error messages and shut down WiFi cleanly before returning to the book.
- Sleep Screen > Cover now generates the current book cover on demand instead of falling back to the dark sleep screen when the setting is changed after opening a book.
- File Browser now previews PNG images instead of trying to open them as EPUBs, and hides common macOS and Windows metadata files.
- File Browser now refreshes immediately after falling back to the root folder from a stale saved path.
- File Browser now stops loading oversized folders before low memory can crash the device and shows a memory error instead.
- TXT reader long-press Power page turns now work when Long Power Button is set to Page Turn.
- SD-card font read failures no longer risk a reboot while cleaning up the failed file read.
- Page Overlay sleep screens no longer force EPUB chapters to re-index after waking.
- Page Overlay sleep screens now use the current screen as the overlay background outside the reader instead of trying to rebuild a stale book page.

## [v1.3.2] - 2026-06-10

### Added

- Current date in the top-right Settings header on X3 devices.
- Dark Reader Mode for EPUB and TXT reading screens, plus shortcut actions for the power button and front-button long press.
- File Browser long-press folder action for choosing a custom sleep-image folder instead of only `/.sleep` or `/sleep`.
- Expanded X3 Reading Stats, including streaks, time charts, editable dates, all-time backups, reset controls, an idle-time threshold, and the `Minimal Stats` sleep screen.
- `Reset Reading Pace` in the EPUB reader menu when Time Left is enabled, for clearing only the time-left pace estimate while keeping book reading stats.

### Changed

- Display, Reader, and Controls settings now open list menus instead of cycling through options one by one.
- The X3 clock visibility setting is now phrased as `Hide Clock`, with existing `Show Clock` preferences migrated to the matching hide behavior.
- Reading time and time-left pace tracking now ignore page intervals longer than the configured idle-time threshold.
- Web portal pages now use shared templates, stylesheet, and logo assets, reducing on-device page size and improving browser caching.
- Already-cached EPUBs now open directly to the first page without an extra book-loading popup refresh.
- Reader font-size choices now show point sizes like `10 pt` instead of names like `Tiny`.

### Fixed

- Inverted reader menus now honor orientation-aware side-button navigation.
- EPUB book time-left estimates now wait for more session pace samples and use a progress-based floor after pace data exists, reducing swings from unusually short or long pages.
- Deleting an EPUB book cache now preserves that book's reading stats and pace data.
- X3 clock settings now have clearer UTC offset editing, and `Sync Date/Time` can use saved WiFi networks automatically.
- Home, Lyra Carousel, WiFi setup, and SD-card font flows now release memory more aggressively to avoid freezes or crashes on constrained builds.
- Vietnamese settings labels no longer show replacement diamonds after generated translation offsets shifted.
- KOReader Sync now lands correctly at chapter starts and shows more specific connection guidance.
- EPUB bookmarks saved under the old unstable path hash now show up again, including for books moved to `/Read`.
- SD-card font downloads now use versioned direct S3-hosted HTTP endpoints with CRC validation, avoiding GitHub release redirects and ESP32-C3 TLS stalls when loading the font catalog.
- EPUB text blocks now keep the book's alignment style when an inline image appears before the text.

## [v1.3.1] - 2026-05-28

### Added

- EPUB reading-position improvements, including bookmark anchors, bookmark preview snippets, and optional chapter/book time-left estimates.
- Nearby Reading Stats sync with separate totals for this device and all synced CrossInk readers.
- Per-server OPDS filename settings so downloaded books can use either Author - Title or Title - Author.
- EPUB render heap diagnostics that include the largest allocatable block, not just total free heap.

### Changed

- Moved the X3 reader clock into a new top-centered status bar and moved clock settings to Settings > System > Device.
- Reworked Display, Reader, Controls, in-reader options, and larger System settings groups so related options open as submenus.
- Improved OPDS and font download responsiveness by reducing progress-update overhead and temporarily disabling WiFi power saving during transfers.
- Book selection now shows a loading popup before EPUB indexing or cache loading begins.
- Delayed the automatic finished-book prompt until the reader leaves the chapter where they reach 99%.

### Fixed

- WiFi settings screen now keeps the displayed MAC address consistent with the router-visible WiFi address.
- Reader UI issues with inverted menu button hints, Lyra Carousel popups, and Auto Page Turn interval persistence.
- Web uploads and KOReader Sync progress saves now preserve progress, stats, settings, and valid resume data for refreshed book files.
- OPDS low-memory handling now shows a specific parser-buffer memory message and releases SD-card fonts before catalog loading.
- EPUB cache, CSS, table, SD-card font, and allocation failure paths now recover, retry, or stop cleanly under low memory instead of opening unstyled pages, failing unnecessarily, or risking a reboot.
- EPUB text with invisible word-joiner characters no longer shows replacement diamonds for missing font glyphs.
- Clarified the low-memory EPUB image warning so it says some or all images may be missing.

## [v1.3.0] - 2026-05-21

### Added

- Back/Cancel support while downloading books from OPDS catalogs.
- Recent Books long-press menu in both List and Grid views with delete, cache delete, completion, and remove-from-recents actions.
- Minimal sleep screen option that shows the current book cover and reading progress on a dark background.
- More detailed WiFi connection debug logs for scans, selected networks, status changes, disconnect reasons, and timeouts.
- 9pt `Itty Bitty` reader font size, plus build flags for omitting Itty Bitty and Large reader font assets in size-constrained firmware variants.
- In-reader confirmation message when a shortcut turns tilt-to-turn on or off.

### Fixed

- WiFi and OPDS connection-flow edge cases: manual Settings connections now show the connected status before continuing, copied or corrupted saved-password files are rejected before use, OPDS retries show loading before requests, and large OPDS feeds fail safely under low memory instead of rebooting.
- Reader and Home UI polish issues, including landscape status-bar settings, missing Vietnamese labels, File Browser and Lyra Carousel icon alignment, cover thumbnail artifacts, and duplicate Home progress/stat loading.
- EPUB cache and low-memory handling now use stable cache folder keys, migrate older cache folders where possible, rebuild stale section caches, lay out very long text blocks earlier, stream table fallback content when heap is tight, and clarify the warning text.
- Sleep-entry, network, and SD-card font download reliability improvements: cached sleep-screen assets are reused, OPDS pages idle normally after load, the X3 tilt sensor sleeps outside the reader, WiFi power saving is disabled during transfers, WebDAV stack usage is lower, longer stalls are tolerated, interrupted font files are retried, and active reader fonts are freed when needed.
- Remaining reader service edge cases, including an XTC chapter selector crash on memory-constrained builds, SD-card font size selection, SD-card font-size shortcuts skipping manually installed sizes, and KOReader Sync login compatibility with self-hosted servers that return valid JSON on success.

### Changed

- Modified upstream "page-as-sleep" behavior into a new `Sleep Screen >  Quick Resume` option, which also keeps `Quick Resume on Timeout` on, and renamed the timeout-only toggle.
- Improved reader and browser menu behavior by moving the Footnotes shortcut above Select Chapter, wrapping long book titles in action menus, and reducing progress-screen repaint work during OPDS and SD font downloads.

## [v1.2.11.1] - 2026-05-15

### Changed

- Removed Medium font size from `xlarge` build to get it below the size limit

### Fixed

- Lyra Carousel is now included by activating the build flag `DCROSSINK_ENABLE_LYRA_CAROUSEL=1`

---

## [v1.2.11] - 2026-05-14

### Added

- New personal theme: "Minimal"
- Custom sleep timer picker so `Time to Sleep` can be set from 1 to 30 minutes instead of cycling fixed presets.
- In-reader Controls shortcut for customizing buttons without leaving the book.
- Bookmark cleanup shortcuts: hold Select on a bookmark to delete it, or hold Open on a book in Bookmarks to clear that book's bookmark list.
- Confirmation message after deleting a book's cache from the reader or File Browser.
- File Browser long-press action for deleting an EPUB or XTC book's cache.
- Downloaded-font size range setting so SD-card fonts can use compact, default, or large point-size sets.
- File Browser long-press action for marking EPUB books as finished or unfinished.

### Changed

- Hardened deep sleep entry by shutting WiFi down before waiting for the power button to be released.
- Raised the web file-transfer filename limit from 100 to 150 bytes so longer uploaded filenames are preserved.
- Made the in-reader Reader Options menu include the same Reader settings and actions as Settings > Reader.
- Split SD-card font descriptions and supported languages into separate lines in the font download screen.

### Fixed

- Inline EPUB images no longer disappear in landscape when their bottom edge slightly overlaps the screen margin.
- Reduced unnecessary low-memory image suppression for JPEG-heavy EPUB chapters and added CSS heap diagnostics during chapter rebuilds.
- Allowed wider inline JPEG images in EPUBs to render when they still fit the total pixel and heap safety limits.
- SD-card font picker no longer reopens immediately after selecting a font from Settings > Reader > Font Family.
- In-reader font-size changes now work for SD-card fonts.
- In-reader SD-card font changes now rebuild the current EPUB page layout consistently.

## [v1.2.10] - 2026-05-11

### Added

- `Recent Books View` setting so the dedicated Recent Books screen can switch between the classic list and a 3x3 cover grid.
- More flexible reader controls, including orientation-aware front/side button settings, nav-only or all-button front inversion, tilt page turn shortcuts, and side-button long-press rotation actions.
- Per-session auto page turn interval picker with values from 5 to 120 seconds.
- File Browser Home/Back long-press action for toggling hidden files and folders.
- EPUB rendering and diagnostics improvements, including visible `<hr> ` separators and heap logs around section rebuilds, image extraction, page serialization, and sleep-cache rebuilds.
- Reader font coverage for block redactions, black-square ornaments, Greek category letters, and turned-comma punctuation (PR #104).
- Simulator tools for testing sleep/wake behavior and smoke-testing common screens and EPUB reader menus.

### Changed

- Reduced Controls settings section spacing so the grouped controls fit better on X3 screens.
- Made front reader long-press actions trigger when the hold delay is reached while normal page turns still trigger on release.
- Used the fast EPUB spine/TOC indexing path for books with 300+ spine entries so heavily split books build `book.bin` faster on first open.
- Allowed the web file manager and WebDAV to browse dot-prefixed hidden files when hidden files are enabled, matching the device file browser.

### Fixed

- Reader button and shortcut behavior, including X3 power-button wake filtering, folder delete long-press timing, and WiFi scan/connect screens that could not be exited while work was in progress.
- RoundedRaff home-menu, keyboard, and button-hint rendering issues so Settings remains reachable and compact labels no longer overlap or disappear.
- Font and glyph handling now reduces persistent SD-card font advance-cache memory, releases optional font caches before image extraction only when heap is tight, and shows a visible replacement symbol when compact UI fonts lack `U+FFFD`.
- KOReader Sync authentication diagnostics and an in-reader sync crash, including clearer handling when a server or proxy returns non-JSON content.
- EPUB text rendering for redactions, whitespace-only XHTML text nodes, simple black CSS span backgrounds, list bullets in `<li> <p> ...</p> </li> ` items, and very long base64-like text runs.
- EPUB image, thumbnail, and section-rebuild stability so image-heavy chapters use less temporary memory, scale images more reliably, avoid stale dimensions, and suppress optional image work earlier under heap pressure.
- EPUB low-memory and cache safety now skips optional next-chapter indexing and sleep-page cache rebuilds when heap is tight, fails safely with a malformed-book warning and Home exit path, rebuilds incompatible fork-written caches, and handles low-memory CSS parsing, truncated SD writes, invalid serialized strings, and failed temp-cache promotion.
- Home no longer crashes after clearing reading cache when the source EPUB cache is missing.
- Reader prewarm behavior now skips image decoding, keeps mixed-style font glyphs cached together, and avoids section rebuilds for render-quality-only option changes.
- Concurrent render/storage crashes are avoided by serializing `GfxRenderer` scratch-buffer access, shared SPI bus access, and failed SPI lock cleanup.
- Recent Books, EPUB/XTC thumbnail caches, deleted-folder metadata, and XTC cover scaling now keep cached book data in sync and grid covers fill their slots correctly.
- Simulator build configuration now lets SDL2 and simulator-provided network/OTA shims compile cleanly.

---

## [v1.2.9.1] - 2026-05-03

### Changed

- Cleaned up EPUB table rendering by removing synthetic row/cell labels and defaulting table cells to readable left alignment
- Allow simple EPUB tables with full-width note rows so a single `colspan` cell spanning the whole table no longer forces the entire table back to paragraph fallback

### Fixed

- Power-button shortcut conflicts outside the reader so reader-only actions fall back to `Confirm` while Sleep, Refresh, Screenshot, Sync Progress, and File Transfer remain real power actions.
- Potential crash when using `Go to %` in EPUBs.
- Potential crash when entering sleep with Page Overlay enabled if the cached EPUB page data is invalid.
