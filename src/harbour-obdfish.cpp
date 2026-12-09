/*
 * Copyright (C) 2016 Jens Drescher, Germany
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include <sailfishapp.h>
#include "serialportprofile.h"
#include "filewriter.h"
#include "projectsettings.h"
#include "plotwidget.h"

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <BluezQt/Manager>
#include <BluezQt/InitManagerJob>
#include <BluezQt/PendingCall>
#else
#include <KF5/BluezQt/bluezqt/manager.h>
#include <KF5/BluezQt/bluezqt/initmanagerjob.h>
#include <KF5/BluezQt/bluezqt/pendingcall.h>
#endif

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    app->setApplicationVersion(QString(APP_VERSION));

    // Without Bluetooth the app still starts; the main page shows bluetoothError and the Bluetooth parts stay off.
    QString bluetoothError;
    BluezQt::Manager *manager = new BluezQt::Manager();
    BluezQt::InitManagerJob *initJob = manager->init();
    initJob->exec();

    SerialPortProfile *profile = new SerialPortProfile(app.data());
    if (initJob->error()) {
        qWarning() << "Error initializing manager:" << initJob->errorText();
        bluetoothError = initJob->errorText();
    } else {
        BluezQt::PendingCall *spp = manager->registerProfile(profile);
        spp->waitForFinished();

        if (spp->error()) {
            qWarning() << "Error registering profile" << spp->errorText();
            bluetoothError = spp->errorText();
        } else {
            qDebug() << "Profile registered";
        }
    }

    qmlRegisterType<PlotWidget,1>("harbour.obdfish", 1, 0, "PlotWidget");
    qmlRegisterType<FileWriter,1>("harbour.obdfish", 1, 0, "FileWriter");
    qmlRegisterType<ProjectSettings,1>("harbour.obdfish", 1, 0, "ProjectSettings");
    auto view = SailfishApp::createView();
    view->rootContext()->setContextProperty("obdConnection", profile);
    view->rootContext()->setContextProperty("bluetoothError", bluetoothError);

    view->setSource(SailfishApp::pathTo("qml/harbour-obdfish.qml"));
    view->show();

    return app->exec();
}

