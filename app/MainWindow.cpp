/*
 * Copyright (c) 2026 Douglas Gilbert.
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QCloseEvent>
#include <QMenuBar>
#include <QAction>
#include <QMessageBox>
#include <QComboBox>
#include <QStringList>
#include <QSettings>
#include <QFileDialog>
#include <QFrame>
#include <QStatusBar>
#include <QToolTip>
#include <QContextMenuEvent>
#include <QMenu>
#include <QActionGroup>

#include <string.h>   // for strchr()

#ifdef HAVE_CONFIG_H
#include "config.h"
#else
#ifdef SDG_DEBUG
#warning "config.h file NOT found"
#endif
#endif

/* Include config.h _before_ any local includes in case they need it */

#include "MainWindow.h"
#include "FrontPanelWindow.h"
#include "InstrumentFactory.h"
#include "SettingsIO.h"
#include "Utility.h"
#include "GeneralWidget.h"
#include "GeneralState.h"
#include "ChannelWidget.h"
#include "QuantityEdit.h"
#include "AppController.h"
#include "cli_options.h"

#include "debug.h"


MainWindow::MainWindow(const CLI_options &cli_opts, QWidget *parent)
    : QMainWindow(parent),
      m_cli_options(cli_opts),
      m_controller(new AppController(this))
{
    setWindowTitle("SDG Control");

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);

    auto *connectionLayout = new QHBoxLayout;

    auto *instrumentLabel = new QLabel("Instrument:", central);
    instrumentLabel->setToolTip(
        "The Instrument is a Siglent SDG2000X series function generator");

    m_instrumentCombo = new QComboBox(central);
    m_instrumentCombo->addItem("Simulator");
    m_instrumentCombo->addItem("Siglent SDG2000X");
    m_instrumentCombo->setToolTip(
        "The Simulator is a dummy backend so no real SDG2000X is needed");

    m_ipaddrLabel = new QLabel("Host / IP:", central);

    QSettings qset("sdg-control", "sdg-control");

    m_ipaddrEdit = new QLineEdit(qset.value("host", "sdg2000x").toString(),
                                 central);
    m_ipaddrEdit->setObjectName("ipaddrEdit");

    m_connectButton = new QPushButton("Connect", central);
    m_connectButton->setObjectName("connectButton");
    m_connectButton->setToolTip(
        "Try to connect to the given Host/IP or the simulator");
    m_disconnectButton = new QPushButton("Disconnect", central);
    m_disconnectButton->setObjectName("disconnectButton");
    m_disconnectButton->setToolTip(
        "Disconnect from either a Host/IP or the simulator");
    m_disconnectButton->setEnabled(false);

    m_immediateCheck = new QCheckBox("Immediate updates", central);
    m_immediateCheck->setObjectName("immediateCheck");
    m_immediateCheck->setChecked(true);
    m_immediateCheck->setToolTip(
        "If Checked: changes are sent to the function generator\n"
        "when editing of each field is complete.\n"
        "If Unchecked: changes are sent when Send button is pressed.");

    m_sendButton = new QPushButton("Send", central);
    m_sendButton->setObjectName("sendButton");
    m_sendButton->hide();
    m_sendButton->setEnabled(false);
    m_sendButton->setToolTip(
        "Send all pending changes to the connected function generator.");

    auto *modeLayout = new QHBoxLayout;

    modeLayout->addWidget(m_immediateCheck);
    modeLayout->addStretch();
    modeLayout->addWidget(m_sendButton);

    layout->addLayout(modeLayout);

    connectionLayout->addWidget(instrumentLabel);
    connectionLayout->addWidget(m_instrumentCombo);
    connectionLayout->addWidget(m_ipaddrLabel);
    connectionLayout->addWidget(m_ipaddrEdit);
    connectionLayout->addWidget(m_connectButton);
    connectionLayout->addWidget(m_disconnectButton);

    layout->addLayout(connectionLayout);

    m_sendButton->installEventFilter(this);

    m_connectionStateEdit = new QLineEdit(central);
    m_connectionStateEdit->setReadOnly(true);
    m_connectionStateEdit->setFocusPolicy(Qt::NoFocus);
    m_connectionStateEdit->setText("Not connected");

    m_generalWidget = new GeneralWidget(m_controller,
                        &m_pendingGeneralState.m_generalDirtyState, central);

    m_ch1Widget = new ChannelWidget(m_controller, 1,
                                    pendingChannelDirtyState(1), central);
    m_ch2Widget = new ChannelWidget(m_controller, 2,
                                    pendingChannelDirtyState(2), central);

    m_refreshButton = new QPushButton("Refresh", central);
    m_refreshButton->setObjectName("refreshButton");
    m_refreshButton->setEnabled(false);
    m_refreshButton->setToolTip(
        "Read the current settings from the function generator.\n"
        "Any unsent changes are discarded.");

    layout->addWidget(m_connectionStateEdit);

    m_scpiTrafficWidget = new ScpiTrafficWidget(central);

    layout->addWidget(m_scpiTrafficWidget);

    auto *generalAndChannelsLayout = new QHBoxLayout;

    generalAndChannelsLayout->addWidget(m_ch1Widget);
    generalAndChannelsLayout->addWidget(m_ch2Widget);
    generalAndChannelsLayout->addWidget(m_generalWidget);

    layout->addLayout(generalAndChannelsLayout);

    layout->addWidget(m_refreshButton);

    auto *frame = new QFrame(this);

    frame->setFrameShape(QFrame::Box);
    frame->setFrameShadow(QFrame::Plain);
    frame->setLineWidth(2);

    auto *frameLayout = new QVBoxLayout(frame);
    frameLayout->setContentsMargins(4, 4, 4, 4);
    frameLayout->addWidget(central);

    setCentralWidget(frame);

    // Start with Simulator showing as default connection selection
    setInstrument(InstrumentType::Simulator);
    m_ipaddrLabel->setVisible(false);
    m_ipaddrEdit->setVisible(false);

    prepareChannelConnects();
    prepareGeneralConnects();

    prepareMainConnects();

    prepareMenuBar();

    loadQSettings();
}

#if 0
    // QLabel can be made selectable, but QLineEdit(read-only) was chosen
    // because it provides a more obvious copyable text field.
    m_connectionStateEdit = new QLabel("Not connected", central);
    m_connectionStateEdit->setTextInteractionFlags(
                Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
#endif

// Offloaded work from the ctor
void MainWindow::prepareMenuBar()
{
    auto *fileMenu = menuBar()->addMenu("&File");

    auto *loadAction = fileMenu->addAction("&Load J settings");
    auto *saveAction = fileMenu->addAction("&Save J settings");
    auto *quitAction = fileMenu->addAction("&Quit");

    connect(loadAction,
            &QAction::triggered,
            this,
            &MainWindow::loadSettings);

    connect(saveAction,
            &QAction::triggered,
            this,
            &MainWindow::saveSettings);

    connect(quitAction,
            &QAction::triggered,
            this,
            &QWidget::close);

    QMenu *editMenu = menuBar()->addMenu("&Edit");

    m_adaptiveDecimalStepAction = editMenu->addAction("Spin second MS digit");
    m_adaptiveDecimalStepAction->setCheckable(true);
    m_adaptiveDecimalStepAction->setChecked(false);
    m_adaptiveDecimalStepAction->setEnabled(false);
    // m_adaptiveDecimalStepAction->setStatusTip(<str>); // but no Status bar
    m_adaptiveDecimalStepAction->setToolTip(
        "In Adaptive decimal step mode the\n"
        "second Most Significant Digit spins");

    editMenu->addSeparator();

    QAction *hdr = editMenu->addAction("Select a Phase/Delay preference:");
    hdr->setEnabled(false);
    // Exclusive group: only one option can be selected
    QActionGroup *group = new QActionGroup(editMenu);
    group->setExclusive(true);
    QAction *offAct = editMenu->addAction("Neither");
    QAction *phaseAct  = editMenu->addAction("Phase");
    QAction *delayAct = editMenu->addAction("Delay");

    for (QAction *action : {offAct, phaseAct, delayAct}) {
        action->setCheckable(true);
        group->addAction(action);
    }
    // Default selection
    phaseAct->setChecked(true);

    editMenu->addSeparator();

    m_resetAction = editMenu->addAction("Reset SDG and set defaults");
    m_clearQAction = editMenu->addAction("Clear Q settings");

    connect(m_resetAction,
            &QAction::triggered,
            this,
            [this]()
            {
                sdgDebug() << "Reset requested";
                if (m_generator && m_generator->reset())
                    refreshClicked();
            });

    connect(m_clearQAction,
            &QAction::triggered,
            this,
            [this]()
            {
                sdgDebug() << "Clear Q settings requested";
                QSettings qset("sdg-control", "sdg-control");
                m_clearQSettingsRequested = true;
                qset.clear();
            });

    connect(m_adaptiveDecimalStepAction,
            &QAction::toggled,
            this,
            [this](bool checked)
            {
                m_controller->secondMSD_inform(checked);
            });

    // Respond to the selected option
    connect(group, &QActionGroup::triggered,
                     [&](QAction *action)
            {
                // sdgDebug() << "Selected preference:" << action->text();
                m_ch1Widget->setUiPhaseDelayPrefer(action->text());
                m_ch2Widget->setUiPhaseDelayPrefer(action->text());
            });

    auto *viewMenu = menuBar()->addMenu("&View");

    m_showChannel1Action = viewMenu->addAction("Show Channel 1");
    m_showChannel1Action->setCheckable(true);
    // Assume at startup, both Channels are visible
    m_showChannel1Action->setChecked(true);
    // At this point the widgets have not yet been shown, so isVisible()
    // cannot be used to initialize these actions.
    // Needs a connect(viewMenu, QMenu::hovered, ...) for toolTip to work
    m_showChannel1Action->setToolTip(
        "When UNchecked, Channel 1 is hidden leaving\n"
        "more screen 'real estate' for Channel 2");

    m_showChannel2Action = viewMenu->addAction("Show Channel 2");
    m_showChannel2Action->setCheckable(true);
    m_showChannel2Action->setChecked(true);
    m_showChannel2Action->setToolTip(
        "When UNchecked, Channel 2 is hidden leaving\n"
        "more screen 'real estate' for Channel 1");

    m_showGeneralAction = viewMenu->addAction("Show General Settings");
    m_showGeneralAction->setCheckable(true);
    m_showGeneralAction->setChecked(false);
    m_showGeneralAction->setToolTip(
        "When Checked, a General settings window will appear\n"
        "when UNchecked, the General settings window is hidden");

    QAction *scpiTrafficAction = viewMenu->addAction("SCPI Activity");

    scpiTrafficAction->setCheckable(true);
    scpiTrafficAction->setChecked(false);
    m_scpiTrafficWidget->setVisible(false);

    m_frontPanelAction = viewMenu->addAction("Show front panel");
    m_frontPanelAction->setCheckable(true);
    m_frontPanelAction->setEnabled(false);
    m_frontPanelAction->setToolTip(
        "Fetch SDG2000X's screen as a bmp and render it");

#ifdef SDG_DEVELOPER_UI
    m_debugStatusAction = viewMenu->addAction("Show Debug status field");
    m_debugStatusAction->setCheckable(true);
    m_debugStatusAction->setChecked(false);
    m_debugStatusAction->setEnabled(true);
    m_ch1Widget->setVisibleUiStatus(false);
    m_ch2Widget->setVisibleUiStatus(false);

    connect(m_debugStatusAction,
            &QAction::toggled,
            this,
            [this](bool checked)
            {
                m_ch1Widget->setVisibleUiStatus(checked);
                m_ch2Widget->setVisibleUiStatus(checked);
            });
#endif

    connect(m_showGeneralAction,
            &QAction::toggled,
            this,
            [this](bool checked)
            {
                m_generalWidget->setVisible(checked);
            });

    connect(m_showChannel1Action,
            &QAction::toggled,
            this,
            [this](bool checked)
            {
                m_ch1Widget->setVisible(checked);
            });

    connect(m_showChannel2Action,
            &QAction::toggled,
            this,
            [this](bool checked)
            {
                m_ch2Widget->setVisible(checked);
            });

    connect(m_frontPanelAction,
            &QAction::toggled,
            this,
            [this](bool checked)
            {
                if (checked)
                {
                    if (!m_frontPanelWindow)
                        createFrontPanelWindow();

                    m_frontPanelWindow->show();
                    m_frontPanelWindow->raise();
                    m_frontPanelWindow->activateWindow();
                    m_frontPanelWindow->updateScreen();
                }
                else
                {
                    if (m_frontPanelWindow)
                        m_frontPanelWindow->hide();
                }
            });

    connect(scpiTrafficAction, &QAction::toggled, m_scpiTrafficWidget,
            &QWidget::setVisible);

    // This connect() is to display the 'Show Channel 1/2' toolTips
    connect(viewMenu,
            &QMenu::hovered,
            this,
            [](QAction *action)
            {
                if (action && !action->toolTip().isEmpty())
                {
                    QToolTip::showText(
                        QCursor::pos(),
                        action->toolTip());
                }
                else
                {
                    QToolTip::hideText();
                }
            });

    auto *helpMenu = menuBar()->addMenu("&Help");

    auto *aboutAction = helpMenu->addAction("&About SDG Control");

    connect(aboutAction,
            &QAction::triggered,
            this,
            [this]()
            {
                QString text;

                text += QString("SDG Control\n\n");
                text += QString("Version: %1\n\n")
                            .arg(SDG_CONTROL_VERSION);
                text += QString(
                    "Controls Siglent SDG2000X series Function/Arbitrary\n");

                text += QString(
                    "Waveform generators over a TCP connection using\n");
                text += QString(
                    "the SCPI command set. Based on the Qt6 application\n");
                text += QString("development framework.\n\n");
                text += QString("Build time: %1").arg(BUILD_TIME);

                QMessageBox::about(this, "About SDG Control", text);
            });
}

void MainWindow::prepareChannelConnects()
{
    connect(m_ch1Widget,
            &ChannelWidget::hideRequested,
            this,
            [this](int)
            {
                m_ch1Widget->hide();
                m_showChannel1Action->setChecked(false);
            });

    connect(m_ch2Widget,
            &ChannelWidget::hideRequested,
            this,
            [this](int)
            {
                m_ch2Widget->hide();
                m_showChannel2Action->setChecked(false);
            });

    // Define a Lambda function to ease the tedium of doing a connect for
    // each channel
    auto connectChannelWidgets =
        [this](auto signal, auto setter)
        {
            connect(m_ch1Widget, signal, this, setter);
            connect(m_ch2Widget, signal, this, setter);
        };

    connectChannelWidgets(
        &ChannelWidget::waveformChanged,
        [this](int channel, const QString &waveform)
        {
            setWaveform(channel, waveform);
        });

    connectChannelWidgets(
        &ChannelWidget::frequencyChanged,
        [this](int channel, double value)
        {
            setFrequency(channel, value);
        });

    connectChannelWidgets(
        &ChannelWidget::periodChanged,
        [this](int channel, double value)
        {
            setPeriod(channel, value);
        });

    connectChannelWidgets(
        &ChannelWidget::amplitudeChanged,
        [this](int channel,
               double value,
               const QString &representation)
        {
            setAmplitude(channel, value, representation);
        });

    connectChannelWidgets(
        &ChannelWidget::offsetChanged,
        [this](int channel,
               double value,
               const QString &representation)
        {
            setOffset(channel, value, representation);
        });

    connectChannelWidgets(
        &ChannelWidget::vHighChanged,
        [this](int channel,
               double value,
               const QString &representation)
        {
            setVHigh(channel, value, representation);
        });

    connectChannelWidgets(
        &ChannelWidget::vLowChanged,
        [this](int channel,
               double value,
               const QString &representation)
        {
            setVLow(channel, value, representation);
        });

    connectChannelWidgets(
        &ChannelWidget::phaseChanged,
        [this](int channel, double value)
        {
            setPhase(channel, value);
        });

    connectChannelWidgets(
        &ChannelWidget::dutyChanged,
        [this](int channel, double value)
        {
            setDuty(channel, value);
        });

    connectChannelWidgets(
        &ChannelWidget::rampSymmetryChanged,
        [this](int channel, double value)
        {
            setRampSymmetry(channel, value);
        });

    connectChannelWidgets(
        &ChannelWidget::pulseWidthChanged,
        [this](int channel, double value)
        {
            setPulseWidth(channel, value);
        });

    connectChannelWidgets(
        &ChannelWidget::pulseRiseChanged,
        [this](int channel, double value)
        {
            setPulseRise(channel, value);
        });

    connectChannelWidgets(
        &ChannelWidget::pulseFallChanged,
        [this](int channel, double value)
        {
            setPulseFall(channel, value);
        });

    connectChannelWidgets(
        &ChannelWidget::noiseBandsetChanged,
        [this](int channel, bool enabled)
        {
            setNoiseBandset(channel, enabled);
        });

    connectChannelWidgets(
        &ChannelWidget::noiseStdevChanged,
        [this](int channel, double value)
        {
            setNoiseStdev(channel, value);
        });

    connectChannelWidgets(
        &ChannelWidget::noiseMeanChanged,
        [this](int channel, double value)
        {
            setNoiseMean(channel, value);
        });

    connectChannelWidgets(
        &ChannelWidget::noiseBandwidthChanged,
        [this](int channel, double value)
        {
            setNoiseBandwidth(channel, value);
        });

    connectChannelWidgets(
        &ChannelWidget::dcOffsetChanged,
        [this](int channel, double value)
        {
            setDcOffset(channel, value);
        });

    connectChannelWidgets(
        &ChannelWidget::dcPrecisionHighChanged,
        [this](int channel, bool enabled)
        {
            setDcPrecisionHigh(channel, enabled);
        });

    connectChannelWidgets(
        &ChannelWidget::polarityChanged,
        [this](int channel, Polarity polarity)
        {
            setPolarity(channel, polarity);
        });

    connectChannelWidgets(
        &ChannelWidget::outputLoadChanged,
        [this](int channel, OutputLoad load)
        {
            setOutputLoad(channel, load);
        });

    connectChannelWidgets(
        &ChannelWidget::externalOutputChanged,
        [this](int channel, bool enabled)
        {
            setExternalOutput(channel, enabled);
        });

    connectChannelWidgets(
        &ChannelWidget::harmonicsTypeChanged,
        [this](int channel, HarmonicsType type)
        {
            setHarmonicsType(channel, type);
        });

    connectChannelWidgets(
        &ChannelWidget::harmonicOrdersChanged,
        [this](int channel, const QSet<int> &orders)
        {
            setHarmonicOrders(channel, orders);

            ChannelWidget *cwid =
                channel == 1 ? m_ch1Widget : m_ch2Widget;

            cwid->restoreHarmonicValues(
                *pendingChannelState(channel));
        });

    connectChannelWidgets(
        &ChannelWidget::harmonicAmplitudeChanged,
        [this](int channel, int order, double value)
        {
            setHarmonicAmplitude(channel, order, value);
        });

    connectChannelWidgets(
        &ChannelWidget::harmonicPhaseChanged,
        [this](int channel, int order, double value)
        {
            setHarmonicPhase(channel, order, value);
        });

    connectChannelWidgets(
        &ChannelWidget::harmonicOrdersChanged,
        [this](int channel)
        {
            ChannelWidget *cwid =
                channel == 1 ? m_ch1Widget : m_ch2Widget;

            cwid->restoreHarmonicValues(*pendingChannelState(channel));
        });
}

void MainWindow::prepareGeneralConnects()
{
    connect(m_generalWidget,
            &GeneralWidget::hideRequested,
            this,
            [this]()
            {
                m_generalWidget->hide();
                m_showGeneralAction->setChecked(false);
            });

    connect(m_generalWidget,
            &GeneralWidget::clockSourceChanged,
            this,
            [this](ClockSource cs)
            {
                setClockSource(cs);
            });

    connect(m_generalWidget,
            &GeneralWidget::overVoltageProtectionChanged,
            this,
            [this](OverVoltageProtection ovp)
            {
                setOverVoltageProtection(ovp);
            });

    connect(m_generalWidget,
            &GeneralWidget::phaseModeChanged,
            this,
            [this](PhaseMode pm)
            {
                setPhaseMode(pm);
            });

    connect(m_generalWidget,
            &GeneralWidget::multiDeviceSyncChanged,
            this,
            [this](MultiDeviceSync mds)
            {
                setMultiDeviceSync(mds);
            });
}

void MainWindow::prepareMainConnects()
{
    connect(m_immediateCheck,
            &QCheckBox::toggled,
            this,
            [this](bool checked)
            {
                m_immediateMode = checked;

                if (checked)
                {
                    m_sendButton->hide();
                    sdgDebug() << "enter Immediate mode";
                }
                else
                {
                    m_sendButton->show();
                    sdgDebug() << "enter Send mode";
                    m_sendButton->setEnabled(m_sendEnabled);
                }
            });

    connect(m_instrumentCombo,
            &QComboBox::currentIndexChanged,
            this,
            [this](int index)
            {
                switch (index)
                {
                case 0:
                    setInstrument(InstrumentType::Simulator);
                    m_ipaddrLabel->setVisible(false);
                    m_ipaddrEdit->setVisible(false);
                    break;
                case 1:
                    setInstrument(InstrumentType::SDG2000X);
                    m_ipaddrLabel->setVisible(true);
                    m_ipaddrEdit->setVisible(true);
                    break;
                }
            });

    connect(m_connectButton,
            &QPushButton::clicked,
            this,
            &MainWindow::connectClicked);

    connect(m_disconnectButton,
            &QPushButton::clicked,
            this,
            &MainWindow::disconnectClicked);

    connect(m_refreshButton,
            &QPushButton::clicked,
            this,
            &MainWindow::refreshClicked);

    connect(m_sendButton,
            &QPushButton::clicked,
            this,
            &MainWindow::sendClicked);
}

MainWindow::~MainWindow()
{
    DEBUG_FUNC << "starting";
    delete m_frontPanelWindow;
    delete m_generator;
}

ChannelState *MainWindow::pendingChannelState(int channel)
{
    // channel argument should be 1 or 2, if otherwise use channel 2
    return &m_pendingState[(channel == 1) ? 0 : 1].m_channelState;
}

ChannelDirtyState *MainWindow::pendingChannelDirtyState(int channel)
{
    return &m_pendingState[(channel == 1) ? 0 : 1].m_channelDirtyState;
}

void MainWindow::setInstrument(InstrumentType type)
{
    if (m_generator)
    {
        if (m_generator->isConnected())
            m_generator->disconnect();

        delete m_generator;
    }

    m_generator = createInstrument(type, this);

    connect(m_generator,
            &Instrument::disconnected,
            this,
            &MainWindow::connectionLost);

    connect(m_generator,
            &Instrument::scpiSent,
            m_scpiTrafficWidget,
            &ScpiTrafficWidget::transmit);

    connect(m_generator,
            &Instrument::scpiReceived,
            m_scpiTrafficWidget,
            &ScpiTrafficWidget::receive);

    m_connectButton->setEnabled(true);
    m_disconnectButton->setEnabled(false);
    m_refreshButton->setEnabled(false);

    m_ch1Widget->setControlsEnabled(false);
    m_ch2Widget->setControlsEnabled(false);
    m_generalWidget->setControlsEnabled(false);

    m_pendingState = {};
    m_pendingGeneralState = {};
    setSendEnabled(false);

    m_connectionStateEdit->setText("Not connected");
}

QString MainWindow::displayIdentification(const QString &idn) const
{
    QStringList fields = idn.split(',');

    if (fields.size() >= 4)
        fields[2] = "<hidden serial>";

    return fields.join(',');
}

#ifdef SDG_DEVELOPER_UI
static void setChannelStatus(int my_chan, ChannelWidget * cwid,
                             const ChannelState &ch)
{
    auto amp = ch.amplitude;
    const QString missing = "---";

    QString common =
    QString("CH%1: %2  %3 Hz  %4,%5,%6 Vpp,Vrms,dBm  Offset %7 V  Phase %8°")
        .arg(my_chan)
        .arg(ch.waveform)
        .arg(ch.frequency, 0, 'f', 1)
        .arg(amp.v_ppValid
                 ? QString::number(amp.getVpp(), 'f', 3) : missing)
        .arg(amp.v_rmsValid
                 ? QString::number(amp.getVrms(), 'f', 3) : missing)
        .arg(amp.dBmValid
                 ? QString::number(amp.get_dBm(), 'f', 1) : missing)
        .arg(ch.offset, 0, 'f', 2)
        .arg(ch.phase, 0, 'f', 1);

    if (ch.waveform == "RAMP")
        cwid->setUiStatus( QString("%1  Sym %2  ExternalOutput %3")
            .arg(common)
            .arg(ch.rampSymmetry)
            .arg(ch.output.externalOutput ? "ON" : "OFF"));
    else if (ch.waveform == "DC")
        cwid->setUiStatus( QString("%1  DC_OFST %2  ExternalOutput %3")
            .arg(common)
            .arg(ch.dcOffset)
            .arg(ch.output.externalOutput ? "ON" : "OFF"));
    else if (ch.waveform == "PULSE")
        cwid->setUiStatus(
            QString("%1  Width %2  Rise %3  Fall %4  ExternalOutput %5")
                   .arg(common)
                   .arg(ch.pulseWidth)
                   .arg(ch.pulseRise)
                   .arg(ch.pulseFall)
                   .arg(ch.output.externalOutput ? "ON" : "OFF"));
    else if (ch.waveform == "SQUARE")
        cwid->setUiStatus( QString("%1  Duty %2 ExternalOutput %3")
            .arg(common)
            .arg(ch.duty)
            .arg(ch.output.externalOutput ? "ON" : "OFF"));
    else if (my_chan == 1 && ch.waveform == "SINE")
        cwid->setUiStatus( QString("%1  ExternalOutput %2  %3")
            .arg(common)
            .arg(ch.output.externalOutput ? "ON" : "OFF")
            .arg(BUILD_TIME));
    else
        cwid->setUiStatus( QString("%1  ExternalOutput %2")
            .arg(common)
            .arg(ch.output.externalOutput ? "ON" : "OFF"));
}
#endif

// This function is called when the Refresh button is pressed
static void setChannelFields(int my_chan, ChannelWidget * cwid,
                             const ChannelState & ch)
{
    cwid->setUiWaveform(ch.waveform);
    cwid->setUiFrequency(ch.frequency);
    cwid->setUiAmplitude(ch.amplitude);
    cwid->setUiOffset(ch.offset);
    cwid->setUiVHigh(ch.vHigh);
    cwid->setUiVLow(ch.vLow);
    cwid->setUiPhase(ch.phase);
    cwid->setUiDuty(ch.duty);
    cwid->setUiRampSymmetry(ch.rampSymmetry);
    cwid->setUiPulseWidth(ch.pulseWidth);
    cwid->setUiPulseRise(ch.pulseRise);
    cwid->setUiPulseFall(ch.pulseFall);
    cwid->setUiNoiseBandset(ch.noiseBandset);
    cwid->setUiNoiseStdev(ch.noiseStdev);
    cwid->setUiNoiseMean(ch.noiseMean);
    cwid->setUiNoiseBandwidth(ch.noiseBandwidth);
    cwid->setUiDcOffset(ch.dcOffset);

// DC Precision is present in the SDG UI/firmware but is not currently
// documented by Siglent and is not returned by BSWV?. Leave the field
// in the application state/UI so it can be wired up if a future
// firmware/SCPI implementation exposes it.
    cwid->setUiDcPrecisionHigh(ch.dcPrecisionHigh);

    // Note: ch.output has type OutputState which holds several fields
    cwid->setUiOutput(ch.output);

    cwid->setUiHarmonics(ch);

#ifdef SDG_DEVELOPER_UI
    setChannelStatus(my_chan, cwid, ch);
#else
    Q_UNUSED(my_chan);
#endif
}

// This function is called when the Refresh button is pressed
static void setGeneralFields(GeneralWidget * gwid, const GeneralState & gs)
{
    gwid->setUiClockSource(gs.clockSource);
    gwid->setUiOverVoltageProtection(gs.overVoltageProtection);
    gwid->setUiPhaseMode(gs.phaseMode);
    gwid->setUiMultiDeviceSync(gs.multiDeviceSync);
}

static inline bool haveIOError(const ChannelState & ch)
{
    return (ch.waveform == "READ TIMEOUT" || ch.waveform == "WRITE ERROR");
}

void MainWindow::refreshClicked()
{
    sdgDebug() << "Refresh clicked";

    constexpr const char *ioErrorMsg = "WRITE or READ error";

    if (!m_generator->isConnected())
    {
        m_connectionStateEdit->setText("Not connected");
        return;
    }

    const bool wasDirty = isSendEnabled();

    m_connectionStateEdit->setText(
               displayIdentification(m_generator->identification()));

    auto ch1 = m_generator->getChannelState(1);

    if (haveIOError(ch1))
    {
        DEBUG_FUNC << ":ch1: " << ioErrorMsg;
        return;
    }
    // Need to carry over userRepresentation from existing UI state
    ch1.amplitude.userRepresentation =
        pendingChannelState(1)->amplitude.userRepresentation;

    setChannelFields(1, m_ch1Widget, ch1);

    auto ch2 = m_generator->getChannelState(2);

    if (haveIOError(ch2))
    {
        DEBUG_FUNC << ":ch2: " << ioErrorMsg;
        return;
    }
    // Need to carry over userRepresentation from existing UI state
    ch2.amplitude.userRepresentation =
        pendingChannelState(2)->amplitude.userRepresentation;

    setChannelFields(2, m_ch2Widget, ch2);

    *pendingChannelState(1) = ch1;
    *pendingChannelState(2) = ch2;

    m_pendingGeneralState.m_generalState = m_generator->getGeneralState();
    setGeneralFields(m_generalWidget, m_pendingGeneralState.m_generalState);

    if (wasDirty)
    {
        // Not a bug: the SDG is the source of truth, so Refresh overwrites
        // locally committed but unsent UI changes.
        // In the future, optionally ask the user to confirm the overwrite.
        DEBUG_FUNC << ">>> Refresh overwrote locally committed unsent data";
    }
    setSendEnabled(false);
}

// Connect replaces the existing pending settings with the state read from
// the SDG (or simulator). In effect, Connect performs a Refresh.
void MainWindow::connectClicked()
{
    DEBUG_FUNC;

    const auto connectionFailed = [this](const QString &message)
    {
        m_connectionStateEdit->setText(message);
        m_ch1Widget->setControlsEnabled(false);
        m_ch2Widget->setControlsEnabled(false);
        m_generalWidget->setControlsEnabled(false);
    };

    const QString address = m_ipaddrEdit->text().trimmed();

    QString host = address;
    quint16 tcp_port = scpi_port_default;

    // Handle bracketed IPv6 addresses: [::1]:5555
    if (address.startsWith('['))
    {
        const int closeBracket = address.indexOf(']');

        if (closeBracket < 0)
        {
            connectionFailed("Invalid address: missing closing bracket");
            return;
        }
        host = address.mid(1, closeBracket - 1);

        const QString remainder = address.mid(closeBracket + 1);

        if (!remainder.isEmpty())
        {
            if (!remainder.startsWith(':'))
            {
                connectionFailed("Invalid address after IPv6 hostname");
                return;
            }

            const QString portText = remainder.mid(1);
            bool ok = false;
            const uint port = portText.toUInt(&ok);

            if (!ok || port < 1 || port > 65535)
            {
                connectionFailed( "Invalid TCP port (must be 1-65535)");
                return;
            }
            tcp_port = static_cast<quint16>(port);
        }
    }
    else
    {
        const int colonCount = address.count(':');

        // A single colon separates hostname and port.
        // Multiple colons are treated as an unbracketed IPv6 address.
        if (colonCount == 1)
        {
            const int colon = address.indexOf(':');

            host = address.left(colon);

            const QString portText = address.mid(colon + 1);
            bool ok = false;
            const uint port = portText.toUInt(&ok);

            if (!ok || port < 1 || port > 65535)
            {
                connectionFailed("Invalid TCP port (must be 1-65535)");
                return;
            }

            tcp_port = static_cast<quint16>(port);
        }
    }

    if (host.isEmpty())
    {
        connectionFailed("Please enter a device name or IP address");
        return;
    }

    if (!m_generator->connectTo(host, tcp_port))
    {
        connectionFailed("Connection failed: " +
                         m_generator->getConnectionError());
        return;
    }

    m_ch1Widget->setControlsEnabled(true);
    m_ch2Widget->setControlsEnabled(true);
    m_generalWidget->setControlsEnabled(true);

    m_refreshButton->setEnabled(true);

    QSettings qset("sdg-control", "sdg-control");
    qset.setValue("host", m_ipaddrEdit->text());

    m_connectionStateEdit->setText(m_generator->identification());

    m_connectButton->setEnabled(false);
    m_disconnectButton->setEnabled(true);

    m_adaptiveDecimalStepAction->setEnabled(true);

    refreshClicked();
    m_instrumentCombo->setEnabled(false);
    updateFrontPanelAction();
}

void MainWindow::disconnectClicked()
{
    DEBUG_FUNC;
    m_generator->disconnect();

    m_connectButton->setEnabled(true);
    m_disconnectButton->setEnabled(false);
    m_refreshButton->setEnabled(false);

    m_adaptiveDecimalStepAction->setEnabled(false);

    m_ch1Widget->setControlsEnabled(false);
    m_ch2Widget->setControlsEnabled(false);
    m_generalWidget->setControlsEnabled(false);

    // m_connectionStateEdit->clear();
    m_connectionStateEdit->setText("Disconnected");
    m_instrumentCombo->setEnabled(true);
    updateFrontPanelAction();
}

void MainWindow::sendClicked()
{
    bool ok = true;

    DEBUG_FUNC;

    if (!m_generator->isConnected())
        return;

    for (int channel = 1; channel <= 2; channel++)
    {
        const auto state = pendingChannelState(channel);
        const auto dirtyState = pendingChannelDirtyState(channel);

        bool local_ok = m_generator->applyChannelState(channel, *state,
                                                       *dirtyState);

        if (local_ok)
        {
            dirtyState->clearAll();

            DEBUG_FUNC << "Chan=" << channel
                       << " apply OK, dirty cleared";
        }
        else
        {
            DEBUG_FUNC << "Chan=" << channel
                       << " setting of at least one field failed";
        }
        ok &= local_ok;
    }

    auto gen_ok = m_generator->applyGeneralState(
                          m_pendingGeneralState.m_generalState,
                          m_pendingGeneralState.m_generalDirtyState);

    if (gen_ok)
    {
        DEBUG_FUNC << "General fields applied OK";
        if (ok)
        {
            DEBUG_FUNC << "Everything applied okay; disabling Send";
            setSendEnabled(false);
        }
    }
    else
    {
        DEBUG_FUNC << "Applying General fields failed";
    }
}

void MainWindow::connectionLost()
{
    DEBUG_FUNC;

    m_connectionStateEdit->setText("Connection lost");

    m_disconnectButton->setEnabled(false);
    m_connectButton->setEnabled(true);
    m_refreshButton->setEnabled(false);

    m_ch1Widget->setControlsEnabled(false);
    m_ch2Widget->setControlsEnabled(false);
    m_generalWidget->setControlsEnabled(false);

    m_instrumentCombo->setEnabled(true);

    updateFrontPanelAction();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    DEBUG_FUNC;

    if (!m_clearQSettingsRequested)
        saveQSettings();

    if (m_generator && m_generator->isConnected())
    {
        m_generator->disconnect();
    }
    if (m_frontPanelWindow)
    {
        DEBUG_FUNC << "closing frontPanelWindow";
        m_frontPanelWindow->close();
    }
    event->accept();
}

void MainWindow::setWaveform(int channel, const QString & waveform)
{
    DEBUG_FUNC << "channel=" << channel << " waveform=" << waveform;
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->waveform = waveform;
    dirtyState->m_waveform = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_waveform = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setFrequency(int channel, double value)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->frequency = value;
    dirtyState->m_frequency = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_frequency = true;
    }
    else
        setSendEnabled(true);
}

// Note that the Period field exists on the UI side (calling this method
// when changes to it are completed) but on the instrument side it is
// represented by its reciprocal placed in the Frequency holder.
void MainWindow::setPeriod(int channel, double value)
{
    if (value > 0.0)
        setFrequency(channel, 1.0 / value);
    else
        DEBUG_FUNC << "<< WILD period=" << value << " chan="
                   << channel << " >>";
}

void MainWindow::setAmplitude(int channel, double value,
                              const QString &representation)
{
    auto pendingState = pendingChannelState(channel);
    AmplitudeState & ampState = pendingState->amplitude;
    auto dirtyState = pendingChannelDirtyState(channel);

    DEBUG_FUNC << "value =" << value << "representation =" << representation;

    ampState.v_ppValid = false;
    ampState.v_rmsValid = false;
    ampState.dBmValid = false;

    if (representation == "Vpp")
    {
        ampState.setAmplitudeVpp(value);
        ampState.v_ppValid = true;
    }
    else if (representation == "mVpp")
    {
        ampState.setAmplitudeVpp(value * 0.001);
        ampState.v_ppValid = true;
    }
    else if (representation == "Vrms")
    {
        ampState.setAmplitudeVrms(value);
        ampState.v_rmsValid = true;
    }
    else if (representation == "mVrms")
    {
        ampState.setAmplitudeVrms(value * 0.001);
        ampState.v_rmsValid = true;
    }
    else if (representation == "dBm")
    {
        ampState.setAmplitude_dBm(value);
        ampState.dBmValid = true;
    }
    else
    {
        sdgDebug() << objectName() << ">>>> BAD representation:"
                   << representation;
        return;
    }
    ampState.userRepresentation = representation;

    dirtyState->m_amplitude = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_amplitude = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setOffset(int channel, double value,
                           const QString &representation)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);
    double volts = value;

    // Normalize to the unit of Volts
    if (representation == "mVdc")
        volts *= 0.001;

    pendingState->offset = volts;

    sdgDebug()
        << "setOffset:"
        << "value =" << value
        << "representation =" << representation
        << "volts =" << volts;

    dirtyState->m_offset = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_offset = false;
    }
    else
        setSendEnabled(true);
}

// According to User manual: Vpp = Vhigh - Vlow     and
// Offset = (Vhigh - Vlow) / 2       also Vpp >= 0 and Vhigh >= Vlow
void MainWindow::setVHigh(int channel, double value,
                          const QString &representation)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);
    double volts = value;

    // Normalize to the unit of Volts
    if (representation == "mV")
        volts *= 0.001;

    if (m_immediateMode && (volts < pendingState->vLow)) {
          DEBUG_FUNC << "Vlow > Vhigh NOT allowed";
         // want pop-up here, ignore volts, set vLow <--- Vhigh and exit??
         return;
    }
    pendingState->vHigh = volts;

    DEBUG_FUNC << "value =" << value << "representation =" << representation
               << "volts =" << volts;

    dirtyState->m_vHigh = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_vHigh = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setVLow(int channel, double value,
                          const QString &representation)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);
    double volts = value;

    // Normalize to the unit of Volts
    if (representation == "mV")
        volts *= 0.001;

    if (m_immediateMode && (volts > pendingState->vHigh)) {
         DEBUG_FUNC << "Vlow > Vhigh NOT allowed";
         // want pop-up here, ignore volts, set vLow <--- Vhigh and exit??
         return;
    }
    pendingState->vLow = volts;

    DEBUG_FUNC << "value =" << value << "representation =" << representation
               << "volts =" << volts;

    dirtyState->m_vLow = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_vLow = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setPhase(int channel, double value)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->phase = value;
    dirtyState->m_phase = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_phase = false;
    }
}

void MainWindow::setDuty(int channel, double value)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->duty = value;
    dirtyState->m_duty = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_duty = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setRampSymmetry(int channel, double value)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->rampSymmetry = value;
    dirtyState->m_rampSymmetry = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_rampSymmetry = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setPulseWidth(int channel, double value)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->pulseWidth = value;
    dirtyState->m_pulseWidth = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_pulseWidth = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setPulseRise(int channel, double value)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->pulseRise = value;
    dirtyState->m_pulseRise = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_pulseRise = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setPulseFall(int channel, double value)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->pulseFall = value;
    dirtyState->m_pulseFall = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_pulseFall = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setNoiseBandset(int channel, bool enabled)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->noiseBandset = enabled;
    dirtyState->m_noiseBandset = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_noiseBandset = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setNoiseStdev(int channel, double value)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->noiseStdev = value;
    dirtyState->m_noiseStdev = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_noiseStdev = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setNoiseMean(int channel, double value)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->noiseMean = value;
    dirtyState->m_noiseMean = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_noiseMean = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setNoiseBandwidth(int channel, double value)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->noiseBandwidth = value;
    dirtyState->m_noiseBandwidth = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_noiseBandwidth = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setDcOffset(int channel, double value)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->dcOffset = value;
    dirtyState->m_dcOffset = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_dcOffset = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setDcPrecisionHigh(int channel, bool enabled)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->dcPrecisionHigh = enabled;
    dirtyState->m_dcPrecisionHigh = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_dcPrecisionHigh = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setPolarity(int channel, Polarity polarity)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->output.polarity = polarity;
    dirtyState->m_polarity = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_polarity = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setOutputLoad(int channel, OutputLoad load)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->output.outputLoad = load;
    dirtyState->m_outputLoad = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_outputLoad = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setExternalOutput(int channel, bool externalOutput)
{
    auto pendingState = pendingChannelState(channel);
    auto dirtyState = pendingChannelDirtyState(channel);

    pendingState->output.externalOutput = externalOutput;
    dirtyState->m_externalOutput = true;
    if (m_immediateMode)
    {
        if (m_generator->applyChannelState(channel, *pendingState,
                                           *dirtyState))
            dirtyState->m_externalOutput = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setClockSource(ClockSource cs)
{
    auto & genState { m_pendingGeneralState.m_generalState };
    auto & genDirty { m_pendingGeneralState.m_generalDirtyState };

    genState.clockSource = cs;
    genDirty.m_clockSource = true;
    if (m_immediateMode)
    {
        if (m_generator->applyGeneralState(genState, genDirty))
            genDirty.m_clockSource = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setOverVoltageProtection(OverVoltageProtection ovp)
{
    auto & genState { m_pendingGeneralState.m_generalState };
    auto & genDirty { m_pendingGeneralState.m_generalDirtyState };

    genState.overVoltageProtection = ovp;
    genDirty.m_overVoltageProtection = true;
    if (m_immediateMode)
    {
        if (m_generator->applyGeneralState(genState, genDirty))
            genDirty.m_overVoltageProtection = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setPhaseMode(PhaseMode pm)
{
    auto & genState { m_pendingGeneralState.m_generalState };
    auto & genDirty { m_pendingGeneralState.m_generalDirtyState };

    genState.phaseMode = pm;
    genDirty.m_phaseMode = true;
    if (m_immediateMode)
    {
        if (m_generator->applyGeneralState(genState, genDirty))
            genDirty.m_phaseMode = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setMultiDeviceSync(MultiDeviceSync mds)
{
    auto & genState { m_pendingGeneralState.m_generalState };
    auto & genDirty { m_pendingGeneralState.m_generalDirtyState };

    genState.multiDeviceSync = mds;
    genDirty.m_multiDeviceSync = true;
    if (m_immediateMode)
    {
        if (m_generator->applyGeneralState(genState, genDirty))
            genDirty.m_multiDeviceSync = false;
    }
    else
        setSendEnabled(true);
}

void MainWindow::setSendEnabled(bool value)
{
    m_sendEnabled = value;

    if (!m_immediateMode)
        m_sendButton->setEnabled(m_sendEnabled);
}

bool MainWindow::isSendEnabled() const
{
    return m_sendEnabled;
}

void MainWindow::setHarmonicsType(int channel, HarmonicsType type)
{
    auto pendingState = pendingChannelState(channel);
    pendingState->harmonicsType = type;
}

void MainWindow::setHarmonicOrders(int channel, const QSet<int> &orders)
{
    auto pendingState = pendingChannelState(channel);
    pendingState->selectedHarmonicOrders = orders;
}

void MainWindow::setHarmonicAmplitude(int channel, int order, double value)
{
    auto pendingState = pendingChannelState(channel);

    pendingState->harmonics[order].amplitude = value;
}

void MainWindow::setHarmonicPhase(int channel, int order, double value)
{
    auto pendingState = pendingChannelState(channel);

    pendingState->harmonics[order].phase = value;
}

void MainWindow::loadSettings()
{
    DEBUG_FUNC;

    QString fileName = QFileDialog::getOpenFileName(
        this,
        tr("Load Settings"),
        QString(),
        tr("JSON settings (*.json)")
    );

    if (fileName.isEmpty())
        return;

    std::array<ChannelState, 2> loadedState;
    GeneralState genState;
    QString error;

    if (!SettingsIO::load(fileName, loadedState, genState, &error))
    {
        sdgDebug() << "Load failed:" << error;
        return;
    }

    *pendingChannelState(1) = loadedState[0];
    pendingChannelDirtyState(1)->setAll();
    *pendingChannelState(2) = loadedState[1];
    pendingChannelDirtyState(2)->setAll();

    m_pendingGeneralState.m_generalState = genState;
    m_pendingGeneralState.m_generalDirtyState.setAll();

    updateWidgetsFromState();

    setSendEnabled(true);
}

void MainWindow::saveSettings()
{
    DEBUG_FUNC;

    QString fileName = QFileDialog::getSaveFileName(
        this,
        tr("Save Settings"),
        QString(),
        tr("JSON settings (*.json)")
    );

    if (fileName.isEmpty())
        return;

    if (!fileName.endsWith(".json", Qt::CaseInsensitive))
        fileName += ".json";

    std::array<ChannelState, 2> stateToSave;

    stateToSave[0] = *pendingChannelState(1);
    stateToSave[1] = *pendingChannelState(2);

    SettingsIO::save(fileName, stateToSave,
                     m_pendingGeneralState.m_generalState);
}

void MainWindow::updateWidgetsFromState()
{
    updateChannelWidget(1, *pendingChannelState(1));
    updateChannelWidget(2, *pendingChannelState(2));

    updateGeneralWidget(m_pendingGeneralState.m_generalState);
}

// This method is only invoked during Load Settings (from JSON) file
void MainWindow::updateChannelWidget(int channel, const ChannelState &state)
{
    ChannelWidget *widget = (channel == 1) ? m_ch1Widget : m_ch2Widget;

    // accept the default second argument of each set*State() method, so
    // that is makeDirty = true.
    // This could be made more efficient by checking the prior value of
    // each field and only setting dirty if the new value is different.
    widget->setUiWaveform(state.waveform);
    widget->setUiFrequency(state.frequency);
    widget->setUiAmplitude(state.amplitude);
    widget->setUiOffset(state.offset);
    widget->setUiVHigh(state.offset);
    widget->setUiVLow(state.offset);
    widget->setUiPhase(state.phase);
    widget->setUiDuty(state.duty);
    widget->setUiRampSymmetry(state.rampSymmetry);
    widget->setUiPulseWidth(state.pulseWidth);
    widget->setUiPulseRise(state.pulseRise);
    widget->setUiPulseFall(state.pulseFall);
    widget->setUiNoiseBandset(state.noiseBandset);
    widget->setUiNoiseStdev(state.noiseStdev);
    widget->setUiNoiseMean(state.noiseMean);
    widget->setUiNoiseBandwidth(state.noiseBandwidth);
    widget->setUiDcOffset(state.dcOffset);
    widget->setUiDcPrecisionHigh(state.dcPrecisionHigh);

    widget->setUiOutput(state.output);
}

void MainWindow::updateGeneralWidget(const GeneralState &state)
{
    m_generalWidget->setUiClockSource(state.clockSource);
    m_generalWidget->setUiOverVoltageProtection(state.overVoltageProtection);
}

void MainWindow::createFrontPanelWindow()
{
    if (m_frontPanelWindow)
        return;

    m_frontPanelWindow = new FrontPanelWindow(m_generator);

    connect(m_frontPanelWindow,
            &FrontPanelWindow::windowClosed,
            this,
            [this]()
            {
                m_frontPanelAction->setChecked(false);
                updateFrontPanelAction();
            });

    connect(m_frontPanelWindow,
            &QObject::destroyed,
            this,
            [this]()
            {
                DEBUG_FUNC << "got QObject destroyed from front panel";
                m_frontPanelWindow = nullptr;
            });
}

void MainWindow::updateFrontPanelAction()
{
    const bool connected =
        m_generator &&
        m_generator->hasFrontPanel() &&
        m_generator->isConnected();

    const bool canHide =
        m_frontPanelWindow &&
        m_frontPanelAction->isChecked();

    m_frontPanelAction->setEnabled(connected || canHide);

    if (m_frontPanelWindow)
        m_frontPanelWindow->setInstrumentConnected(connected);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_sendButton)
    {
        return QWidget::eventFilter(watched, event);
    }
    if (watched == m_sendButton && event->type() == QEvent::ContextMenu)
    {
        auto *contextEvent = static_cast<QContextMenuEvent *>(event);

        showSendContextMenu(contextEvent->globalPos());

        return true;
    }

    return QWidget::eventFilter(watched, event);
}

void MainWindow::showSendContextMenu(const QPoint &globalPos)
{
    QMenu menu(this);

    auto *hiAction = menu.addAction("Highlight changed fields");
    auto *offAction = menu.addAction("Remove highlight from fields");

    connect(hiAction,
            &QAction::triggered,
            this,
            [this]
            {
                m_generalWidget->selectAllIfDirty(true);
                m_ch1Widget->selectAllIfDirty(true);
                m_ch2Widget->selectAllIfDirty(true);
            });

    connect(offAction,
            &QAction::triggered,
            this,
            [this]
            {
                m_generalWidget->selectAllIfDirty(false);
                m_ch1Widget->selectAllIfDirty(false);
                m_ch2Widget->selectAllIfDirty(false);
            });

    if (menu.isEmpty())
        return;

    menu.exec(globalPos);
}

void MainWindow::saveQSettings()
{
    QSettings settings("sdg-control", "sdg-control");

    settings.setValue("geometry", saveGeometry());
    settings.setValue("windowState", saveState());
}

void MainWindow::loadQSettings()
{
    QSettings settings("sdg-control", "sdg-control");

    const QByteArray geometry =
        settings.value("geometry").toByteArray();

    if (!geometry.isEmpty())
        restoreGeometry(geometry);
    else
        resize(860, 500);

    const QByteArray state =
        settings.value("windowState").toByteArray();

    if (!state.isEmpty())
        restoreState(state);
}
