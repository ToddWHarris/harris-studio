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
#include "printprovider.h"

#include <QPrinter>
#include <QPrintDialog>
#include <QWindow>

// PROTOTYPE, not verified: widgets for the "Print score and parts" dialog
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QImage>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

#include "printplan.h"

#include "draw/painter.h"

#include "notation/inotationpainting.h"

#include "log.h"

using namespace muse;
using namespace muse::draw;
using namespace mu::notation;

namespace mu::print {
PrintProvider::PrintProvider(const kors::modularity::ContextPtr& iocCtx)
    : Contextable(iocCtx)
{
}

Ret PrintProvider::printNotation(INotationPtr notation)
{
    IF_ASSERT_FAILED(notation) {
        return make_ret(Ret::Code::InternalError);
    }

    INotationPaintingPtr painting = notation->painting();

    SizeF pageSizeInch = painting->pageSizeInch();
    QPrinter printerDev(QPrinter::HighResolution);
    QPageSize ps(QPageSize::id(pageSizeInch.toQSizeF(), QPageSize::Inch));
    printerDev.setPageSize(ps);
    printerDev.setPageOrientation(pageSizeInch.width() > pageSizeInch.height() ? QPageLayout::Landscape : QPageLayout::Portrait);

    //printerDev.setCreator("MuseScore Studio Version: " VERSION);
    printerDev.setFullPage(true);
    if (!printerDev.setPageMargins(QMarginsF())) {
        LOGW() << "unable to clear printer margins";
    }

    printerDev.setDocName(notation->projectWorkTitleAndPartName().toQString());
    printerDev.setOutputFormat(QPrinter::NativeFormat);
    printerDev.setFromTo(1, painting->pageCount());

    QPrintDialog pd(&printerDev);
    pd.setMinMax(1, painting->pageCount());

    // HACK: ensure we have a valid windowHandle to which we can set a transient parent to
    pd.winId();
    // the print dialog needs a valid parent window to show the modern print dialog on Windows 11
    pd.windowHandle()->setTransientParent(mainWindow()->qWindow());
    if (!pd.exec()) {
        return muse::make_ret(Ret::Code::Cancel);
    }

    Painter painter(&printerDev, "print");

    INotationPainting::Options opt;
    opt.fromPage = printerDev.fromPage() - 1;
    opt.toPage = printerDev.toPage() - 1;
    // See https://doc.qt.io/qt-5/qprinter.html#supportsMultipleCopies
    opt.copyCount = printerDev.supportsMultipleCopies() ? 1 : printerDev.copyCount();
    opt.deviceDpi = printerDev.logicalDpiX();
    opt.onNewPage = [&printerDev]() { printerDev.newPage(); };

    painting->paintPrint(&painter, opt);

    painter.endDraw();

    return muse::make_ok();
}

// =====================================================================================
// PROTOTYPE, not verified: Finale-style "Print score and parts" (finale-top5 branch)
// =====================================================================================

namespace {
struct PartsDialogResult {
    bool accepted = false;
    bool twoUp = false;
    bool newSheetPerCopy = true;
};

PartsDialogResult runPartsDialog(std::vector<IPrintProvider::PrintItem>& items, QWindow* parentWindow)
{
    QDialog dlg;
    dlg.setWindowTitle(QObject::tr("Print score and parts"));
    dlg.setObjectName("PrintScoreAndPartsDialog");

    auto* layout = new QVBoxLayout(&dlg);
    layout->addWidget(new QLabel(QObject::tr("Choose what to print and how many copies of each:")));

    auto* table = new QTableWidget(int(items.size()), 2, &dlg);
    table->setHorizontalHeaderLabels({ QObject::tr("Score / part"), QObject::tr("Copies") });
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->verticalHeader()->hide();

    std::vector<QSpinBox*> spins;
    for (int row = 0; row < int(items.size()); ++row) {
        auto* nameItem = new QTableWidgetItem(items[row].name);
        nameItem->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
        nameItem->setCheckState(items[row].selected ? Qt::Checked : Qt::Unchecked);
        table->setItem(row, 0, nameItem);

        auto* spin = new QSpinBox(table);
        spin->setRange(1, 999);
        spin->setValue(std::max(items[row].copies, 1));
        table->setCellWidget(row, 1, spin);
        spins.push_back(spin);
    }
    layout->addWidget(table);

    auto* twoUp = new QCheckBox(QObject::tr("2-up: two pages side by side on one sheet (two Letter pages on 11x17 / Tabloid)"), &dlg);
    layout->addWidget(twoUp);
    auto* newSheet = new QCheckBox(QObject::tr("Start each copy on a new sheet when printing double-sided"), &dlg);
    newSheet->setChecked(true);
    layout->addWidget(newSheet);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    buttons->button(QDialogButtonBox::Ok)->setText(QObject::tr("Print…"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    layout->addWidget(buttons);

    dlg.resize(560, 420);
    dlg.winId();
    if (parentWindow && dlg.windowHandle()) {
        dlg.windowHandle()->setTransientParent(parentWindow);
    }

    PartsDialogResult result;
    if (dlg.exec() != QDialog::Accepted) {
        return result;
    }

    for (int row = 0; row < int(items.size()); ++row) {
        items[row].selected = table->item(row, 0)->checkState() == Qt::Checked;
        items[row].copies = spins[row]->value();
    }
    result.accepted = true;
    result.twoUp = twoUp->isChecked();
    result.newSheetPerCopy = newSheet->isChecked();
    return result;
}
}

Ret PrintProvider::printNotations(std::vector<PrintItem> items, const PrepareFunc& prepare)
{
    if (items.empty()) {
        return make_ret(Ret::Code::InternalError);
    }

    QWindow* parentWindow = mainWindow() ? mainWindow()->qWindow() : nullptr;
    const PartsDialogResult choice = runPartsDialog(items, parentWindow);
    if (!choice.accepted) {
        return muse::make_ret(Ret::Code::Cancel);
    }

    std::vector<PrintItem> chosen;
    std::vector<INotationPtr> notations;
    for (const PrintItem& item : items) {
        if (item.selected && item.notation && item.copies > 0) {
            chosen.push_back(item);
            notations.push_back(item.notation);
        }
    }
    if (chosen.empty()) {
        return muse::make_ret(Ret::Code::Cancel);
    }

    if (prepare) {
        prepare(notations);
    }

    // sheet size from the first chosen score/part; 2-up puts two of its pages side by side
    const SizeF pageInch = chosen.front().notation->painting()->pageSizeInch();
    const QSizeF sheetInch = choice.twoUp ? QSizeF(pageInch.width() * 2, pageInch.height()) : pageInch.toQSizeF();

    QPrinter printerDev(QPrinter::HighResolution);
    printerDev.setPageSize(QPageSize(QPageSize::id(sheetInch, QPageSize::Inch, QPageSize::FuzzyOrientationMatch)));
    printerDev.setPageOrientation(sheetInch.width() > sheetInch.height() ? QPageLayout::Landscape : QPageLayout::Portrait);
    printerDev.setFullPage(true);
    if (!printerDev.setPageMargins(QMarginsF())) {
        LOGW() << "unable to clear printer margins";
    }
    printerDev.setDocName(QObject::tr("Score and parts"));

    // Test hook for the Xvfb smoke test: print to a PDF file instead of showing the system dialog
    const QByteArray pdfPath = qgetenv("MU_PROTO_PRINT_TO_PDF");
    if (!pdfPath.isEmpty()) {
        printerDev.setOutputFormat(QPrinter::PdfFormat);
        printerDev.setOutputFileName(QString::fromLocal8Bit(pdfPath));
        if (choice.newSheetPerCopy) {
            printerDev.setDuplex(QPrinter::DuplexLongSide);
        }
    } else {
        printerDev.setOutputFormat(QPrinter::NativeFormat);
        QPrintDialog pd(&printerDev);
        pd.setOption(QAbstractPrintDialog::PrintPageRange, false);
        pd.winId();
        if (parentWindow && pd.windowHandle()) {
            pd.windowHandle()->setTransientParent(parentWindow);
        }
        if (!pd.exec()) {
            return muse::make_ret(Ret::Code::Cancel);
        }
    }

    std::vector<PrintPlanInput> planInput;
    for (const PrintItem& item : chosen) {
        planInput.push_back({ int(item.notation->painting()->pageCount()), item.copies });
    }
    PrintPlanOptions planOpt;
    planOpt.twoUp = choice.twoUp;
    planOpt.duplex = choice.newSheetPerCopy && printerDev.duplex() != QPrinter::DuplexNone;
    if (!pdfPath.isEmpty()) {
        // Qt's PDF output always reports DuplexNone, so the test hook treats the checkbox as "duplex on"
        planOpt.duplex = choice.newSheetPerCopy;
    }
    const std::vector<PrintSide> plan = makePrintPlan(planInput, planOpt);
    LOGI() << "print score and parts: " << plan.size() << " sides, twoUp=" << planOpt.twoUp << " duplexPadding=" << planOpt.duplex;

    if (!choice.twoUp) {
        // 1-up: vector output through the normal print path, one page at a time
        Painter painter(&printerDev, "print-parts");
        bool first = true;
        for (const PrintSide& side : plan) {
            if (!first) {
                printerDev.newPage();
            }
            first = false;
            const PrintSlot& slot = side.cells[0];
            if (slot.item < 0) {
                continue; // blank back side
            }
            INotationPainting::Options opt;
            opt.fromPage = slot.page;
            opt.toPage = slot.page;
            opt.copyCount = 1;
            opt.deviceDpi = printerDev.logicalDpiX();
            chosen[slot.item].notation->painting()->paintPrint(&painter, opt);
        }
        painter.endDraw();
        return muse::make_ok();
    }

    // 2-up: each page is rendered to an image at 360 dpi, then placed on the left or right half of the sheet.
    // (A vector 2-up path would need the engraving painter to accept an offset; left for later.)
    constexpr int RENDER_DPI = 360;
    QPainter qp(&printerDev);
    const QRectF sheet = printerDev.paperRect(QPrinter::DevicePixel);
    bool first = true;
    for (const PrintSide& side : plan) {
        if (!first) {
            printerDev.newPage();
        }
        first = false;
        for (int s = 0; s < 2; ++s) {
            const PrintSlot& slot = side.cells[s];
            if (slot.item < 0) {
                continue;
            }
            INotationPaintingPtr painting = chosen[slot.item].notation->painting();
            const SizeF pin = painting->pageSizeInch();
            QImage img(int(pin.width() * RENDER_DPI), int(pin.height() * RENDER_DPI), QImage::Format_ARGB32_Premultiplied);
            img.setDotsPerMeterX(int(RENDER_DPI / 0.0254));
            img.setDotsPerMeterY(int(RENDER_DPI / 0.0254));
            img.fill(Qt::white);
            {
                Painter p(&img, "print-2up-page");
                INotationPainting::Options opt;
                opt.fromPage = slot.page;
                opt.toPage = slot.page;
                opt.copyCount = 1;
                opt.deviceDpi = RENDER_DPI;
                painting->paintPng(&p, opt);
                p.endDraw();
            }
            const QRectF half(sheet.left() + s * sheet.width() / 2.0, sheet.top(), sheet.width() / 2.0, sheet.height());
            QSizeF target = QSizeF(img.size()).scaled(half.size(), Qt::KeepAspectRatio);
            QRectF dest(half.left() + (half.width() - target.width()) / 2.0, half.top() + (half.height() - target.height()) / 2.0,
                        target.width(), target.height());
            qp.drawImage(dest, img);
        }
    }
    qp.end();
    return muse::make_ok();
}
}
