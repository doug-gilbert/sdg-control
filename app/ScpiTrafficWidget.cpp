/*
 * Copyright (c) 2026 Douglas Gilbert.
 * SPDX-License-Identifier: BSD-2-Clause
 */



#include "ScpiTrafficWidget.h"

#include <QListView>
#include <QStandardItemModel>
#include <QStandardItem>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDateTime>
#include <QScrollBar>
#include <QColor>
#include <QFontDatabase>

ScpiTrafficWidget::ScpiTrafficWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 2, 0, 2);
    mainLayout->setSpacing(3);

    auto *header = new QHBoxLayout;

    auto *title = new QLabel("SCPI Activity", this);
    title->setStyleSheet("font-weight: bold;");

    txCountLabel = new QLabel("TX: 0", this);
    rxCountLabel = new QLabel("RX: 0", this);

    auto *clearButton = new QPushButton("Clear", this);
    clearButton->setMaximumWidth(65);

    pauseCheck = new QCheckBox("Pause", this);

    autoScrollCheck = new QCheckBox("Auto-scroll", this);
    autoScrollCheck->setChecked(true);

    header->addWidget(title);
    header->addStretch();
    header->addWidget(txCountLabel);
    header->addWidget(rxCountLabel);
    header->addWidget(pauseCheck);
    header->addWidget(autoScrollCheck);
    header->addWidget(clearButton);

    mainLayout->addLayout(header);

    model = new QStandardItemModel(this);

    view = new QListView(this);
    view->setModel(model);
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view->setSelectionMode(QAbstractItemView::ExtendedSelection);
    view->setUniformItemSizes(true);
    view->setAlternatingRowColors(true);

    view->setFont(QFontDatabase::systemFont(
        QFontDatabase::FixedFont));

    view->setMinimumHeight(65);
    view->setMaximumHeight(100);

    mainLayout->addWidget(view);

    connect(clearButton, &QPushButton::clicked,
            this, [this]()
    {
        model->clear();
        txCount = 0;
        rxCount = 0;
        txCountLabel->setText("TX: 0");
        rxCountLabel->setText("RX: 0");
    });
}

void ScpiTrafficWidget::transmit(const QString &command)
{
    append("TX", command, QColor("#2878cc"));
}

void ScpiTrafficWidget::receive(const QString &response)
{
    append("RX", response, QColor("#26965b"));
}

void ScpiTrafficWidget::append(
    const QString &direction,
    const QString &message,
    const QColor &colour)
{
    if (pauseCheck->isChecked())
        return;

    const QString timestamp =
        QDateTime::currentDateTime()
            .toString("HH:mm:ss.zzz");

    const QString text =
        QString("%1  %2  %3")
            .arg(timestamp, direction, message);

    auto *item = new QStandardItem(text);
    item->setForeground(colour);
    item->setToolTip(message);

    model->appendRow(item);

    while (model->rowCount() > MaxEntries)
        model->removeRow(0);

    if (direction == "TX")
    {
        ++txCount;
        txCountLabel->setText(
            QString("TX: %1").arg(txCount));
    }
    else
    {
        ++rxCount;
        rxCountLabel->setText(
            QString("RX: %1").arg(rxCount));
    }

    if (autoScrollCheck->isChecked())
    {
        view->scrollTo(
            model->index(model->rowCount() - 1, 0));
    }
}

