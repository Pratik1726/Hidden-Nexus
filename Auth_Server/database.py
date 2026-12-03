import sqlite3
from pathlib import Path


DB_PATH = Path(__file__).parent / "HiddenNexus.db"


def get_connection():
    connection = sqlite3.connect(DB_PATH)
    connection.row_factory = sqlite3.Row
    return connection


def initialize_database():

    connection = get_connection()
    cursor = connection.cursor()

    # Create players table
    cursor.execute("""
        CREATE TABLE IF NOT EXISTS players (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            username TEXT UNIQUE NOT NULL,
            pass_hash TEXT NOT NULL,
            salt TEXT NOT NULL,
            created_at TEXT DEFAULT CURRENT_TIMESTAMP,
            is_logged_in INTEGER DEFAULT 0
        )
    """)

    # Check whether is_logged_in column exists
    cursor.execute("PRAGMA table_info(players)")

    columns = [column["name"] for column in cursor.fetchall()]

    # Add column if missing
    if "is_logged_in" not in columns:

        cursor.execute("""
            ALTER TABLE players
            ADD COLUMN is_logged_in INTEGER DEFAULT 0
        """)

    connection.commit()
    connection.close()