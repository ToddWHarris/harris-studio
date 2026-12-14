/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <csignal>
#include <string>

#include <QApplication>
#include <QStyleHints>
#include <QQuickWindow>
#include <QSslSocket>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

#include "appfactory.h"
#include "internal/commandlineparser.h"
#include "global/iapplication.h"

#include "muse_framework_config.h"
#include "app_config.h"

#include "log.h"

// C++20 check
// #include <concepts>
// #include <type_traits>
// consteval int square(int n) { return n * n; }
// static_assert(square(5) == 25);
// ========================

#ifndef MUSE_MODULE_DIAGNOSTICS_CRASHPAD_CLIENT
static void crashCallback(int signum)
{
    const char* signame = "UNKNOWN SIGNAME";
    const char* sigdescript = "";
    switch (signum) {
    case SIGILL:
        signame = "SIGILL";
        sigdescript = "Illegal Instruction";
        break;
    case SIGSEGV:
        signame = "SIGSEGV";
        sigdescript =  "Invalid memory reference";
        break;
    }
    LOGE() << "Oops! Application crashed with signal: [" << signum << "] " << signame << "-" << sigdescript;
    exit(EXIT_FAILURE);
}

#endif

// Harris Studio: the app was called "Harris Score" before. On the first start after the rename, copy the
// old settings and data folders to the new names (the old folders are left as they are), and point paths
// inside the settings files at the new names.
static void harrisCopyTree(const QString& from, const QString& to)
{
    QDir src(from);
    if (!src.exists()) {
        return;
    }
    QDir().mkpath(to);
    const QFileInfoList entries = src.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
    for (const QFileInfo& fi : entries) {
        QString name = fi.fileName();
        name.replace(QStringLiteral("HarrisScore"), QStringLiteral(APP_BRAND_ID));
        const QString target = to + QStringLiteral("/") + name;
        if (fi.isSymLink()) {
            QFile::link(fi.symLinkTarget(), target);
        } else if (fi.isDir()) {
            harrisCopyTree(fi.absoluteFilePath(), target);
        } else {
            const QString suffix = fi.suffix().toLower();
            const bool isSettingsText = (suffix == "ini" || suffix == "conf" || suffix == "json") && fi.size() < 4 * 1024 * 1024;
            if (isSettingsText) {
                QFile in(fi.absoluteFilePath());
                QFile out(target);
                if (in.open(QIODevice::ReadOnly) && out.open(QIODevice::WriteOnly)) {
                    QByteArray data = in.readAll();
                    data.replace("HarrisScore", APP_BRAND_ID);
                    out.write(data);
                }
            } else {
                QFile::copy(fi.absoluteFilePath(), target);
            }
        }
    }
}

static void harrisMigrateOldFolders()
{
    if (QStringLiteral(APP_BRAND_ID) == QStringLiteral("HarrisScore")) {
        return;
    }
    const QString home = QDir::homePath();
    const QString configHome = qEnvironmentVariableIsEmpty("XDG_CONFIG_HOME") ? home + "/.config" : qEnvironmentVariable("XDG_CONFIG_HOME");
    const QString dataHome = qEnvironmentVariableIsEmpty("XDG_DATA_HOME") ? home + "/.local/share" : qEnvironmentVariable("XDG_DATA_HOME");
    const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString appName = QCoreApplication::applicationName();                 // e.g. HarrisStudio5Development
    QString oldAppName = appName;
    oldAppName.replace(QStringLiteral(APP_BRAND_ID), QStringLiteral("HarrisScore"));  // e.g. HarrisScore5Development

    const QList<QPair<QString, QString> > pairs = {
        { configHome + "/HarrisScore", configHome + "/" + APP_BRAND_ORG },
        { dataHome + "/HarrisScore", dataHome + "/" + APP_BRAND_ORG },
        { docs + "/" + oldAppName, docs + "/" + appName },
    };
    for (const auto& p : pairs) {
        if (QDir(p.first).exists() && !QDir(p.second).exists()) {
            harrisCopyTree(p.first, p.second);
        }
    }
}

#ifndef MUSE_APP_UNSTABLE
// Harris Studio release build: settings and data live in HarrisStudio5 folders, while development builds use
// HarrisStudio5Development. On the first release start, copy the development folders (or the older Harris Score
// ones) into the release folders, so preferences, shortcuts, workspaces, SoundFonts and user files carry over.
// Existing release files are never overwritten, and the old folders are left as they are.
static void harrisCopyFileNoOverwrite(const QString& from, const QString& to)
{
    if (!QFileInfo::exists(from) || QFileInfo::exists(to)) {
        return;
    }
    QDir().mkpath(QFileInfo(to).absolutePath());
    QFile::copy(from, to);
}

static void harrisCopyTreeNoOverwrite(const QString& from, const QString& to)
{
    QDir src(from);
    if (!src.exists()) {
        return;
    }
    QDir().mkpath(to);
    const QFileInfoList entries = src.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
    for (const QFileInfo& fi : entries) {
        const QString target = to + QStringLiteral("/") + fi.fileName();
        if (fi.isSymLink()) {
            if (!QFileInfo::exists(target)) {
                QFile::link(fi.symLinkTarget(), target);
            }
        } else if (fi.isDir()) {
            harrisCopyTreeNoOverwrite(fi.absoluteFilePath(), target);
        } else {
            harrisCopyFileNoOverwrite(fi.absoluteFilePath(), target);
        }
    }
}

static void harrisMigrateDevFoldersToRelease()
{
    const QString home = QDir::homePath();
    const QString configHome = qEnvironmentVariableIsEmpty("XDG_CONFIG_HOME") ? home + "/.config" : qEnvironmentVariable("XDG_CONFIG_HOME");
    const QString dataHome = qEnvironmentVariableIsEmpty("XDG_DATA_HOME") ? home + "/.local/share" : qEnvironmentVariable("XDG_DATA_HOME");
    const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString appName = QCoreApplication::applicationName();          // HarrisStudio5 (release)
    const QString devAppName = appName + QStringLiteral("Development");   // HarrisStudio5Development
    QString oldAppName = appName;
    oldAppName.replace(QStringLiteral(APP_BRAND_ID), QStringLiteral("HarrisScore")); // HarrisScore5
    const QString oldDevAppName = oldAppName + QStringLiteral("Development");        // HarrisScore5Development
    const QString org = QStringLiteral(APP_BRAND_ORG);                    // HarrisStudio
    const QString oldOrg = QStringLiteral("HarrisScore");

    // Settings file (.conf) in the organization folder under ~/.config
    const QString configOrg = configHome + "/" + org + "/";
    const QStringList configSources = {
        configOrg + devAppName + ".conf",
        configHome + "/" + oldOrg + "/" + oldDevAppName + ".conf",
        configHome + "/" + oldOrg + "/" + oldAppName + ".conf",
    };
    for (const QString& from : configSources) {
        if (QFileInfo::exists(from)) {
            harrisCopyFileNoOverwrite(from, configOrg + appName + ".conf");
            break;
        }
    }

    // App data folder (~/.local/share/<org>/<app>) and user files folder (~/Documents/<app>)
    const QList<QPair<QString, QStringList> > dirTargets = {
        { dataHome + "/" + org + "/" + appName,
          { dataHome + "/" + org + "/" + devAppName,
            dataHome + "/" + oldOrg + "/" + oldDevAppName,
            dataHome + "/" + oldOrg + "/" + oldAppName } },
        { docs + "/" + appName,
          { docs + "/" + devAppName,
            docs + "/" + oldDevAppName,
            docs + "/" + oldAppName } },
    };
    for (const auto& t : dirTargets) {
        for (const QString& from : t.second) {
            if (QDir(from).exists()) {
                harrisCopyTreeNoOverwrite(from, t.first);
                break;
            }
        }
    }
}
#endif

static void app_init_qrc()
{
    Q_INIT_RESOURCE(app);

#ifdef Q_OS_WIN
    Q_INIT_RESOURCE(app_win);
#endif
}

int main(int argc, char** argv)
{
#ifndef MUSE_MODULE_DIAGNOSTICS_CRASHPAD_CLIENT
    signal(SIGSEGV, crashCallback);
    signal(SIGILL, crashCallback);
    signal(SIGFPE, crashCallback);
#endif

    // ====================================================
    // Setup global Qt application variables
    // ====================================================

    app_init_qrc();

    qputenv("QT_STYLE_OVERRIDE", "Fusion");
    qputenv("QML_DISABLE_DISK_CACHE", "true");

    // HACK: Workaround for crash #28840. This disables the incremental GC
    if (!qEnvironmentVariableIsSet("MU_QV4_GC_TIMELIMIT")) {
        qputenv("QV4_GC_TIMELIMIT", "0");
    }

    if (!qEnvironmentVariableIsSet("QT_QUICK_FLICKABLE_WHEEL_DECELERATION")) {
        qputenv("QT_QUICK_FLICKABLE_WHEEL_DECELERATION", "5000");
    }

#ifdef Q_OS_LINUX
    // Harris Studio: "-platform <name>" on the command line (for example "-platform offscreen" for
    // headless conversion on a computer without a display) counts like MU_QT_QPA_PLATFORM=<name>.
    for (int i = 1; i + 1 < argc; ++i) {
        const std::string a = argv[i];
        if ((a == "-platform" || a == "--platform") && qEnvironmentVariable("MU_QT_QPA_PLATFORM").isEmpty()) {
            qputenv("MU_QT_QPA_PLATFORM", argv[i + 1]);
            break;
        }
    }

    if (qEnvironmentVariable("MU_QT_QPA_PLATFORM") != "offscreen") {
        qputenv("QT_QPA_PLATFORMTHEME", "gtk3");
    }

    //! NOTE Forced X11, with Wayland there are a number of problems now
    if (qEnvironmentVariable("MU_QT_QPA_PLATFORM") == "") {
        qputenv("QT_QPA_PLATFORM", "xcb");
    }
#endif

#ifdef Q_OS_WIN
    // NOTE: There are some problems with rendering the application window on some integrated graphics processors
    //       see https://github.com/musescore/MuseScore/issues/8270
    if (!qEnvironmentVariableIsSet("QT_OPENGL_BUGLIST")) {
        qputenv("QT_OPENGL_BUGLIST", ":/resources/win_opengl_buglist.json");
    }
#endif

    QGuiApplication::styleHints()->setMousePressAndHoldInterval(250);

#ifdef MUSE_APP_UNSTABLE
    QCoreApplication::setApplicationName(MUSE_APP_NAME_MACHINE_READABLE MUSE_APP_VERSION_MAJOR "Development");
#else
    QCoreApplication::setApplicationName(MUSE_APP_NAME_MACHINE_READABLE MUSE_APP_VERSION_MAJOR);
#endif
    QCoreApplication::setOrganizationName(APP_BRAND_ORG);
    QCoreApplication::setOrganizationDomain(APP_BRAND_ORG_DOMAIN);
    QCoreApplication::setApplicationVersion(MUSE_APP_VERSION);

#if !defined(Q_OS_WIN) && !defined(Q_OS_DARWIN) && !defined(Q_OS_WASM)
    harrisMigrateOldFolders(); // Harris Studio
#ifndef MUSE_APP_UNSTABLE
    harrisMigrateDevFoldersToRelease(); // Harris Studio release build
#endif
#endif

#if !defined(Q_OS_WIN) && !defined(Q_OS_DARWIN) && !defined(Q_OS_WASM)
    // Any OS that uses Freedesktop.org Desktop Entry Specification (e.g. Linux, BSD)
#ifndef MUSE_APP_INSTALL_SUFFIX
#define MUSE_APP_INSTALL_SUFFIX ""
#endif
    QGuiApplication::setDesktopFileName(APP_BRAND_DESKTOP_ID MUSE_APP_INSTALL_SUFFIX);
#endif

    using namespace muse;
    using namespace mu::app;

    auto fixSslBackend = []() {
#ifdef Q_OS_WIN
        // NOTE: Force schannel backend. Qt prefers OpenSSL when qopensslbackend.dll
        //       is present, which can crash on ABI mismatch with bundled OpenSSL.
        //       see https://github.com/musescore/MuseScore/issues/33401
        QSslSocket::setActiveBackend("schannel");
#endif
    };

    // ====================================================
    // Parse command line options
    // ====================================================
#ifdef MUE_ENABLE_CONSOLEAPP
    CommandLineParser commandLineParser;
    commandLineParser.init();
    commandLineParser.parse(argc, argv);

    IApplication::RunMode runMode = commandLineParser.runMode();
    QCoreApplication* qapp = nullptr;

    if (runMode == IApplication::RunMode::AudioPluginRegistration) {
        qapp = new QCoreApplication(argc, argv);
    } else {
        qapp = new QApplication(argc, argv);
    }

    fixSslBackend();

    commandLineParser.processBuiltinArgs(*qapp);
    std::shared_ptr<MuseScoreCmdOptions> opt = commandLineParser.options();

#else
    QCoreApplication* qapp = new QApplication(argc, argv);

    fixSslBackend();

    std::shared_ptr<MuseScoreCmdOptions> opt = std::make_shared<MuseScoreCmdOptions>();
    opt->runMode = IApplication::RunMode::GuiApp;
#endif

    // ====================================================
    // Setup application
    // ====================================================

    //! NOTE: We immediately launch the application's event loop
    // to be able to show a splash screen (on Linux, splash screen won't show without event loop).
    // All subsequent initialization steps will be executed as events in the event loop.

    std::shared_ptr<muse::IApplication> app;
    QMetaObject::invokeMethod(qapp, [qapp, &app, &opt]() {
        AppFactory f;
        app = f.newApp(opt);
        IF_ASSERT_FAILED(app) {
            return;
        }
        app->showSplash();
        QMetaObject::invokeMethod(qapp, [qapp, &app]() {
            app->setup();
            QMetaObject::invokeMethod(qapp, [&app]() {
                app->setupNewContext();

#ifndef QT_NO_SSL
                LOGI() << QString("SSL Info: supported: %1, build: %2, runtime: %3, active backend: %4, available backends: %5")
                    .arg(QSslSocket::supportsSsl())
                    .arg(QSslSocket::sslLibraryBuildVersionString())
                    .arg(QSslSocket::sslLibraryVersionString())
                    .arg(QSslSocket::activeBackend())
                    .arg(QSslSocket::availableBackends().join(", "));
#endif
            }, Qt::QueuedConnection);
        }, Qt::QueuedConnection);
    }, Qt::QueuedConnection);

    // ====================================================
    // Run main loop
    // ====================================================
    int code = qapp->exec();

    // ====================================================
    // Quit
    // ====================================================

    if (app) {
        app->finish();
    }

    delete qapp;

    LOGI() << "Goodbye!! code: " << code;
    return code;
}
