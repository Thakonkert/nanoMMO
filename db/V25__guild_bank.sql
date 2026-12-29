-- The gold in a guild's bank. A withdrawal takes from it in the guild's
-- transaction, and the saver adds a deposit in the one that writes the bag
-- the gold came from.
ALTER TABLE guilds
  ADD COLUMN gold INT UNSIGNED NOT NULL DEFAULT 0,
  ALGORITHM = INSTANT;

-- Each move of gold into (above 0) or out of (below 0) a guild's bank, which
-- is the log that its members read. The ids are random and come from the game
-- servers, so a move that's saved twice counts once. settled_at is NULL while
-- the gold of a payout isn't in a saved bag, and a world server hands it over
-- until it is. The rows outlive the guild, as a payout can too.
CREATE TABLE guild_gold (
  id BIGINT UNSIGNED NOT NULL PRIMARY KEY,
  guild INT UNSIGNED NOT NULL,
  player INT UNSIGNED NOT NULL,
  gold INT NOT NULL,
  moved_at TIMESTAMP(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  settled_at TIMESTAMP(3) NULL,
  KEY guild_gold_log (guild, moved_at),
  KEY guild_gold_waiting (settled_at)
);
