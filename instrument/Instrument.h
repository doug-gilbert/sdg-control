/*
 * Copyright (c) 2026 Douglas Gilbert.
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <QObject>
#include <QByteArray>

#include "ChannelState.h"
#include "GeneralState.h"

class QString;

constexpr quint16 scpi_port_default = 5025;


class Instrument : public QObject
{
    Q_OBJECT

public:
    explicit Instrument(QObject *parent = nullptr)
        : QObject(parent)
    {
    }

    ~Instrument() override = default;

    virtual bool connectTo(const QString &host,
                           quint16 tcp_port = scpi_port_default) = 0;

    virtual void disconnect() = 0;

    virtual bool isConnected() const = 0;

    virtual QString identification() = 0;

    virtual QString getConnectionError() const = 0;

    virtual ChannelState getChannelState(int channel) = 0;

    virtual GeneralState getGeneralState() = 0;

    virtual bool applyChannelState(int channel,
                                   const ChannelState &state,
                                   const ChannelDirtyState &dirty) = 0;

    virtual bool applyGeneralState(const GeneralState &state,
                                   const GeneralDirtyState &dirty) = 0;

    virtual bool hasFrontPanel() const { return false; }

    virtual QByteArray getFrontPanelImage() { return {}; }

    virtual bool toggleChannelFocus() { return false; }

    virtual bool waitForOperationComplete(int timeout_ms)
         {  Q_UNUSED(timeout_ms) ; return true; }

    virtual bool reset() { return true; }

signals:
    void disconnected();

    void scpiSent(const QString &command);
    void scpiReceived(const QString &response);
};
