// OxygenPlugin
// Created: 9/23/2026 7:59:02 AM

#pragma once

#include "iec104_socket.h"

#include "odkfw_software_channel_plugin.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <deque>
#include <fstream>
#include <iostream>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace odk::framework;

class IEC104_Instance : public SoftwareChannelInstance
{
public:

    IEC104_Instance();
    ~IEC104_Instance() override;

    // Describe how the software channel should be shown in the "Add Channel" dialog
    static odk::RegisterSoftwareChannel getSoftwareChannelInfo();

    InitResult init(const InitParams& params) override;

    bool update() override;

    void create(odk::IfHost* host) override;

    bool configure(
        const odk::UpdateChannelsTelegram& request,
        std::map<std::uint32_t, std::uint32_t>& channel_id_map) override;

    void prepareProcessing(odk::IfHost* host) override;
    void stopProcessing(odk::IfHost* host) override;

    void process(ProcessingContext& context, odk::IfHost* host) override;

private:

    enum class TransmissionMode : int
    {
        CYCLIC = 0,
        SPONTANEOUS = 1
    };

private:

    struct DataPoint
    {
        std::uint64_t m_channel_id = 0;
        odk::ChannelDataformat::SampleFormat m_sample_format = odk::ChannelDataformat::SampleFormat::INVALID;
        std::uint32_t m_ioa = 0;

        bool m_has_range = false;
        double m_range_min = 0.0;
        double m_range_max = 0.0;

        double m_deadband = 1.0;
        double m_cyclic_seconds = 1.0;

        bool m_has_latest = false;
        double m_latest_value = 0.0;
        std::uint64_t m_latest_timestamp = 0;

        bool m_has_last_spontaneous = false;
        double m_last_spontaneous_value = 0.0;

        bool m_enabled = true;
    bool m_source_available = true;

        std::chrono::steady_clock::time_point m_last_cyclic_sent = std::chrono::steady_clock::now();
    };

    struct Event
    {
        std::uint32_t m_ioa = 0;
        float m_value = 0.0f;
        std::uint8_t m_qds = 0;
        std::chrono::system_clock::time_point m_time = std::chrono::system_clock::now();
        bool m_is_important = false;
    };

private:

    void ensureDefaultProperties();
    void refreshConfigFromProperties();
    void rebuildPointsFromRequestedInputs();

    void setServerError(const std::string& error_text);
    std::string getServerError() const;
    void clearServerError();

    void startServer();
    void stopServer();
    void serverThreadMain();

    bool tryAcceptClient();
    void closeClient();
    bool sendBytes(const std::uint8_t* data, std::size_t size);

    void receiveFrames();
    void processApdu(const std::uint8_t* data, std::size_t size);
    void handleIFormat(const std::uint8_t* asdu, std::size_t size);
    void handleUFormat(std::uint8_t control_byte);

    void sendSFrame();
    void sendUFrame(std::uint8_t function_code);
    bool sendIFrame(const std::vector<std::uint8_t>& asdu);

    void flushBufferedEventsToLive();
    void enqueueEvent(const Event& ev);
    bool popBatch(std::vector<Event>& out_batch);
    void generateCyclicEvents();

    void sendInterrogationActivationConfirm(std::uint8_t qoi);
    void sendInterrogationActivationTermination(std::uint8_t qoi);
    void sendInterrogationData();

    void handleClockSync(const std::uint8_t* asdu, std::size_t size);

    std::vector<std::uint8_t> buildType36Asdu(const std::vector<Event>& events, std::uint8_t cot) const;
    std::vector<std::uint8_t> buildType100Asdu(std::uint8_t cot, std::uint8_t qoi) const;

    static void encodeCp56Time2a(std::uint8_t out[7], const std::chrono::system_clock::time_point& tp);
    static bool decodeCp56Time2a(const std::uint8_t in[7], std::chrono::system_clock::time_point& tp);

    double readNumericValue(const StreamIterator& it, odk::ChannelDataformat::SampleFormat fmt) const;
    std::chrono::system_clock::time_point getSynchronizedNow() const;
    void exportChannelMappingCsvAuto();
    bool exportChannelMappingCsv(const std::string& file_path, const std::string& content);
    std::string buildChannelMappingCsvContent();

private:

    PluginChannelPtr m_status_channel;

    std::vector<DataPoint> m_points;
    std::unordered_map<std::uint64_t, std::size_t> m_channel_to_point;
    std::unordered_set<std::uint64_t> m_published_channel_ids;

    mutable std::mutex m_points_mutex;
    std::mutex m_events_mutex;
    mutable std::mutex m_server_error_mutex;
    std::string m_server_error;
    std::deque<Event> m_live_events;
    std::deque<Event> m_buffered_events;

    std::thread m_server_thread;
    std::atomic<bool> m_running = false;
    std::atomic<bool> m_client_connected = false;
    std::atomic<bool> m_data_transfer_active = false;
    std::atomic<bool> m_reconnect_required = false;

    std::atomic<std::uint64_t> m_dropped_events = 0;

    std::uint16_t m_tx_sequence = 0;
    std::uint16_t m_rx_sequence = 0;

    iec104_socket::Handle m_listen_socket = iec104_socket::INVALID_HANDLE;
    iec104_socket::Handle m_client_socket = iec104_socket::INVALID_HANDLE;

    std::vector<std::uint8_t> m_rx_buffer;
    std::chrono::steady_clock::time_point m_next_send_allowed = std::chrono::steady_clock::now();

    unsigned int m_port = 2404;
    unsigned int m_common_address = 1;
    unsigned int m_max_values_per_telegram = 16;
    unsigned int m_max_telegrams_per_second = 150;
    unsigned int m_max_buffered_events = 20000;
    std::atomic<int> m_transmission_mode = static_cast<int>(TransmissionMode::CYCLIC);
    double m_default_deadband = 1.0;
    double m_default_cyclic_seconds = 1.0;

    bool m_has_time_offset = false;
    std::chrono::system_clock::duration m_time_offset = std::chrono::system_clock::duration::zero();
    std::size_t m_last_channel_map_export_hash = 0;
    bool m_has_last_channel_map_export_hash = false;
};

class IEC104 : public SoftwareChannelPlugin<IEC104_Instance>
{
public:
    void registerTranslations() final;
};
