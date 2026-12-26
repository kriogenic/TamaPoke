# chess.com points

*This is the core of Mu-Muu's fork, in their words: they built it for their daughter.*

I made this for my daughter. She loves chess, but like any kid she sometimes
loses the drive to practise. So this pet lives on chess: the games she plays on
chess.com turn into points, and the points buy candy, potions, eggs and
accessories for her companion.

**Play on chess.com → the board syncs every night → points buy candy, eggs and
potions → the next morning the pet cheers about yesterday's games.**

- Only real games count: games with 10+ minutes of base time, or daily games.
  Blitz, bullet and games against bots don't. A win gives 10 points, a draw 7
  and a loss 5 (a lost game teaches as much as a won one), and new personal
  bests (rating, tactics, Puzzle Rush) give bonuses, so practice pays off.
- Steps and the small farm harvest give only a trickle of points, so chess
  stays the main way to earn, unless you use the
  [Pokémon GO Plus](pokemon-go-plus.md), which pays for every catch and spin.
- Basic care (food, play, bath, sleep) is always free. Skipping chess never
  hurts the pet; playing just makes its life richer.
- The board syncs once a night, and the next day the pet cheers about
  yesterday's games ("You won 3 games!").
- It only reads chess.com's public data for one username (the
  [Published-Data API](https://www.chess.com/news/view/published-data-api)):
  no login, no password, and nothing is ever posted to chess.com.
- The username goes on the board's Wi-Fi setup page (see [Wi-Fi](install.md#wi-fi)),
  so the web installer build earns chess points too. If you build the firmware
  yourself you can also set a default in `config_private.h` (see
  [Personal settings](install.md#personal-settings)).
