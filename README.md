# 🎵 EmoTune v1.1 — Emotion-Driven Music Recommender

> *Tune out your Emotions*

EmoTune is a console-based music recommendation system written in C that suggests songs based on how you feel. The user selects or describes their current mood, and EmoTune picks a matching track from a built-in library of 400+ songs. It also lets users manage a personal playlist, browse listening history, submit song recommendations for admin review, view play-count rankings, and generate full playlists using an emotional path algorithm — all within a fully styled, color-coded terminal interface.

---

## 📋 Table of Contents

- [Overview](#overview)
- [Data Structures & Algorithms](#data-structures--algorithms)
- [Features](#features)
- [How to Compile and Run](#how-to-compile-and-run)
- [File Structure](#file-structure)
- [Mood Categories](#mood-categories)

---

## Overview

EmoTune maps 8 emotional states — **Happy, Sad, Angry, Scared, Disgusted, Anxious, Surprised, In Love** — plus an open-ended "Others" option to a curated library of songs. It is designed as a final project demonstrating the practical use of multiple data structures and algorithms in a real, interactive application.

Key highlights:
- 400+ pre-seeded songs across 9 mood categories
- Animated splash screen, color-coded UI, and a live "Now Playing" bar
- Persistent storage — users, songs, history, and pending recommendations are all saved to `.txt` files
- Full user authentication with hashed username lookup
- Admin approval queue for user-submitted songs
- Smart playlist generation using Dijkstra's shortest path algorithm on a mood graph

---

## Data Structures & Algorithms

### 📦 Data Structures

| Data Structure | Implementation | Feature It Supports |
|---|---|---|
| **Singly Linked List** | `MusicLibrary` — songs stored as a linked list | Music library browsing, mood-based lookup |
| **Stack (Linked List)** | `HistoryStack` — LIFO listening history | Listening history (last played shown first) |
| **Queue (Linked List)** | `PlaylistQueue` — FIFO song queue | My Playlist (first added plays first) |
| **Stack (Linked List)** | `PendingStack` — LIFO pending requests | Admin approval queue for user-submitted songs |
| **Binary Search Tree** | `bstRoot` — built from song library | Fast song lookup by ID |
| **Hash Table** | `hashTable[211]` with linear probing | O(1) average user login lookup |
| **Graph** | 9-node weighted adjacency matrix of moods | Playlist Generator — mood path finding |
| **Array** | `users[]`, `sortedIds[]`, `matches[]` | User storage, binary search, mood matching |

### ⚙️ Algorithms

| Algorithm | Where It Is Used | Feature It Supports |
|---|---|---|
| **Merge Sort** | `mergeSortSongs()` | Browse Library A–Z by title |
| **Bubble Sort** | `sortByPlayCount()` | Song Rankings by play count |
| **Binary Search** | `binarySearchId()` | Lookup song by ID in Library |
| **BST Search** | `bstSearch()` | Fast song retrieval after binary search |
| **Dijkstra's Shortest Path** | `dijkstra()` on mood graph | Playlist Generator — finds shortest emotional path between two moods |
| **Hash Function (djb2)** | `hashStr()` | Maps usernames to hash table slots for fast login |

---

## Features

| # | Feature | Description |
|---|---|---|
| 1 | **Input My Mood** | Choose from 8 moods or describe your own; get a random matching song |
| 2 | **My Playlist** | Add songs and play them in order using a FIFO queue |
| 3 | **Listening History** | View recently played songs via a LIFO stack |
| 4 | **Song Rankings** | Top 15 most-played songs sorted by play count (Bubble Sort) |
| 5 | **Browse Library** | Browse all songs by ID or A–Z (Merge Sort); look up by ID (Binary Search + BST) |
| 6 | **Recommend a Song** | Submit a song for admin review via the pending stack |
| 7 | **Approve Songs** | Admin approves or rejects user-submitted songs from the pending stack |
| 8 | **Playlist Generator** | Enter your current mood and target mood; Dijkstra finds the shortest emotional path and fills your playlist with songs at every step |

---

## How to Compile and Run

### Requirements

- **Operating System:** Windows (uses `windows.h`, `conio.h`, and Windows Console APIs)
- **Compiler:** GCC via [MinGW-w64](https://www.mingw-w64.org/) or [Dev-C++](https://sourceforge.net/projects/orwelldevcpp/)

### Compile via Command Prompt

Open **Command Prompt** in the project folder and run:

```bash
gcc Final_Project_EmoTune.c -o EmoTune.exe
```

With warnings enabled:

```bash
gcc -Wall -Wextra Final_Project_EmoTune.c -o EmoTune.exe
```

### Compile via Dev-C++

1. Open **Dev-C++**
2. Click **File** → **Open** → select `Final_Project_EmoTune.c`
3. Press **F11** to Compile & Run

### Run

```bash
EmoTune.exe
```

Or double-click `EmoTune.exe` in File Explorer.

### First Run Notes

On the very first launch, the app automatically seeds 400+ songs and creates the required data files:

| File | Purpose |
|---|---|
| `users.txt` | Stores registered user accounts |
| `songs.txt` | Stores the full song library with play counts |
| `pending_songs.txt` | Stores user-submitted song recommendations |

> ⚠️ Do not delete these files between sessions or your data will reset.

---

## File Structure

```
EmoTune/
├── Final_Project_EmoTune.c   # Full source code (single-file project)
├── README.md                 # This file
├── users.txt                 # Auto-generated on first run
├── songs.txt                 # Auto-generated on first run
└── pending_songs.txt         # Auto-generated on first run
```

---

## Mood Categories

| Key | Mood | Example Artists |
|---|---|---|
| A | Happy 😊 | Pharrell Williams, BTS, Katy Perry |
| B | Sad 😢 | Adele, Bon Iver, Billie Eilish |
| C | Angry 😠 | Linkin Park, Metallica, Eminem |
| D | Scared 😨 | Evanescence, My Chemical Romance, Imagine Dragons |
| E | Disgusted 🤢 | Paramore, Billie Eilish |
| F | Anxious 😰 | Twenty One Pilots, Ariana Grande |
| G | Surprised 😲 | The Weeknd, Lady Gaga, Ariana Grande |
| H | In Love 💕 | Ed Sheeran, Bruno Mars, Stevie Wonder |
| I | Others 🎵 | The Beatles, Coldplay, Marconi Union |

---

## Playlist Generator — How It Works

The **Playlist Generator** uses a **weighted mood graph** and **Dijkstra's Shortest Path Algorithm** to build a smooth emotional journey between two moods.

```
Example:  Feeling SAD, want to feel HAPPY

Dijkstra finds:  sad -> anxious -> surprised -> happy

Step 1 — sad      : plays 2 sad songs
Step 2 — anxious  : plays 2 anxious songs
Step 3 — surprised: plays 2 surprised songs
Step 4 — happy    : plays 2 happy songs

Result: 8 songs added to your playlist in emotional order 🎵
```

The mood graph has **9 nodes** (moods) connected by **weighted edges** representing emotional distance. Closer moods have lower weights, making transitions feel natural.
