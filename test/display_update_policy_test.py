import sys
import os

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "main", "display"))

passed = 0
failed = 0


def check(cond, msg):
    global passed, failed
    if cond:
        passed += 1
    else:
        failed += 1
        print(f"FAIL: {msg}")


def should_update_text(current, next):
    if current == "" and next == "":
        return False
    return current != next


def should_update_emotion(current, next):
    if next == "":
        return False
    return current != next


def test_text_empty_to_empty():
    check(not should_update_text("", ""), "empty->empty should not update")


def test_text_empty_to_value():
    check(should_update_text("", "hello"), "empty->value should update")


def test_text_value_to_empty():
    check(should_update_text("hello", ""), "value->empty should update")


def test_text_same():
    check(not should_update_text("hello", "hello"), "same text should not update")


def test_text_different():
    check(should_update_text("hello", "world"), "different text should update")


def test_text_unicode_same():
    s = "你好世界"
    check(not should_update_text(s, s), "same unicode should not update")


def test_text_unicode_different():
    check(should_update_text("你好", "再见"), "different unicode should update")


def test_emotion_empty_next():
    check(not should_update_emotion("happy", ""), "empty next emotion should not update")


def test_emotion_same():
    check(not should_update_emotion("neutral", "neutral"), "same emotion should not update")


def test_emotion_different():
    check(should_update_emotion("neutral", "happy"), "different emotion should update")


def test_emotion_empty_current():
    check(should_update_emotion("", "happy"), "empty current to value should update")


def test_emotion_both_empty():
    check(not should_update_emotion("", ""), "both empty emotion should not update")


test_text_empty_to_empty()
test_text_empty_to_value()
test_text_value_to_empty()
test_text_same()
test_text_different()
test_text_unicode_same()
test_text_unicode_different()
test_emotion_empty_next()
test_emotion_same()
test_emotion_different()
test_emotion_empty_current()
test_emotion_both_empty()

print(f"Passed: {passed}, Failed: {failed}")
sys.exit(0 if failed == 0 else 1)
