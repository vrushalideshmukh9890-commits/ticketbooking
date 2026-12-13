# SkyBook — Flight Reservation System

SkyBook is a Data Structures mini project built with a C++ backend and an HTML/CSS/JavaScript frontend. It runs locally on Windows 10/11 and does not require a database server.

## Features

- Search flights by departure city, destination, and travel date.
- Sort flights by price or journey duration.
- Book a seat using passenger name and email.
- Receive a unique PNR for a reservation.
- Look up or cancel a booking using its PNR.
- Prevent duplicate seat reservations for the same flight and date.
- Add passengers to a FIFO waiting list when a flight is full.
- Persist bookings in `cpp/data/bookings.txt`.
- Promote a waiting-list passenger when a confirmed booking is cancelled.
- Responsive interface and a project section explaining the data structures.

## Requirements

- Windows 10 or Windows 11
- MinGW-w64 `g++` compiler
- A modern browser

If you use MSYS2, the compiler is commonly located at `C:\msys64\mingw64\bin\g++.exe`. Add `C:\msys64\mingw64\bin` to your Windows PATH, then reopen the terminal.

## Run the project

1. Extract the ZIP file.
2. Open the extracted `SkyBook_Project` folder.
3. Double-click `run.bat`.
4. Wait for `Build successful` and `SkyBook is running at http://localhost:8080`.
5. Open `http://localhost:8080` in Chrome or Edge.
6. Keep the black terminal window open while using the website.

To stop the server, press `Ctrl+C` in the terminal.

## Compile manually

Open Command Prompt in the project root and run:

```bat
g++ -std=c++17 -O2 cpp\src\main.cpp -o SkyBookServer.exe -lws2_32
SkyBookServer.exe
```

## Folder structure

```text
SkyBook_Project/
├── cpp/
│   ├── include/
│   ├── lib/
│   ├── src/main.cpp
│   └── data/bookings.txt
├── docs/
│   ├── README.md
│   ├── PROJECT_REPORT.md
│   └── DATA_STRUCTURES.md
├── frontend/
│   ├── index.html
│   ├── css/style.css
│   ├── js/script.js
│   └── assets/images/
├── .gitignore
├── README.md
└── run.bat
```

## Troubleshooting

- **`g++ is not recognized`:** install/configure MinGW-w64 and add its `bin` folder to PATH, then reopen the terminal.
- **Port 8080 is already occupied:** close another local server using port 8080, then run `run.bat` again.
- **The page says it cannot connect:** make sure the terminal is still open and says the server is running. Use `http://localhost:8080`, not by opening `index.html` directly.
- **Changes do not appear:** refresh the browser with `Ctrl+F5`.
- **Reset saved bookings:** stop the server, delete `cpp/data/bookings.txt`, then start `run.bat` again. This deletes saved booking records.

## Notes

The flight schedule and fares are sample project data, not live airline inventory. Booking records are stored locally in a tab-separated text file. This is an educational demonstration, not a production payment or airline system.
