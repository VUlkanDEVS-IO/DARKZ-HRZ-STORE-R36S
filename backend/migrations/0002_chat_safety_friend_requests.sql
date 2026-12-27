-- DARKZ HRZ STORE / D1 migration 0002
-- Adds request-based friends, chat safeguards and moderation without deleting existing accounts or messages.

ALTER TABLE users ADD COLUMN role TEXT NOT NULL DEFAULT 'user';
ALTER TABLE users ADD COLUMN muted_until INTEGER NOT NULL DEFAULT 0;
ALTER TABLE users ADD COLUMN is_banned INTEGER NOT NULL DEFAULT 0;
ALTER TABLE users ADD COLUMN last_msg_at INTEGER NOT NULL DEFAULT 0;

ALTER TABLE messages ADD COLUMN is_deleted INTEGER NOT NULL DEFAULT 0;
ALTER TABLE messages ADD COLUMN deleted_at INTEGER;
ALTER TABLE messages ADD COLUMN deleted_by TEXT;

CREATE TABLE IF NOT EXISTS friend_blocks (
  blocker_id TEXT NOT NULL,
  blocked_id TEXT NOT NULL,
  created_at INTEGER NOT NULL,
  PRIMARY KEY(blocker_id, blocked_id),
  FOREIGN KEY(blocker_id) REFERENCES users(id) ON DELETE CASCADE,
  FOREIGN KEY(blocked_id) REFERENCES users(id) ON DELETE CASCADE,
  CHECK(blocker_id <> blocked_id)
);

CREATE TABLE IF NOT EXISTS reports (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  message_id INTEGER NOT NULL,
  reporter_id TEXT NOT NULL,
  reported_user_id TEXT NOT NULL,
  reason TEXT NOT NULL CHECK(reason IN ('spam','harassment','inappropriate','suspicious_link','other')),
  status TEXT NOT NULL DEFAULT 'open' CHECK(status IN ('open','resolved','ignored')),
  created_at INTEGER NOT NULL,
  UNIQUE(message_id, reporter_id),
  FOREIGN KEY(message_id) REFERENCES messages(id) ON DELETE CASCADE,
  FOREIGN KEY(reporter_id) REFERENCES users(id) ON DELETE CASCADE,
  FOREIGN KEY(reported_user_id) REFERENCES users(id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS mod_logs (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  moderator_id TEXT NOT NULL,
  action TEXT NOT NULL,
  target_user_id TEXT,
  target_message_id INTEGER,
  details TEXT NOT NULL DEFAULT '',
  created_at INTEGER NOT NULL,
  FOREIGN KEY(moderator_id) REFERENCES users(id),
  FOREIGN KEY(target_user_id) REFERENCES users(id)
);

CREATE TABLE IF NOT EXISTS chat_settings (
  id INTEGER PRIMARY KEY CHECK(id=1),
  paused INTEGER NOT NULL DEFAULT 0 CHECK(paused IN (0,1)),
  slow_mode_seconds INTEGER NOT NULL DEFAULT 2,
  links_blocked INTEGER NOT NULL DEFAULT 1 CHECK(links_blocked IN (0,1)),
  max_message_length INTEGER NOT NULL DEFAULT 300,
  min_account_age_seconds INTEGER NOT NULL DEFAULT 300,
  updated_at INTEGER NOT NULL DEFAULT 0,
  updated_by TEXT
);

INSERT OR IGNORE INTO chat_settings(id,paused,slow_mode_seconds,links_blocked,max_message_length,min_account_age_seconds,updated_at)
VALUES(1,0,2,1,300,300,unixepoch());

CREATE INDEX IF NOT EXISTS idx_friends_pending_target ON friends(friend_id,status,created_at DESC);
CREATE INDEX IF NOT EXISTS idx_friends_pending_sender ON friends(user_id,status,created_at DESC);
CREATE INDEX IF NOT EXISTS idx_friend_blocks_blocked ON friend_blocks(blocked_id,blocker_id);
CREATE INDEX IF NOT EXISTS idx_reports_status_created ON reports(status,created_at DESC);
CREATE INDEX IF NOT EXISTS idx_reports_reported_user ON reports(reported_user_id,created_at DESC);
CREATE INDEX IF NOT EXISTS idx_mod_logs_created ON mod_logs(created_at DESC);
CREATE INDEX IF NOT EXISTS idx_messages_deleted_lookup ON messages(id,is_deleted);
