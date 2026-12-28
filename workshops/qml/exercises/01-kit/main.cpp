#include <QCoreApplication>
#include <QFile>
#include <QLibraryInfo>

#include <cstdlib>
#include <iostream>

int main(int argc, char *argv[])
{
    QCoreApplication app{argc, argv};
    std::cout << "Qt " << qVersion() << " at "
              << QLibraryInfo::path(QLibraryInfo::PrefixPath).toStdString() << '\n';

    QFile resource{":/station/call-sign.txt"};
    if (!resource.open(QIODevice::ReadOnly)) {
        std::cerr << "No :/station/call-sign.txt in the executable. "
                     "Add the resource to lesson_01 in CMakeLists.txt.\n";
        return EXIT_FAILURE;
    }
    const auto call_sign = resource.readAll().trimmed();
    std::cout << "Station online  /  " << call_sign.toStdString() << '\n';
    return call_sign == "KEPLER 07" ? EXIT_SUCCESS : EXIT_FAILURE;
}
