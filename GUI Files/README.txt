How to run (Qt Creator)

1. Download the project folder from Google Drive.
2. Open CMakeLists.txt in Qt Creator and select the kit Desktop Qt 6 MinGW 64-bit.
3. Press Run.


Files

legacy_game_logic/  - the games' code, working with no changes.
gui/gamesession.*   - the link between the GUI and the game classes.
gui/mainwindow.*    - the screen drawing, following the design in the PDF.


Running the .exe outside Qt Creator

Use windeployqt, and keep dic.txt next to the .exe.