/*
 * Copyright (c) 2026 Douglas Gilbert.
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <QComboBox>

class CheckableComboBox : public QComboBox
{
    Q_OBJECT

public:
    explicit CheckableComboBox(QWidget *parent = nullptr);

signals:
    void checkStateChanged();

protected:
    void showPopup() override;

    bool eventFilter(QObject *watched, QEvent *event) override;
};
