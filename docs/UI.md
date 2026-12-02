# NyaLauncy UI conventions

NyaLauncy draws on the PSP debug screen: **68 columns x 34 rows** of 8x8 text.
Everything below lives in `ui.h` / `ui.c`. Follow it when adding a screen.

## Tokens

### Colors (`ui.h`, `0x00BBGGRR`)

| Token | Use |
|---|---|
| `COL_BG` | Background of every screen |
| `COL_SEL` | Background of the selected list row |
| `COL_TEXT` | Normal text |
| `COL_DIM` | Secondary text: descriptions, paths, info notes, legends |
| `COL_LINE` | Dividers and brackets |
| `COL_TITLE` | The "N y a L a u n c y" title |
| `COL_ACCENT` | Pink: cat, cursor `>`, highlights |
| `COL_ACCENT2` | Light blue: screen titles, section names, category names |
| `COL_GOOD` / `COL_WARN` / `COL_BAD` | Success / warning / error, and bar levels |

Never write a hex color outside `ui.h`.

### Layout (`ui.h`)

| Token | Row | Holds |
|---|---|---|
| (header) | 0-3 | Cat, title, version, clock, battery, `USB ON` or `USB mm:ss`, `DEV`, divider |
| `UI_ROW_CONTENT` | 5 | First row of a screen's content |
| `UI_LIST_ROWS` | 22 | List height from row 5 (rows 5-26) |
| `UI_ROW_DETAIL` | 28-29 | Details of the selected item (path, ID) |
| `UI_ROW_STATUS` | 30 | `ui_note()` messages, tips |
| `UI_ROW_FOOTER` | 32-33 | Divider and button legend |

Text is at most `UI_TEXT_W` (66) columns, in **both** languages. Never print
into column 67: the cursor would wrap.

## Components

| Function | What it draws |
|---|---|
| `ui_header(title)` | Clears the screen and draws the header. Put counts in the title, e.g. `Homebrew (7)`. |
| `ui_footer(fmt, ...)` | Button legend on row 33. |
| `ui_item(selected, fmt, ...)` | One full-width list row; selected rows get `COL_SEL` and `>`. |
| `ui_item_at(x, y, w, selected, text)` | A list row at a fixed position and width (main menu). |
| `UiList` + `ui_list_input` + `ui_list_scroll` | Cursor, wrapping, paging (←/→) and scrolling for any list. |
| `ui_note(NOTE(kind, text))` | Status message on `UI_ROW_STATUS`; `NO_NOTE` clears it. |
| `ui_bar(x, y, label, pct, suffix, high_is_good)` | 10-step bar. `high_is_good = 1` for battery, `0` for storage. |
| `ui_section(name)` | A light-blue section heading. |
| `ui_marquee(x, y, w, text, offset)` | Text that scrolls like a news ticker when longer than `w`. |
| `ui_wait_button()` | "Press any button..." and wait. |

### Notes

| Kind | Color | Use for |
|---|---|---|
| `NOTE_INFO` | dim | Neutral info: "Not saved yet", stats, "Refreshes every second" |
| `NOTE_OK` | green | Something worked: "Saved." |
| `NOTE_WARN` | yellow | Needs attention: USB is on, confirm with X again |
| `NOTE_ERROR` | red | Something failed: save or launch errors |

## Button legend

Order: **X (main action) → □ → △ → L/R → START → O back → L+R USB → extras**,
separated by three spaces. Write buttons as `X`, `O`, `[]` (□), `/\` (△).

```
X play   [] pin   L/R category   /\ rescan   O back   L+R USB
```

Global buttons work everywhere and need no screen code: **L+R** (held about a second) toggles USB,
**holding SELECT** opens Nerd Mode.

## Text

- Every visible string is `L("English", "Indonesian")`; lists use
  `[LANG_COUNT][N]` arrays indexed by `g_lang`.
- Screen titles match the menu item that opens the screen.
- The debug font is ASCII only; `text_ascii()` cleans titles read from games.
