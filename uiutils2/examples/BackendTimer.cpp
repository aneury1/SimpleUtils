#include <compose/time/AlarmState.h>
#include <compose/time/TimerState.h>
#include <chrono>
#include <iostream>
#include <thread>

using namespace simpleutils::gui::compose;
using namespace std::chrono_literals;

int main() {
  TimerState timer = TimerState::countdown(2s, 100ms);
  timer.setOnFinished([] { std::cout << "Countdown finished\n"; });
  AlarmState alarm;
  alarm.setOnRing([] { std::cout << "Alarm fired\n"; });
  alarm.armAfter(1500ms);
  timer.start();

  // Replace this loop with your existing backend event loop or scheduler.
  // These state handles deliberately do not create background threads.
  while (!timer.current().finished() || alarm.current().armed()) {
    timer.tick();
    alarm.tick();
    std::cout << '\r' << formatTimer(timer.current(), TimerFormat::Tenths)
              << "   " << std::flush;
    std::this_thread::sleep_for(100ms);
  }
  std::cout << '\n';
}
