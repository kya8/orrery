#include <QtQuickTest/quicktest.h>

#include <algorithm>

int main(int argc, char **argv)
{
    QTEST_SET_MAIN_SOURCE_PATH
    // Quick Test hides the underlying QML file and location in silent mode.
    // Keep the concise default for CTest and the original text protocol.
    if (argc > 1 && QByteArrayView(argv[1]) == "-silent" && qgetenv("ORRERY_PROTOCOL") == "2") {
        std::copy(argv + 2, argv + argc + 1, argv + 1);
        --argc;
    }
    return quick_test_main(argc, argv, "workshop", nullptr);
}
