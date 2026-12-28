# Hidden Nexus – A Multiplayer Arena Game

**Hidden Nexus** is a computer-science-inspired 1v1 multiplayer arena combat game built with **Unreal Engine 5**, **Python (FastAPI)**, and **SQLite**. Players battle over a Local Area Network (LAN) using combat abilities themed around computer science concepts—including a real-time **Binary Search Tree (BST) puzzle** lock mechanic.

---

## Gameplay

<img width="573" height="297" alt="Screenshot 2026-12-27 223305" src="https://github.com/user-attachments/assets/71e8ce10-47e1-43ce-984d-fdd5b4ee0f2c" />

## Download (Windows)

[Hidden Nexus v1.0.0](https://github.com/Pratik1726/Hidden-Nexus/releases/tag/v1.0.0)

### How to Play
1. Download the Windows zip and extract the whole folder.
2. Run the game. Allow it through Windows Firewall if asked.
3. For a match, use two PCs on the same local network.
4. Start matchmaking on the first PC and wait until it enters the arena (about 15 seconds), then start it on the second.

---

## Key Features

* **1v1 LAN Multiplayer (Listen Server):** One player hosts the match and acts as the authoritative server while the second player joins over the same local network.
* **Automatic LAN Matchmaking:** The game searches for a LAN session and hosts one itself if none is found.
* **Authentication System (in source, not used in the v1.0.0 build):** Local user registration and login powered by a Python FastAPI backend and SQLite database using salted `PBKDF2-HMAC-SHA256` password hashing.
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

1. **Matchmaking & Gameplay:** The game searches for a LAN session every 5 seconds. If none is found within 15 seconds, it creates one and becomes the authoritative Listen Server, synchronizing movement, combat, cooldowns, and puzzle states.
2. **Authentication (source only):** `UAuthSubsystem` sends HTTP requests (`POST /register`, `POST /login`) to the FastAPI server, which validates credentials against the local SQLite database.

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
1. **Open the project:** Right-click the `.uproject` file, select **Generate Visual Studio project files** (first time only), then open it in **Unreal Engine 5.8**. Click **Yes** if prompted to rebuild missing modules.
2. **Test on a single PC:** In the Play settings, set **Number of Players** to `2` and **Net Mode** to **Play Standalone**, press **Play**, and start matchmaking in one window first, then the other.
3. **Authentication server (optional):** From the backend folder, run:
   ```bash
   python -m uvicorn main:app --host 0.0.0.0 --port 8000
   ```
   This creates `HiddenNexus.db` on startup. Set `AuthServerURL` in `AuthSubsystem.cpp` (or call `SetAuthServerURL()`) to `http://<server-PC-local-IP>:8000`.

---

## Known Limitations
* Matchmaking has been tested with two game instances on one PC; separate-PC setups may need firewall or router changes.
* If both players start matchmaking at the same time, both may become hosts.
* Android is experimental: it runs, but cannot yet join a PC and has no touch controls.
* The v1.0.0 build does not include the login screen.

---

## Author & Academic Credits

* **Developer:** Pratik Bablu Pandit
* **Project Guide:** Prof. Sanskar Sharma
* **Program:** B.Sc. Computer Science (Semester V) — University of Mumbai (2026–2027)
* **Institution:** Kapol Vidyanidhi College of Hotel Management, Kandivali (W), Mumbai
