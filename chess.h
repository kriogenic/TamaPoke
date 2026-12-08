#pragma once
#include <stdint.h>
#include <ArduinoJson.h>

// Shop points earned playing chess on chess.com (public API,
// no login). The board syncs once a day (midnight): it downloads the stats and
// the month's archive, and adds whatever is new since last time.
//
// Games: only those with a base of 10 min or more (and daily correspondence ones); the
// untimed ones ("-", against chess.com's bots) don't count. Win = 10,
// draw = 7, loss (any other ending) = 5: losing teaches too, and this way
// losing on purpose to drop rating doesn't pay. Records: new best rapid
// or daily +20, each new hundred in rapid +50, tactics record +10,
// Puzzle Rush record +10. The first sync only notes the marks
// (it doesn't pay for the past).
//
// The account is entered in the Wi-Fi portal (NVS "chess"/"user"); if there is none,
// config_private.h's one is used (CHESS_USER). Changing account starts
// over as if it were the first time.

#include <stddef.h>
#include "config.h"  // CHESS_USER

#define CHESS_USER_MIN 3   // chess.com usernames: 3 to 25 characters
#define CHESS_USER_MAX 25

#define PTS_LOSS 5
#define PTS_DRAW 7
#define PTS_WIN 10
#define PTS_BEST_RATING 20
#define PTS_HUNDRED 50
#define PTS_TACTICS_BEST 10
#define PTS_RUSH_BEST 10
#define CHESS_MIN_BASE_SECS 600

// what has already been counted (saved in NVS)
struct ChessState {
  uint32_t watermark = 0;  // end_time (UTC) of the last counted game
  bool baseline = false;   // the initial stats marks have been taken
  uint16_t bestRapid = 0, bestDaily = 0, hundredRapid = 0, tacticsHigh = 0, rushBest = 0;
  char owner[CHESS_USER_MAX + 1] = "";  // account these marks belong to ("" = from before it was set)
};

// summary of one sync (shown the next day)
struct ChessReport {
  uint16_t games = 0, wins = 0;
  int32_t gamePts = 0, bonusPts = 0;
  bool newBestRapid = false, newBestDaily = false, newTactics = false, newRush = false;
  uint16_t hundreds = 0;   // new hundreds passed in rapid
  uint32_t newestEnd = 0;  // end_time of the most recent counted game
  int32_t total() const { return gamePts + bonusPts; }
};

// username as typed -> lowercase into out (cap >= CHESS_USER_MAX + 1).
// Only letters, digits, _ and -, from CHESS_USER_MIN to CHESS_USER_MAX. false if invalid.
bool chessNormUser(const char *in, char *out, size_t cap);
// the account being synced: the portal's or, if none, CHESS_USER. false if neither
bool chessAccount(char *out, size_t cap);
inline bool chessHasAccount() {
  char u[CHESS_USER_MAX + 1];
  return chessAccount(u, sizeof(u));
}
// the portal's one (already normalised); "" clears it and CHESS_USER applies again
void chessSaveUser(const char *user);
// before syncing. If the marks belong to another account, start over
// as the first time (only the marks are noted, not paid). With no marks
// taken, counting starts from todayUtc (today's local midnight, in UTC), but
// the watermark never goes back: what was counted is never paid twice. The
// marks from before the account was set belonged to legacyOwner (CHESS_USER).
// true if the account changed.
bool chessPrepare(ChessState &st, const char *user, const char *legacyOwner, uint32_t todayUtc);

// does a game with this time_control count? ("600", "900+10", "1/259200", "-")
bool chessCountsTimeControl(const char *tc);
// points for a counting game by the player's "result" on chess.com:
// "win" = PTS_WIN; draws ("agreed", "repetition", "stalemate", "insufficient",
// "50move", "timevsinsufficient") = PTS_DRAW; anything else (a loss) = PTS_LOSS
int32_t chessGamePoints(const char *result);
// ArduinoJson filter for the monthly archive (only the fields that are used)
void chessArchiveFilter(JsonDocument &filter);
// adds up the new games (end_time > st.watermark) of st.owner in a monthly archive
void chessScoreArchive(JsonVariantConst archive, const ChessState &st, ChessReport &rep);
// /stats marks: the first time it only notes them; after that it pays the records
void chessScoreStats(JsonVariantConst stats, ChessState &st, ChessReport &rep);
// after adding the points: moves the watermark forward so nothing is counted twice
void chessCommit(ChessState &st, const ChessReport &rep);
// the archive for month (y, m) was downloaded whole and is from before the current month (yNow, mNow) in UTC: that month
// won't change any more, so the watermark moves to its last second even if there were no new games.
// Without this, after more than 3 months without playing the same 3 old months were always downloaded and never the current one
void chessArchiveDone(ChessState &st, int y, int m, int yNow, int mNow);

void chessLoad(ChessState &st);
void chessSave(const ChessState &st);
// what the last good sync brought (to report it later, e.g. Stack-chan);
// day = local day (wall epoch / 86400). false if there hasn't been one yet.
void chessSaveReport(const ChessReport &rep, uint32_t day);
bool chessLoadReport(ChessReport &rep, uint32_t &day);
