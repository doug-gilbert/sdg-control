/*
 * Copyright (c) 2026 Douglas Gilbert.
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <QString>

#ifdef HAVE_CONFIG_H
#include "config.h"
#else
#ifdef SDG_DEBUG
#warning "config.h file NOT found"
#endif
#endif

#include "Utility.h"
#include "debug.h"


QString Utility::polarityToString(Polarity polarity)
{
    switch (polarity) {
    case Polarity::Normal:
        return "Normal";
    case Polarity::Inverted:
        return "Inverted";
    }
    return "Normal";    // defensive fallback
}

Polarity Utility::stringToPolarity(const QString &str)
{
    if (str == "Inverted")
        return Polarity::Inverted;
    return Polarity::Normal;
}

QString Utility::outputLoadToString(OutputLoad load)
{
    switch (load) {
    case OutputLoad::Ohms50:
        return "50";
    case OutputLoad::HiZ:
        return "HiZ";
    }
    return "50";
}

OutputLoad Utility::stringToOutputLoad(const QString &str)
{
    if (str == "HiZ")
        return OutputLoad::HiZ;
    return OutputLoad::Ohms50;
}

QString Utility::clockSourceToString(ClockSource refClk)
{
    switch (refClk) {
    case ClockSource::Internal:
        return "Internal";
    case ClockSource::External:
        return "External";
    }
    return "Internal";
}

ClockSource Utility::stringToClockSource(const QString &str)
{
    if (str == "Internal")
        return ClockSource::Internal;
    return ClockSource::External;
}

QString Utility::overVoltageProtectionToString(OverVoltageProtection src)
{
    switch (src) {
    case OverVoltageProtection::On:
        return "On";
    case OverVoltageProtection::Off:
        return "Off";
    }
    return "Off";
}

OverVoltageProtection Utility::stringToOverVoltageProtection(
                                        const QString &str)
{
    if (str == "On" || str == "ON")
        return OverVoltageProtection::On;
    return OverVoltageProtection::Off;
}

QString Utility::phaseModeToString(PhaseMode mode)
{
    switch (mode) {
    case PhaseMode::PhaseLocked:
        return "Phase-Locked";
    case PhaseMode::Independent:
        return "Independent";
    }
    return "PhaseLocked";
}

PhaseMode Utility::stringToPhaseMode(const QString &modeStr)
{
    if (modeStr == "Phase-Locked" || modeStr == "PhaseLocked")
        return PhaseMode::PhaseLocked;
    return PhaseMode::Independent;
}

QString Utility::multiDeviceSyncToString(MultiDeviceSync mds)
{
    switch (mds) {
    case MultiDeviceSync::Master:
        return "Master";
    case MultiDeviceSync::Slave:
        return "Slave";
    }
    return "Off";
}

MultiDeviceSync Utility::stringToMultiDeviceSync(const QString &mdsStr)
{
    if (mdsStr == "Master")
        return MultiDeviceSync::Master;
    if (mdsStr == "Slave")
        return MultiDeviceSync::Slave;
    return MultiDeviceSync::Off;
}

QString Utility::harmonicsTypeToString(HarmonicsType hType)
{
    switch (hType) {
    case HarmonicsType::None:
        return "None";
    case HarmonicsType::Even:
        return "Even";
    case HarmonicsType::Odd:
        return "Odd";
    case HarmonicsType::All:
        return "All";
    }
    return "None";
}


HarmonicsType Utility::stringToHarmonicsType(const QString &hTypeStr)
{
    if (hTypeStr == "None")
        return HarmonicsType::None;
    if (hTypeStr == "Even")
        return HarmonicsType::Even;
    if (hTypeStr == "Odd")
        return HarmonicsType::Odd;
    if (hTypeStr == "All")
        return HarmonicsType::All;
    return HarmonicsType::None;
}
