# Validation

Executed using g++ with C++17 in this environment:

- ComponentSeparationTests: passed
- DesktopRetainedTests: passed
- ImageTests: passed
- ThemeTests: passed (17 presets and 136 variant palettes)
- TimerTests: passed
- Independent public header syntax checks (desktop, retained, umbrella): passed

All toolkit-independent translation units were compiled for these tests.
The environment did not contain backendutils Message.h, so an empty, temporary
declaration-only header was used for the headless Compose tests (they do not call
Message methods). This header is not included in the SDK. The desktop/retained
test also passed separately without any substitute headers.

FacturacionSimple's 26 non-platform-printer UI/invoicing translation units
and InvoicePresenterTests passed C++17 syntax checking with actual project
headers and a temporary SQLite declaration. The CMake version macro was
supplied for the two files that use it. The native wx/CUPS/Windows build,
SDK installation and full fiscal integration were not executed here, because
the native build dependencies and CMake are not installed.
