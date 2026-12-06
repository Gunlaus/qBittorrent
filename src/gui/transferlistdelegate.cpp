/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2025  Vladimir Golovnev <glassez@yandex.ru>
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

#include "transferlistdelegate.h"

#include <QApplication>
#include <QPainter>
#include <QModelIndex>

#include "base/preferences.h"
#include "uithememanager.h"
#include "transferlistmodel.h"

TransferListDelegate::TransferListDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QSize TransferListDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    // Reimplementing sizeHint() because the 'name' column contains text+icon.
    // When that WHOLE column goes out of view(eg user scrolls horizontally)
    // the rows shrink if the text's height is smaller than the icon's height.
    // This happens because icon from the 'name' column is no longer drawn.

    if (m_nameColHeight == -1)
    {
        const QModelIndex nameColumn = index.sibling(index.row(), TransferListModel::TR_NAME);
        m_nameColHeight = QStyledItemDelegate::sizeHint(option, nameColumn).height();
    }

    QSize size = QStyledItemDelegate::sizeHint(option, index);
    size.setHeight(std::max(m_nameColHeight, size.height()));
    return size;
}

void TransferListDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    switch (index.column())
    {
    case TransferListModel::TR_PROGRESS:
        {
            using namespace BitTorrent;

            const auto isEnableState = [](const TorrentState state) -> bool
            {
                switch (state)
                {
                case TorrentState::Error:
                case TorrentState::StoppedDownloading:
                case TorrentState::Unknown:
                    return false;
                default:
                    return true;
                }
            };

            const int progress = static_cast<int>(index.data(TransferListModel::UnderlyingDataRole).toReal());

            const QModelIndex statusIndex = index.siblingAtColumn(TransferListModel::TR_STATUS);
            const auto torrentState = statusIndex.data(TransferListModel::UnderlyingDataRole).value<TorrentState>();

            if (UIThemeManager::instance()->isImagineStyle())
            {
                const QString value = index.data().toString();
                QStyleOptionViewItem cell {option};
                initStyleOption(&cell, index);
                cell.text.clear();
                const QStyle *style = cell.widget ? cell.widget->style() : QApplication::style();
                style->drawControl(QStyle::CE_ItemViewItem, &cell, painter, cell.widget);
                const QRect bounds = cell.rect.adjusted(9, 0, -9, 0);
                const int labelWidth = cell.fontMetrics.horizontalAdvance(value);
                const int trackWidth = bounds.width() - labelWidth - 9;
                painter->save();
                painter->setRenderHint(QPainter::Antialiasing);
                if (trackWidth > 8)
                {
                    const QRectF track(bounds.left(), bounds.center().y() - 2, trackWidth, 4);
                    painter->setPen(Qt::NoPen);
                    painter->setBrush(QColor(54, 70, 88));
                    painter->drawRoundedRect(track, 2, 2);
                    if (progress > 0)
                    {
                        painter->setBrush(isEnableState(torrentState) ? QColor(67, 180, 255) : QColor(111, 132, 155));
                        painter->drawRoundedRect(QRectF(track.topLeft(),
                            QSizeF(track.width() * std::clamp(progress, 0, 100) / 100.0, track.height())), 2, 2);
                    }
                }
                painter->setPen(QColor(205, 220, 236));
                painter->setFont(cell.font);
                painter->drawText(bounds, Qt::AlignVCenter | Qt::AlignRight, value);
                painter->restore();
                break;
            }

            QStyleOptionViewItem customOption {option};
            customOption.state.setFlag(QStyle::State_Enabled, isEnableState(torrentState));

            const QColor color = Preferences::instance()->getProgressBarFollowsTextColor() ? index.data(Qt::ForegroundRole).value<QColor>() : QColor();

            m_progressBarPainter.paint(painter, customOption, index.data().toString(), progress, color);
        }
        break;
    default:
        QStyledItemDelegate::paint(painter, option, index);
        break;
    }
}
