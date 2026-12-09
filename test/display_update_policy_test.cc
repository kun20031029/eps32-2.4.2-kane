#include "../main/display/display_update_policy.h"

#include <cassert>
#include <iostream>
#include <string>

using namespace display_update_policy;

static int g_passed = 0;
static int g_failed = 0;

#define CHECK(cond, msg)                                          \
    do {                                                          \
        if (cond) {                                               \
            ++g_passed;                                           \
        } else {                                                  \
            ++g_failed;                                           \
            std::cerr << "FAIL: " << msg << " (line " << __LINE__ \
                      << ")" << std::endl;                        \
        }                                                         \
    } while (0)

void test_text_empty_to_empty() {
    CHECK(!ShouldUpdateText("", ""), "empty->empty should not update");
}

void test_text_empty_to_value() {
    CHECK(ShouldUpdateText("", "hello"), "empty->value should update");
}

void test_text_value_to_empty() {
    CHECK(ShouldUpdateText("hello", ""), "value->empty should update");
}

void test_text_same() {
    CHECK(!ShouldUpdateText("hello", "hello"), "same text should not update");
}

void test_text_different() {
    CHECK(ShouldUpdateText("hello", "world"), "different text should update");
}

void test_text_unicode_same() {
    std::string s = u8"你好世界";
    CHECK(!ShouldUpdateText(s, s), "same unicode should not update");
}

void test_text_unicode_different() {
    CHECK(ShouldUpdateText(u8"你好", u8"再见"), "different unicode should update");
}

void test_emotion_empty_next() {
    CHECK(!ShouldUpdateEmotion("happy", ""), "empty next emotion should not update");
}

void test_emotion_same() {
    CHECK(!ShouldUpdateEmotion("neutral", "neutral"), "same emotion should not update");
}

void test_emotion_different() {
    CHECK(ShouldUpdateEmotion("neutral", "happy"), "different emotion should update");
}

void test_emotion_empty_current() {
    CHECK(ShouldUpdateEmotion("", "happy"), "empty current to value should update");
}

void test_emotion_both_empty() {
    CHECK(!ShouldUpdateEmotion("", ""), "both empty emotion should not update");
}

int main() {
    test_text_empty_to_empty();
    test_text_empty_to_value();
    test_text_value_to_empty();
    test_text_same();
    test_text_different();
    test_text_unicode_same();
    test_text_unicode_different();
    test_emotion_empty_next();
    test_emotion_same();
    test_emotion_different();
    test_emotion_empty_current();
    test_emotion_both_empty();

    std::cout << "Passed: " << g_passed << ", Failed: " << g_failed << std::endl;
    return g_failed == 0 ? 0 : 1;
}
