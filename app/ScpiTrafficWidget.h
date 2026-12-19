/*
 * Copyright (c) 2026 Douglas Gilbert.
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <QWidget>

class QListView;
class QStandardItemModel;
class QLabel;
class QCheckBox;

class ScpiTrafficWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ScpiTrafficWidget(QWidget *parent = nullptr);

public slots:
    void transmit(const QString &command);
    void receive(const QString &response);

private:
    void append(const QString &direction,
                const QString &message,
                const QColor &colour);

    QListView *view;
    QStandardItemModel *model;

    QLabel *txCountLabel;
    QLabel *rxCountLabel;

    QCheckBox *autoScrollCheck;
    QCheckBox *pauseCheck;

    int txCount = 0;
    int rxCount = 0;

    static constexpr int MaxEntries = 2000;
};

