// Host check: c++ -std=c++98 tools/test_first_generation_video.cpp -o check-models
#include "../symbian/include/platform/first_generation_video.h"
#include <stdio.h>

int main()
{
    // SysUtil text is uppercased before the product matcher runs.
    const char *const enabled[] = {
        "111.040.1511\r\nRM-626\r\n", "OTHER BUILD\nRM-626", "RM-596",
        "RM-707", "RM-659", "RM-675", "RM-691", "RM-749", "RM-601",
        "RM-718", "RM-679", "\n\t RM-596  \r\nNOKIA",
        "NOKIA N8-00", "E7-00", "X7-00.1", "NOKIA C7-00S", "C7-00.1",
        "C6-01.3", "T7-00", "NOKIA ASTOUND", "ORO", "N8", "E7", "X7", "C7"
    };
    const char *const unchanged[] = {
        "111.040.1511", "111.040.1511\nRM-779", "RM-670", "RM-774", "RM-807",
        "RM-750", "RM-609", "RM-612", "C6-00", "NOKIA 603", "NOKIA 808",
        "RM-6260", "XRM-626", "N8-000", "NOKIA E70", "BUILD FOR E7",
        "RM-675 EXTRA", "NOKIA ", "  \r\n\t ", "", 0
    };
    const size_t on = sizeof(enabled) / sizeof(enabled[0]);
    const size_t off = sizeof(unchanged) / sizeof(unchanged[0]);
    for (size_t i = 0; i < on + off; ++i) {
        const char *field = i < on ? enabled[i] : unchanged[i - on];
        if (wiliwili::firstGenerationVideoDevice(field) != (i < on)) {
            fprintf(stderr, "Unexpected video layout for %s\n", field ? field : "(null)");
            return 1;
        }
    }
    printf("PASS: %u compact, %u unchanged\n", (unsigned)on, (unsigned)off);
    return 0;
}
