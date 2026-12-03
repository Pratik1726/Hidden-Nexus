from fastapi import FastAPI
from pydantic import BaseModel
import sqlite3
from contextlib import asynccontextmanager

from database import get_connection, initialize_database
from auth import generate_password_hash, verify_password


# python -m uvicorn main:app --host 0.0.0.0 --port 8000


@asynccontextmanager
async def lifespan(app: FastAPI):

    initialize_database()

    print("[AUTH] Database initialized.")

    yield

    print("[AUTH] Server shutting down.")


app = FastAPI(
    title="Hidden Nexus Authentication Server",
    version="1.0",
    lifespan=lifespan
)


# REQUESTS

class RegisterRequest(BaseModel):
    username: str
    password: str


class LoginRequest(BaseModel):
    username: str
    password: str


class LogoutRequest(BaseModel):
    player_id: int


# ENDPOINTS


@app.get("/")
def root():

    return {
        "status": "Online",
        "server": "HiddenNexus Auth Server"
    }


@app.get("/health")
def health():

    return {
        "status": "OK"
    }


# REGISTER


@app.post("/register")
def register(request: RegisterRequest):

    username = request.username.strip()
    password = request.password

    if len(username) < 3:

        return {
            "success": False,
            "message": "Username must be at least 3 characters."
        }

    if len(password) < 8:

        return {
            "success": False,
            "message": "Password must be at least 8 characters."
        }

    if len(password) > 16:

        return {
            "success": False,
            "message": "Password cannot exceed 16 characters."
        }

    connection = get_connection()

    try:

        cursor = connection.cursor()

        # Check if username exists

        cursor.execute(
            "SELECT id FROM players WHERE username = ?",
            (username,)
        )

        existing_player = cursor.fetchone()

        if existing_player:

            return {
                "success": False,
                "message": "Username already exists."
            }

        # Generate password hash

        password_hash, salt = generate_password_hash(password)

        cursor.execute(
            """
            INSERT INTO players
            (username, pass_hash, salt)
            VALUES (?, ?, ?)
            """,
            (username, password_hash, salt)
        )

        connection.commit()

        player_id = cursor.lastrowid

        return {
            "success": True,
            "message": "Account created successfully.",
            "player_id": player_id,
            "username": username
        }

    except sqlite3.Error as error:

        return {
            "success": False,
            "message": "Database error.",
            "error": str(error)
        }

    finally:

        connection.close()


# LOGIN


@app.post("/login")
def login(request: LoginRequest):

    username = request.username.strip()
    password = request.password

    connection = get_connection()

    try:

        cursor = connection.cursor()

        cursor.execute(
            """
            SELECT id, username, pass_hash, salt, is_logged_in
            FROM players
            WHERE username = ?
            """,
            (username,)
        )

        player = cursor.fetchone()

        if not player:

            return {
                "success": False,
                "message": "Invalid username or password."
            }

        # Verify password

        password_correct = verify_password(
            password,
            player["pass_hash"],
            player["salt"]
        )

        if not password_correct:

            return {
                "success": False,
                "message": "Invalid username or password."
            }

        # Check existing login

        if player["is_logged_in"] == 1:

            return {
                "success": False,
                "message": "This account is already logged in on another device."
            }

        # Atomically claim the login

        cursor.execute(
            """
            UPDATE players
            SET is_logged_in = 1
            WHERE id = ? AND is_logged_in = 0
            """,
            (player["id"],)
        )

        connection.commit()

        # Check whether login was successfully claimed

        if cursor.rowcount == 0:

            return {
                "success": False,
                "message": "This account is already logged in on another device."
            }

        return {
            "success": True,
            "message": "Login successful.",
            "player_id": player["id"],
            "username": player["username"]
        }

    except sqlite3.Error as error:

        return {
            "success": False,
            "message": "Database error.",
            "error": str(error)
        }

    finally:

        connection.close()


# LOGOUT


@app.post("/logout")
def logout(request: LogoutRequest):

    connection = get_connection()

    try:

        cursor = connection.cursor()

        cursor.execute(
            """
            UPDATE players
            SET is_logged_in = 0
            WHERE id = ?
            """,
            (request.player_id,)
        )

        connection.commit()

        if cursor.rowcount == 0:

            return {
                "success": False,
                "message": "Player account not found."
            }

        return {
            "success": True,
            "message": "Logout successful."
        }

    except sqlite3.Error as error:

        return {
            "success": False,
            "message": "Database error.",
            "error": str(error)
        }

    finally:

        connection.close()