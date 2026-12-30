-- The face of a character, chosen as it's made. Indexes into the lists eyes,
-- eye_lines and mouths of data/figures.txtpb, as V16 has the other looks.
--
-- NULL for characters from before the choice, whose id picks them.

ALTER TABLE players
  ADD COLUMN eyes TINYINT UNSIGNED NULL,
  ADD COLUMN eye_lines TINYINT UNSIGNED NULL,
  ADD COLUMN mouth TINYINT UNSIGNED NULL,
  ALGORITHM = INSTANT;
