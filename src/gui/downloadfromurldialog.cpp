/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2006  Christophe Dumez <chris@qbittorrent.org>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If you
 * modify file(s), you may extend this exception to your version of the file(s),
 * but you are not obligated to do so. If you do not wish to do so, delete this
 * exception statement from your version.
 */

#include "downloadfromurldialog.h"

#include <QClipboard>
#include <QKeyEvent>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QStringView>

#include "base/net/downloadmanager.h"
#include "imagine/dialogs.h"
#include "ui_downloadfromurldialog.h"
#include "uithememanager.h"
#include "utils.h"

#define SETTINGS_KEY(name) u"DownloadFromURLDialog/" name

namespace
{
    bool isDownloadable(const QString &str)
    {
        return (Net::DownloadManager::hasSupportedScheme(str)
            || str.startsWith(u"magnet:", Qt::CaseInsensitive)
#ifdef QBT_USES_LIBTORRENT2
            || ((str.size() == 64) && !str.contains(QRegularExpression(u"[^0-9A-Fa-f]"_s))) // v2 hex-encoded SHA-256 info-hash
#endif
            || ((str.size() == 40) && !str.contains(QRegularExpression(u"[^0-9A-Fa-f]"_s))) // v1 hex-encoded SHA-1 info-hash
            || ((str.size() == 32) && !str.contains(QRegularExpression(u"[^2-7A-Za-z]"_s)))); // v1 Base32 encoded SHA-1 info-hash
    }
}

DownloadFromURLDialog::DownloadFromURLDialog(QWidget *parent)
    : QDialog(parent)
    , m_ui(new Ui::DownloadFromURLDialog)
    , m_storeDialogSize(SETTINGS_KEY(u"Size"_s))
{
    m_ui->setupUi(this);

    const bool imagine = UIThemeManager::instance()->isImagineStyle();
    if (imagine)
    {
        setWindowTitle(tr("Add from link"));
        auto *form = qobject_cast<QVBoxLayout *>(layout());
        Imagine::decorateDialog(this, form, windowTitle(),
            tr("Queue a magnet link, a torrent URL, or an info hash."), m_ui->buttonBox);

        m_ui->downloadURL_lbl->setText(tr("Transfer links"));
        m_ui->downloadURL_lbl->setObjectName(u"imagineDialogSection"_s);
        m_ui->downloadURL_lbl->setBuddy(m_ui->textUrls);
        m_ui->textUrls->setPlaceholderText(tr("Paste one link or info hash per line"));
        m_ui->textUrls->setAcceptRichText(false);
        m_ui->textUrls->setMinimumHeight(135);
        m_ui->label_infos->setObjectName(u"imagineDialogDescription"_s);
        m_ui->label_infos->setWordWrap(true);
        auto *addButton = m_ui->buttonBox->button(QDialogButtonBox::Ok);
        auto *linkHeader = new QHBoxLayout;
        auto *pasteButton = new QPushButton(tr("Paste"), this);
        form->removeWidget(m_ui->downloadURL_lbl);
        linkHeader->addWidget(m_ui->downloadURL_lbl);
        linkHeader->addStretch();
        linkHeader->addWidget(pasteButton);
        form->insertLayout(1, linkHeader);
        connect(pasteButton, &QPushButton::clicked, this, [this]
        {
            const QString clipboardText = qApp->clipboard()->text();
            if (clipboardText.trimmed().isEmpty())
                return;

            m_ui->textUrls->setPlainText(clipboardText);
            m_ui->textUrls->moveCursor(QTextCursor::End);
            m_ui->textUrls->setFocus();
        });
        m_ui->buttonBox->setCenterButtons(false);
        m_ui->label_infos->setText(tr("One link or info hash per line."));
        const auto updateLinkState = [this, addButton]
        {
            addButton->setEnabled(!m_ui->textUrls->toPlainText().trimmed().isEmpty());
        };
        connect(m_ui->textUrls, &QTextEdit::textChanged, this, updateLinkState);
        updateLinkState();
    }

    m_ui->buttonBox->button(QDialogButtonBox::Ok)->setText(imagine ? tr("Add links") : tr("Download"));
    connect(m_ui->buttonBox, &QDialogButtonBox::accepted, this, &DownloadFromURLDialog::onSubmit);
    connect(m_ui->buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    m_ui->textUrls->setWordWrapMode(imagine
        ? QTextOption::WrapAnywhere : QTextOption::NoWrap);

    // Paste clipboard if there is an URL in it
    const QString clipboardText = qApp->clipboard()->text();
    const QList<QStringView> clipboardList = QStringView(clipboardText).split(u'\n');

    // show urls in the original order as from the clipboard
    QStringList urls;
    urls.reserve(clipboardList.size());

    for (QStringView url : clipboardList)
    {
        url = url.trimmed();

        if (url.isEmpty())
            continue;

        if (const QString urlString = url.toString(); isDownloadable(urlString))
            urls << urlString;
    }

    if (!urls.isEmpty())
    {
        m_ui->textUrls->setPlainText(urls.join(u'\n') + u"\n");
        if (imagine)
        {
            m_ui->textUrls->selectAll();
            m_ui->textUrls->setFocus();
        }
        else
        {
            m_ui->textUrls->moveCursor(QTextCursor::End);
            m_ui->buttonBox->setFocus();
        }
    }

    if (const QSize dialogSize = m_storeDialogSize; dialogSize.isValid())
        resize(dialogSize);
}

DownloadFromURLDialog::~DownloadFromURLDialog()
{
    m_storeDialogSize = size();
    delete m_ui;
}

void DownloadFromURLDialog::onSubmit()
{
    const QString plainText = m_ui->textUrls->toPlainText();
    const QList<QStringView> urls = QStringView(plainText).split(u'\n');

    // process urls in the original order as from the widget
    QSet<QStringView> uniqueURLs;
    QStringList urlList;
    urlList.reserve(urls.size());

    for (QStringView url : urls)
    {
        url = url.trimmed();

        if (url.isEmpty())
            continue;

        if (!uniqueURLs.contains(url))
        {
            uniqueURLs.insert(url);
            urlList << url.toString();
        }
    }

    if (urlList.isEmpty())
    {
        QMessageBox::warning(this, tr("No URL entered"), tr("Please type at least one URL."));
        return;
    }

    emit urlsReadyToBeDownloaded(urlList);
    accept();
}

void DownloadFromURLDialog::keyPressEvent(QKeyEvent *event)
{
    if ((event->modifiers() == Qt::ControlModifier) && (event->key() == Qt::Key_Return))
    {
        onSubmit();
        return;
    }

    QDialog::keyPressEvent(event);
}
