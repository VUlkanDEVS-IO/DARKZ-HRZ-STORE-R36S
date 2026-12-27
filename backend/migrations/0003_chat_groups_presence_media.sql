-- DARKZ HRZ STORE social expansion / 0003
ALTER TABLE users ADD COLUMN last_seen_at INTEGER NOT NULL DEFAULT 0;
ALTER TABLE messages ADD COLUMN message_type TEXT NOT NULL DEFAULT 'text';
ALTER TABLE messages ADD COLUMN media_url TEXT;
CREATE TABLE IF NOT EXISTS chat_groups (
 id INTEGER PRIMARY KEY AUTOINCREMENT,
 owner_id TEXT NOT NULL,
 name TEXT NOT NULL,
 created_at INTEGER NOT NULL,
 updated_at INTEGER NOT NULL,
 FOREIGN KEY(owner_id) REFERENCES users(id) ON DELETE CASCADE
);
CREATE TABLE IF NOT EXISTS chat_group_members (
 group_id INTEGER NOT NULL,
 user_id TEXT NOT NULL,
 member_role TEXT NOT NULL DEFAULT 'member' CHECK(member_role IN ('owner','admin','member')),
 joined_at INTEGER NOT NULL,
 PRIMARY KEY(group_id,user_id),
 FOREIGN KEY(group_id) REFERENCES chat_groups(id) ON DELETE CASCADE,
 FOREIGN KEY(user_id) REFERENCES users(id) ON DELETE CASCADE
);
CREATE TABLE IF NOT EXISTS chat_group_messages (
 id INTEGER PRIMARY KEY AUTOINCREMENT,
 group_id INTEGER NOT NULL,
 sender_id TEXT NOT NULL,
 body TEXT NOT NULL DEFAULT '',
 message_type TEXT NOT NULL DEFAULT 'text' CHECK(message_type IN ('text','gif')),
 media_url TEXT,
 created_at INTEGER NOT NULL,
 is_deleted INTEGER NOT NULL DEFAULT 0,
 deleted_at INTEGER,
 deleted_by TEXT,
 FOREIGN KEY(group_id) REFERENCES chat_groups(id) ON DELETE CASCADE,
 FOREIGN KEY(sender_id) REFERENCES users(id) ON DELETE CASCADE,
 FOREIGN KEY(deleted_by) REFERENCES users(id)
);
CREATE INDEX IF NOT EXISTS idx_users_last_seen ON users(last_seen_at);
CREATE INDEX IF NOT EXISTS idx_messages_pair_id ON messages(sender_id,receiver_id,id);
CREATE INDEX IF NOT EXISTS idx_cgm_group_id_id ON chat_group_messages(group_id,id);
CREATE INDEX IF NOT EXISTS idx_cgm_group_sender_created ON chat_group_messages(group_id,sender_id,created_at);
CREATE INDEX IF NOT EXISTS idx_cgm_user_groups ON chat_group_members(user_id,group_id);