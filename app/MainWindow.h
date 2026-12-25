/*
 * Copyright (c) 2026 Douglas Gilbert.
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <QMainWindow>

#include <array>

#include "InstrumentFactory.h"
#include "ScpiTrafficWidget.h"

class QLineEdit;
class QPushButton;
class QCloseEvent;
class QCheckBox;
class QComboBox;
class QAction;
class QPoint;
class QLabel;

class ChannelWidget;
class AppController;
class FrontPanelWindow;
class GeneralWidget;
class CLI_options;

/// All other windows in sdg-control live within (or are owned by) this one.
/// There is only one instance of this class (i.e. it's a singleton). The
/// destructor of this class is designed to clean up all other windows. All
/// windows (widgets) are modal apart from FrontPanelWindow.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    // constructor (ctor) invoked in main.cpp
    explicit MainWindow(const CLI_options &cli_opts,
                        QWidget *parent = nullptr);

    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:  ///< 'slots' Qt6 keyword not needed with modern connects()s
    void refreshClicked();
    void connectClicked();
    void disconnectClicked();
    void connectionLost();
    void sendClicked();
    void loadSettings();
    void saveSettings();

private:
    bool m_debugFocus = false;

    bool m_immediateMode = true;
    bool m_sendEnabled = false;    ///< is Send button enabled in Send mode

    GeneralWidget *m_generalWidget = nullptr;

    ChannelWidget *m_ch1Widget = nullptr;
    ChannelWidget *m_ch2Widget = nullptr;

    FrontPanelWindow *m_frontPanelWindow = nullptr;
    QAction *m_frontPanelAction = nullptr;
#ifdef SDG_DEVELOPER_UI
    QAction *m_debugStatusAction = nullptr;
#endif

    /**
     * Channel is either 1 or 2. Take care when indexing this array with
     * the channel number (i.e. need to use 'channel - 1' as the index
     * since array indexing is origin 0.
     */
    std::array<PendingChannelState, 2> m_pendingState;

    PendingGeneralState m_pendingGeneralState;

    QCheckBox *m_immediateCheck;
    QPushButton *m_sendButton;

    QLabel * m_ipaddrLabel;
    QLineEdit *m_ipaddrEdit;
    QPushButton *m_connectButton;
    QPushButton *m_disconnectButton;
    QPushButton *m_refreshButton;
    QComboBox *m_instrumentCombo;

    QLineEdit *m_connectionStateEdit;

    ScpiTrafficWidget *m_scpiTrafficWidget;

    QAction *m_resetAction;
    QAction *m_adaptiveDecimalStepAction;
    QAction *m_phaseDelayPreferAction;
    QAction *m_clearQAction;
    bool m_clearQSettingsRequested = false;

    QAction *m_showGeneralAction;

    QAction *m_showChannel1Action;
    QAction *m_showChannel2Action;

    Instrument *m_generator = nullptr;

    AppController *m_controller = nullptr;

    const CLI_options &m_cli_options;

    void loadQSettings();
    void saveQSettings();

    void createFrontPanelWindow();
    void updateFrontPanelAction();

    void setInstrument(InstrumentType type);

    void setSendEnabled(bool value);
    bool isSendEnabled() const;

    void updateWidgetsFromState();
    void updateChannelWidget(int channel, const ChannelState &state);
    void updateGeneralWidget(const GeneralState &state);

    // ChannelWidget fields changed signals call these
    void setWaveform(int channel, const QString & waveform);
    void setFrequency(int channel, double value);
    void setPeriod(int channel, double value);
    void setAmplitude(int channel, double value,
                      const QString &representation);
    void setOffset(int channel, double value, const QString &representation);
    void setVHigh(int channel, double value, const QString &representation);
    void setVLow(int channel, double value, const QString &representation);
    void setPhase(int channel, double value);
    void setDuty(int channel, double value);
    void setRampSymmetry(int channel, double value);
    void setPulseWidth(int channel, double value);
    void setPulseRise(int channel, double value);
    void setPulseFall(int channel, double value);
    void setNoiseBandset(int channel, bool enabled);
    void setNoiseStdev(int channel, double value);
    void setNoiseMean(int channel, double value);
    void setNoiseBandwidth(int channel, double value);
    void setDcOffset(int channel, double value);
    void setDcPrecisionHigh(int channel, bool enabled);
    void setPolarity(int channel, Polarity polarity);
    void setOutputLoad(int channel, OutputLoad load);
    void setExternalOutput(int channel, bool enabled);
    void setHarmonicsType(int channel, HarmonicsType type);
    void setHarmonicOrders(int channel, const QSet<int> &orders);
    void setHarmonicAmplitude(int channel, int order, double value);
    void setHarmonicPhase(int channel, int order, double value);

    // GeneralWidget fields changed signals call these
    void setClockSource(ClockSource cs);
    void setOverVoltageProtection(OverVoltageProtection ovp);
    void setPhaseMode(PhaseMode pm);
    void setMultiDeviceSync(MultiDeviceSync mds);

    // ctor offloads
    void prepareMenuBar();
    void prepareChannelConnects();
    void prepareGeneralConnects();
    void prepareMainConnects();

    QString displayIdentification(const QString &idn) const;

    bool eventFilter(QObject *watched, QEvent *event);

    void showSendContextMenu(const QPoint &globalPos);

    // Access functions for components of m_pendingState. As long as an
    // instance of this class exists, the returned pointer will be valid.
    ChannelState *pendingChannelState(int channel);
    ChannelDirtyState *pendingChannelDirtyState(int channel);
};
