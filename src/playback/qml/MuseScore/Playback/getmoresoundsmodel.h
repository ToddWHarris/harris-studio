/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2022 MuseScore Limited and others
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

#pragma once


#include <QObject>
#include <QString>
#include <QVariantList>
#include <qqmlintegration.h>

#include "internal/harrisgetmoresoundscatalog.h"

#include "async/asyncable.h"
#include "modularity/ioc.h"

#include "global/iglobalconfiguration.h"
#include "global/io/ifilesystem.h"
#include "interactive/iinteractive.h"
#include "interactive/iplatforminteractive.h"
#include "audio/main/iaudioconfiguration.h"
#include "audio/main/isoundfontcontroller.h"

namespace mu::playback {

class GetMoreSoundsModel : public QObject, public muse::async::Asyncable, public muse::Contextable
{
    Q_OBJECT

    Q_PROPERTY(QVariantList items READ items CONSTANT)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)

    QML_ELEMENT

    muse::GlobalInject<muse::IGlobalConfiguration> globalConfiguration;
    muse::GlobalInject<muse::io::IFileSystem> fileSystem;
    muse::GlobalInject<muse::IPlatformInteractive> platformInteractive;
    muse::GlobalInject<muse::audio::IAudioConfiguration> audioConfiguration;
    muse::GlobalInject<muse::audio::ISoundFontController> soundFontController;
    muse::ContextInject<muse::IInteractive> interactive = { this };

public:
    explicit GetMoreSoundsModel(QObject* parent = nullptr);

    QVariantList items() const;
    QString statusText() const;

    //! NOTE Opens the official download page in the system web browser
    Q_INVOKABLE void openDownloadPage(int index);
    //! NOTE File picker, then copies the chosen .sf2/.sf3 into a SoundFonts folder the app scans
    Q_INVOKABLE void addSoundFont();

signals:
    void statusTextChanged();

private:
    void setStatusText(const QString& text);
    muse::io::path_t installDir() const;

    QString m_statusText;
};
}
