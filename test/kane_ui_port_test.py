"""TDD tests for porting the EEZ "main" (clock/weather) page into the kane board.

The reference project is esp32-jason-1-suping-202601. After it goes online the
device shows the EEZ Studio page (screens.c -> objects.main) with the clock, the
date and a weather card; while a conversation is running it shows the standard
chat page instead.

This file is run as a plain python script (there is no native host C++ compiler
on this machine), so it combines:

  1. logic mirrors of the pure C++ helpers (weekday translation, time/date
     formatting, page gating), and
  2. integration checks that assert the real sources contain the expected wiring.

Usage: python test/kane_ui_port_test.py
"""

import os
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))

passed = 0
failed = 0


def check(cond, msg):
    global passed, failed
    if cond:
        passed += 1
    else:
        failed += 1
        print(f"FAIL: {msg}")


def read_source(rel_path):
    with open(os.path.join(ROOT, rel_path), "r", encoding="utf-8") as handle:
        return handle.read()


def check_file_contains(rel_path, needle, msg):
    try:
        content = read_source(rel_path)
    except OSError as err:
        check(False, f"{msg} (cannot read {rel_path}: {err})")
        return
    check(needle in content, f"{msg} (missing {needle!r} in {rel_path})")


# ---------------------------------------------------------------------------
# Logic mirrors
# ---------------------------------------------------------------------------

WEEKDAY_MAP = {
    "Monday": "周一",
    "Tuesday": "周二",
    "Wednesday": "周三",
    "Thursday": "周四",
    "Friday": "周五",
    "Saturday": "周六",
    "Sunday": "周日",
}


def english_to_chinese_weekday(name):
    return WEEKDAY_MAP.get(name, "未知")


def format_time(hour, minute, second):
    return f"{hour:02d}:{minute:02d}:{second:02d}"


def format_date(month, day, weekday_en):
    return f"{month:02d}月{day:02d}日 {english_to_chinese_weekday(weekday_en)}"


def set_time_should_refresh(current_page_is_main):
    """SetTime must only refresh the labels while the main page is shown."""
    return current_page_is_main


def set_page_target(page, current_page):
    """SetPage('main')/SetPage('screen') reloads only when the page differs."""
    return None if page == current_page else page


def test_weekday_all_names():
    for eng, chn in WEEKDAY_MAP.items():
        check(english_to_chinese_weekday(eng) == chn, f"{eng} -> {chn}")


def test_weekday_unknown():
    check(english_to_chinese_weekday("Freeday") == "未知", "unknown weekday -> 未知")
    check(english_to_chinese_weekday("") == "未知", "empty weekday -> 未知")


def test_time_format():
    check(format_time(14, 16, 32) == "14:16:32", "time is HH:MM:SS")
    check(format_time(9, 5, 3) == "09:05:03", "time is zero padded")
    check(format_time(0, 0, 0) == "00:00:00", "midnight")


def test_date_format():
    check(format_date(10, 3, "Wednesday") == "10月03日 周三", "date is MM月DD日 周X")
    check(format_date(1, 1, "Sunday") == "01月01日 周日", "date is zero padded")


def test_set_time_gate():
    check(set_time_should_refresh(True), "refresh while main page is shown")
    check(not set_time_should_refresh(False), "do not refresh while chat page is shown")


def test_set_page_switch():
    check(set_page_target("main", "screen") == "main", "screen -> main switches")
    check(set_page_target("screen", "main") == "screen", "main -> screen switches")
    check(set_page_target("main", "main") is None, "same page is a no-op")
    check(set_page_target("screen", "screen") is None, "same page is a no-op")


# ---------------------------------------------------------------------------
# Integration checks (the port must actually be wired into the sources)
# ---------------------------------------------------------------------------

def test_display_base_declares_page_api():
    check_file_contains("main/display/display.h", "virtual void SetTime(",
                        "Display base declares SetTime")
    check_file_contains("main/display/display.h", "virtual void SetPage(",
                        "Display base declares SetPage")


def test_eez_screen_assets_present():
    check_file_contains("main/display/ui/screens.c", "void create_screen_main()",
                        "EEZ create_screen_main exists")
    check_file_contains("main/display/ui/screens.c", "objects.text_time",
                        "EEZ main page owns text_time")
    check_file_contains("main/display/ui/screens.c", "objects.text_date",
                        "EEZ main page owns text_date")


def test_kane_display_uses_eez_page():
    rel = "main/boards/kane/esp32s3-kane/kane_lcd_display.cc"
    check_file_contains(rel, "create_screen_main()", "kane display builds the EEZ main page")
    check_file_contains(rel, "objects.main", "kane display uses the EEZ main object")
    check_file_contains(rel, 'strcmp(page, "main")', "SetPage handles 'main'")
    check_file_contains(rel, 'strcmp(page, "screen")', "SetPage handles 'screen'")
    check_file_contains(rel, "%H:%M:%S", "clock uses HH:MM:SS like the reference")
    check_file_contains(rel, "EnglishToChineseWeekday", "weekday is translated to Chinese")

    header = "main/boards/kane/esp32s3-kane/kane_lcd_display.h"
    check_file_contains(header, "void SetTime(const time_t*", "kane overrides SetTime")
    check_file_contains(header, "void SetPage(const char*", "kane overrides SetPage")


def test_board_instantiates_kane_display():
    rel = "main/boards/kane/esp32s3-kane/esp32s3_kane.cc"
    check_file_contains(rel, '#include "kane_lcd_display.h"', "board includes kane display")
    check_file_contains(rel, "new KaneLcdDisplay(", "board instantiates KaneLcdDisplay")


def test_cmake_builds_ui_sources():
    rel = "main/CMakeLists.txt"
    check_file_contains(rel, '"display/ui"', "display/ui is on the include path")
    check_file_contains(rel, "display/ui/fonts/*.c", "ui fonts are compiled")
    check_file_contains(rel, "display/ui/images/*.c", "ui images are compiled")


def test_application_wires_pages():
    rel = "main/application.cc"
    check_file_contains(rel, 'display->SetPage("main")', "idle state loads the main page")
    check_file_contains(rel, "display->SetTime(", "application refreshes the clock")


def main():
    test_weekday_all_names()
    test_weekday_unknown()
    test_time_format()
    test_date_format()
    test_set_time_gate()
    test_set_page_switch()
    test_display_base_declares_page_api()
    test_eez_screen_assets_present()
    test_kane_display_uses_eez_page()
    test_board_instantiates_kane_display()
    test_cmake_builds_ui_sources()
    test_application_wires_pages()

    print(f"Passed: {passed}, Failed: {failed}")
    sys.exit(0 if failed == 0 else 1)


if __name__ == "__main__":
    main()
