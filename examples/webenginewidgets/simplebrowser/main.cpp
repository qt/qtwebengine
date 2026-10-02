// Copyright (C) 2016 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

#include "browser.h"
#include "browserwindow.h"
#include "tabwidget.h"
#include "webview.h"
#include <QApplication>
#include <QLoggingCategory>
#include <QWebEngineProfile>
#include <QWebEngineSettings>

using namespace Qt::StringLiterals;

QUrl commandLineUrlArgument()
{
    const QStringList args = QCoreApplication::arguments();
    for (const QString &arg : args.mid(1)) {
        if (!arg.startsWith(u'-'))
            return QUrl::fromUserInput(arg);
    }
    return QUrl(u"chrome://qt"_s);
}

bool isSingleProcessMode()
{
    const QStringList args = QCoreApplication::arguments();
    if (args.contains("--single-process"_L1))
        return true;

    const QStringList flags = qEnvironmentVariable("QTWEBENGINE_CHROMIUM_FLAGS").split(u' ');
    if (flags.contains("--single-process"_L1))
        return true;

    return false;
}

int main(int argc, char **argv)
{
    QCoreApplication::setOrganizationName("QtExamples");

    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(u":AppLogoColor.png"_s));
    QLoggingCategory::setFilterRules(u"qt.webenginecontext.debug=true"_s);

    QWebEngineProfile::defaultProfile()->settings()->setAttribute(QWebEngineSettings::PluginsEnabled, true);
    QWebEngineProfile::defaultProfile()->settings()->setAttribute(QWebEngineSettings::DnsPrefetchEnabled, true);
    QWebEngineProfile::defaultProfile()->settings()->setAttribute(
            QWebEngineSettings::ScreenCaptureEnabled, true);

    QUrl url = commandLineUrlArgument();

    Browser browser;
    bool offTheRecord = isSingleProcessMode();
    BrowserWindow *window = browser.createHiddenWindow(offTheRecord);
    window->tabWidget()->setUrl(QUrl(u"qrc:/disclaimer.html"_s));
    window->tabWidget()->createBackgroundTab()->setUrl(url);
    window->show();
    return app.exec();
}
