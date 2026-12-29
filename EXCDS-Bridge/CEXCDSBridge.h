#pragma once
#include "sio_client.h"
#include "EuroScopePlugIn.h"

#include "Response/ExcdsResponse.h"
#include "MessageHandler.h"

#include "InfParser.h"

#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <vector>
#include <Windows.h>

class CEXCDSBridge : public EuroScopePlugIn::CPlugIn
{
public:
    using MessageHandlerFn = void (MessageHandler::*)(sio::event&);

    static CEXCDSBridge* GetInstance();
    static sio::socket::ptr GetSocket();
    static bool IsSocketOpen();
    static void EmitSafe(const std::string& eventName, sio::message::ptr payload);
    static void SendEuroscopeMessage(const char* callsign, const char* message, const char* id);
    static void SendEuroscopeMessage(const char*, ExcdsResponseType);

    CEXCDSBridge();
    virtual ~CEXCDSBridge();

    void Shutdown();

    // Listens to EuroScope
    void OnFlightPlanFlightPlanDataUpdate(EuroScopePlugIn::CFlightPlan FlightPlan);
    void OnFlightPlanFlightStripPushed(EuroScopePlugIn::CFlightPlan fp, const char* sSenderController, const char* sTargetController) override;
    void OnFlightPlanControllerAssignedDataUpdate(EuroScopePlugIn::CFlightPlan FlightPlan, int DataType);
    void OnFlightPlanDisconnect(EuroScopePlugIn::CFlightPlan FlightPlan);
    void OnTimer(int Counter);
    void OnRadarTargetPositionUpdate(EuroScopePlugIn::CRadarTarget rt);
    void OnCompileFrequencyChat(const char* sSenderCallsign,
        double Frequency,
        const char* sChatMessage);
    void OnCompilePrivateChat(const char* sSenderCallsign, const char* sReceiverCallsign, const char* sChatMessage);
    void OnPlaneInformationUpdate(const char* sCallsign, const char* sLivery, const char* sPlaneType);
    void OnControllerDisconnect(EuroScopePlugIn::CController controller);

private:
    struct PendingInboundCommand {
        std::shared_ptr<sio::event> event;
        MessageHandlerFn handler = nullptr;
    };

    void bind_events();
    void ensure_socket_connected();
    void bind_queued(sio::socket::ptr sock, const char* name, MessageHandlerFn handler);
    void queue_inbound_command(sio::event& e, MessageHandlerFn handler);
    void drain_inbound_commands();
    void emit_heartbeat(bool fullFlightPlans);
    void create_marshal_window();
    void destroy_marshal_window();
    void reject_inbound(sio::event& e, const std::string& reason);
    void maybe_query_self_inf();
    void issue_self_inf(const std::string& callsign);
    void clear_session_identity();
    void try_capture_self_inf(const char* sender, const char* receiver, const char* message);
    static LRESULT CALLBACK MarshalWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    MessageHandler _messageHandler;
    bool _eventsBound = false;
    bool _shutdown = false;
    HWND _marshalHwnd = nullptr;

    std::mutex _inboundMutex;
    std::queue<PendingInboundCommand> _inboundQueue;

    std::string _sessionCallsign;
    std::string _sessionCid;
    std::string _euroscopeVersion;
    std::vector<InfPlugin> _sessionPlugins;
    DWORD _lastInfQueryAt = 0;
};
