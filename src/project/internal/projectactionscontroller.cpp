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

#include "projectactionscontroller.h"

#include "engraving/dom/score.h" // PROTOTYPE, not verified
#include "translation.h"
#include "notation/iexcerptnotation.h"
#include "notation/inotationpainting.h"
#include "notation/inotationelements.h"

#include <QBuffer>
#include <QFileInfo>
#include <QTemporaryFile>
#include <QUrl>
#include <QUrlQuery>
#include <QTimer>
#include <QApplication> // PROTOTYPE, not verified: bookmark dialogs
#include <QDialog>
#include <QDialogButtonBox>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <qobject.h>

#include "async/async.h"
#include "defer.h"
#include "types/ret.h"
#include "rcommand/commandtypes.h"

#include "notation/imasternotation.h"
#include "notation/inotationinteraction.h"
#include "notation/inotationselection.h"

#include "inotationproject.h"
#include "notation/inotationundostack.h" // PROTOTYPE, not verified
#include "notation/internal/scorebookmarks.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/segment.h"
#include "engraving/editing/editscoreproperties.h"
#include "types/projecturis.h"

#include "../projectcommands.h"
#include "appshell/appshellcommands.h"

#include "log.h"

using namespace mu;
using namespace mu::project;
using namespace mu::notation;
using namespace muse;

void ProjectActionsController::init()
{
    auto d = commandDispatcher();

    d->onRequest(this, PROJECT_NEW_COMMAND, [this]() { return newProject(); });
    d->onRequest(this, PROJECT_OPEN_COMMAND, [this](const rcommand::Params& params) { return openProject(params); });
    d->onRequest(this, PROJECT_CLOSE_COMMAND, [this]() { return closeProject(); });

    d->onRequest(this, PROJECT_SAVE_COMMAND, [this]() { return runAsync(saveProject(SaveMode::Save)); });
    d->onRequest(this, PROJECT_SAVE_AS_COMMAND, [this]() { return runAsync(saveProject(SaveMode::SaveAs)); });
    d->onRequest(this, PROJECT_SAVE_A_COPY_COMMAND, [this]() { return runAsync(saveProject(SaveMode::SaveCopy)); });
    d->onRequest(this, PROJECT_SAVE_SELECTION_COMMAND, [this]() {
        return runAsync(saveProject(SaveMode::SaveSelection, SaveLocationType::Local));
    });
    d->onRequest(this, PROJECT_SAVE_TO_CLOUD_COMMAND, [this]() { return runAsync(saveProject(SaveMode::Save, SaveLocationType::Cloud)); });
    d->onRequest(this, PROJECT_SAVE_AT_COMMAND, [this](const rcommand::Params& params) { return runAsync(saveProjectAt(params)); });

    d->onRequest(this, PROJECT_PUBLISH_COMMAND, [this]() { return runAsync(publish()); });
    d->onRequest(this, PROJECT_SHARE_AUDIO_COMMAND, [this]() { return runAsync(sharedAudio()); });

    d->onRequest(this, PROJECT_EXPORT_COMMAND, [this]() { return exportScore(); });
    d->onRequest(this, PROJECT_CONVERT_TO_SCORE_COMMAND, [this]() { return convertFileToScore(); });

    d->onRequest(this, PROJECT_PRINT_COMMAND, [this]() { return printScore(); });
    d->onRequest(this, PROJECT_PRINT_PARTS_COMMAND, [this]() { return printScoreAndParts(); }); // PROTOTYPE, not verified
    d->onRequest(this, PROJECT_ADD_BOOKMARK_COMMAND, [this]() { return addBookmark(); }); // PROTOTYPE, not verified
    d->onRequest(this, PROJECT_GO_TO_BOOKMARK_COMMAND, [this]() { return showBookmarks(); }); // PROTOTYPE, not verified
    d->onRequest(this, PROJECT_CLEAR_RECENT_COMMAND, [this]() { return clearRecentScores(); });
    d->onRequest(this, PROJECT_CONTINUE_LAST_SESSION_COMMAND, [this]() { return continueLastSession(); });
    d->onRequest(this, PROJECT_PROPERTIES_COMMAND, [this]() { return openProjectProperties(); });

    saveProjectScenario()->busyChanged().onNotify(this, [this]() {
        m_busyChanged.notify();
    });

    openProjectScenario()->busyChanged().onNotify(this, [this]() {
        m_busyChanged.notify();
    });

    closeProjectScenario()->busyChanged().onNotify(this, [this]() {
        m_busyChanged.notify();
    });

    // listen changes
    projectSession()->projectChanged().onNotify(this, [this]() {
        auto project = projectSession()->project();
        if (project) {
            project->needSaveChanged().onNotify(this, [this]() {
                m_needSaveChanged.notify();
            });
        }

        auto notation = projectSession()->currentNotation();
        if (notation) {
            notation->interaction()->selectionChanged().onNotify(this, [this]() {
                m_hasSelectionChanged.notify();
            });
        }
    });
}

bool ProjectActionsController::hasProject() const
{
    return currentNotationProject() != nullptr;
}

muse::async::Notification ProjectActionsController::hasProjectChanged() const
{
    return projectSession()->projectChanged();
}

bool ProjectActionsController::needSave() const
{
    return currentNotationProject() ? currentNotationProject()->isNeedSave() : false;
}

muse::async::Notification ProjectActionsController::needSaveChanged() const
{
    return m_needSaveChanged;
}

bool ProjectActionsController::isBusy(BusyStatus status) const
{
    return m_busyStatuses.contains(status)
           || saveProjectScenario()->isBusy(status)
           || openProjectScenario()->isBusy(status)
           || closeProjectScenario()->isBusy(status);
}

void ProjectActionsController::setBusy(BusyStatus status, bool isBusy)
{
    bool wasBusy = m_busyStatuses.contains(status);
    if (wasBusy == isBusy) {
        return;
    }

    if (isBusy) {
        m_busyStatuses.insert(status);
    } else {
        m_busyStatuses.erase(status);
    }

    m_busyChanged.notify();
}

muse::async::Notification ProjectActionsController::busyChanged() const
{
    return m_busyChanged;
}

bool ProjectActionsController::hasSelection() const
{
    return currentNotationSelection() ? !currentNotationSelection()->isNone() : false;
}

muse::async::Notification ProjectActionsController::hasSelectionChanged() const
{
    return m_hasSelectionChanged;
}

INotationProjectPtr ProjectActionsController::currentNotationProject() const
{
    return projectSession()->project();
}

IMasterNotationPtr ProjectActionsController::currentMasterNotation() const
{
    return currentNotationProject() ? currentNotationProject()->masterNotation() : nullptr;
}

INotationPtr ProjectActionsController::currentNotation() const
{
    return currentMasterNotation() ? currentMasterNotation()->notation() : nullptr;
}

INotationInteractionPtr ProjectActionsController::currentInteraction() const
{
    return currentNotation() ? currentNotation()->interaction() : nullptr;
}

INotationSelectionPtr ProjectActionsController::currentNotationSelection() const
{
    return currentNotation() ? currentInteraction()->selection() : nullptr;
}

muse::Ret ProjectActionsController::openPageIfNeed(muse::Uri pageUri)
{
    if (!interactive()->isOpened(pageUri).val) {
        interactive()->open(pageUri);
    }
    return make_ret(Ret::Code::Ok);
}

muse::Ret ProjectActionsController::openProject(const muse::io::path_t& path, const QString& displayNameOverride)
{
    return runAsync(openProjectScenario()->openProject(path, displayNameOverride));
}

muse::Ret ProjectActionsController::openProject(const muse::rcommand::Params& params)
{
    return runAsync(openProjectScenario()->openProject(params));
}

bool ProjectActionsController::isProjectOpened(const muse::io::path_t& scorePath) const
{
    auto project = projectSession()->project();
    if (!project) {
        return false;
    }

    LOGD() << "project->path: " << project->path() << ", check path: " << scorePath;
    if (project->path() == scorePath) {
        return true;
    }

    return false;
}

bool ProjectActionsController::isAnyProjectOpened() const
{
    auto project = projectSession()->project();
    if (project) {
        return true;
    }
    return false;
}

muse::Ret ProjectActionsController::newProject()
{
    //! NOTE This method is synchronous,
    //! but inside `multiwindowsProvider` there can be an event loop
    //! to wait for the responses from other instances, accordingly,
    //! the events (like user click) can be executed and this method can be called several times,
    //! before the end of the current call.
    //! So we ignore all subsequent calls until the current one completes.
    if (isBusy(BusyStatus::Opening)) {
        return make_ret(Ret::Code::Busy);
    }
    setBusy(BusyStatus::Opening, true);

    DEFER {
        setBusy(BusyStatus::Opening, false);
    };

    if (projectSession()->project()) {
        if (multiwindowsProvider()->isHasWindowWithoutProject()) {
            multiwindowsProvider()->activateWindowWithoutProject({ QString::fromStdString(PROJECT_NEW_COMMAND.toString()) });
            return make_ok();
        }
        QStringList args;
        args << "--session-type" << "start-with-new";
        multiwindowsProvider()->openNewWindow(args);
        return make_ok();
    }

    auto promise = interactive()->open(NEW_SCORE_URI);
    promise.onResolve(this, [this](const Val&) {
        Ret ret = openProjectScenario()->finishOpening();

        if (!ret) {
            LOGE() << ret.toString();
        }
    });

    return make_ok();
}

muse::Ret ProjectActionsController::closeProject()
{
    bool anyInstanceWithoutProject = multiwindowsProvider()->isHasWindowWithoutProject();

    return runAsync(closeProjectScenario()->closeOpenedProject(true)
                    .then<Ret>(this, [this, anyInstanceWithoutProject](const Ret& ret, auto resolve) {
        if (ret && anyInstanceWithoutProject) {
            //! NOTE: we need to call `quit` in the next event loop due to controlling the lifecycle of this method
            async::Async::call(this, [this]() {
                commandDispatcher()->dispatch(appshell::APP_QUIT_COMMAND, { { "all_instances", muse::Val(false) } });
            });
            multiwindowsProvider()->activateWindowWithoutProject();
        }

        return resolve(ret);
    }));
}

//! Commands report that the flow has started; its outcome is shown to the user by the scenario itself
muse::Ret ProjectActionsController::runAsync(async::Promise<Ret> flow)
{
    flow.onResolve(this, [](const Ret& ret) {
        if (!ret) {
            LOGD() << ret.toString();
        }
    });

    return make_ok();
}

async::Promise<Ret> ProjectActionsController::saveProject(SaveMode saveMode, SaveLocationType saveLocationType, bool force)
{
    return saveProjectScenario()->saveProject(saveMode, saveLocationType, force);
}

async::Promise<Ret> ProjectActionsController::publish()
{
    return saveProjectScenario()->publish();
}

async::Promise<Ret> ProjectActionsController::sharedAudio()
{
    return saveProjectScenario()->shareAudio();
}

async::Promise<Ret> ProjectActionsController::saveProjectAt(const muse::rcommand::Params& params)
{
    return saveProjectScenario()->saveProjectAt(params);
}

muse::Ret ProjectActionsController::convertFileToScore()
{
    convertFileToScoreScenario()->convertFiles();
    return make_ok();
}

muse::Ret ProjectActionsController::clearRecentScores()
{
    recentFilesController()->clearRecentFiles();
    return make_ok();
}

muse::Ret ProjectActionsController::continueLastSession()
{
    const RecentFilesList& recentScorePaths = recentFilesController()->recentFilesList();

    if (recentScorePaths.empty()) {
        Ret ret = openPageIfNeed(HOME_PAGE_URI);
        if (!ret) {
            LOGE() << ret.toString();
        }
        return ret;
    }

    muse::io::path_t lastScorePath = recentScorePaths.front().path;
    return openProject(lastScorePath);
}

muse::Ret ProjectActionsController::exportScore()
{
    static const Uri EXPORT_URI("musescore://project/export");
    if (!interactive()->isOpened(EXPORT_URI).val) {
        interactive()->open(EXPORT_URI);
    }
    return make_ok();
}

muse::Ret ProjectActionsController::printScore()
{
    INotationPtr notation = projectSession()->currentNotation();
    if (!notation) {
        return make_ret(Ret::Code::InternalError);
    }

    printProvider()->printNotation(notation);
    return make_ok();
}

// PROTOTYPE, not verified: Finale-style "print score and parts" (finale-top5 branch)
muse::Ret ProjectActionsController::printScoreAndParts()
{
    IMasterNotationPtr master = currentMasterNotation();
    if (!master) {
        return make_ret(Ret::Code::InternalError);
    }

    std::vector<print::IPrintProvider::PrintItem> items;
    items.push_back({ muse::qtrc("project", "Full score"), master->notation(), 1, true });

    const ExcerptNotationList potential = master->potentialExcerpts();
    for (const IExcerptNotationPtr& excerpt : potential) {
        items.push_back({ excerpt->name().toQString(), excerpt->notation(), 1, true });
    }

    std::vector<std::pair<INotationPtr, ViewMode> > restoreModes;

    auto prepare = [master, potential, &restoreModes](const std::vector<INotationPtr>& chosen) {
        ExcerptNotationList toInit;
        for (const INotationPtr& n : chosen) {
            for (const IExcerptNotationPtr& e : potential) {
                if (e->notation() == n) {
                    toInit.push_back(e);
                }
            }
        }
        master->initExcerpts(toInit);

        for (const INotationPtr& n : chosen) {
            restoreModes.emplace_back(n, n->painting()->viewMode());
            n->painting()->setViewMode(ViewMode::PAGE);
            mu::engraving::Score* score = n->elements()->msScore();
            if (!score->autoLayoutEnabled()) {
                score->doLayout();
            }
        }
    };

    muse::Ret ret = printProvider()->printNotations(items, prepare);

    for (auto& [n, mode] : restoreModes) {
        n->painting()->setViewMode(mode);
    }
    return ret;
}

muse::Ret ProjectActionsController::openProjectProperties()
{
    interactive()->open(PROJECT_PROPERTIES_URI);
    return make_ok();
}

// PROTOTYPE, not verified: Finale-style named bookmarks (finale-next4 branch).
// Finale reference: View > Bookmarks > Add Bookmark (F:db-add-bookmark.txt), Edit Bookmarks (F:db-edit-bookmarks.txt),
// and the Bookmarks submenu that lists bookmarks to jump to (F:sub-bookmarks.txt). Implemented from MuseScore's own
// code; bookmarks are stored in the master score's meta tags so they are saved with the .mscz.
namespace {
int absoluteMeasureNo(const mu::engraving::Score* score, const mu::engraving::Measure* target)
{
    int no = 1;
    for (const mu::engraving::Measure* m = score->firstMeasure(); m; m = m->nextMeasure(), ++no) {
        if (m == target) {
            return no;
        }
    }
    return 1;
}

int selectedMeasureNo(const INotationPtr& notation)
{
    const mu::engraving::Score* score = notation->elements()->msScore();
    const mu::engraving::Selection& sel = score->selection();
    const mu::engraving::Measure* m = nullptr;
    if (sel.isRange() && sel.startSegment()) {
        m = sel.startSegment()->measure();
    } else if (sel.element()) {
        m = sel.element()->findMeasure();
    } else if (!sel.elements().empty()) {
        m = sel.elements().front()->findMeasure();
    }
    return m ? absoluteMeasureNo(score, m) : 1;
}

void storeBookmarks(const IMasterNotationPtr& master, const ScoreBookmarkList& list, const TranslatableString& actionName)
{
    mu::engraving::MasterScore* score = master->masterScore();
    std::map<String, String> tags = score->metaTags();
    if (list.empty()) {
        tags.erase(bookmarks::META_TAG_KEY);
    } else {
        tags[bookmarks::META_TAG_KEY] = bookmarks::serialize(list);
    }
    master->notation()->undoStack()->prepareChanges(actionName);
    score->undo(new mu::engraving::ChangeMetaTags(score, tags));
    master->notation()->undoStack()->commitChanges();
    master->notation()->notationChanged().send(muse::RectF());
}

void goToMeasure(const INotationPtr& notation, int measureNo)
{
    mu::engraving::Measure* m = notation->elements()->measure(measureNo - 1);
    if (!m) {
        return;
    }
    notation->interaction()->clearSelection(); // a range select would otherwise extend the old selection
    notation->interaction()->select({ m }, mu::engraving::SelectType::RANGE, 0);
    notation->interaction()->showItem(m);
}
}

muse::Ret ProjectActionsController::addBookmark()
{
    IMasterNotationPtr master = currentMasterNotation();
    INotationPtr notation = projectSession()->currentNotation();
    if (!master || !notation) {
        return make_ret(Ret::Code::InternalError);
    }

    const int measureNo = selectedMeasureNo(notation);
    bool ok = false;
    const QString name = QInputDialog::getText(QApplication::activeWindow(), muse::qtrc("project", "Add bookmark"),
                                               muse::qtrc("project", "Bookmark name for measure %1:").arg(measureNo),
                                               QLineEdit::Normal, bookmarks::defaultName(measureNo).toQString(), &ok);
    if (!ok) {
        return make_ret(Ret::Code::Cancel);
    }

    ScoreBookmarkList list = bookmarks::parse(master->masterScore()->metaTag(bookmarks::META_TAG_KEY));
    bookmarks::addOrReplace(list, { String::fromQString(name), measureNo });
    storeBookmarks(master, list, TranslatableString("undoableAction", "Add bookmark"));
    return make_ok();
}

muse::Ret ProjectActionsController::showBookmarks()
{
    IMasterNotationPtr master = currentMasterNotation();
    INotationPtr notation = projectSession()->currentNotation();
    if (!master || !notation) {
        return make_ret(Ret::Code::InternalError);
    }

    ScoreBookmarkList list = bookmarks::parse(master->masterScore()->metaTag(bookmarks::META_TAG_KEY));

    QDialog dlg(QApplication::activeWindow());
    dlg.setObjectName("BookmarksDialog");
    dlg.setWindowTitle(muse::qtrc("project", "Bookmarks"));
    auto* layout = new QVBoxLayout(&dlg);
    auto* hint = new QLabel(muse::qtrc("project", "Bookmarks keep an absolute measure number. "
                                                  "Add one with Ctrl+Alt+K (View > Bookmarks > Add bookmark)."), &dlg);
    hint->setWordWrap(true);
    layout->addWidget(hint);
    auto* listWidget = new QListWidget(&dlg);
    listWidget->setMinimumSize(360, 220);
    layout->addWidget(listWidget);

    auto refill = [&]() {
        listWidget->clear();
        for (const ScoreBookmark& b : list) {
            listWidget->addItem(muse::qtrc("project", "%1  (measure %2)").arg(b.name.toQString()).arg(b.measureNo));
        }
        if (!list.empty()) {
            listWidget->setCurrentRow(0);
        }
    };
    refill();

    auto* buttons = new QDialogButtonBox(&dlg);
    QPushButton* goButton = buttons->addButton(muse::qtrc("project", "Go to"), QDialogButtonBox::AcceptRole);
    QPushButton* deleteButton = buttons->addButton(muse::qtrc("project", "Delete"), QDialogButtonBox::ActionRole);
    buttons->addButton(QDialogButtonBox::Close);
    layout->addWidget(buttons);

    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    QObject::connect(goButton, &QPushButton::clicked, &dlg, &QDialog::accept);
    QObject::connect(listWidget, &QListWidget::itemDoubleClicked, &dlg, &QDialog::accept);
    QObject::connect(deleteButton, &QPushButton::clicked, &dlg, [&]() {
        const int row = listWidget->currentRow();
        if (row < 0 || row >= int(list.size())) {
            return;
        }
        bookmarks::remove(list, list[row].name);
        storeBookmarks(master, list, TranslatableString("undoableAction", "Delete bookmark"));
        refill();
    });

    if (dlg.exec() != QDialog::Accepted) {
        return make_ok();
    }

    const int row = listWidget->currentRow();
    if (row >= 0 && row < int(list.size())) {
        goToMeasure(notation, list[row].measureNo);
    }
    return make_ok();
}
