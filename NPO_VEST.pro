QT       += core gui widgets network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++14

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    mnemo/MnemoConfig.cpp \
    mnemo/MnemoView.cpp

HEADERS += \
    mainwindow.h \
    mnemo/MnemoConfig.h \
    mnemo/MnemoImageStore.h \
    mnemo/MnemoTagStore.h \
    mnemo/MnemoAction.h \
    mnemo/IMnemoItem.h \
    mnemo/MnemoItems.h \
    mnemo/MnemoScene.h \
    mnemo/MnemoView.h

FORMS += \
    mainwindow.ui


# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

CONF_SOURCE_DIR = $$PWD/confdisp

#exists($$CONF_SOURCE_DIR) {
#    QMAKE_POST_LINK += $$quote(rm -rf $$OUT_PWD/confdisp) $$escape_expand(\n\t)
#    QMAKE_POST_LINK += $$quote(cp -r $$CONF_SOURCE_DIR $$OUT_PWD/) $$escape_expand(\n\t)
#}
