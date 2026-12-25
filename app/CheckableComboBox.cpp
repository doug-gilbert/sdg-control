/*
 * Copyright (c) 2026 Douglas Gilbert.
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include "CheckableComboBox.h"

#include <QAbstractItemView>
#include <QMouseEvent>
#include <QStandardItemModel>

CheckableComboBox::CheckableComboBox(QWidget *parent)
    : QComboBox(parent)
{
    setModel(new QStandardItemModel(this));
    setEditable(false);

    view()->viewport()->installEventFilter(this);
}

void CheckableComboBox::showPopup()
{
    QComboBox::showPopup();
}

bool CheckableComboBox::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == view()->viewport() &&
        event->type() == QEvent::MouseButtonRelease)
    {
        auto *mouseEvent = static_cast<QMouseEvent *>(event);

        if (mouseEvent->button() == Qt::LeftButton)
        {
            QModelIndex index = view()->indexAt(
                mouseEvent->position().toPoint());

            if (index.isValid())
            {
                auto *model = qobject_cast<QStandardItemModel *>(
                    this->model());

                if (model)
                {
                    QStandardItem *item = model->itemFromIndex(index);

                    if (item && item->isCheckable())
                    {
                        item->setCheckState(
                            item->checkState() == Qt::Checked
                                ? Qt::Unchecked
                                : Qt::Checked);
                        emit checkStateChanged();

                        return true;
                    }
                }
            }
        }
    }

    return QComboBox::eventFilter(watched, event);
}
