/*
 * Copyright (c) 2026 Douglas Gilbert.
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <QTcpSocket>
#include <QString>
#include <QByteArray>


class ScpiConnection : public QObject
{
    Q_OBJECT

public:
    explicit ScpiConnection(QObject *parent = nullptr);

    ~ScpiConnection();

    bool connectTo(const QString& host, quint16 port = 5025);

    void disconnect();

    QString query(const QString& command, int timeout = 3000);
    QByteArray queryBinary(const QString& command);

    bool command(const QString& command);

    bool waitForOperationComplete(int timeout_ms = 10000);

    bool isConnected() const;

    QString errorString() const;

    uint32_t numScpiSent() const { return m_numScpiSent; }

signals:
    void disconnected();
    void connectionError(const QString &message);

    // SCPI traffic monitor
    void scpiSent(const QString &command);
    void scpiReceived(const QString &response);

private:
    QTcpSocket socket;

    // Running count of SCPI commands sent. Useful for knowing if
    // anything was sent in the last commit. If not, no need to wait.
    uint32_t m_numScpiSent = 0;

};
