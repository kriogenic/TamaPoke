# How to play

## Screens

From the main screen:

| Gesture | Opens |
|---|---|
| swipe **right** | Pokédex: one cover per region, swipe on to the next region, tap a cover to open its grid (up/down for pages, tap a Pokémon for details) |
| swipe **left** | activities: the farm (album button at the bottom), the tournament, the gyms and fun |
| swipe **up** | the pet's card: profile, abilities, medals (swipe left/right for pages) |
| swipe **down** | settings: clock (24-hour, or 12-hour with AM/PM), temperature unit (°C/°F), sound (high, medium, low or off), Wi-Fi, language, backup (save one now or restore it), stats, screen brightness (three levels), sync chess now |
| tap the **points** at the top | shop (items, eggs, accessories) |
| **long press** the pet | send it to the farm, or release it |

Buttons along the bottom: **Feed** (berry, candy, medicine), **Play**,
**Light** (sleep / wake) and **Bath** (cleans up poops).

Touching the pet: tap to pet it, stroke back and forth, double tap to make it
hop, poke the head or belly, tickle it (too much and it gets annoyed), drag it
to walk, draw a circle to spin it. Tilting the board makes it walk downhill,
laying it face down puts it to sleep, and a hard shake makes it dizzy.

<table><tr><td align="center"><img src="screenshots/en/sleep.png" width="220" alt="Main screen (asleep at night)"><br>Main screen (asleep at night)</td><td align="center"><img src="screenshots/en/card.png" width="220" alt="Pet card"><br>Pet card</td><td align="center"><img src="screenshots/en/settings.png" width="220" alt="Settings"><br>Settings</td></tr></table>

<table><tr><td align="center"><img src="screenshots/en/stats.png" width="220" alt="Stats"><br>Stats</td><td align="center"><img src="screenshots/en/standby.png" width="220" alt="Standby clock"><br>Standby clock</td></tr></table>

<table><tr><td align="center"><img src="screenshots/en/activities.png" width="220" alt="Activities (swipe left)"><br>Activities (swipe left)</td></tr></table>

## Care

- Four needs from 0 to 100: food, joy, energy and hygiene. They drop every
  minute while awake and much slower while asleep. Poops lower hygiene.
- A need at 10 or below counts as a **care mistake** (at most one per hour).
  Two or more poops, being overweight, or a need at 20 or below can make it
  **sick**: give medicine, or every 2 hours sick counts as a mistake. If it
  stays sick and awake for 10 minutes it takes a medicine from the bag by
  itself. It never spends your points: with no medicine in the bag it stays
  sick until you give it one.
- If all four needs sit at 0 for an hour, a run-away button appears.
- **Night:** if the light is still on, it falls asleep by itself at 23:00 and
  wakes at 07:00. Turning the screen off with PWR also puts it to sleep, and
  only another press of PWR turns it back on: touches are ignored then, so it
  doesn't wake up in a pocket (if you laid it face down, turning it face up
  works too).
- **On battery:** after 5 minutes with nobody touching it, the screen turns
  off by itself and it goes to sleep, exactly as if you had pressed PWR, so its
  needs barely drop while you are away. Press PWR to wake it. Plugged in, the
  screen stays on and shows the standby clock instead.
- **Self-care:** while plugged in and with nobody touching it for 10 minutes,
  it brings any need below 40 back up to 50, one per minute, and it doesn't
  get sick. It does this silently: no animation, no sound, and the standby
  clock stays on. This doesn't count as your care.
- **Natures** (rolled at hatch, a mint from the shop rolls a new one): easygoing,
  glutton, playful, tidy, lazy. One need drops a little faster and its favourite
  care gives more.

<table><tr><td align="center"><img src="screenshots/en/care_feed.png" width="220" alt="Feeding"><br>Feeding</td><td align="center"><img src="screenshots/en/care_bath.png" width="220" alt="Bath"><br>Bath</td><td align="center"><img src="screenshots/en/care_pat.png" width="220" alt="Head pat"><br>Head pat</td></tr></table>

## Growing up

- Evolution is by **age**, the same for every line: the first at 3 days, the
  second at 5 days. Each care mistake delays it by 2 hours and all needs must
  be at 40 or more. When it's ready, a button lets you evolve or keep the
  current form. An **evolution potion** (100 points) skips the wait in days; the
  needs still have to be at 40 or more.
- The **level** follows evolution: in each stage it climbs to the level that
  species evolves at in the games (Bulbasaur 16, Ivysaur 32) right when it is
  due to evolve. In a final form, or while it waits to evolve, it gains a level
  every 4 hours, up to 100. Level medals at 10, 20 and 30.
- In its final form, after **7 days** it asks to retire (you can choose to stay
  together for a while). It then moves to the **farm**, where you can take it
  back any time; the album keeps the page, and you open a new egg.
- **Abilities** (0-100, no battles): strength (strength potion) slows energy loss
  by up to 50%, speed (speed potion) slows joy loss by up to 50%, and
  endurance grows by 1 for every 3 hours of good care (screen off counts in the
  daytime; night sleep and lights off pause it) and cuts the chance of
  getting sick by up to 60%. The endurance potion isn't sold: it turns up in the
  grass on the main screen and on Fun treasure hunts, and waits on the harvest
  page of the bag. In the tournament and the gyms each one helps where
  its stats count: strength with Attack, speed with Speed, endurance with HP and
  Defense.

<table><tr><td align="center"><img src="screenshots/en/abilities.png" width="220" alt="Abilities"><br>Abilities</td><td align="center"><img src="screenshots/en/medals.png" width="220" alt="Medals"><br>Medals</td></tr></table>

## Points and shop

You start with 10 points. Basic care is free.

- **chess.com** (once a username is set on the Wi-Fi page or in
  `CHESS_USER`): synced once a day at midnight, on
  the next boot, or with **Sync now**. A game with 10+ minutes base time or a
  daily game gives 10 points for a win, 7 for a draw and 5 for a loss; games
  without a clock (bots) don't count. A new best rapid or daily rating gives 20, each new hundred in rapid
  50, a new tactics or Puzzle Rush best 10. The first sync, and the first after
  changing the username, only records your current marks.
- **Steps** from the accelerometer, also with the screen off (not while the
  board is switched off with a long press): 1 point per 1000 steps (5 a day at
  most), and 10 more the day you reach 10,000. An iPhone can send its own count
  (see [Steps from an iPhone](#steps-from-an-iphone)); the higher of the two counts.
- Completing a region's Pokédex: 200 points, a crown and a shiny legendary egg
  from that region.
- A small daily farm harvest after 07:00.
- **Rewards from home**: a parent's iPhone can give points for anything (chores,
  reading, a good day), as many as the parent likes (see [Rewards from a parent's iPhone](#rewards-from-a-parents-iphone)).

| Item | Points |
|---|---|
| Candy (joy and food, but fattening) | 2 |
| Medicine | 3 |
| Strength potion / speed potion | 5 each |
| Evolution potion | 100 |
| Mega Stone (also from a tournament gold, one a day) | 150 |
| Mint (gives your companion a new random nature) | 50 |
| Shiny charm | 50 |
| Shiny Candy (makes your companion shiny right away) | 500 |
| Common / rare / legendary egg | 10 / 30 / 100 |
| Accessories (bow, flower, cap, witch hat, top hat, crown) | 15-80 |

[Items](items.md) lists what each one does, where else it comes from and the odds.

Eggs can only be opened when you have no partner. Swipe left in the shop for the
bag, then the **harvest** (what you get from [Fun](#fun)), then accessories, then the points book.

Buying asks first (YES / NO), and so does anything in [Fun](#fun) that costs points.

The **points book** is the last page of the shop (or tap the points at the top of the shop): this week
day by day, points earned (green) and spent (orange), where they came from (chess, steps, Pokémon GO Plus, rewards from home, other) and
where they went (shop, fun), and last week. Every Monday the main screen shows a short summary of
last week.

<table><tr><td align="center"><img src="screenshots/en/shop.png" width="220" alt="Shop"><br>Shop</td><td align="center"><img src="screenshots/en/bag.png" width="220" alt="Bag"><br>Bag</td><td align="center"><img src="screenshots/en/accessories.png" width="220" alt="Accessories"><br>Accessories</td></tr></table>

<table><tr><td align="center"><img src="screenshots/en/shop_confirm.png" width="220" alt="Confirm before buying"><br>Confirm before buying</td><td align="center"><img src="screenshots/en/points_book.png" width="220" alt="Points book"><br>Points book</td></tr></table>

## Surprises in the grass

Now and then a tuft of grass rustles on the ground of the main screen: tap it to
find what's hidden there. One a day (two candies, a medicine, a potion or a
common egg), one a week from Monday (a rare egg, a shiny charm or two potions: endurance plus strength or speed,
with blue sparkles) and one a month (a legendary egg, a Mega Stone or an
evolution potion, with gold sparkles). The most valuable one shows first. They
never give points.

<table><tr><td align="center"><img src="screenshots/en/grass.png" width="220" alt="A rustling clump of grass"><br>A rustling clump of grass</td></tr></table>

## Pokédex, farm and album

- The 9 regions open in order: the next one opens once every common and rare
  species of the previous one has been registered. Eggs only bring species
  from open regions. With **Easy regions** ticked on the Wi-Fi page, any 10
  registered species of a region open the next one; if it's turned off later,
  regions already open stay open.
- The **farm** keeps companions you send there on the SD card. They keep
  growing at a tenth of the speed (without evolving), come back healthy, and
  sometimes walk across the main screen. Species in the farm don't come out of
  eggs or evolutions. The farm keeps one of each species: if one is already
  there, another of the same species can't go in (you can release it instead).
  Tap the heart on a farm Pokémon's page to make it a favourite: favourites
  come first when you pick Pokémon for the gyms and Fun.
- The **album** keeps one page per companion that has left, with dates, level,
  medals and how it ended.
- A **backup** of the game is written to the SD once a day (Wi-Fi details are
  not included). In settings, open **BACKUP** and tap **SAVE NOW** to save a
  fresh copy. **RESTORE** takes the game back to that backup, companion included.
  Both buttons ask first. If your current companion is not the one in the backup
  (another species, or another Pokémon of the same species) and the farm has none
  of its kind, it goes to the farm first so you keep it.
- **Moving to another board:** Tap **SAVE NOW** on the old board. Flash the new
  board, then put in the old board's SD card (it also holds the farm, the album
  and the friend photos). When the card has a backup, the starter screen shows
  **RESTORE** with its date. Tap it and confirm without picking a starter.
  Then set up Wi-Fi so the clock is right. When the new board looks right,
  erase the old one with the web installer, so two boards don't share one game.

<table><tr><td align="center"><img src="screenshots/en/dex_cover.png" width="220" alt="Region cover"><br>Region cover</td><td align="center"><img src="screenshots/en/dex_locked.png" width="220" alt="Locked region"><br>Locked region</td><td align="center"><img src="screenshots/en/dex_grid.png" width="220" alt="Region grid"><br>Region grid</td></tr></table>

<table><tr><td align="center"><img src="screenshots/en/dex_detail.png" width="220" alt="Pokédex entry"><br>Pokédex entry</td><td align="center"><img src="screenshots/en/farm.png" width="220" alt="Farm"><br>Farm</td><td align="center"><img src="screenshots/en/album.png" width="220" alt="Album"><br>Album</td></tr></table>

## Tournament

Swipe left from the main screen and tap **Tournament**, then pick one of the eleven events. Your
companion competes against two Pokémon drawn at random, each at the event's own
venue. Nobody taps and nobody fights: it plays out by itself.

Who does well depends on what each Pokémon is: its species' stats (each event
weighs them its own way), its genes and training, its evolution stage, Mega
Evolution (+15%) and its type. Rivals get random genes and training, and every
event has a bit of luck, so the strongest doesn't always win.

| Event | What counts | Type bonus | Venue |
|---|---|---|---|
| 100m dash | speed | Electric +15%, Fighting +10% (Rock, Steel -10%) | running track with stands |
| Hurdles | speed and spring | Fighting +15%, Bug +10% (Rock, Steel -10%) | track with hurdles |
| 50m swim | speed and stamina | Water +25%, Ice +10% (Fire, Rock -15%) | pool with lane ropes |
| Long jump | power and speed | Fighting, Flying +15% (Rock, Steel -10%) | run-up, board and sand pit |
| High jump | power | Flying +25%, Psychic +15% (Rock, Steel -15%) | bar and mat |
| Weights | power and steadiness | Fighting +20%, Steel, Rock +15% (Flying, Fairy, Bug -10%) | stage with spotlights |
| Climbing | power and speed | Rock +20%, Ground +15%, Bug +10% (Water, Steel -10%) | climbing wall |
| Diving | technique | Water +20%, Psychic, Flying, Fairy +10% (Fire, Rock -15%) | platform and pool |
| Skating | speed | Ice +25%, Fairy +10% (Fire -15%) | ice rink |
| Torch run | stamina | Fire +25%, Dragon +10% (Water, Ice -10%) | city road |
| Trail run | a bit of everything | Dark, Ghost +15%, Poison, Grass +10% (Steel, Rock -10%) | forest trail with logs |

A gold medal cheers it up and, the first one each day, gives a **Mega Stone**.
Competing tires it a little; it can't take part asleep, sick or very tired.

<table><tr><td align="center"><img src="screenshots/en/tournament_menu.png" width="220" alt="Tournament"><br>Tournament</td><td align="center"><img src="screenshots/en/tournament_race.png" width="220" alt="Torch run"><br>Torch run</td><td align="center"><img src="screenshots/en/tournament_podium.png" width="220" alt="Podium"><br>Podium</td></tr></table>

## Gyms

Swipe left from the main screen and tap **Gyms**. Every region has 8 gyms (72 in
all) with the leaders and badges from the games, and three Pokémon each leader
used in the anime. It's still sport, not battles: each gym picks the three
events that suit its type best, and it's a 3-on-3 team contest.

- Your team is your companion plus two Pokémon you pick from the farm (you need
  at least two there). Before starting you can swap who does which event; the
  leader puts each of theirs where they do best.
- Each event is one against one: win two of the three and the badge is yours.
- Gyms open with their region and go in order: you need the badge of the one
  before. One try per gym per day.
- Each gym is harder than the last: the leaders' Pokémon get better genes and
  more training. A few teams that were far too strong in their own events (Leon's,
  for example) are toned down, so a well-raised farm can win every league.
- Badges 2, 4 and 6 of a region also give a rare egg, badge 8 a legendary egg.
- With all 8 badges the region's **League** opens: the Elite Four and then the
  Champion, one after the other (one try a day). The first win gives a
  legendary egg and a Shiny Charm.

The gym list is also the badge case: swipe left/right to change region.

<table><tr><td align="center"><img src="screenshots/en/gyms_list.png" width="220" alt="Gyms and badges"><br>Gyms and badges</td><td align="center"><img src="screenshots/en/gyms_detail.png" width="220" alt="A gym"><br>A gym</td><td align="center"><img src="screenshots/en/gyms_lineup.png" width="220" alt="Lineup"><br>Lineup</td></tr></table>

## Fun

Swipe left from the main screen and tap **Fun**. There are four activities and
every type has one. Your companion goes if it's the right type (awake, healthy
and not too tired); otherwise you pick one of the right type from the farm, so
collecting different types pays off.

| Activity | Types | Cost | How | What you get |
|---|---|---|---|---|
| Orchard | Grass, Bug, Ground, Poison, Fairy | 8 per plot | 3 plots in real time: plant, water once (ripe in 12 h, 24 h if not watered), harvest | 2-3 fruits |
| Fishing | Water, Ice, Dragon | 5 | cast, then tap when the float dips | fish, pearls, now and then a water-type egg |
| Mining | Rock, Steel, Fighting, Fire | 10 | tap the rock until it breaks | Mega Stone shards (10 make a stone), sometimes a fossil egg |
| Treasure | Normal, Flying, Electric, Psychic, Ghost, Dark | 8 | it sets off for an hour, then you collect | candy, medicine, potions, an accessory, rarely a shiny charm |

Fun **costs points and never gives any**: points still come from chess. Chess
also brings luck the same day: if you played, one more thing from every
activity; if you won, the rare finds are twice as likely.

- **Fruits** raise training: strength fruit, endurance fruit and speed fruit
  +3 each, the gold fruit +3 to all three and full joy. Up to 3 a day per
  Pokémon raise anything (after that they're just a snack). Training helps in
  the tournament and the gyms, and farm Pokémon can eat fruits too (tap one at
  the top of their page in the farm), since gym teammates use their own training.
- **Fish** fills it up, a **pearl** makes it very happy. Fish and fruits are also in the
  **Feed** menu (a second row, when you have some).
- While the companion is out on a treasure hunt, the main screen shows a sign
  with the minutes left.

<table><tr><td align="center"><img src="screenshots/en/fun_list.png" width="220" alt="Fun"><br>Fun</td><td align="center"><img src="screenshots/en/fun_orchard.png" width="220" alt="Orchard"><br>Orchard</td><td align="center"><img src="screenshots/en/fun_fishing.png" width="220" alt="Fishing"><br>Fishing</td></tr></table>

## Friends: meet and mail

When a friend has a board too, the two can become friends. Swipe left on the main screen and tap **FRIENDS**: **MEET** is at
the top and your friends are listed below. Both boards need this firmware or newer.

**Meet (boards side by side)**: both open **MEET** and each board finds the other when they are close.
Tap the other board and say yes on both; the two screens show the same 4-digit code, and once it matches you
are friends. While the page is open the boards talk directly over radio (ESP-NOW) and home Wi-Fi pauses; it
comes back when the page closes or after 3 idle minutes.

With a friend nearby:

- **Play**: the two Pokémon run, catch and dance together; when both kids tap their own Pokémon at once, they high-five.
- **Gift**: pick something from the bag; it only goes if the friend accepts, otherwise it comes back.
- **Trade**: each kid picks one Pokémon from their farm, both see the pair, and once both say yes they swap. Only farm Pokémon (never the companion), two different species, and never a species the other board already has: on its farm, as its companion, in its egg or away on a stay (it says "<friend> has that one"). Pokémon out on a treasure hunt are greyed out. A lost message or a friend walking away never loses a Pokémon: at worst both keep a copy.
- **Race and gyms together**: a tournament race with a third random rival; at a gym the one who invites brings two and the friend's companion is the third. Tied results share a place on the podium, so both boards show the same order.
- **Photo**: one per friend per day, the first time you meet, kept on the SD card and shown on the friend page. The Pokédex also marks species a friend has raised (they don't count as raised by you).

**Mail (when apart)**: after meeting once, both boards know each other's mailbox. In the **FRIENDS** list a
friend you can write to says "Visit, card, gift"; one that says "Meet once to mail" (for example a friend made
before mail existed) needs one more **MEET** first. Tap the friend and pick:

- **VISIT**: your companion goes to their screen. Their board says whose Pokémon came to see them, and your
  companion stays there 3 minutes. You need a companion (not an egg), and you can visit each friend up to 3 times a day.
- **POSTCARD**: pick a messenger (your companion or any Pokémon on your farm; it only carries the card and
  doesn't leave your farm), then one of 12 phrases and one of 8 pictures. The phrases: Hello! · Miss you! ·
  Let's play! · See you tomorrow! · Good morning! · Sweet dreams! · Thank you! · You can do it! · Happy
  birthday! · Had a great day! · Won at chess today! · My Pokemon evolved!
- **GIFT**: pick a messenger, then an item from the bag. It leaves your bag when you send it.
- **Invite over**: invite the friend's Pokémon to stay with you for a whole day, a sleepover or a work day (see below).

The board asks before anything goes, then says "Sent! Arrives at the next sync". Both boards need Wi-Fi. Mail
goes out and comes in at the next sync: every 15 minutes on USB, with the weather on battery, or sooner with
**SYNC NOW** at the bottom of the friends page. The friend's row shows how many postcards and gifts are
still on the way; with too many waiting, the board asks you to wait a bit.

On the friend's board the messenger walks onto the main screen and waits with an envelope or a gift box until
someone taps it ("Tap to open"). It shows the postcard or the gift, stays 3 minutes and leaves; a gift goes
into the bag. Postcards and gifts are resent every 4 hours until the friend's board confirms them; a visit is
sent only once. A gift that isn't confirmed within 14 days comes back to your bag ("A gift came back to your
bag"). You can have up to 4 friends. Meeting and mail **give no points**.

**Invite over (a longer stay)**: tap **Invite over** on the friend's page and pick one of three stays. Each one
can only be sent at certain hours (outside them it says "From 7:00"), and its button shows when the guest would
go home. Times round up to the next full hour.

| Stay | Invite between | The friend answers by | Goes home |
| --- | --- | --- | --- |
| A whole day | 7:00 and 20:00 | 12 hours later | 24 hours after saying yes |
| A sleepover | 12:00 and 21:30 | 22:00 | 9:00 the next morning |
| A work day | 6:00 and 14:00 | 15:00 | 17:00, or 2 hours after saying yes if that is later |

The invite travels like a postcard. On the friend's board a messenger brings it ("<friend> invites your
Pokemon!"); they tap **Pick one** and choose who goes (their companion or any farm Pokémon), or **Next time**.
Pokémon out on a treasure hunt can't go. If the companion goes, the board asks for a new one (**Pick a new
companion**), so the farm needs another Pokémon to take its place. While it is away it stays on its own farm
(tapping it says "<Pokémon> is at <friend>'s") and can't be traded. When the stay ends it comes home to the
farm, walks onto the main screen and says "I'm back!" and what it did.

At your place the guest arrives at the next sync ("<friend>'s <Pokémon> came to stay!") and wanders around the
main screen with your companion. Tap it to play together: a ball game on a whole day (tap the ball to kick it),
building a wall on a work day (tap the pile of bricks), and at a sleepover, from 19:00, two little beds by a
lamp (tap the lamp); earlier in the day they play ball, and whenever your companion is asleep they go to bed
too. Playing with a guest cheers your companion up once a day but gives no points. When the time is up it says
"Bye!" and goes home, and on its own board it tells how it went: the goals scored, the bricks laid or the
little beds.

One invite at a time: none while one is waiting for an answer or a guest is staying, and 24 hours between
invites. If the friend says **Next time** or doesn't answer in time, you can invite again straight away. To
invite you need a companion (not an egg, not on a treasure hunt). Nothing changes hands: the guest is only
visiting and always goes home to its own farm. Both boards need this firmware (2026.12.04 or newer).

Mail goes through an internet mailbox, [ntfy.sh](https://ntfy.sh) by default (free, no account). Everything is
encrypted and signed with the key made when the two boards paired, so the mailbox only sees noise. To use your
own mailbox, deploy the free Cloudflare Worker in [`tools/mailbox-worker`](../tools/mailbox-worker/README.md) and
set `MAILBOX_URL` and `MAILBOX_KEY` in `config_private.h`. Friends belong to the save, not the board: move a
save to another board and your friends still know it.

<table><tr><td align="center"><img src="screenshots/en/friends.png" width="220" alt="Friends"><br>Friends</td><td align="center"><img src="screenshots/en/friends_meet.png" width="220" alt="Meet"><br>Meet</td><td align="center"><img src="screenshots/en/friends_menu.png" width="220" alt="A friend nearby"><br>A friend nearby</td></tr></table>

<table><tr><td align="center"><img src="screenshots/en/friends_play.png" width="220" alt="Play together"><br>Play together</td><td align="center"><img src="screenshots/en/friends_mail.png" width="220" alt="A messenger arrives"><br>A messenger arrives</td><td align="center"><img src="screenshots/en/friends_card.png" width="220" alt="Postcard"><br>Postcard</td></tr></table>

## Mega Evolution

Use a **Mega Stone** from the bag: the 41 species that have Mega sprites in PMD
SpriteCollab (Charizard X, Mewtwo Y, Gengar, Lucario, Rayquaza...) Mega Evolve
for 24 hours, then change back. They stay Mega on the farm and when you pick
them from there for your gym team. If your companion has no Mega form, the stone
is greyed out in the bag and can't be tapped. The sprites are `mons/mNNN.bin` on the SD (`tools/pack_pmd.py mega`).
Some Megas from the games, like Blastoise or Charizard Y, aren't in yet because
there are no sprites for them; the guide on the website lists the ones that are.

## Steps from an iPhone

The board can take the day's steps from the iPhone's Health app (handy when the
board stays at home). It has to be on the home Wi-Fi, plugged in or awake on battery
(screen on: press PWR first; once the screen turns itself off it goes offline to save the
battery); the phone on the same network. The code is on the stats page (settings → stats → "Phone
steps code").

In the **Shortcuts** app: Automation → New Automation → **Time of Day** (for
example 9:00 PM, daily) → Run Immediately, with these actions:

1. **Find Health Samples** where Type is **Steps** and Start Date is **Today**.
2. **Calculate Statistics**: **Sum** of the Health Samples.
3. **Get Contents of URL**: `http://tamapoke.local/steps?n=` + the Sum + `&k=` + your code.

The first time iOS asks to allow local network access: allow it. Health data is
locked while the phone is locked, so pick a time when it's usually in use (or
run the shortcut by hand). The board keeps the higher of the phone's count and
its own, so nothing is counted twice.

## Hockey practice from an iPhone

A second shortcut sends minutes of hockey practice (on a SuperDeker or anything
else): **1 point every 5 minutes, up to 6 a day**. Several sessions in a day add up,
the main screen shows today's minutes and points, and the points book counts
them under "other". Keep it on a parent's phone so the points stay honest.

In the **Shortcuts** app, a new shortcut with:

1. **Ask for Input**: type **Number**, prompt "Minutes of hockey practice?".
2. **Get Contents of URL**: `http://tamapoke.local/hockey?min=` + Provided Input + `&k=` + your code (the same one as for steps).
3. **Show Result** (optional): the board answers `{"ok":true,"min":15}`.

Same conditions as the steps: board plugged in or awake, phone on the home Wi-Fi.

## Rewards from a parent's iPhone

A third shortcut lets a parent give points for anything they like (chores, reading,
a good day): **0 to 100 points at a time, with no daily limit**. The board wakes up and
shows "REWARD" with the points, and the points book has a "reward" line. Keep it on
a parent's phone.

In the **Shortcuts** app, a new shortcut with:

1. **Ask for Input**: type **Number**, prompt "How many points? (1-10)".
2. **Get Contents of URL**: `http://tamapoke.local/reward?pts=` + Provided Input + `&k=` + your code (the same one as for steps).
3. **Show Result** (optional): the board answers `{"ok":true,"pts":5}`.

Same conditions as the steps: board plugged in or awake, phone on the same Wi-Fi as the board.


## World and power

- Weather from Open-Meteo: every hour when plugged in, every 3 hours on battery
  (not between 00:00 and 06:00). Rain, snow, fog and storms show on screen and
  affect moods by type; sunrise and sunset drive day and night.
- Seasons, holidays (New Year, Lunar New Year, Lantern Festival, Valentine's,
  Easter, Mother's and Father's Day, Dragon Boat, Canada Day, Mid-Autumn,
  Thanksgiving, Halloween, Christmas) and a birthday (set over serial with
  `BDAY month day`).
- **Standby clock:** plugged in and untouched for 90 seconds, the screen shows
  a large clock with the date and weather.
- Time comes from NTP at boot and every hour.

<table><tr><td align="center"><img src="screenshots/en/scene_snow_night.png" width="220" alt="Snowy night"><br>Snowy night</td><td align="center"><img src="screenshots/en/scene_christmas.png" width="220" alt="Christmas"><br>Christmas</td><td align="center"><img src="screenshots/en/scene_halloween.png" width="220" alt="Halloween"><br>Halloween</td></tr></table>
