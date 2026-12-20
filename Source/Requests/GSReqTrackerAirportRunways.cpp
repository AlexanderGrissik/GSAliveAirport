// Copyright (c) 2026 Alexander Grissik
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// See LICENSE for details
#include "GSReqTrackerAirportRunways.h"
#include "General/GSAircraftTrackerThread.h"
#include "General/GSLogStream.h"
#include <algorithm>
#include <array>
#include <cstring>

namespace NS_GSAliveAirport
{

void GSReqTrackerAirportRunways::InitDatums(GSSimConnect& handler)
{
    constexpr auto RUNWAY_DATUMS = std::to_array<const char*>({ "OPEN AIRPORT", "OPEN RUNWAY", "LENGTH", "CLOSE RUNWAY", "CLOSE AIRPORT" });
    handler.InvokeAddFacilityDatums(RUNWAY_DATUMS, GSDatumID_AirportRunways);
}

GSInvokeRC GSReqTrackerAirportRunways::Process()
{
    const auto id = m_simHandle.NextRequestID();
    const auto rc = m_simHandle.InvokeRequest(id, SimConnect_RequestFacilityData, GSDatumID_AirportRunways, id, m_icao.c_str(), "");
    if (!rc.isOK()) {
        Complete(std::nullopt);
        GSLogStream::LogError("Runway data request failed for ") << m_icao << ": " << rc.rc;
    }
    return rc;
}

bool GSReqTrackerAirportRunways::OnMessage(SIMCONNECT_RECV* message, DWORD messageSize)
{
    if (message->dwID == SIMCONNECT_RECV_ID_FACILITY_DATA) {
        const auto& entry = *static_cast<const SIMCONNECT_RECV_FACILITY_DATA*>(message);
        if (entry.Type == SIMCONNECT_FACILITY_DATA_RUNWAY && messageSize >= sizeof(entry)) {
            float lengthMeters = 0.0F;
            std::memcpy(&lengthMeters, &entry.Data, sizeof(lengthMeters));
            m_longestMeters = std::max(m_longestMeters, lengthMeters);
        }
        return false;
    }

    if (message->dwID == SIMCONNECT_RECV_ID_FACILITY_DATA_END) {
        Complete(m_longestMeters);
    } else {
        Complete(std::nullopt);
        GSLogStream::LogError("Unexpected runway data response for ") << m_icao << ": " << message->dwID;
    }
    return true;
}

void GSReqTrackerAirportRunways::OnException(SIMCONNECT_RECV_EXCEPTION* message)
{
    Complete(std::nullopt);
    GSLogStream::LogError("Runway data request failed for ") << m_icao << ": " << message->dwException;
}

void GSReqTrackerAirportRunways::Complete(std::optional<float> longestMeters)
{
    auto& tracker = static_cast<GSAircraftTrackerThread&>(m_simHandle);
    tracker.HandleAirportRunways(m_icao, longestMeters);
}

}
