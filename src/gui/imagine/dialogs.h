// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>
#include <QDialogButtonBox>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QString>
#include <QVBoxLayout>

namespace Imagine
{
    inline QLabel *label(QWidget *parent, const QString &text, const char *objectName)
    {
        auto *result = new QLabel(text, parent);
        result->setObjectName(QString::fromLatin1(objectName));
        result->setTextFormat(Qt::PlainText);
        return result;
    }

    inline void decorateDialog(QDialog *dialog, QVBoxLayout *layout, const QString &title, const QString &description,
        QDialogButtonBox *buttons, const bool destructive = false)
    {
        dialog->setProperty("imagineDialog", true);
        layout->setContentsMargins(20, 18, 20, 16);
        layout->setSpacing(14);

        auto *header = new QFrame(dialog);
        header->setObjectName(QStringLiteral("imagineDialogHeader"));
        header->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        auto *headerLayout = new QVBoxLayout(header);
        headerLayout->setContentsMargins(17, 13, 17, 14);
        headerLayout->setSpacing(4);
        headerLayout->addWidget(label(header, title, "imagineDialogTitle"));
        if (!description.isEmpty())
        {
            auto *subtitle = label(header, description, "imagineDialogDescription");
            subtitle->setWordWrap(true);
            headerLayout->addWidget(subtitle);
        }
        layout->insertWidget(0, header);

        if (auto *button = buttons->button(QDialogButtonBox::Ok))
            button->setObjectName(destructive ? QStringLiteral("imagineDestructiveButton") : QStringLiteral("imaginePrimaryButton"));
    }
}
