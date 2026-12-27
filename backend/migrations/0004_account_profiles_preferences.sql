-- DARKZ HRZ STORE / D1 migration 0004
-- Adds account profile details and preferences without removing any existing data.
ALTER TABLE users ADD COLUMN display_name TEXT NOT NULL DEFAULT '';
ALTER TABLE users ADD COLUMN bio TEXT NOT NULL DEFAULT '';
ALTER TABLE users ADD COLUMN profile_note TEXT NOT NULL DEFAULT '';
ALTER TABLE users ADD COLUMN private_note TEXT NOT NULL DEFAULT '';
ALTER TABLE users ADD COLUMN preferred_language TEXT NOT NULL DEFAULT 'pt-BR';

CREATE UNIQUE INDEX IF NOT EXISTS idx_users_display_name_unique
  ON users(display_name COLLATE NOCASE)
  WHERE display_name <> '';

CREATE TRIGGER IF NOT EXISTS prevent_display_name_username_collision_insert
BEFORE INSERT ON users
WHEN NEW.display_name <> ''
 AND EXISTS(SELECT 1 FROM users WHERE username=NEW.display_name COLLATE NOCASE)
BEGIN
  SELECT RAISE(ABORT, 'DISPLAY_NAME_TAKEN');
END;

CREATE TRIGGER IF NOT EXISTS prevent_display_name_username_collision_update
BEFORE UPDATE OF display_name ON users
WHEN NEW.display_name <> ''
 AND EXISTS(SELECT 1 FROM users WHERE id<>NEW.id AND username=NEW.display_name COLLATE NOCASE)
BEGIN
  SELECT RAISE(ABORT, 'DISPLAY_NAME_TAKEN');
END;
