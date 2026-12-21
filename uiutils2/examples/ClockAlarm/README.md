# ClockAlarm

Standalone C++17 example for the installed uiutils SDK with the new time
components. Copy this directory outside the library and build:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="$HOME/.local"
cmake --build build --parallel
./build/bin/ClockAlarm
```

Omit CMAKE_PREFIX_PATH if uiutils is installed in a standard system prefix.
The clock displays local wall time, with 12/24-hour formatting. The alarm accepts
hour, minute and second (24-hour input) and schedules the next local occurrence.
Use "Test in 5 seconds" for a quick demonstration. On firing, it requests the
system bell and displays a modal alert. It is an in-process alarm, so the app
must be running, and the OS may suppress the bell.
