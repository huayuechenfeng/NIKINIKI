#ifndef WILIWILI_SYMBIAN_FIRST_GENERATION_VIDEO_H
#define WILIWILI_SYMBIAN_FIRST_GENERATION_VIDEO_H

#include <string.h>

namespace wiliwili {

// SysUtil text is uppercased by the caller. Match complete product identifiers,
// never a firmware version, a substring of a longer RM code or a build label.
inline bool firstGenerationVideoDevice(const char *text)
{
    static const char *const products[] = {
        "RM-596", "N8", "N8-00",
        "RM-626", "E7", "E7-00",
        "RM-707", "RM-659", "X7", "X7-00", "X7-00.1",
        "RM-675", "RM-691", "RM-749", "C7", "C7-00", "C7-00.1", "C7-00S",
        "ASTOUND", "ORO",
        "RM-601", "RM-718", "C6-01", "C6-01.3",
        "RM-679", "T7", "T7-00"
    };
    while (text && *text) {
        text += strspn(text, " \t\r\n");
        const char *end = text + strcspn(text, "\r\n");
        const char *next = end;
        while (end > text && (end[-1] == ' ' || end[-1] == '\t'))
            --end;
        if (end - text > 6 && strncmp(text, "NOKIA ", 6) == 0)
            text += 6;
        const size_t length = static_cast<size_t>(end - text);
        for (size_t i = 0; i < sizeof(products) / sizeof(products[0]); ++i) {
            if (strlen(products[i]) == length && !memcmp(products[i], text, length))
                return true;
        }
        text = next;
    }
    return false;
}

} // namespace wiliwili

#endif
