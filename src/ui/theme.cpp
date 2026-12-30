#include "ui/theme.h"

namespace vicemenu {

const std::vector<Theme>& themes() {
    static const std::vector<Theme> list = {
        {"sunset", 0x2B1236F2, 0x15122BF5, 0x6B4470FF, 0x3B2349FF, 0x7A2A5CFF, 0x59204AFF, 0xFF5C93FF, 0xFFFFFFFF,
         0xFF5C93FF, 0x1F0A1FFF, 0xFFAE78FF, 0x5AD1E0FF, 0xF6EDF3FF, 0xC9B3C6FF, 0x5B4163FF, 0xFFC857FF, 0x4A1B4FFF},
        {"contrast", 0x000000FF, 0x000000FF, 0xFFFFFFFF, 0x262626FF, 0xFFD23FFF, 0xFFD23FFF, 0xFFFFFFFF, 0x000000FF,
         0xFFD23FFF, 0x000000FF, 0xFFD23FFF, 0x7FE9F5FF, 0xFFFFFFFF, 0xE6DCE3FF, 0x8C7B89FF, 0xFFD23FFF, 0x4A1B4FFF},
    };
    return list;
}

int themeIndex(std::string_view id) {
    for (size_t i = 0; i < themes().size(); i++)
        if (id == themes()[i].id) return static_cast<int>(i);
    return 0;
}

}  // namespace vicemenu
