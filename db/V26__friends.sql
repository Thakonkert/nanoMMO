-- The characters that a character has added to its friends. A list belongs to
-- one character. The other side has a separate row, or none.
CREATE TABLE friends (
  player INT UNSIGNED NOT NULL,
  friend INT UNSIGNED NOT NULL,
  added_at TIMESTAMP(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  PRIMARY KEY (player, friend),
  CONSTRAINT friends_player FOREIGN KEY (player)
    REFERENCES players (id) ON DELETE CASCADE,
  CONSTRAINT friends_friend FOREIGN KEY (friend)
    REFERENCES players (id) ON DELETE CASCADE
);
