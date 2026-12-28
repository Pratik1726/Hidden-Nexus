# Hidden Nexus – A Multiplayer Arena Game

**Hidden Nexus** is a computer-science-inspired 1v1 multiplayer arena combat game built with **Unreal Engine 5**, **Python (FastAPI)**, and **SQLite**. Players battle over a Local Area Network (LAN) using combat abilities themed around computer science concepts—including a real-time **Binary Search Tree (BST) puzzle** lock mechanic.

---
<img width="573" height="297" alt="Screenshot 2026-12-27 223305" src="https://github.com/user-attachments/assets/71e8ce10-47e1-43ce-984d-fdd5b4ee0f2c" />

## Download : 
 [Hidden Nexus v1.0](https://github.com/Pratik1726/Hidden-Nexus/releases/tag/v1.0.0)


## Key Features

* **1v1 LAN Multiplayer (Listen Server):** One player hosts the match and acts as the authoritative server while the second player joins over the same local network.
* **Authentication System:** Local user registration and login powered by a Python FastAPI backend and SQLite database using salted `PBKDF2-HMAC-SHA256` password hashing.
* **Combat & Survivability:** Close-range melee combat paired with a dual-bar **Health Point (200 HP)** and **Defense Point (150 DP)** system.
* **CS-Themed Abilities:**
  * **Binary Chain (Alpha):** Fires a chain projectile to stun, pull, spin, or grapple targets.
  * **Float Overflow (Beta):** Manipulates gravity (`0.1x` low-gravity float) to suspend opponents mid-air before slamming them down for heavy damage.
  * **DS Lock (Gamma):** Activates when an opponent's Defense Points reach `0`, trapping them inside a 15-second **15-node Binary Search Tree (BST) puzzle** validated via in-order traversal.
  * **Overclock:** Temporarily boosts Defense Points to `200`, increases damage dealt by `10%`, reduces incoming damage by `10%`, and resets/reduces ability cooldowns.

---

## Tech Stack

| Component | Technology |
| :--- | :--- |
| **Game Engine** | Unreal Engine 5.8 (Blueprints + C++, UMG UI) |
| **Backend API** | Python, FastAPI |
| **Database** | SQLite (`HiddenNexus.db`) |
| **Networking** | Unreal LAN TCP/UDP Replication & HTTP REST API |
| **3D & Tooling** | Blender, Fab Assets, Visual Studio |

---

## Architecture Overview

1. **Authentication Flow:** Unreal Engine UI sends HTTP requests (`POST /register`, `POST /login`) to the FastAPI server, which validates credentials against the local SQLite database.
2. **Matchmaking & Gameplay:** Once authenticated, players create or join a LAN session. The Host acts as the authoritative Listen Server to synchronize movement, combat, cooldowns, and puzzle states.

### API Endpoints
* `GET /` — Root server status
* `GET /health` — Service health check
* `POST /register` — Register a new player account
* `POST /login` — Authenticate an existing player and claim active session
* `POST /logout` — Release an active player session

---

## Prerequisites & Setup

### System & Software Requirements
* **OS:** Windows 10 / 11
* **Game Engine:** Unreal Engine 5.8
* **IDE / Compiler:** Visual Studio (with C++ game development workloads installed)
* **Backend:** Python 3.x with `fastapi` and `uvicorn` installed
* **Graphics:** DirectX 11 / DirectX 12 compatible GPU
* **Network:** Both players connected to the same Local Area Network (LAN)

### Running the Project from Source
1. **Start the Authentication Server:**
   Navigate to the backend folder and start the FastAPI server (this automatically initializes `HiddenNexus.db` on startup):
   ```bash
   python -m uvicorn main:app --host 0.0.0.0 --port 8000
   ```
2. **Configure the Host IP (If Needed):**
   * By default, `UAuthSubsystem` connects to `http://192.168.56.1:8000`.
   * If your Host PC uses a different LAN IP address, update `AuthServerURL` in `AuthSubsystem.cpp` or call `SetAuthServerURL()` in Blueprints before logging in.
3. **Generate Visual Studio Project Files & Open in UE5:**
   * Right-click the `HiddenNexus.uproject` file in the project folder and select **Generate Visual Studio project files** (if opening for the first time).
   * Double-click `HiddenNexus.uproject` to launch the project in **Unreal Engine 5.8** (click **Yes** if prompted to rebuild missing modules).
4. **Play a Multiplayer Match in Editor (PIE) or LAN:**
   * **Single-PC Testing:** Set the Play-In-Editor (PIE) **Number of Players** to `2` and **Net Mode** to **Play As Listen Server**, then press **Play**.
   * **Two-PC LAN Testing:** Open the `.uproject` on both PCs on the same LAN, press **Play**, register/sign in (or use Guest mode), and have Player 1 **Host Match** while Player 2 selects **Join Match**.
---

## Author & Academic Credits

* **Developer:** Pratik Bablu Pandit (Seat No: `510515529`)
* **Project Guide:** Prof. Sanskar Sharma
* **Program:** B.Sc. Computer Science (Semester V) — University of Mumbai (2026–2027)
* **Institution:** Kapol Vidyanidhi College of Hotel Management, Kandivali (W), Mumbai
