// Copyright (c) 2026 Alexander Grissik
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// See LICENSE for details
#pragma once

namespace NS_GSAliveAirport
{

class GSRunwayInfo
{
public:
    float m_longestMeters = 0.0F;
    bool m_resolveComplete = false;
    bool m_scanRequested = false;

    bool Qualifies() const { return m_resolveComplete && m_longestMeters >= s_minRunwayLengthMeters; }

private:
    static constexpr float s_minRunwayLengthMeters = 152.4F; // 500 ft
};

} // namespace NS_GSAliveAirport
