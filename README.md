# Smart Study Duration Recorder

A modern, minimalist study timer web application with session tracking.

## Project Structure

```
project.send/
├── index.html                 # Frontend (study timer UI)
├── server.cpp                # Backend (C++ HTTP server)
├── run-server.bat            # Batch file to compile and run
├── project 1.cpp             # Original C++ student record system
├── output/                   # Compiled executables
└── *.txt                     # Student records (auto-created)
```

## Quick Start

### 1️⃣ Compile and Run the Server

**On Windows:**
```bash
double-click run-server.bat
```

Or manually:
```bash
g++ -Wall -Wextra -std=c++11 -o output\server.exe server.cpp -lws2_32
output\server.exe
```

### 2️⃣ Open in Browser

Once the server is running and shows:
```
[SERVER] Listening... Open your browser to http://localhost:3000
```

Open your browser and navigate to:
```
http://localhost:3000
```

To open the app from a phone or another device on the same Wi-Fi, use your PC's local IP address:
```
http://192.168.29.137:3000
```

If the phone cannot connect, allow `server.exe` through Windows Firewall for private networks.

## Features

✅ **Study Timer** - Track focus sessions with a circular progress ring  
✅ **Session Logging** - Automatic save of study sessions (min. 5 seconds)  
✅ **Statistics** - Total sessions, total time today, best session  
✅ **Subject Tracking** - Label each study session  
✅ **Motivation Quotes** - Random quotes while studying  
✅ **Data Persistence** - Sessions stored in memory during runtime  
✅ **Shared Accounts** - Usernames and passwords are saved in `accounts.txt` so different users can log in with different passwords

## How to Use

1. **Enter Subject/Task** - Type what you're studying (optional)
2. **Click Start** - Begin your study session
3. **Click Pause** - Pause/resume the timer
4. **Click Reset** - Stop and save session
5. **View Stats** - Check your progress in the stats boxes

## API Endpoints

The backend provides these endpoints:

| Method | Endpoint | Description |
|--------|----------|-------------|
| GET    | `/api/sessions` | Get all sessions and stats |
| POST   | `/api/sessions` | Save a new study session |
| GET    | `/` | Serve index.html |

### GET /api/sessions Response
```json
{
  "sessions": 5,
  "totalToday": 3600,
  "best": 1200,
  "logs": [
    {
      "subj": "Math Chapter 5",
      "secs": 1200,
      "timeStr": "14:30"
    }
  ]
}
```

### POST /api/sessions Request
```
Form Data:
- subj: Study subject (string)
- secs: Duration in seconds (number)
- day: Day name (string)
- date: Day of month (number)
- month: Month (number)
- year: Year (number)
- start: Start time (unix timestamp)
- end: End time (unix timestamp)
```

## Technical Stack

- **Frontend**: HTML5 + CSS3 + Vanilla JavaScript
- **Backend**: C++ with Windows Sockets (Winsock2)
- **Protocol**: HTTP/1.1
- **Port**: 3000

## System Requirements

- Windows 7+ (uses Winsock2)
- MinGW/G++ compiler (or any C++ compiler with Winsock2 support)
- Modern web browser

## Troubleshooting

### Server won't compile
- Make sure you have MinGW/G++ installed
- Check that `g++` is in your PATH

### Port 3000 already in use
- Edit `server.cpp` and change `#define PORT 3000` to another port
- Recompile and run

### Sessions not saving
- Make sure the app runs for at least 5 seconds to save
- Check browser console (F12) for errors

## Files Modified

- `front. html.cpp` → Extracted to `index.html` (proper HTML file)
- `project 1.cpp` → Original student record system (reference)
- `server.cpp` → New HTTP backend server

## Notes

- Sessions are stored in memory; data clears when server restarts
- Keep `accounts.txt` in the project folder if you want existing users and passwords to stay active
- To persist data across restarts, modify `server.cpp` to save to files
- The frontend expects CORS headers; server includes them by default

---

**Happy studying! 📖✨**
