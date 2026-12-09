#ifndef DISPLAY_UPDATE_POLICY_H
#define DISPLAY_UPDATE_POLICY_H

#include <string>

namespace display_update_policy {

inline bool ShouldUpdateText(const std::string& current, const std::string& next) {
    if (current.empty() && next.empty()) {
        return false;
    }
    return current != next;
}

inline bool ShouldUpdateEmotion(const std::string& current, const std::string& next) {
    if (next.empty()) {
        return false;
    }
    return current != next;
}

}  // namespace display_update_policy

#endif
