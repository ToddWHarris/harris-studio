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

#include "getmoresoundsmodel.h"

#include <QDir>

#include "log.h"
#include "translation.h"

#include "audio/common/soundfonttypes.h"

using namespace mu::playback;
using namespace muse;

GetMoreSoundsModel::GetMoreSoundsModel(QObject* parent)
    : QObject(parent), muse::Contextable(muse::iocCtxForQmlObject(this))
{
}

QVariantList GetMoreSoundsModel::items() const
{
    QVariantList result;
    int index = 0;
    for (const GetMoreSoundsEntry& e : getMoreSoundsCatalog()) {
        QVariantMap m;
        m["index"] = index++;
        m["name"] = e.name;
        m["description"] = e.description;
        m["size"] = e.size;
        m["license"] = e.license;
        m["url"] = e.url;
        result << m;
    }
    return result;
}

QString GetMoreSoundsModel::statusText() const
{
    return m_statusText;
}

void GetMoreSoundsModel::setStatusText(const QString& text)
{
    if (m_statusText == text) {
        return;
    }
    m_statusText = text;
    emit statusTextChanged();
}

void GetMoreSoundsModel::openDownloadPage(int index)
{
    const std::vector<GetMoreSoundsEntry> catalog = getMoreSoundsCatalog();
    if (index < 0 || index >= static_cast<int>(catalog.size())) {
        return;
    }

    // Harris Studio itself makes no network request: the system web browser opens the page.
    Ret ret = platformInteractive()->openUrl(catalog[index].url.toStdString());
    if (!ret) {
        LOGE() << "could not open " << catalog[index].url << ": " << ret.toString();
        setStatusText(muse::qtrc("playback", "Could not open the web browser. The page is %1").arg(catalog[index].url));
    }
}

muse::io::path_t GetMoreSoundsModel::installDir() const
{
    // 1. The app's SoundFonts folder (harris-studio/SoundFonts, which is share/mscore-5.0/sound), if it can be written
    const io::path_t appSoundDir = globalConfiguration()->appDataPath() + "/sound";
    if (fileSystem()->exists(appSoundDir) && fileSystem()->isWritable(appSoundDir)) {
        return appSoundDir;
    }

    // 2. Otherwise the user's SoundFonts folders from Preferences > Folders
    for (const io::path_t& dir : audioConfiguration()->userSoundFontDirectories()) {
        if (fileSystem()->exists(dir) && fileSystem()->isWritable(dir)) {
            return dir;
        }
    }

    // 3. Otherwise create the default user folder
    for (const io::path_t& dir : audioConfiguration()->userSoundFontDirectories()) {
        if (fileSystem()->makePath(dir) && fileSystem()->isWritable(dir)) {
            return dir;
        }
    }

    return io::path_t();
}

void GetMoreSoundsModel::addSoundFont()
{
    std::vector<std::string> filter = { muse::trc("playback", "SoundFont files") + " (*.sf2 *.sf3)" };
    interactive()->selectOpeningFile(muse::trc("playback", "Add a SoundFont"), io::path_t(), filter)
    .onResolve(this, [this](const io::path_t& src) {
        if (src.empty()) {
            return;
        }

        if (!muse::audio::synth::isSoundFont(src)) {
            setStatusText(muse::qtrc("playback", "This is not a SoundFont file. Choose a .sf2 or .sf3 file."));
            return;
        }

        const io::path_t dir = installDir();
        if (dir.empty()) {
            setStatusText(muse::qtrc("playback", "No SoundFonts folder can be written. Check Preferences > Folders."));
            return;
        }

        const io::path_t dst = dir + "/" + io::filename(src);
        if (QDir::cleanPath(src.toQString()) == QDir::cleanPath(dst.toQString())) {
            setStatusText(muse::qtrc("playback", "%1 is already in the SoundFonts folder.").arg(io::filename(src).toQString()));
            return;
        }

        if (fileSystem()->exists(dst)) {
            soundFontController()->addSoundFont(muse::audio::synth::SoundFontUri::fromLocalFile(dst));
            setStatusText(muse::qtrc("playback", "%1 is already in the SoundFonts folder. Pick it in Mixer > Sound.")
                          .arg(io::filename(src).toQString()));
            return;
        }

        Ret ret = fileSystem()->copy(src, dst, false);
        if (!ret) {
            LOGE() << "could not copy SoundFont to " << dst << ": " << ret.toString();
            setStatusText(muse::qtrc("playback", "Could not copy the SoundFont to %1.").arg(dir.toQString()));
            return;
        }

        soundFontController()->addSoundFont(muse::audio::synth::SoundFontUri::fromLocalFile(dst));
        LOGI() << "Harris Studio: added SoundFont " << dst;
        setStatusText(muse::qtrc("playback", "Added %1. Pick it in Mixer > Sound > SoundFonts.").arg(io::filename(src).toQString()));
    })
    .onReject(this, [](int, const std::string&) {
    });
}
