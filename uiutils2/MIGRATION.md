# Native and retained component migration

This release adds the native and retained APIs required by Facturación Simple.
The implementation is migrated from the existing SimpleTran GUI source.
The old GUI and Core dependencies are not needed by these modules.

| Previous include | New include |
|---|---|
| simpletran/gui/Desktop.hpp | uiutils/desktop/Desktop.hpp |
| simpletran/gui/desktop/BusinessTheme.hpp | uiutils/desktop/BusinessTheme.hpp |
| simpletran/gui/desktop/BarChart.hpp | uiutils/desktop/BarChart.hpp |
| simpletran/gui/Application.hpp | uiutils/retained/Application.hpp |
| simpletran/gui/Component.hpp | uiutils/retained/Component.hpp |
| simpletran/gui/controls/Input.hpp | uiutils/retained/controls/Input.hpp |
| simpletran/gui/controls/Table.hpp | uiutils/retained/controls/Table.hpp |

Use `simpleutils::gui::desktop` for native controls,
`simpleutils::gui::retained` for retained components, and
`simpleutils::gui::compose` for declarative screens. Do not mix unqualified
names from these APIs. The retained modal window API can be used from the
native desktop event loop, as in Facturación Simple.

Native desktop programs use `DesktopApp::run()`. Standalone Compose
programs use `compose::run()`. A single application must not launch two
independent wxWidgets event loops.

The migration adds a headless retained-component contract test, including
lifecycle, events, typed values, validation, themes, table selection and
UTF-8 code point counting. Full wxWidgets build/runtime validation requires
a native development environment.
