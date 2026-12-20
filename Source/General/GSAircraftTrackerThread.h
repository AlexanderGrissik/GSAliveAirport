// Copyright (c) 2026 Alexander Grissik
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// See LICENSE for details
#pragma once

#include "SimObjects/GSAircraft.h"
#include "General/GSGeography.h"
#include "GSSimConnect.h"
#include "GSAirport.h"
#include "GSRunwayInfo.h"
#include "Requests/GSReqTrackerEventAirportAdded.h"
#include "Requests/GSReqTrackerEventAirportRemoved.h"
#include <chrono>
#include <memory>
#include <optional>
#include <stop_token>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace NS_GSAliveAirport
{

class GSAircraftTrackerThread final : public GSSimConnect
{
public:
    static constexpr DWORD DiscoveryRadiusMeters = 5000;
    static constexpr double DiscoveryRadiusDegPow = GSGeography::DegDistPowFromMeters(DiscoveryRadiusMeters);
    static constexpr double MinAirportRefreshDistMtr = 2000;
    static constexpr double MinAirportRefreshDistDegPow = GSGeography::DegDistPowFromMeters(MinAirportRefreshDistMtr);

    ~GSAircraftTrackerThread() override { Stop(); }
#pragma warning(push)
#pragma warning(disable : 4355)
    GSAircraftTrackerThread(GSSimConnect& singleObserver, GSSimConnect& animThread, GSSimConnect& utilityThread):
        m_singleObserver(singleObserver), m_animThread(animThread), m_utilityThread(utilityThread),
        m_airportAddedReqID(NextRequestID()), m_airportRemovedReqID(NextRequestID()),
        m_airportAddedReq(*this), m_airportRemovedReq(*this) {}
#pragma warning(pop)
    GSAircraftTrackerThread(const GSAircraftTrackerThread &) = delete;
    GSAircraftTrackerThread &operator=(const GSAircraftTrackerThread &) = delete;

    void Start();
    void Stop();
    
    void OnConnect() override;
    void OnDisconnect() override;
    void OnSimStart() override;
    void OnSimStop() override;
    void OnCommand(GSCommand& cmd) override;

    void SetInProgress(bool v) { m_scanInProgress = v; }
    void SetAirportScanInProgress(bool v) { m_scanAirportInProgress = v; }

    using AirportLocation = std::pair<const std::string, GSCoord>;

    void HandleRemoved();
    void ClearFailedAircraft(DWORD objectID) { m_tracked.extract(objectID); }
    bool HandleScanMessage(const SIMCONNECT_RECV_SIMOBJECT_DATA_BYTYPE& entry);
    void HandleAircraftConstScan(const SIMCONNECT_RECV_SIMOBJECT_DATA& entry, const AirportLocation& airportInfo);
    bool HandleScanAirportMessage(const SIMCONNECT_RECV_AIRPORT_LIST &entry);
    void HandleScanAirportRemovedMessage(const SIMCONNECT_RECV_AIRPORT_LIST &entry);
    void HandleAirportInfoMessage(const SIMCONNECT_RECV& entry, DWORD aircraftID, const AirportLocation& airportInfo);
    void HandleAirportRunways(const std::string& icao, std::optional<float> longestMeters);
    GSInvokeRC SpawnTestAircraft(int type, SIMCONNECT_DATA_INITPOSITION& pos);

  private:

    struct GSAirportScanInfo {
        AirportLocation m_location;
        GSRunwayInfo m_runways;
    };

    using AirportScanCache = std::unordered_map<std::string, GSAirportScanInfo>;

    const char* GetDebugName() const override { return "GSAircraftTrackerThread"; }

    static void AircraftTrackerLoop(std::stop_token stopToken, GSAircraftTrackerThread *self);
    void RunLoopTracker(std::stop_token stopToken);

    void RequestScan();
    void RequestAirportScan();
    bool FetchActiveAirport(GSAircraft& aircraft, const AirportLocation& airportInfo);
    void ClearAirport(const std::string& icao);
    bool HandleExistingAircraft(std::shared_ptr<GSAircraft>& aircraft, std::shared_ptr<GSAircraft>& exisitng, const SIMCONNECT_RECV_SIMOBJECT_DATA_BYTYPE& entry);
    void PostNewAircraft(std::shared_ptr<GSAircraft>& aircraft);
    void HandleAircraftUser(std::shared_ptr<GSAircraft>& aircraft);
    void SpawnTestAircrafts();
    void SpawnTestAircraftsJetway();
    void SubscribeAirportList();
    void UnsubscribeAirportList();
    const AirportScanCache::value_type* FindClosesAirportToAircraft(const GSAircraft& aircraft);
    const AirportLocation* ResolveAirportForAircraft(const GSAircraft& aircraft);
    const AirportLocation* IsNewAircraftEligable(const GSAircraft& aircraft);

    std::unordered_map<DWORD, std::shared_ptr<GSAircraft>> m_tracked;
    std::unordered_set<DWORD> m_lastScanIDs;
    GSInvokeRC m_rc{};
    bool m_scanInProgress = false;
    bool m_scanAirportInProgress = false;
    GSSimConnect& m_singleObserver;
    GSSimConnect& m_animThread;
    GSSimConnect& m_utilityThread;
    GSTimePoint m_lastScanTime{};
    GSTimePoint m_lastAirportScanTime{};
    std::jthread m_thread;
    GSAircraft m_userAircraft;
    AirportScanCache m_airportCache;
    std::vector<AirportScanCache::value_type*> m_unresolvedAirports;
    std::unordered_map<std::string, std::pair<size_t, std::shared_ptr<GSAirport>>> m_activeAirports;
    DWORD m_airportAddedReqID = 0;
    DWORD m_airportRemovedReqID = 0;

    GSReqTrackerEventAirportAdded m_airportAddedReq;
    GSReqTrackerEventAirportRemoved m_airportRemovedReq;
};
} // namespace NS_GSAliveAirport
