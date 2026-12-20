// Copyright (c) 2026 Alexander Grissik
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// See LICENSE for details
#pragma once

#include "GSRequest.h"
#include <optional>
#include <string>

namespace NS_GSAliveAirport
{

class GSReqTrackerAirportRunways final : public GSRequest
{
public:
    GSReqTrackerAirportRunways(GSSimConnect& handler, const std::string& icao): GSRequest(handler), m_icao(icao) {}

    static void InitDatums(GSSimConnect& handler);

    GSInvokeRC Process() override;
    bool OnMessage(SIMCONNECT_RECV* message, DWORD messageSize) override;
    void OnException(SIMCONNECT_RECV_EXCEPTION* message) override;

private:
    void Complete(std::optional<float> longestMeters);

    std::string m_icao;
    float m_longestMeters = 0.0F;
};

}
