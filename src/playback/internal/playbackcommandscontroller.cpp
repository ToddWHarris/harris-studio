/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) MuseScore Limited and others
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

#include "playbackcommandscontroller.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QSpinBox>
#include <QVBoxLayout>

#include <vector>

#include "rcommand/commandtypes.h"
#include "audio/common/audiotypes.h"

#include "../playbackcommands.h"

using namespace muse;
using namespace muse::rcommand;
using namespace muse::audio;
using namespace mu::playback;

void PlaybackCommandsController::init()
{
    registerCommand(PLAY_TOGGLE_COMMAND, &IPlaybackController::togglePlay);
    registerCommand(PLAY_COMMAND, &IPlaybackController::play, false);
    registerCommand(PLAY_SELECTION_COMMAND, &IPlaybackController::playFromSelection, false);
    registerCommand(PAUSE_COMMAND, &IPlaybackController::pause, false);
    registerCommand(PAUSE_AND_SELECT_COMMAND, &IPlaybackController::pause, true);
    registerCommand(STOP_COMMAND, &IPlaybackController::stop);
    registerCommand(REWIND_COMMAND, [this](const rcommand::Params& params) { return rewind(params); });
    registerCommand(LOOP_TOGGLE_COMMAND, &IPlaybackController::toggleLoopPlayback);
    // PROTOTYPE, not verified: Finale-style transport additions
    registerCommand(SEEK_MEASURE_BACK_COMMAND, [this]() { return seekMeasure(-1); });
    registerCommand(SEEK_MEASURE_FORWARD_COMMAND, [this]() { return seekMeasure(+1); });
    registerCommand(SEEK_END_COMMAND, [this]() { return playbackController()->rewind(playbackController()->totalPlayTime()); });
    registerCommand(LOOP_REPEAT_ENDLESS_COMMAND, [this]() { playbackController()->setLoopRepeatCount(0); return make_ok(); });
    registerCommand(LOOP_REPEAT_1_COMMAND, [this]() { playbackController()->setLoopRepeatCount(1); return make_ok(); });
    registerCommand(LOOP_REPEAT_2_COMMAND, [this]() { playbackController()->setLoopRepeatCount(2); return make_ok(); });
    registerCommand(LOOP_REPEAT_3_COMMAND, [this]() { playbackController()->setLoopRepeatCount(3); return make_ok(); });
    registerCommand(LOOP_REPEAT_4_COMMAND, [this]() { playbackController()->setLoopRepeatCount(4); return make_ok(); });
    registerCommand(LOOP_REPEAT_5_COMMAND, [this]() { playbackController()->setLoopRepeatCount(5); return make_ok(); });
    registerCommand(LOOP_IN_COMMAND, &IPlaybackController::addLoopBoundary, LoopBoundaryType::LoopIn);
    registerCommand(LOOP_OUT_COMMAND, &IPlaybackController::addLoopBoundary, LoopBoundaryType::LoopOut);
    registerCommand(METRONOME_TOGGLE_COMMAND, &IPlaybackController::toggleMetronome);
    registerCommand(MIDI_TOGGLE_COMMAND, &IPlaybackController::toggleMidiInput);
    registerCommand(MIDI_INPUT_WRITTEN_PITCH_COMMAND, &IPlaybackController::setMidiUseWrittenPitch, true);
    registerCommand(MIDI_INPUT_SOUNDING_PITCH_COMMAND, &IPlaybackController::setMidiUseWrittenPitch, false);
    registerCommand(REPEATS_TOGGLE_COMMAND, &IPlaybackController::togglePlayRepeats);
    registerCommand(CHORDSYMBOLS_TOGGLE_COMMAND, &IPlaybackController::togglePlayChordSymbols);
    registerCommand(HEAR_PLAYBACK_WHEN_EDITING_TOGGLE_COMMAND, &IPlaybackController::toggleHearPlaybackWhenEditing);
    registerCommand(PAN_TOGGLE_COMMAND, &IPlaybackController::toggleAutomaticallyPan);
    registerCommand(COUNTIN_TOGGLE_COMMAND, &IPlaybackController::toggleCountIn);
    registerCommand(OPEN_PLAYBACK_SETUP_COMMAND, [this]() { return showPlaybackSetup(); });
    registerCommand(CLICK_AND_COUNTOFF_COMMAND, [this]() { return showClickAndCountoff(); }); // PROTOTYPE, not verified
    registerCommand(RELOAD_PLAYBACK_CACHE_COMMAND, &IPlaybackController::reloadPlaybackCache);

    registerCommand(TOGGLE_MIXER_SECTION_COMMAND, [this](const rcommand::Params& params) { return toggleMixerSection(params); });
    registerCommand(TOGGLE_AUX_SEND_COMMAND, [this](const rcommand::Params& params) { return toggleAuxSend(params); });
    registerCommand(TOGGLE_AUX_CHANNEL_COMMAND, [this](const rcommand::Params& params) { return toggleAuxChannel(params); });
}

muse::Ret PlaybackCommandsController::rewind(const muse::rcommand::Params& params)
{
    double secs = params.at("position").toDouble();
    return playbackController()->rewind(secs_t(secs));
}

// PROTOTYPE, not verified: Finale transport "back/forward one measure".
// Back goes to the start of the current measure when the position is past its first beat,
// otherwise to the start of the previous measure (like a CD player's back button).
muse::Ret PlaybackCommandsController::seekMeasure(int delta)
{
    if (!playbackController()->isPlayAllowed()) {
        return make_ret(Ret::Code::NotSupported);
    }

    const engraving::MeasureBeat beat = playbackController()->currentBeat();
    int target = beat.measureIndex;
    if (delta > 0) {
        target = std::min(beat.measureIndex + delta, beat.maxMeasureIndex);
    } else if (beat.beat < 0.5f) {
        target = std::max(beat.measureIndex + delta, 0);
    }

    playbackController()->seekBeat(target, 0);
    return make_ok();
}

// PROTOTYPE, not verified: Finale Click and Countoff dialog (F:db-click-and-countoff.txt). Only the settings that map
// onto MuseScore are offered: Countoff when, Measures, and Velocity for Down Beats / Other Beats (Finale Click source).
muse::Ret PlaybackCommandsController::showClickAndCountoff()
{
    QDialog dlg;
    dlg.setObjectName("ClickAndCountoffDialog");
    dlg.setWindowTitle(QObject::tr("Click and countoff"));
    auto* form = new QFormLayout();

    auto* when = new QComboBox(&dlg);
    when->addItem(QObject::tr("Always"), int(CountInWhen::Always));
    when->addItem(QObject::tr("While recording (real-time input)"), int(CountInWhen::WhenRecording));
    when->addItem(QObject::tr("While playing"), int(CountInWhen::WhenPlaying));
    when->addItem(QObject::tr("Never"), int(CountInWhen::Never));
    when->setCurrentIndex(when->findData(int(configuration()->countInWhen())));
    form->addRow(QObject::tr("Count-in:"), when);

    auto* measures = new QSpinBox(&dlg);
    measures->setRange(0, 16);
    measures->setValue(configuration()->countInMeasures());
    form->addRow(QObject::tr("Measures:"), measures);

    auto* down = new QSpinBox(&dlg);
    down->setRange(0, 127);
    down->setSpecialValueText(QObject::tr("Default"));
    down->setValue(configuration()->clickDownbeatVelocity());
    form->addRow(QObject::tr("Down beat velocity:"), down);

    auto* other = new QSpinBox(&dlg);
    other->setRange(0, 127);
    other->setSpecialValueText(QObject::tr("Default"));
    other->setValue(configuration()->clickOtherBeatVelocity());
    form->addRow(QObject::tr("Other beats velocity:"), other);

    auto* note = new QLabel(QObject::tr("The count-in button in the playback settings menu turns count-in on or off.\n"
                                        "Velocities apply to the count-in at once and to the metronome after the next edit."), &dlg);
    note->setWordWrap(true);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    auto* layout = new QVBoxLayout(&dlg);
    layout->addLayout(form);
    layout->addWidget(note);
    layout->addWidget(buttons);

    if (dlg.exec() != QDialog::Accepted) {
        return make_ret(Ret::Code::Cancel);
    }

    configuration()->setCountInWhen(static_cast<CountInWhen>(when->currentData().toInt()));
    configuration()->setCountInMeasures(measures->value());
    configuration()->setClickDownbeatVelocity(down->value());
    configuration()->setClickOtherBeatVelocity(other->value());
    return make_ok();
}

muse::Ret PlaybackCommandsController::showPlaybackSetup()
{
    interactive()->open("musescore://playback/soundprofiles");
    return make_ok();
}

muse::Ret PlaybackCommandsController::toggleMixerSection(const muse::rcommand::Params& params)
{
    MixerSectionType section = str_conv(params.at("section").toString(), MixerSectionType::Unknown);
    if (section == MixerSectionType::Unknown) {
        return make_ret(Ret::Code::BadArgs);
    }

    bool visible = configuration()->isMixerSectionVisible(section);
    configuration()->setMixerSectionVisible(section, !visible);
    return make_ok();
}

muse::Ret PlaybackCommandsController::toggleAuxSend(const muse::rcommand::Params& params)
{
    if (!params.contains("auxsend-index")) {
        return make_ret(Ret::Code::BadArgs);
    }

    aux_channel_idx_t auxSendIndex = static_cast<aux_channel_idx_t>(params.at("auxsend-index").toInt());
    bool visible = configuration()->isAuxSendVisible(auxSendIndex);
    configuration()->setAuxSendVisible(auxSendIndex, !visible);
    return make_ok();
}

muse::Ret PlaybackCommandsController::toggleAuxChannel(const muse::rcommand::Params& params)
{
    if (!params.contains("auxchannel-index")) {
        return make_ret(Ret::Code::BadArgs);
    }

    aux_channel_idx_t auxChannelIndex = static_cast<aux_channel_idx_t>(params.at("auxchannel-index").toInt());
    bool visible = configuration()->isAuxChannelVisible(auxChannelIndex);
    configuration()->setAuxChannelVisible(auxChannelIndex, !visible);
    return make_ok();
}

void PlaybackCommandsController::registerCommand(const muse::rcommand::Command& command, const std::function<Ret()>& handler)
{
    dispatcher()->onRequest(this, command, [this, command, handler]() {
        if (!commandsState()->commandState(command).enabled) {
            return muse::make_ret(Ret::Code::NotSupported);
        }

        return handler();
    });
}

void PlaybackCommandsController::registerCommand(const muse::rcommand::Command& command,
                                                 const std::function<muse::Ret(const muse::rcommand::Params&)>& handler)
{
    dispatcher()->onRequest(this, command, [this, command, handler](const muse::rcommand::Params& params) {
        if (!commandsState()->commandState(command).enabled) {
            return muse::make_ret(Ret::Code::NotSupported);
        }

        return handler(params);
    });
}

void PlaybackCommandsController::registerCommand(const muse::rcommand::Command& command, Ret (IPlaybackController::* handler)())
{
    registerCommand(command, [this, handler]()
    {
        return (playbackController().get()->*handler)();
    });
}

template<typename P1>
void PlaybackCommandsController::registerCommand(const muse::rcommand::Command& command, Ret (IPlaybackController::* handler)(P1), P1 p1)
{
    registerCommand(command, [this, handler, p1]()
    {
        return (playbackController().get()->*handler)(p1);
    });
}
