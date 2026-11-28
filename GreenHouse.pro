QT += widgets sql

CONFIG += c++17
CONFIG += console # для отображения qDebug() в консоли

SOURCES += \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    Plant.h \
    mainwindow.h \
    utils.h

FORMS += \
    mainwindow.ui

TRANSLATIONS += \
    GreenHouse_ru_RU.ts

CONFIG += lrelease
CONFIG += embed_translations

# Передаем путь к корню проекта в C++ через макрос
DEFINES += PROJECT_PATH=\\\"$$PWD\\\"

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES += \
    fonts/Raleway/Raleway-Black.ttf \
    fonts/Raleway/Raleway-Bold.ttf \
    fonts/Raleway/Raleway-Light.ttf \
    fonts/Raleway/Raleway-Medium.ttf \
    images/logo.svg

RESOURCES += \
    resources.qrc
