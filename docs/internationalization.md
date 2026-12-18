# Interface Languages and Translation

[简体中文](internationalization.zh-CN.md)

## Current Scope

Settings offers **Follow system**, **Simplified Chinese**, and **English**. Selection applies immediately and persists. Standalone protocol applications do not load the suite settings page. Their title-bar settings dialog exposes the same language choices, theme modes, and log diagnostics; the **About** dialog shows version and path information. Applications keep separate `interface/language` settings.

Translation covers application navigation, the home and settings pages, standalone mode selectors and title-bar dialogs, IEC 104 clients and servers (including simulated point values, the protocol test matrix, and points under test), IEC 61850 clients and servers, network diagnostics, file analysis, point-table import, the Modbus RTU diagnostic prototype, product-side `tr()` messages, and the shared communication log. Both catalogs cover product modules, but coverage varies by screen. Review both catalogs before merging new interface text.

Existing log summaries, errors, and import results retain the language in which they were generated. Switching languages does not reinterpret history. Protocol events, parser errors, and engineering fields returned by PowerCommCore stay in their original form. Future product-layer localization should use stable error codes and parameters, never reverse-match an error string to infer its meaning.

## Services and Lifecycle

- `src/services/language/LanguageService` manages `QTranslator`. It writes `system`, `zh-CN`, or `en` to `interface/language` through the shared Settings Service. It never accesses protocol objects.
- The QML host registers a foreign singleton via `languageqmltypes.h`. Production applications use one QML engine and one language service. The translator is process-wide; multiple engines cannot select different languages in one process.
- In the full suite, change the language in Settings. Standalone protocol tools offer the same choices in the `ProtocolApplicationWindow` title-bar dialog. The `ThemeModeList` labels are translated in their own context. Switching calls `QQmlEngine::retranslate()` to refresh the existing page rather than rebuilding it.
- The application creates the language service before loading the page. The QML engine manages its lifetime. Retranslation neither reloads components nor disconnects communications.
- The first launch follows the system. The service matches English or Simplified Chinese in system UI language preference order, otherwise it falls back to English. Traditional Chinese is not automatically mapped to Simplified Chinese. System languages are resolved at startup or when selecting **Follow system** again; OS preference changes are not monitored live.
- An invalid saved value falls back to the system setting. Invalid runtime input returns failure without changing preferences. A replacement catalog loads before the old translator is removed. A load failure preserves the current language and shows an error in Settings.
- C++ connection state, point types, quality, and network test state refresh via application `LanguageChange` events. Models are not rebuilt and data is not collected again. Navigation keeps the same component instances and changes only the labels.
- Business values in combo boxes stay stable. `AppComboBox.translationContext` affects only display text, not filters, point types, quality, or address conversion.

## Catalogs and Development Rules

The catalogs are `src/resources/translations/powercommtoolsen.ts` and `src/resources/translations/powercommtoolszhcn.ts`. LinguistTools generates `.qm` files at build time. The `powercommtools_language` target embeds them under `/i18n`; an installation does not depend on a development directory or external catalog files.

Use English source text with `qsTr()` or `tr()` for new user-facing strings. Use placeholders such as `%1` rather than concatenating sentences. Existing Chinese source strings remain to avoid broad changes to business code and tests. Both catalogs provide explicit translations for those strings. Qt falls back to the source text for a missing entry, so missing legacy translations can still display Chinese. Update both catalogs when source text changes.

Mark strings in stable models with `QT_TR_NOOP()` and display them through `qsTranslate()` in the correct context. The context must match the extracted QML filename or C++ class. The shared four-category mapping is the exception: `iec104corecontract.cpp` uses the namespace context `Iec104Shared` so IEC 104 client and server share one mapping. Do not translate protocol identifiers (IOA, COT, ASDU, STARTDT, etc.), user-defined point names, or data. Changing the language never calls `QLocale::setDefault()` and does not change number formats, time zones, dates, or export field contracts. Raw logs and exports are not rewritten.

Update catalogs through the explicit target in a configured build directory; it does not build the application:

```powershell
cmake --build .build/languagetestsqt610 --config Debug --target powercommtools_translations_update
```

Then review both `.ts` files in Qt Linguist. Regular builds compile the catalogs without rewriting them. The source extraction list recursively includes QML and C++ under `src/app`, `src/qml`, `src/modules`, and `src/services`. New modules and standalone application entry points do not require separate directory registration, but their production sources still need to be included in the proper CMake target.

## Terminology

| Chinese term | English |
| --- | --- |
| 遥信 | Indications; use Single-point indication for a single point |
| 遥测 | Measurements |
| 遥控 | Controls |
| 遥调 | Setpoints |
| 总召唤 | General interrogation |
| 完整性扫描 | Integrity scan |
| 网卡 | Network adapter; shorten to Adapter where space is limited |
| 点表 | Point table |
| 公共地址 | Common address (CA) |
| 信息体地址 | Information object address (IOA) |
| 品质 / 质量 | Quality |
| 非当前值 | Not topical |
| 主动上送 | Spontaneous transmission |

## Verification

The language-only tests do not depend on protocol modules and do not build or run the main application:

```powershell
cmake -S tests/language -B .build/languagetestsqt610 -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=<Qt6.10-directory>
cmake --build .build/languagetestsqt610 --config Debug --target languageservicetest --parallel 4
ctest --test-dir .build/languagetestsqt610 -C Debug -R "^languageservice$" --output-on-failure
```

`languageservice` covers system matching, fallbacks, invalid choices, persistence and restoration, repeated switching, in-place settings updates, catalog completeness, leftover Chinese in the English catalog, and placeholders. `applicationnavigation` covers in-place switching on the Network Diagnostics, File Analysis, and IEC 61850 Client pages and while a real local IEC 104 connection is active. The controllers, connections, data, selected points, filters, and workspace must remain unchanged; model displays update by notification.

Use the separate full test directory described in the [build guide](build.md), build `applicationnavigationtest` explicitly, and select `^applicationnavigation$`. The build guide lists other regression targets for affected controls and modules.
